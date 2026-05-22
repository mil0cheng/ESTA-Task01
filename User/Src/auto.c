#include "auto.h"

volatile uint8_t auto_amp_flag = 0;
volatile uint8_t isautolevel = 0;
	
void auto_Trig_Level(void) {

    float a = (((float)mvalue.avg_code / 4096.0f) * 64.0f) + 20.0f;
    __HAL_TIM_SetCounter(&htim4, a);
}

uint16_t* auto_Amp(void) {
    static uint16_t auto_show_frame[200];
    uint16_t *org_frame = get_Adc_Group();
    if (!org_frame) return 0;

    //找最大值和最小值
    uint16_t min = org_frame[0], max = org_frame[0];
    for (int i = 1; i < 200; i++) {
        if (org_frame[i] < min) min = org_frame[i];
        if (org_frame[i] > max) max = org_frame[i];
    }
    uint16_t vpp = max - min;

    //调幅处理整合到单个循环
    for (int i = 0; i < 200; i++) {
        if (vpp < 10) {
            auto_show_frame[i] = 2048; //小信号直接显示在屏幕中间
        } else {
            uint32_t val = ((uint32_t)(org_frame[i] - min) * 3000) / vpp + 500;
            auto_show_frame[i] = (val > 4095) ? 4095 : (uint16_t)val;
        }
    }
    return auto_show_frame;
}

void amp_Auto_Change(void) {

    auto_amp_flag = !auto_amp_flag; 
}

void auto_TimeBase(void) {
    uint32_t signal_freq = freq_Measure();
    if (signal_freq == 0) return;

    uint32_t sample_freq = (signal_freq * 200) / 3;
    if (sample_freq > 3600000) sample_freq = 3600000;
    if (sample_freq == 0) sample_freq = 1;

    // 总分频系数div = 240MHz / sample_freq
    uint64_t div = (240000000ULL + sample_freq / 2) / sample_freq;
    if (div == 0) div = 1;

    // 计算定时器PSC和ARR
    uint32_t psc_div = (div + 65535) / 65536;
    if (psc_div == 0) psc_div = 1; 
    else if (psc_div > 65536) psc_div = 65536;

    uint32_t arr_div = (div + psc_div / 2) / psc_div;
    if (arr_div == 0) arr_div = 1; 
    else if (arr_div > 65536) arr_div = 65536;

    // 修改TIM6前，先停止采样
    uint8_t was_running = ch1_sample_running;
    HAL_TIM_Base_Stop(&htim6);
    HAL_ADC_Stop_DMA(&hadc1);
    ch1_sample_running = 0;

    // 设置新的参数
    __HAL_TIM_SET_PRESCALER(&htim6, psc_div - 1);
    __HAL_TIM_SET_AUTORELOAD(&htim6, arr_div - 1);
    __HAL_TIM_SET_COUNTER(&htim6, 0);
    htim6.Instance->EGR = TIM_EGR_UG;
    ch1_ClearAdcFlag();

    if (was_running) ch1_Start_Sample();
}