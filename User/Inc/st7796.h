#ifndef __ST7796_H
#define __ST7796_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

/*==================== 屏幕分辨率 ====================*/
#define ST7796_LCD_WIDTH   320U
#define ST7796_LCD_HEIGHT  480U



//颜色宏
#define BLACK   0x0000
#define WHITE   0xFFFF
#define RED     0xF800
#define GREEN   0x07E0
#define BLUE    0x001F
#define YELLOW  0xFFE0
#define CYAN    0x07FF
#define MAGENTA 0xF81F
#define GRAY    0x8410
#define ORANGE  0xFD20

//字模范围宏
#define ST7796_FONT_FIRST_CHAR   32U
#define ST7796_FONT_LAST_CHAR    126U

/*==================== 固定引脚映射 ====================*/
/* PE0 -> LCD_CS */
#define ST7796_CS_GPIO_Port      GPIOE
#define ST7796_CS_Pin            GPIO_PIN_0

/* PB0 -> LCD_RST */
#define ST7796_RST_GPIO_Port     GPIOB
#define ST7796_RST_Pin           GPIO_PIN_0

/* PD0 -> LCD_RS(DC) */
#define ST7796_DC_GPIO_Port      GPIOD
#define ST7796_DC_Pin            GPIO_PIN_0

/* PD1 -> LED */
#define ST7796_BL_GPIO_Port      GPIOD
#define ST7796_BL_Pin            GPIO_PIN_1

/*高电平点亮背光*/
#define ST7796_BL_ON_LEVEL       GPIO_PIN_SET
#define ST7796_BL_OFF_LEVEL      GPIO_PIN_RESET

/*==================== DMA发送缓冲大小 ====================*/
/* 一次DMA搬运的字节数，必须为偶数 */
#define ST7796_DMA_BUF_BYTES     1024U

typedef enum
{
    ST7796_ROTATION_0 = 0,   /* 320x480 */
    ST7796_ROTATION_1,       /* 480x320 */
    ST7796_ROTATION_2,       /* 320x480 */
    ST7796_ROTATION_3        /* 480x320 */
} ST7796_Rotation_t;

void ST7796_Init(void);
void ST7796_Reset(void);
void ST7796_SetRotation(ST7796_Rotation_t rotation);

void ST7796_BacklightOn(void);
void ST7796_BacklightOff(void);
void ST7796_DisplayOn(void);
void ST7796_DisplayOff(void);

void ST7796_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ST7796_FillRectDMA(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ST7796_FillScreen(uint16_t color);
void ST7796_DrawImageDMA(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *rgb565);

uint16_t ST7796_GetWidth(void);
uint16_t ST7796_GetHeight(void);
bool ST7796_IsBusy(void);

void ST7796_DrawHLine(uint16_t x, uint16_t y, uint16_t w, uint16_t color);
void ST7796_DrawVLine(uint16_t x, uint16_t y, uint16_t h, uint16_t color);
void ST7796_DrawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);

void ST7796_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

void ST7796_DrawCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color);
void ST7796_FillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color);
//图形绘制函数

void ST7796_DrawCharMono(uint16_t x,
                         uint16_t y,
                         char ch,
                         const uint8_t *font,
                         uint16_t color,
                         uint16_t bg_color);

void ST7796_DrawStringMono(uint16_t x,
                           uint16_t y,
                           const char *str,
                           const uint8_t *font,
                           uint16_t color,
                           uint16_t bg_color);

void UI_DrawDashedVLine(uint16_t x,
                               uint16_t y,
                               uint16_t h,
                               uint16_t dash_len,
                               uint16_t gap_len,
                               uint16_t color);

void UI_DrawDashedHLine(uint16_t x,
                               uint16_t y,
                               uint16_t w,
                               uint16_t dash_len,
                               uint16_t gap_len,
                               uint16_t color);

/* 在 main.c 的 HAL_SPI_TxCpltCallback 里调用 */
void ST7796_SpiTxCpltCallback(SPI_HandleTypeDef *hspi);
												 
												 
extern const uint8_t font_8x8_basic[95][8];


void DrawTwoWave(const uint16_t *ch1, const uint16_t *ch2);
void DrawWave_ch2(const uint16_t *samples, uint16_t wave_color);
												 
												 
#ifdef __cplusplus
}
#endif

#endif
