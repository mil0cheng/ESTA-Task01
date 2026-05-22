#include "ft6336.h"

extern I2C_HandleTypeDef hi2c1;

/*==================== 内部宏 ====================*/
#define FT6336_RST_LOW()   HAL_GPIO_WritePin(FT6336_RST_GPIO_Port, FT6336_RST_Pin, GPIO_PIN_RESET)
#define FT6336_RST_HIGH()  HAL_GPIO_WritePin(FT6336_RST_GPIO_Port, FT6336_RST_Pin, GPIO_PIN_SET)

/*==================== FT6336寄存器 ====================*/
#define FT6336_REG_GEST_ID     0x01
#define FT6336_REG_TD_STATUS   0x02
#define FT6336_REG_P1_XH       0x03
#define FT6336_REG_P1_XL       0x04
#define FT6336_REG_P1_YH       0x05
#define FT6336_REG_P1_YL       0x06
#define FT6336_REG_G_MODE      0xA4

static volatile bool s_ft6336_irq_pending = false;
static uint8_t s_ft6336_rotation = 0;

static bool FT6336_ReadRegs(uint8_t reg, uint8_t *buf, uint16_t len)
{
    if (HAL_I2C_Mem_Read(&hi2c1,
                         FT6336_I2C_ADDR,
                         reg,
                         I2C_MEMADD_SIZE_8BIT,
                         buf,
                         len,
                         100) == HAL_OK)
    {
        return true;
    }

    return false;
}

static bool FT6336_WriteReg(uint8_t reg, uint8_t val)
{
    if (HAL_I2C_Mem_Write(&hi2c1,
                          FT6336_I2C_ADDR,
                          reg,
                          I2C_MEMADD_SIZE_8BIT,
                          &val,
                          1,
                          100) == HAL_OK)
    {
        return true;
    }

    return false;
}

static void FT6336_MapXYByRotation(uint16_t *x, uint16_t *y)
{
    uint16_t raw_x = *x;
    uint16_t raw_y = *y;

    switch (s_ft6336_rotation)
    {
    case 0:
        *x = raw_x;
        *y = raw_y;
        break;

    case 1:
        *x = raw_y;
        *y = 320U - 1U - raw_x;
        break;

    case 2:
        *x = 320U - 1U - raw_x;
        *y = 480U - 1U - raw_y;
        break;

    case 3:
        *x = 480U - 1U - raw_y;
        *y = raw_x;
        break;

    default:
        *x = raw_x;
        *y = raw_y;
        break;
    }
}

void FT6336_Reset(void)
{
    FT6336_RST_LOW();
    HAL_Delay(10);
    FT6336_RST_HIGH();
    HAL_Delay(300);
}

void FT6336_Init(void)
{
    uint8_t mode = 0x01; /* interrupt trigger mode */

    FT6336_Reset();

    (void)FT6336_WriteReg(FT6336_REG_G_MODE, mode);

    s_ft6336_irq_pending = false;
    s_ft6336_rotation = 0;
}

void FT6336_SetRotation(uint8_t rotation)
{
    s_ft6336_rotation = (rotation & 0x03U);
}

bool FT6336_ReadTouch(FT6336_Touch_t *touch)
{
    uint8_t buf[6];
    uint16_t x;
    uint16_t y;

    if (touch == NULL)
    {
        return false;
    }

    touch->x       = 0;
    touch->y       = 0;
    touch->event   = 0;
    touch->gesture = 0;
    touch->points  = 0;
    touch->pressed = false;

    // 从0x01开始读
    if (!FT6336_ReadRegs(FT6336_REG_GEST_ID, buf, 6))
    {
        return false;
    }

    touch->gesture = buf[0];
    touch->points  = (buf[1] & 0x0FU);

    if ((touch->points == 0U) || (touch->points > 2U))
    {
        s_ft6336_irq_pending = false;
        return false;
    }

    touch->event = (uint8_t)((buf[2] >> 6) & 0x03U);

    x = (uint16_t)(((uint16_t)(buf[2] & 0x0FU) << 8) | buf[3]);
    y = (uint16_t)(((uint16_t)(buf[4] & 0x0FU) << 8) | buf[5]);

    FT6336_MapXYByRotation(&x, &y);

    touch->x = x;
    touch->y = y;
    touch->pressed = true;

    s_ft6336_irq_pending = false;
    return true;
}

void FT6336_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == FT6336_INT_Pin)
    {
        s_ft6336_irq_pending = true;
    }
}

bool FT6336_HasIRQ(void)
{
    return s_ft6336_irq_pending;
}

void FT6336_ClearIRQ(void)
{
    s_ft6336_irq_pending = false;
}