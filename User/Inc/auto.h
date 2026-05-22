#ifndef __AUTO_H
#define __AUTO_H

#include "main.h"
#include "ch.h"
#include "measure.h"
#include "math.h"
#include "st7796.h"
#include "stdint.h"
#include "adc.h"

// 进行auto调幅标志位，置1为进行auto调幅
extern volatile uint8_t auto_amp_flag;

extern volatile uint8_t isautolevel;

void auto_Trig_Level(void);
uint16_t* auto_Amp(void);
void amp_Auto_Change(void);
void auto_TimeBase(void);

#endif