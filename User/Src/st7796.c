#include "st7796.h"

#include "string.h"
#include "math.h"
#include "ch.h"
#include "calib.h"

extern SPI_HandleTypeDef hspi1;

/*==================== 内部宏 ====================*/
#define ST7796_CS_LOW()    HAL_GPIO_WritePin(ST7796_CS_GPIO_Port,  ST7796_CS_Pin,  GPIO_PIN_RESET)
#define ST7796_CS_HIGH()   HAL_GPIO_WritePin(ST7796_CS_GPIO_Port,  ST7796_CS_Pin,  GPIO_PIN_SET)

#define ST7796_DC_LOW()    HAL_GPIO_WritePin(ST7796_DC_GPIO_Port,  ST7796_DC_Pin,  GPIO_PIN_RESET)
#define ST7796_DC_HIGH()   HAL_GPIO_WritePin(ST7796_DC_GPIO_Port,  ST7796_DC_Pin,  GPIO_PIN_SET)

#define ST7796_RST_LOW()   HAL_GPIO_WritePin(ST7796_RST_GPIO_Port, ST7796_RST_Pin, GPIO_PIN_RESET)
#define ST7796_RST_HIGH()  HAL_GPIO_WritePin(ST7796_RST_GPIO_Port, ST7796_RST_Pin, GPIO_PIN_SET)

#define ST7796_MIN(a,b)    ((a) < (b) ? (a) : (b))

/*==================== 内部变量 ====================*/
static volatile bool s_st7796_dma_busy = false;
static uint16_t s_lcd_width  = ST7796_LCD_WIDTH;
static uint16_t s_lcd_height = ST7796_LCD_HEIGHT;
static ST7796_Rotation_t s_rotation = ST7796_ROTATION_0;

/* H7 上如果开了 D-Cache，DMA 发之前建议 clean 一下 */
__attribute__((section(".lcd_dma_buf"), aligned(32)))
static uint8_t s_dma_buf[ST7796_DMA_BUF_BYTES];
/*==================== DCache清理 ====================*/
static void ST7796_CleanDCache(const void *addr, uint32_t len)
{
#if defined (__DCACHE_PRESENT) && (__DCACHE_PRESENT == 1U)
    uintptr_t start = ((uintptr_t)addr) & ~(uintptr_t)0x1FU;
    uintptr_t end   = (((uintptr_t)addr) + len + 31U) & ~(uintptr_t)0x1FU;
    SCB_CleanDCache_by_Addr((uint32_t *)start, (int32_t)(end - start));
#else
    (void)addr;
    (void)len;
#endif
}

/*==================== 内部辅助函数 ====================*/
static int32_t ST7796_Abs32(int32_t x)
{
    return (x < 0) ? (-x) : x;
}

static void ST7796_DrawPixelSafe(int32_t x, int32_t y, uint16_t color)
{
    if ((x < 0) || (y < 0) ||
        (x >= (int32_t)s_lcd_width) ||
        (y >= (int32_t)s_lcd_height))
    {
        return;
    }

    ST7796_DrawPixel((uint16_t)x, (uint16_t)y, color);
}

static void ST7796_DrawHLineSafe(int32_t x, int32_t y, int32_t w, uint16_t color)
{
    int32_t x_end;

    if ((y < 0) || (y >= (int32_t)s_lcd_height) || (w <= 0))
    {
        return;
    }

    x_end = x + w - 1;

    if ((x > (int32_t)s_lcd_width - 1) || (x_end < 0))
    {
        return;
    }

    if (x < 0)
    {
        w += x;
        x = 0;
    }

    if ((x + w) > (int32_t)s_lcd_width)
    {
        w = (int32_t)s_lcd_width - x;
    }

    if (w <= 0)
    {
        return;
    }

    ST7796_FillRectDMA((uint16_t)x, (uint16_t)y, (uint16_t)w, 1, color);
}

static void ST7796_DrawVLineSafe(int32_t x, int32_t y, int32_t h, uint16_t color)
{
    int32_t y_end;

    if ((x < 0) || (x >= (int32_t)s_lcd_width) || (h <= 0))
    {
        return;
    }

    y_end = y + h - 1;

    if ((y > (int32_t)s_lcd_height - 1) || (y_end < 0))
    {
        return;
    }

    if (y < 0)
    {
        h += y;
        y = 0;
    }

    if ((y + h) > (int32_t)s_lcd_height)
    {
        h = (int32_t)s_lcd_height - y;
    }

    if (h <= 0)
    {
        return;
    }

    ST7796_FillRectDMA((uint16_t)x, (uint16_t)y, 1, (uint16_t)h, color);
}

/*==================== 基础发送函数 ====================*/
static void ST7796_WriteCommand(uint8_t cmd)
{
    ST7796_CS_LOW();
    ST7796_DC_LOW();
    HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY);
    ST7796_CS_HIGH();
}

static void ST7796_WriteData(const uint8_t *data, uint16_t len)
{
    if ((data == NULL) || (len == 0U))
    {
        return;
    }

    ST7796_CS_LOW();
    ST7796_DC_HIGH();
    HAL_SPI_Transmit(&hspi1, (uint8_t *)data, len, HAL_MAX_DELAY);
    ST7796_CS_HIGH();
}

static void ST7796_WriteCommandData(uint8_t cmd, const uint8_t *data, uint16_t len)
{
    ST7796_WriteCommand(cmd);
    ST7796_WriteData(data, len);
}

static void ST7796_TxDmaBlocking(uint8_t *buf, uint16_t len)
{
    if ((buf == NULL) || (len == 0U))
    {
        return;
    }

    while (s_st7796_dma_busy)
    {
    }

    ST7796_CleanDCache(buf, len);

    s_st7796_dma_busy = true;
    if (HAL_SPI_Transmit_DMA(&hspi1, buf, len) != HAL_OK)
    {
        s_st7796_dma_busy = false;
        return;
    }

    while (s_st7796_dma_busy)
    {
    }
}


/* 命令和参数在同一次 CS 事务中发送 */
static void ST7796_WriteCommandDataSameCS(uint8_t cmd, const uint8_t *data, uint16_t len)
{
    ST7796_CS_LOW();

    ST7796_DC_LOW();
    HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY);

    if ((data != NULL) && (len > 0U))
    {
        ST7796_DC_HIGH();
        HAL_SPI_Transmit(&hspi1, (uint8_t *)data, len, HAL_MAX_DELAY);
    }

    ST7796_CS_HIGH();
}

/*==================== 地址窗口 ====================*/
/* 关键修正：
   0x2A -> 参数 -> 0x2B -> 参数 -> 0x2C 连续发送
   并在结尾保持 CS 为低、DC 为高，后续可紧接像素流 */
static void ST7796_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint8_t data[4];
    uint8_t cmd;

    ST7796_CS_LOW();

    /* Column Address Set: 0x2A */
    cmd = 0x2A;
    ST7796_DC_LOW();
    HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY);

    data[0] = (uint8_t)(x0 >> 8);
    data[1] = (uint8_t)(x0 & 0xFF);
    data[2] = (uint8_t)(x1 >> 8);
    data[3] = (uint8_t)(x1 & 0xFF);
    ST7796_DC_HIGH();
    HAL_SPI_Transmit(&hspi1, data, 4, HAL_MAX_DELAY);

    /* Row Address Set: 0x2B */
    cmd = 0x2B;
    ST7796_DC_LOW();
    HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY);

    data[0] = (uint8_t)(y0 >> 8);
    data[1] = (uint8_t)(y0 & 0xFF);
    data[2] = (uint8_t)(y1 >> 8);
    data[3] = (uint8_t)(y1 & 0xFF);
    ST7796_DC_HIGH();
    HAL_SPI_Transmit(&hspi1, data, 4, HAL_MAX_DELAY);

    /* Memory Write: 0x2C */
    cmd = 0x2C;
    ST7796_DC_LOW();
    HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY);

    /* 后续像素数据直接发送 */
    ST7796_DC_HIGH();
}

/*==================== 公共接口 ====================*/
void ST7796_Reset(void)
{
     ST7796_RST_HIGH();
    HAL_Delay(20);

    ST7796_RST_LOW();
    HAL_Delay(50);

    ST7796_RST_HIGH();
    HAL_Delay(150);
}

void ST7796_BacklightOn(void)
{
    HAL_GPIO_WritePin(ST7796_BL_GPIO_Port, ST7796_BL_Pin, ST7796_BL_ON_LEVEL);
}

void ST7796_BacklightOff(void)
{
    HAL_GPIO_WritePin(ST7796_BL_GPIO_Port, ST7796_BL_Pin, ST7796_BL_OFF_LEVEL);
}

void ST7796_DisplayOn(void)
{
    ST7796_WriteCommand(0x29);
}

void ST7796_DisplayOff(void)
{
    ST7796_WriteCommand(0x28);
}

void ST7796_SetRotation(ST7796_Rotation_t rotation)
{
    uint8_t madctl = 0x48;

    s_rotation = rotation;

    switch (rotation)
    {
    case ST7796_ROTATION_0:
        madctl = 0x48;
        s_lcd_width  = 320;
        s_lcd_height = 480;
        break;

    case ST7796_ROTATION_1:
        madctl = 0x28;
        s_lcd_width  = 480;
        s_lcd_height = 320;
        break;

    case ST7796_ROTATION_2:
        madctl = 0x88;
        s_lcd_width  = 320;
        s_lcd_height = 480;
        break;

    case ST7796_ROTATION_3:
        madctl = 0xE8;
        s_lcd_width  = 480;
        s_lcd_height = 320;
        break;

    default:
        madctl = 0x48;
        s_lcd_width  = 320;
        s_lcd_height = 480;
        break;
    }

    ST7796_WriteCommandDataSameCS(0x36, &madctl, 1);
}

void ST7796_Init(void)
{
		HAL_Delay(100);
    uint8_t data[16];

    ST7796_CS_HIGH();
    ST7796_DC_HIGH();
    ST7796_BacklightOff();

    ST7796_Reset();

    /* 软件复位、退出睡眠 */
    ST7796_WriteCommand(0x01);
    HAL_Delay(120);

    ST7796_WriteCommand(0x11);
    HAL_Delay(150);

    /* -------- ST7796S SPI 初始化序列 -------- */
    data[0] = 0xC3;
    ST7796_WriteCommandDataSameCS(0xF0, data, 1);

    data[0] = 0x96;
    ST7796_WriteCommandDataSameCS(0xF0, data, 1);

    data[0] = 0x48;
    ST7796_WriteCommandDataSameCS(0x36, data, 1);

    data[0] = 0x55;   /* RGB565 */
    ST7796_WriteCommandDataSameCS(0x3A, data, 1);

    data[0] = 0x01;
    ST7796_WriteCommandDataSameCS(0xB4, data, 1);

    data[0] = 0x80;
    data[1] = 0x02;
    data[2] = 0x3B;
    ST7796_WriteCommandDataSameCS(0xB6, data, 3);

    data[0] = 0x40;
    data[1] = 0x8A;
    data[2] = 0x00;
    data[3] = 0x00;
    data[4] = 0x29;
    data[5] = 0x19;
    data[6] = 0xA5;
    data[7] = 0x33;
    ST7796_WriteCommandDataSameCS(0xE8, data, 8);

    data[0] = 0x06;
    ST7796_WriteCommandDataSameCS(0xC1, data, 1);

    data[0] = 0xA7;
    ST7796_WriteCommandDataSameCS(0xC2, data, 1);

    data[0] = 0x18;
    ST7796_WriteCommandDataSameCS(0xC5, data, 1);

    HAL_Delay(120);

    data[0]  = 0xF0;
    data[1]  = 0x09;
    data[2]  = 0x0B;
    data[3]  = 0x06;
    data[4]  = 0x04;
    data[5]  = 0x15;
    data[6]  = 0x2F;
    data[7]  = 0x54;
    data[8]  = 0x42;
    data[9]  = 0x3C;
    data[10] = 0x17;
    data[11] = 0x14;
    data[12] = 0x18;
    data[13] = 0x1B;
    ST7796_WriteCommandDataSameCS(0xE0, data, 14);

    data[0]  = 0xE0;
    data[1]  = 0x09;
    data[2]  = 0x0B;
    data[3]  = 0x06;
    data[4]  = 0x04;
    data[5]  = 0x03;
    data[6]  = 0x2B;
    data[7]  = 0x43;
    data[8]  = 0x42;
    data[9]  = 0x3B;
    data[10] = 0x16;
    data[11] = 0x14;
    data[12] = 0x17;
    data[13] = 0x1B;
    ST7796_WriteCommandDataSameCS(0xE1, data, 14);

    data[0] = 0x3C;
    ST7796_WriteCommandDataSameCS(0xF0, data, 1);

    data[0] = 0x69;
    ST7796_WriteCommandDataSameCS(0xF0, data, 1);

    HAL_Delay(120);

    ST7796_DisplayOn();
    HAL_Delay(20);

    ST7796_SetRotation(ST7796_ROTATION_1);
    ST7796_BacklightOn();
}

void ST7796_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
    uint8_t data[2];

    if ((x >= s_lcd_width) || (y >= s_lcd_height))
    {
        return;
    }

    ST7796_SetAddressWindow(x, y, x, y);

    data[0] = (uint8_t)(color >> 8);
    data[1] = (uint8_t)(color & 0xFF);
    HAL_SPI_Transmit(&hspi1, data, 2, HAL_MAX_DELAY);

    ST7796_CS_HIGH();
}

void ST7796_FillRectDMA(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    uint32_t total_bytes;
    uint32_t remaining;
    uint16_t chunk;
    uint8_t hi;
    uint8_t lo;
    uint16_t i;

    if ((x >= s_lcd_width) || (y >= s_lcd_height) || (w == 0U) || (h == 0U))
    {
        return;
    }

    if ((x + w) > s_lcd_width)
    {
        w = s_lcd_width - x;
    }

    if ((y + h) > s_lcd_height)
    {
        h = s_lcd_height - y;
    }

    hi = (uint8_t)(color >> 8);
    lo = (uint8_t)(color & 0xFF);

    for (i = 0; i < ST7796_DMA_BUF_BYTES; i += 2U)
    {
        s_dma_buf[i]     = hi;
        s_dma_buf[i + 1] = lo;
    }

    ST7796_SetAddressWindow(x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));

    total_bytes = (uint32_t)w * (uint32_t)h * 2U;
    remaining = total_bytes;

    /* SetAddressWindow() 结尾已进入写显存状态 */

    while (remaining > 0U)
    {
        chunk = (uint16_t)ST7796_MIN(remaining, ST7796_DMA_BUF_BYTES);
        ST7796_TxDmaBlocking(s_dma_buf, chunk);
        remaining -= chunk;
    }

    ST7796_CS_HIGH();
}

void ST7796_FillScreen(uint16_t color)
{
    ST7796_FillRectDMA(0, 0, s_lcd_width, s_lcd_height, color);
}

void ST7796_FillScreen_Blocking(uint16_t color)
{
    uint32_t pixels;
    uint8_t data[2];

    data[0] = (uint8_t)(color >> 8);
    data[1] = (uint8_t)(color & 0xFF);

    ST7796_SetAddressWindow(0, 0, s_lcd_width - 1U, s_lcd_height - 1U);

    pixels = (uint32_t)s_lcd_width * (uint32_t)s_lcd_height;
    while (pixels--)
    {
        HAL_SPI_Transmit(&hspi1, data, 2, HAL_MAX_DELAY);
    }

    ST7796_CS_HIGH();
}


void ST7796_DrawImageDMA(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *rgb565)
{
    uint32_t total_pixels;
    uint32_t sent_pixels = 0U;
    uint16_t chunk_pixels;
    uint16_t i;
    uint16_t color;

    if ((rgb565 == NULL) || (w == 0U) || (h == 0U))
    {
        return;
    }

    if ((x >= s_lcd_width) || (y >= s_lcd_height))
    {
        return;
    }

    if ((x + w) > s_lcd_width)
    {
        w = s_lcd_width - x;
    }

    if ((y + h) > s_lcd_height)
    {
        h = s_lcd_height - y;
    }

    total_pixels = (uint32_t)w * (uint32_t)h;

    ST7796_SetAddressWindow(x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));

    while (sent_pixels < total_pixels)
    {
        chunk_pixels = (uint16_t)ST7796_MIN((total_pixels - sent_pixels), (ST7796_DMA_BUF_BYTES / 2U));

        for (i = 0; i < chunk_pixels; i++)
        {
            color = rgb565[sent_pixels + i];
            s_dma_buf[2U * i]     = (uint8_t)(color >> 8);
            s_dma_buf[2U * i + 1] = (uint8_t)(color & 0xFF);
        }

        ST7796_TxDmaBlocking(s_dma_buf, (uint16_t)(chunk_pixels * 2U));
        sent_pixels += chunk_pixels;
    }

    ST7796_CS_HIGH();
}

uint16_t ST7796_GetWidth(void)
{
    return s_lcd_width;
}

uint16_t ST7796_GetHeight(void)
{
    return s_lcd_height;
}

bool ST7796_IsBusy(void)
{
    return s_st7796_dma_busy;
}

void ST7796_SpiTxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi == &hspi1)
    {
        s_st7796_dma_busy = false;
    }
}

/*==================== 图形绘制函数 ====================*/
void ST7796_DrawHLine(uint16_t x, uint16_t y, uint16_t w, uint16_t color)
{
    ST7796_DrawHLineSafe((int32_t)x, (int32_t)y, (int32_t)w, color);
}

void ST7796_DrawVLine(uint16_t x, uint16_t y, uint16_t h, uint16_t color)
{
    ST7796_DrawVLineSafe((int32_t)x, (int32_t)y, (int32_t)h, color);
}

void ST7796_DrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color)
{
    int32_t dx = ST7796_Abs32((int32_t)x1 - (int32_t)x0);
    int32_t sx = (x0 < x1) ? 1 : -1;
    int32_t dy = -ST7796_Abs32((int32_t)y1 - (int32_t)y0);
    int32_t sy = (y0 < y1) ? 1 : -1;
    int32_t err = dx + dy;
    int32_t e2;

    while (1)
    {
        ST7796_DrawPixelSafe(x0, y0, color);

        if ((x0 == x1) && (y0 == y1))
        {
            break;
        }

        e2 = 2 * err;

        if (e2 >= dy)
        {
            err += dy;
            x0 += (int16_t)sx;
        }

        if (e2 <= dx)
        {
            err += dx;
            y0 += (int16_t)sy;
        }
    }
}

void ST7796_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if ((w == 0U) || (h == 0U))
    {
        return;
    }

    ST7796_DrawHLine(x, y, w, color);

    if (h > 1U)
    {
        ST7796_DrawHLine(x, (uint16_t)(y + h - 1U), w, color);
    }

    if (h > 2U)
    {
        ST7796_DrawVLine(x, (uint16_t)(y + 1U), (uint16_t)(h - 2U), color);

        if (w > 1U)
        {
            ST7796_DrawVLine((uint16_t)(x + w - 1U), (uint16_t)(y + 1U), (uint16_t)(h - 2U), color);
        }
    }
}

void ST7796_DrawCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color)
{
    int32_t x = 0;
    int32_t y = r;
    int32_t d = 1 - r;

    if (r < 0)
    {
        return;
    }

    while (x <= y)
    {
        ST7796_DrawPixelSafe(x0 + x, y0 + y, color);
        ST7796_DrawPixelSafe(x0 - x, y0 + y, color);
        ST7796_DrawPixelSafe(x0 + x, y0 - y, color);
        ST7796_DrawPixelSafe(x0 - x, y0 - y, color);

        ST7796_DrawPixelSafe(x0 + y, y0 + x, color);
        ST7796_DrawPixelSafe(x0 - y, y0 + x, color);
        ST7796_DrawPixelSafe(x0 + y, y0 - x, color);
        ST7796_DrawPixelSafe(x0 - y, y0 - x, color);

        if (d < 0)
        {
            d += (2 * x + 3);
        }
        else
        {
            d += (2 * (x - y) + 5);
            y--;
        }

        x++;
    }
}

void ST7796_FillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color)
{
    int32_t x = 0;
    int32_t y = r;
    int32_t d = 1 - r;

    if (r < 0)
    {
        return;
    }

    while (x <= y)
    {
        ST7796_DrawHLineSafe(x0 - x, y0 + y, 2 * x + 1, color);
        ST7796_DrawHLineSafe(x0 - x, y0 - y, 2 * x + 1, color);
        ST7796_DrawHLineSafe(x0 - y, y0 + x, 2 * y + 1, color);
        ST7796_DrawHLineSafe(x0 - y, y0 - x, 2 * y + 1, color);

        if (d < 0)
        {
            d += (2 * x + 3);
        }
        else
        {
            d += (2 * (x - y) + 5);
            y--;
        }

        x++;
    }
}

/*==================== 字符和字符串函数 ====================*/
void ST7796_DrawCharMono(uint16_t x,
                         uint16_t y,
                         char ch,
                         const uint8_t *font,
                         uint16_t color,
                         uint16_t bg_color)
{
    uint16_t row;
    uint16_t col;
    const uint8_t *glyph;
    uint8_t ch_u8;
    uint16_t draw_color;

    if (font == NULL)
    {
        return;
    }

    // 如果字符起点已经超出屏幕，直接不画
    if ((x >= 480) || (y >= 360))
    {
        return;
    }

    ch_u8 = (uint8_t)ch;


    if ((ch_u8 >= 'a') && (ch_u8 <= 'z'))
    {
        ch_u8 = (uint8_t)(ch_u8 - 'a' + 'A');
    }

    // 超出字库范围，用 ? 代替
    if ((ch_u8 < ST7796_FONT_FIRST_CHAR) || (ch_u8 > ST7796_FONT_LAST_CHAR))
    {
        ch_u8 = '?';
    }

    glyph = &font[(uint16_t)(ch_u8 - ST7796_FONT_FIRST_CHAR) * 8U];

    for (row = 0U; row < 8U; row++)
    {
        for (col = 0U; col < 8U; col++)
        {
            if (glyph[row] & (0x80U >> col))
            {
                draw_color = color;
            }
            else
            {
                draw_color = bg_color;
            }

            ST7796_DrawPixelSafe((int32_t)x + col,
                                 (int32_t)y + row,
                                 draw_color);
        }
    }
}

void ST7796_DrawStringMono(uint16_t x,
                           uint16_t y,
                           const char *str,
                           const uint8_t *font,
                           uint16_t color,
                           uint16_t bg_color)
{
    uint16_t cur_x;

    if ((str == NULL) || (font == NULL))
    {
        return;
    }

    cur_x = x;

    while (*str != '\0')
    {
        ST7796_DrawCharMono(cur_x,
                             y,
                             *str,
                             font,
                             color,
                             bg_color);

        cur_x += 8U;
        str++;
    }
}



/*==================== 8x8 ASCII 单色字模 ====================*/
/* 对应 ASCII 32~126，每个字符 8 字节，每字节对应一行，bit7~bit0 对应左到右像素 */
const uint8_t font_8x8_basic[95][8] =
{
    [' ' - ST7796_FONT_FIRST_CHAR] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    ['!' - ST7796_FONT_FIRST_CHAR] = {0x18,0x18,0x18,0x18,0x18,0x00,0x18,0x00},
    ['"' - ST7796_FONT_FIRST_CHAR] = {0x36,0x36,0x24,0x00,0x00,0x00,0x00,0x00},
    ['#' - ST7796_FONT_FIRST_CHAR] = {0x24,0x24,0x7E,0x24,0x7E,0x24,0x24,0x00},
    ['%' - ST7796_FONT_FIRST_CHAR] = {0x62,0x64,0x08,0x10,0x20,0x4C,0x8C,0x00},
    ['&' - ST7796_FONT_FIRST_CHAR] = {0x30,0x48,0x30,0x4A,0x44,0x4A,0x34,0x00},
    ['\''- ST7796_FONT_FIRST_CHAR] = {0x18,0x18,0x10,0x00,0x00,0x00,0x00,0x00},
    ['(' - ST7796_FONT_FIRST_CHAR] = {0x0C,0x18,0x30,0x30,0x30,0x18,0x0C,0x00},
    [')' - ST7796_FONT_FIRST_CHAR] = {0x30,0x18,0x0C,0x0C,0x0C,0x18,0x30,0x00},
    ['*' - ST7796_FONT_FIRST_CHAR] = {0x00,0x66,0x3C,0xFF,0x3C,0x66,0x00,0x00},
    ['+' - ST7796_FONT_FIRST_CHAR] = {0x00,0x18,0x18,0x7E,0x18,0x18,0x00,0x00},
    [',' - ST7796_FONT_FIRST_CHAR] = {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x30},
    ['-' - ST7796_FONT_FIRST_CHAR] = {0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00},
    ['.' - ST7796_FONT_FIRST_CHAR] = {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00},
    ['/'- ST7796_FONT_FIRST_CHAR] = {0x06,0x0C,0x18,0x30,0x60,0xC0,0x80,0x00},

    ['0' - ST7796_FONT_FIRST_CHAR] = {0x3C,0x66,0x6E,0x76,0x66,0x66,0x3C,0x00},
    ['1' - ST7796_FONT_FIRST_CHAR] = {0x18,0x38,0x18,0x18,0x18,0x18,0x3C,0x00},
    ['2' - ST7796_FONT_FIRST_CHAR] = {0x3C,0x66,0x06,0x0C,0x18,0x30,0x7E,0x00},
    ['3' - ST7796_FONT_FIRST_CHAR] = {0x3C,0x66,0x06,0x1C,0x06,0x66,0x3C,0x00},
    ['4' - ST7796_FONT_FIRST_CHAR] = {0x0C,0x1C,0x3C,0x6C,0x7E,0x0C,0x1E,0x00},
    ['5' - ST7796_FONT_FIRST_CHAR] = {0x7E,0x60,0x7C,0x06,0x06,0x66,0x3C,0x00},
    ['6' - ST7796_FONT_FIRST_CHAR] = {0x1C,0x30,0x60,0x7C,0x66,0x66,0x3C,0x00},
    ['7' - ST7796_FONT_FIRST_CHAR] = {0x7E,0x06,0x0C,0x18,0x30,0x30,0x30,0x00},
    ['8' - ST7796_FONT_FIRST_CHAR] = {0x3C,0x66,0x66,0x3C,0x66,0x66,0x3C,0x00},
    ['9' - ST7796_FONT_FIRST_CHAR] = {0x3C,0x66,0x66,0x3E,0x06,0x0C,0x38,0x00},

    [':' - ST7796_FONT_FIRST_CHAR] = {0x00,0x18,0x18,0x00,0x18,0x18,0x00,0x00},
    [';' - ST7796_FONT_FIRST_CHAR] = {0x00,0x18,0x18,0x00,0x18,0x18,0x30,0x00},
    ['<' - ST7796_FONT_FIRST_CHAR] = {0x0C,0x18,0x30,0x60,0x30,0x18,0x0C,0x00},
    ['=' - ST7796_FONT_FIRST_CHAR] = {0x00,0x7E,0x00,0x00,0x7E,0x00,0x00,0x00},
    ['>' - ST7796_FONT_FIRST_CHAR] = {0x60,0x30,0x18,0x0C,0x18,0x30,0x60,0x00},
    ['?' - ST7796_FONT_FIRST_CHAR] = {0x3C,0x66,0x06,0x0C,0x18,0x00,0x18,0x00},

    ['A' - ST7796_FONT_FIRST_CHAR] = {0x18,0x3C,0x66,0x66,0x7E,0x66,0x66,0x00},
    ['B' - ST7796_FONT_FIRST_CHAR] = {0x7C,0x66,0x66,0x7C,0x66,0x66,0x7C,0x00},
    ['C' - ST7796_FONT_FIRST_CHAR] = {0x3C,0x66,0x60,0x60,0x60,0x66,0x3C,0x00},
    ['D' - ST7796_FONT_FIRST_CHAR] = {0x78,0x6C,0x66,0x66,0x66,0x6C,0x78,0x00},
    ['E' - ST7796_FONT_FIRST_CHAR] = {0x7E,0x60,0x60,0x7C,0x60,0x60,0x7E,0x00},
    ['F' - ST7796_FONT_FIRST_CHAR] = {0x7E,0x60,0x60,0x7C,0x60,0x60,0x60,0x00},
    ['G' - ST7796_FONT_FIRST_CHAR] = {0x3C,0x66,0x60,0x6E,0x66,0x66,0x3C,0x00},
    ['H' - ST7796_FONT_FIRST_CHAR] = {0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x00},
    ['I' - ST7796_FONT_FIRST_CHAR] = {0x3C,0x18,0x18,0x18,0x18,0x18,0x3C,0x00},
    ['J' - ST7796_FONT_FIRST_CHAR] = {0x1E,0x0C,0x0C,0x0C,0x0C,0x6C,0x38,0x00},
    ['K' - ST7796_FONT_FIRST_CHAR] = {0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x00},
    ['L' - ST7796_FONT_FIRST_CHAR] = {0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x00},
    ['M' - ST7796_FONT_FIRST_CHAR] = {0x63,0x77,0x7F,0x6B,0x63,0x63,0x63,0x00},
    ['N' - ST7796_FONT_FIRST_CHAR] = {0x66,0x76,0x7E,0x7E,0x6E,0x66,0x66,0x00},
    ['O' - ST7796_FONT_FIRST_CHAR] = {0x3C,0x66,0x66,0x66,0x66,0x66,0x3C,0x00},
    ['P' - ST7796_FONT_FIRST_CHAR] = {0x7C,0x66,0x66,0x7C,0x60,0x60,0x60,0x00},
    ['Q' - ST7796_FONT_FIRST_CHAR] = {0x3C,0x66,0x66,0x66,0x6E,0x3C,0x0E,0x00},
    ['R' - ST7796_FONT_FIRST_CHAR] = {0x7C,0x66,0x66,0x7C,0x78,0x6C,0x66,0x00},
    ['S' - ST7796_FONT_FIRST_CHAR] = {0x3C,0x66,0x60,0x3C,0x06,0x66,0x3C,0x00},
    ['T' - ST7796_FONT_FIRST_CHAR] = {0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x00},
    ['U' - ST7796_FONT_FIRST_CHAR] = {0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00},
    ['V' - ST7796_FONT_FIRST_CHAR] = {0x66,0x66,0x66,0x66,0x66,0x3C,0x18,0x00},
    ['W' - ST7796_FONT_FIRST_CHAR] = {0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00},
    ['X' - ST7796_FONT_FIRST_CHAR] = {0x66,0x66,0x3C,0x18,0x3C,0x66,0x66,0x00},
    ['Y' - ST7796_FONT_FIRST_CHAR] = {0x66,0x66,0x66,0x3C,0x18,0x18,0x18,0x00},
    ['Z' - ST7796_FONT_FIRST_CHAR] = {0x7E,0x06,0x0C,0x18,0x30,0x60,0x7E,0x00},

    ['[' - ST7796_FONT_FIRST_CHAR] = {0x3C,0x30,0x30,0x30,0x30,0x30,0x3C,0x00},
    ['\\'- ST7796_FONT_FIRST_CHAR] = {0x80,0xC0,0x60,0x30,0x18,0x0C,0x06,0x00},
    [']' - ST7796_FONT_FIRST_CHAR] = {0x3C,0x0C,0x0C,0x0C,0x0C,0x0C,0x3C,0x00},
    ['^' - ST7796_FONT_FIRST_CHAR] = {0x18,0x3C,0x66,0x42,0x00,0x00,0x00,0x00},
    ['_' - ST7796_FONT_FIRST_CHAR] = {0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0x00},
};

//画虚线
uint16_t UI_MinU16(uint16_t a, uint16_t b)
{
    return (a < b) ? a : b;
}


void UI_DrawDashedHLine(uint16_t x,
                               uint16_t y,
                               uint16_t w,
                               uint16_t dash_len,
                               uint16_t gap_len,
                               uint16_t color)
{
    uint16_t pos = 0U;
    uint16_t seg;

    while (pos < w)
    {
        seg = UI_MinU16(dash_len, (uint16_t)(w - pos));
        ST7796_DrawHLine((uint16_t)(x + pos), y, seg, color);
        pos = (uint16_t)(pos + dash_len + gap_len);
    }
}

void UI_DrawDashedVLine(uint16_t x,
                               uint16_t y,
                               uint16_t h,
                               uint16_t dash_len,
                               uint16_t gap_len,
                               uint16_t color)
{
    uint16_t pos = 0U;
    uint16_t seg;

    while (pos < h)
    {
        seg = UI_MinU16(dash_len, (uint16_t)(h - pos));
        ST7796_DrawVLine(x, (uint16_t)(y + pos), seg, color);
        pos = (uint16_t)(pos + dash_len + gap_len);
    }
}

//画波形
void DrawWave(const uint16_t *samples, uint16_t wave_color)
{
    static uint16_t wave_buf[256][200];
	

    int16_t y_now[200];

    uint16_t adc;
    uint16_t i;
    uint32_t k;

    int16_t x0, y0;
    int16_t x1, y1;

    int16_t x, y;
    int16_t dx, dy;
    int16_t sx, sy;
    int16_t err, e2;

    if (samples == 0)
    {
        return;
    }

     //   x: 1 ~ 200
     //   y: 1 ~ 256

    for (k = 0; k < 200UL * 256UL; k++)
    {
        ((uint16_t *)wave_buf)[k] = BLACK;
    }

		
		if(isTwo == 0){
		
	if(encoder_target == 1){			
		int16_t y_line =256 - ceil((encoder_ct*64-1280)/16);
		for (i = 0; i < 200; i++)
	{
    wave_buf[y_line][i] = GREEN;
	}
}
	}
		
		
    for (i = 0; i < 200; i++)
    {
        adc = samples[i];

        if (adc > 4095)
        {
            adc = 4095;
        }
				
				if(adc <0){
					adc = 0;
		  	}

        y_now[i] = Calib_AdcToY(adc);


        if (y_now[i] < 0)
        {
            y_now[i] = 0;
        }

        if (y_now[i] > 255)
        {
            y_now[i] = 255;
        }
    }
    for (i = 0; i < 199; i++)
    {
        x0 = (int16_t)i;
        y0 = y_now[i];

        x1 = (int16_t)(i + 1);
        y1 = y_now[i + 1];

        if (x1 >= x0)
        {
            dx = x1 - x0;
            sx = 1;
        }
        else
        {
            dx = x0 - x1;
            sx = -1;
        }

        if (y1 >= y0)
        {
            dy = y0 - y1;
            sy = 1;
        }
        else
        {
            dy = y1 - y0;
            sy = -1;
        }

        err = dx + dy;

        x = x0;
        y = y0;

        while (1)
        {
            if ((x >= 0) && (x < 200) && (y >= 0) && (y < 256))
            {
                wave_buf[y][x] = wave_color;
            }

            if ((x == x1) && (y == y1))
            {
                break;
            }

            e2 = err * 2;

            if (e2 >= dy)
            {
                err = err + dy;
                x = x + sx;
            }

            if (e2 <= dx)
            {
                err = err + dx;
                y = y + sy;
            }
        }
    }

 
	if(isTwo == 0){
    ST7796_DrawImageDMA(1, 1, 200, 256, (const uint16_t *)wave_buf);
	}
	if(isTwo == 1){
		
		ST7796_DrawImageDMA(250,30,200,256,(const uint16_t *)wave_buf);
}
	}
