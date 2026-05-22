#include "calib.h"//零点校正，增益校正


CalibParam_t calib_params[3];

static void Calib_SetVolt(float volt) {
    if (volt < 0.0f) volt = 0.0f;
    if (volt > 3.3f) volt = 3.3f;
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, (uint32_t)(volt * 240.0f / 3.3f));
}

static uint16_t Calib_GetAvg(void) {
    uint16_t *buf = get_Adc_Group();
    if (!buf) return 2048;

    uint32_t sum = 0;
    for (int i = 0; i < 200; i++) sum += buf[i];
    return (uint16_t)(sum / 200);
}

void Calib_Init(void) {
    float v_div_vals[3] = {1.0f, 0.1f, 0.01f};
    for (int i = 0; i < 3; i++) {
        calib_params[i].zero = 2048;
        calib_params[i].code_per_div = 400.0f;
        calib_params[i].neg_k = 1.0f;
        calib_params[i].v_per_div = v_div_vals[i];
    }
}

static void Calib_Step(int target_vdiv, float test_volt, uint16_t diff_hold) {
    vdiv = target_vdiv;
    
    Calib_SetVolt(0.0f); // 测零点
    HAL_Delay(100);
    calib_params[vdiv].zero = Calib_GetAvg();

    Calib_SetVolt(test_volt); //测增益
    HAL_Delay(100);
    uint16_t high = Calib_GetAvg();

    if (high > calib_params[vdiv].zero) {
        uint16_t diff = high - calib_params[vdiv].zero;
        if (diff > diff_hold) {
            calib_params[vdiv].code_per_div = (float)diff / 2.0f; //测试电压均相当于2格
        }
    }
}

void Calib_Run(void) {
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    HAL_GPIO_WritePin(CAL_RELAY_GPIO_Port, CAL_RELAY_Pin, GPIO_PIN_SET);
    HAL_Delay(100);

    //依次3个档位
    Calib_Step(0, 2.0f, 20);
    Calib_Step(1, 0.2f, 20);
    Calib_Step(2, 0.02f, 10);

    Calib_SetVolt(0.0f);
    HAL_GPIO_WritePin(CAL_RELAY_GPIO_Port, CAL_RELAY_Pin, GPIO_PIN_RESET);
    HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
    HAL_Delay(100);
}

int16_t Calib_AdcToY(uint16_t adc) {
    CalibParam_t *p = &calib_params[vdiv]; 

    //参数限幅修正
    float cpd = p->code_per_div;
    float nk = p->neg_k;
    if (nk < 0.5f) nk = 0.5f;
    else if (nk > 2.0f) nk = 2.0f;

    int32_t diff = (int32_t)adc - (int32_t)p->zero;
    
    //正负半周计算
    float factor = (diff >= 0) ? 1.0f : nk; 
    float y_f = 128.0f - ((float)diff * 32.0f * factor / cpd);

    if (y_f < 0.0f) return 0;
    if (y_f > 255.0f) return 255;
    return (int16_t)y_f;
}

float Calib_AdcToVolt(uint16_t adc) {
    CalibParam_t *p = &calib_params[vdiv];
    
    float cpd = p->code_per_div;
    float nk = p->neg_k;
    if (nk < 0.5f) nk = 0.5f;
    else if (nk > 2.0f) nk = 2.0f;

    int32_t diff = (int32_t)adc - (int32_t)p->zero;
    float volt = (float)diff * p->v_per_div / cpd;

    return (volt < 0.0f) ? (volt * nk) : volt; // 负半周修正
}