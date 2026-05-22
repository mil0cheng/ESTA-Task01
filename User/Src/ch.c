#include "ch.h"
#include "adc.h"
#include "dac.h"
#include "tim.h"
#include "usart.h"
#include "stdio.h"

uint16_t * const adc_ring = (uint16_t *)ADC_RING_BASE_ADDR;
uint16_t frame[FRAME_LEN];

volatile uint8_t frame_ready = 0;//一帧（frame）装填完成
volatile uint8_t ch1_sample_running = 0;//正在采样

volatile uint16_t trig_code = 2048U;//触发电平
//单次触发标志位---
volatile uint8_t trig_mode = 0;          //0 连续触发，1 单次触发
volatile uint8_t single_armed = 0;       //0 未等待单次触发，1正在等待单次触发
volatile uint8_t ch1_stop_request = 0;   //1 主循环里停止采样

//编码器
volatile uint8_t encoder_target = 0;   //0：不控制任何东西  1：控制触发电平  2：控制扫描速度


//-----------------------------CH2
volatile uint8_t ch2_sample_running = 0;//正在采样
volatile uint8_t frame_ready_ch2 = 0;//一帧（frame）装填完成

uint16_t * const adc_ring_ch2 = (uint16_t *)0x30020000UL;
uint16_t frame_ch2[FRAME_LEN];

volatile uint16_t trig_code_ch2 = 2048U;//触发电平

//单次触发标志位---
volatile uint8_t trig_mode_ch2 = 0;          //0 连续触发，1 单次触发
volatile uint8_t single_armed_ch2 = 0;       //0 未等待单次触发，1 正在等待单次触发
volatile uint8_t ch2_stop_request = 0;   //1 主循环里停止采样


void ch1_ClearAdcFlag(void)
{
    __HAL_ADC_CLEAR_FLAG(&hadc1, ADC_FLAG_EOC);
    __HAL_ADC_CLEAR_FLAG(&hadc1, ADC_FLAG_EOS);
    __HAL_ADC_CLEAR_FLAG(&hadc1, ADC_FLAG_OVR);
}

void ch2_ClearAdcFlag(void){
    __HAL_ADC_CLEAR_FLAG(&hadc2, ADC_FLAG_EOC);
    __HAL_ADC_CLEAR_FLAG(&hadc2, ADC_FLAG_EOS);
    __HAL_ADC_CLEAR_FLAG(&hadc2, ADC_FLAG_OVR);
}

void ch1_Init(void)
{
    ch1_sample_running = 0;
    frame_ready = 0;

    ch1_setSampleRate(100000U);
    ch1_setVoltDiv(VDIV_1V);

    HAL_TIM_Base_Stop(&htim6);
    HAL_ADC_Stop_DMA(&hadc1);

    __HAL_TIM_SET_COUNTER(&htim6, 0);

    ch1_ClearAdcFlag();

    HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);

    //设置初始触发电平
    set_TrigCode1(2048U);
}

void ch2_Init(void){
    ch2_sample_running = 0;
    frame_ready_ch2 = 0;

    ch2_setSampleRate(100000U);
    ch2_setVoltDiv(VDIV_1V);

    HAL_TIM_Base_Stop(&htim15);
    HAL_ADC_Stop_DMA(&hadc2);

    __HAL_TIM_SET_COUNTER(&htim15, 0);

    ch2_ClearAdcFlag();

    //HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);
    trig_code = 2048U;
}

void ch1_Start_Sample(void)//重新启动 ADC + DMA + TIM6
{
    HAL_TIM_Base_Stop(&htim6);
    HAL_ADC_Stop_DMA(&hadc1);

    frame_ready = 0;

    __HAL_TIM_SET_COUNTER(&htim6, 0);
    ch1_ClearAdcFlag();

    //ADC + DMA 准备好
    //DMA Circular 模式
    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_ring, ADC_RING_LEN);

    //TIM6 开始输出 TRGO
    HAL_TIM_Base_Start(&htim6);
    ch1_sample_running = 1;
}

void ch2_Start_Sample(void)//重新启动 ADC + DMA + TIM15
{
    HAL_TIM_Base_Stop(&htim15);
    HAL_ADC_Stop_DMA(&hadc2);

    frame_ready_ch2 = 0;

    __HAL_TIM_SET_COUNTER(&htim15, 0);
    ch2_ClearAdcFlag();

    //ADC + DMA 准备好
    //DMA Circular 模式
    HAL_ADC_Start_DMA(&hadc2, (uint32_t *)adc_ring_ch2, ADC_RING_LEN);

    //TIM6 开始输出 TRGO
    HAL_TIM_Base_Start(&htim15);
    ch2_sample_running = 1;
}

void ch1_Stop_Sample(void)
{
    HAL_TIM_Base_Stop(&htim6);
    HAL_ADC_Stop_DMA(&hadc1);
    ch1_sample_running = 0;
}

void ch2_Stop_Sample(void)
{
    HAL_TIM_Base_Stop(&htim15);
    HAL_ADC_Stop_DMA(&hadc2);
    ch2_sample_running = 0;
}

uint16_t *get_Adc_Group(void)
{
    //返回200点显示帧
    return frame;
}

uint16_t *get_Adc_Group_ch2(void)
{
    //返回200点显示帧
    return frame_ch2;
}

uint16_t *get_Adc_Ring(void)
{
    //返回 1024 点原始循环缓冲区
    return adc_ring;
}

uint16_t *get_Adc_Ring_ch2(void)
{
    //返回 1024 点原始循环缓冲区
    return adc_ring_ch2;
}

void ch1_setSampleRate(uint32_t freq)
{
    uint32_t arr = 0;

    if (freq == 0U)
    {
        freq = 1U;
    }

    HAL_TIM_Base_Stop(&htim6);
    HAL_ADC_Stop_DMA(&hadc1);

    //TIM6 时钟 240MHz
    //PSC = 59
    //技术频率4MHz
    arr = (4000000U) / freq;

    if (arr == 0U)
    {
        arr = 1U;
    }

    arr = arr - 1U;

    __HAL_TIM_SET_PRESCALER(&htim6, 59);
    __HAL_TIM_SET_AUTORELOAD(&htim6, arr);
    __HAL_TIM_SET_COUNTER(&htim6, 0);

    ch1_ClearAdcFlag();

    //如果改采样率前 ADC 正在运行，改完后继续运行
    if (ch1_sample_running)
    {
        ch1_Start_Sample();
    }
}

void ch2_setSampleRate(uint32_t freq)
{
    uint32_t arr = 0;

    if (freq == 0U)
    {
        freq = 1U;
    }

    HAL_TIM_Base_Stop(&htim15);
    HAL_ADC_Stop_DMA(&hadc2);

    //TIM6 时钟 240MHz
    //PSC = 59
    //计数频率 = 240MHz / 60 = 4MHz
    arr = (4000000U) / freq;

    if (arr == 0U)
    {
        arr = 1U;
    }

    arr = arr - 1U;

    __HAL_TIM_SET_PRESCALER(&htim15, 59);
    __HAL_TIM_SET_AUTORELOAD(&htim15, arr);
    __HAL_TIM_SET_COUNTER(&htim15, 0);

    ch2_ClearAdcFlag();

    //如果改采样率前 ADC 正在运行，改完后继续运行
    if (ch2_sample_running)
    {
        ch2_Start_Sample();
    }
}

void ch1_set36M(void){
    HAL_TIM_Base_Stop(&htim6);
    HAL_ADC_Stop_DMA(&hadc1);
    
    __HAL_TIM_SET_PRESCALER(&htim6, 0);
    __HAL_TIM_SET_AUTORELOAD(&htim6, 66);
    __HAL_TIM_SET_COUNTER(&htim6, 0);

    ch1_ClearAdcFlag();
    
    if (ch1_sample_running)
    {
        ch1_Start_Sample();
    }
}

void set_TrigCode1(uint16_t dac_code)
{
    if (dac_code > 4095U)
    {
        dac_code = 4095U;
    }

    trig_code = dac_code;

    HAL_DAC_SetValue(&hdac1,
                     DAC_CHANNEL_1,
                     DAC_ALIGN_12B_R,
                     dac_code);
}

void ch1_ProcessHalf(uint16_t start_idx)
{
    uint16_t end_idx = 0;
    uint16_t i = 0;
    uint16_t j = 0;
    uint16_t copy_start = 0;
    uint16_t level = 0;

    if (frame_ready)
    {
        //上一帧还没有显示完，不覆盖 frame
        return;
    }
    
    //如果是单次触发模式，并且还没有按下单次触发准备，就不找触发点
    if ((trig_mode == 1) && (single_armed == 0))
    {
        return;
    }

    if (start_idx >= ADC_RING_LEN)
    {
        return;
    }

    end_idx = start_idx + ADC_HALF_LEN;

    if (end_idx > ADC_RING_LEN)
    {
        return;
    }

    level = trig_code;

    //只在当前已经采满的半缓冲区里找触发点
    uint8_t trig_armed = 0;
    uint16_t hys = 20;

    for (i = start_idx + TRIG_PRE_LEN; i < end_idx - TRIG_POST_LEN; i++)
    {
        //先低于下门限，准备触发
        if (adc_ring[i] < level - hys)
        {
            trig_armed = 1;
        }

        //再高于上门限，真正触发
        if ((trig_armed == 1) && (adc_ring[i] > level + hys))
        {
            trig_armed = 0;
            copy_start = i - TRIG_PRE_LEN;

            for (j = 0U; j < FRAME_LEN; j++)
            {
                frame[j] = adc_ring[copy_start + j];
                
                //char message[50];
                //sprintf(message,"%x",0x01);
                //HAL_UART_Transmit(&huart1,message,1,100);
                //printf("%d\r\n",frame[j]);
            }

            frame_ready = 1;
            //如果当前是单次触发模式
            if (trig_mode == 1)
            {
                //单次触发已经完成
                single_armed = 0;
                //通知主循环去停止采样
                ch1_stop_request = 1;
            }
            break;
        }
    }
}

void ch2_ProcessHalf(uint16_t start_idx)
{
    uint16_t end_idx = 0;
    uint16_t i = 0;
    uint16_t j = 0;
    uint16_t copy_start = 0;
    uint16_t level = 0;

    if (frame_ready_ch2)
    {
        //上一帧还没有显示完，不覆盖 frame
        return;
    }
    
    //如果是单次触发模式，并且还没有按下单次触发准备，就不找触发点
    if ((trig_mode_ch2 == 1) && (single_armed_ch2 == 0))
    {
        return;
    }

    if (start_idx >= ADC_RING_LEN)
    {
        return;
    }

    end_idx = start_idx + ADC_HALF_LEN;

    if (end_idx > ADC_RING_LEN)
    {
        return;
    }

    level = trig_code_ch2;

    //只在当前已经采满的半缓冲区里找触发点
    uint8_t trig_armed = 0;
    uint16_t hys = 20;

    for (i = start_idx + TRIG_PRE_LEN; i < end_idx - TRIG_POST_LEN; i++)
    {
        //先低于下门限，准备触发
        if (adc_ring_ch2[i] < level - hys)
        {
            trig_armed = 1;
        }

        //再高于上门限，真正触发
        if ((trig_armed == 1) && (adc_ring_ch2[i] > level + hys))
        {
            trig_armed = 0;
            copy_start = i - TRIG_PRE_LEN;

            for (j = 0U; j < FRAME_LEN; j++)
            {
                frame_ch2[j] = adc_ring_ch2[copy_start + j];
                
                //char message[50];
                //sprintf(message,"%x",0x01);
                //HAL_UART_Transmit(&huart1,message,1,100);
                //printf("%d\r\n",frame[j]);
            }

            frame_ready_ch2 = 1;
            //如果当前是单次触发模式
            if (trig_mode_ch2 == 1)
            {
                //单次触发已经完成
                single_armed_ch2 = 0;
                //通知主循环去停止采样
                ch2_stop_request = 1;
            }
            break;
        }
    }
}

void ch1_SetTrigMode(uint8_t mode)
{
    if (mode == 0)
    {
        //连续触发模式
        trig_mode = 0;
        single_armed = 0;
        ch1_stop_request = 0;

        //如果当前没在采样，就开始采样
        if (ch1_sample_running == 0)
        {
            ch1_Start_Sample();
        }
    }
    else
    {
        //单次触发模式
        trig_mode = 1;
        single_armed = 0;
        ch1_stop_request = 0;
    }
}

void ch2_SetTrigMode(uint8_t mode)
{
    if (mode == 0)
    {
        //连续触发模式
        trig_mode_ch2 = 0;
        single_armed_ch2 = 0;
        ch2_stop_request = 0;

        //如果当前没在采样，就开始采样
        if (ch2_sample_running == 0)
        {
            ch2_Start_Sample();
        }
    }
    else
    {
        //单次触发模式
        trig_mode_ch2 = 1;
        single_armed_ch2 = 0;
        ch2_stop_request = 0;
    }
}

void ch1_ArmSingle(void)
{
    //进入单次触发模式
    trig_mode = 1;

    //表示现在开始等待一次触发
    single_armed = 1;

    //清除上一帧状态
    frame_ready = 0;
    ch1_stop_request = 0;

    //重新启动采样
    ch1_Start_Sample();
}

void ch2_ArmSingle(void)
{
    //进入单次触发模式
    trig_mode_ch2 = 1;

    //表示现在开始等待一次触发
    single_armed_ch2 = 1;

    //清除上一帧状态
    frame_ready_ch2 = 0;
    ch2_stop_request = 0;

    //重新启动采样
    ch2_Start_Sample();
}

void encoder_task(void){
    encoder_ct = __HAL_TIM_GetCounter(&htim4);
    
    if(encoder_ct < 20){
        encoder_ct = 20;
        __HAL_TIM_SetCounter(&htim4,20);
    }
    else if(encoder_ct>84){
        encoder_ct = 84;
        __HAL_TIM_SetCounter(&htim4,84);
    }
    
    if(encoder_target == 0){
        return;
    }
    else if(encoder_target == 1){
        trig_code = encoder_ct*64-1280;
        
        char message[50];
        float value = 0.0;
        
        if(vdiv == 0){
            value = -4.0f + (8.0f * ((float)trig_code)) / 4095.0f;
            if(value < -4.0f) value = -4.0f;
            if(value >  4.0f) value =  4.0f;
        }
        else if(vdiv == 1){
            value =  -0.4f + (0.8f * ((float)trig_code)) / 4095.0f;
            if(value < -0.4f) value = -0.4f;
            if(value >  0.4f) value =  0.4f;
        }
        else if(vdiv == 2){
            value = -0.04f + (0.08f * ((float)trig_code)) / 4095.0f;
            if(value < -0.04f) value = -0.04f;
            if(value >  0.04f) value =  0.04f;
        }
        sprintf(message,"CH1:%.4f",value);
        ST7796_DrawStringMono(205,240,message,(uint8_t *)font_8x8_basic,WHITE,BLACK);    
    }
    else if(encoder_target == 2){
        if(encoder_ct < 22){
            encoder_ct = 22;
            __HAL_TIM_SetCounter(&htim4,22);
        }
        
        uint32_t cont_sample = (encoder_ct - 20)*15625;
        ch1_setSampleRate(cont_sample);
        
        char message[200];
        sprintf(message,"CH1:1/%d",cont_sample);
        ST7796_DrawStringMono(210,245,message,(uint8_t *)font_8x8_basic,WHITE,BLACK);
    }
}

void level_Encoder_Change(void){
    if(encoder_target == 0 ){
        encoder_target = 1;
        return;
    }
    if(encoder_target == 1 ){
        encoder_target = 0;
        return;
    }
}

void timebase_Encoder_Change(void){
    if(encoder_target == 0 ){
        encoder_target = 2;
        return;
    }
    if(encoder_target == 2 ){
        encoder_target = 0;
        return;
    }
}

uint32_t ch1_GetSampleRate(void)
{
    uint32_t psc;
    uint32_t arr;

    psc = htim6.Instance->PSC + 1;
    arr = htim6.Instance->ARR + 1;

    if (psc == 0||arr == 0)
    {
        return 0;
    }

    return 240000000U / psc / arr;
}

uint32_t ch2_GetSampleRate(void)
{
    uint32_t psc;
    uint32_t arr;

    psc = htim15.Instance->PSC + 1;
    arr = htim15.Instance->ARR + 1;

    if (psc == 0 || arr == 0)
    {
        return 0;
    }

    return 240000000U / psc / arr;
}