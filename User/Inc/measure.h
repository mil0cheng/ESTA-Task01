#ifndef __MEASURE_H
#define __MEASURE_H

#include "main.h"
#include "st7796.h"
#include "stdio.h"
#include "handle.h"
#include "tim.h"
#include "auto.h"
#include "spectrum.h"
#include "calib.h"


typedef struct
{
    int16_t max_code;
    int16_t min_code;
    int16_t vpp_code;
    int16_t avg_code;
	
		float freq;
	
} Mvalue_t;

extern Mvalue_t mvalue;
extern Mvalue_t mvalue_ch2;

void Measure_Init(void);
void Measure_Update(const uint16_t *samples, uint16_t len);
float freq_Measure(void);

void DrawMeasureMenu(void);//画测量菜单区

void Measure_Update_ch2(const uint16_t *samples, uint16_t len);
void DrawMeasureMenu_ch2(void);


void FreqComp_Init(void);
void FreqComp_IC_Callback(TIM_HandleTypeDef *htim);
float FreqComp_GetHz(void);
uint8_t FreqComp_IsValid(void);
#define FREQ_COMP_TIMER_HZ  10000000.0f

#endif