#ifndef __HANDLE_H
#define __HANDLE_H

#include "main.h"
#include "st7796.h"
#include "ch.h"

typedef enum
{
	TB_0P2S = 0,
	TB_0P2MS,
	TB_20US,
	TB_5US,
	TB_CONTINUE
	
}Timebase_m;

typedef enum
{
	VDIV_1V = 0,
	VDIV_0P1V,
	VDIV_0P01V
	
}Voltdiv_m;

typedef enum
{
    COUPLE_DC = 0,
    COUPLE_AC
} Couple_m;


typedef struct
{
	Timebase_m timebase;
	Voltdiv_m voltdiv;
	Couple_m couple;
	uint8_t ch_flag;//置1为通道1，置0为通道2
}Ch_t;

extern Ch_t ch1;
extern Ch_t ch2;

void handleTimeBt(Ch_t ch);
void handleVoltBt(Ch_t ch);
void ch1_setVoltDiv(Voltdiv_m voltdiv);

extern volatile uint8_t vdiv;//电压档标志位

void CH1_setCouple(Couple_m couple);

void ch2_setVoltDiv(Voltdiv_m voltdiv);

#endif