#ifndef __CH_H
#define __CH_H

#include "main.h"
#include "stdio.h"
#include "handle.h" 

#define ADC_RING_LEN        1024U
#define ADC_HALF_LEN        512U

#define FRAME_LEN           200U
#define TRIG_PRE_LEN        100U
#define TRIG_POST_LEN       99U

#define ADC_RING_BASE_ADDR  0x30000000UL

extern volatile uint8_t frame_ready;
extern volatile uint8_t trig_mode;
extern volatile uint8_t single_armed;
extern volatile uint8_t ch1_stop_request;
extern volatile uint8_t encoder_target;
extern volatile uint16_t trig_code;
extern volatile uint8_t ch1_sample_running;


void ch1_ClearAdcFlag(void);
void ch1_Init(void);
void ch1_Start_Sample(void);
void ch1_Stop_Sample(void);

void ch1_setSampleRate(uint32_t freq);
void ch1_set36M(void);
void set_TrigCode1(uint16_t dac_code);

void ch1_SetTrigMode(uint8_t mode);//设置触发模式 0为连续触发
void ch1_ArmSingle(void);

uint16_t *get_Adc_Group(void);
uint16_t *get_Adc_Ring(void);

void ch1_ProcessHalf(uint16_t start_idx);

void level_Encoder_Change(void);
void timebase_Encoder_Change(void);
void encoder_task(void);

uint32_t ch1_GetSampleRate(void);//获得当前采样率





//-----------------------------CH2
void ch1_ClearAdcFlag(void);
void ch2_Init(void);
void ch2_Start_Sample(void);
void ch2_Stop_Sample(void);

uint16_t *get_Adc_Group_ch2(void);
uint16_t *get_Adc_Ring_ch2(void);
void ch2_setSampleRate(uint32_t freq);
void ch2_ProcessHalf(uint16_t start_idx);

void ch2_ArmSingle(void);
void ch2_SetTrigMode(uint8_t mode);

uint32_t ch2_GetSampleRate(void);


extern volatile uint8_t frame_ready_ch2;
extern volatile uint8_t trig_mode_ch2;
extern volatile uint8_t single_armed_ch2;
extern volatile uint8_t ch2_stop_request;
extern volatile uint16_t trig_code_ch2;
extern volatile uint8_t ch2_sample_running;








#endif