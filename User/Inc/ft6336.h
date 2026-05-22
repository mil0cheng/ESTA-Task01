#ifndef __FT6336_H
#define __FT6336_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

/*==================== 固定引脚映射 ====================*/
/* PD2 -> CTP_RST */
#define FT6336_RST_GPIO_Port      GPIOD
#define FT6336_RST_Pin            GPIO_PIN_2

/* PE1 -> CTP_INT */
#define FT6336_INT_GPIO_Port      GPIOE
#define FT6336_INT_Pin            GPIO_PIN_1

/* FT6336U 7-bit地址为0x38，HAL里要左移1位 */
#define FT6336_I2C_ADDR           (0x38 << 1)

typedef struct
{
    uint16_t x;
    uint16_t y;
    uint8_t  event;      /* 0:按下 1:抬起 2:接触 3:无事件 */
    uint8_t  gesture;
    uint8_t  points;
    bool     pressed;
} FT6336_Touch_t;

void FT6336_Init(void);
void FT6336_Reset(void);
void FT6336_SetRotation(uint8_t rotation);

/* 可周期性调用，也可在EXTI置位后调用 */
bool FT6336_ReadTouch(FT6336_Touch_t *touch);

/* 在 main.c 的 HAL_GPIO_EXTI_Callback 里调用 */
void FT6336_EXTI_Callback(uint16_t GPIO_Pin);

/* 查询是否收到过触摸中断 */
bool FT6336_HasIRQ(void);
void FT6336_ClearIRQ(void);

#ifdef __cplusplus
}
#endif

#endif