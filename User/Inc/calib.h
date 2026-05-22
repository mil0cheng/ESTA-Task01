#ifndef __CALIB_H
#define __CALIB_H

#include "main.h"
#include "tim.h"
#include "gpio.h"
#include "ch.h"

typedef struct {
    uint16_t zero;           // 零点 ADC 值
    float code_per_div;      // 每格对应的 ADC 差值
    float neg_k;             // 负半周修正系数
    float v_per_div;         // 当前档位的电压值 (如 1.0f, 0.1f, 0.01f)
} CalibParam_t;

// [0]1V/div
// [1]0.1V/div
// [2]0.01V/div
extern CalibParam_t calib_params[3];

void Calib_Init(void);
void Calib_Run(void);
int16_t Calib_AdcToY(uint16_t adc);
float Calib_AdcToVolt(uint16_t adc);

#endif