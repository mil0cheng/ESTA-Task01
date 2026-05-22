#include "measure.h"

Mvalue_t mvalue;
Mvalue_t mvalue_ch2;

void Measure_Init(void)
{
    mvalue.max_code = 0;
    mvalue.min_code = 0;
    mvalue.vpp_code = 0;
    mvalue.avg_code = 0;
	
	  mvalue_ch2.max_code = 0;
    mvalue_ch2.min_code = 0;
    mvalue_ch2.vpp_code = 0;
    mvalue_ch2.avg_code = 0;
}

void Measure_Update(const uint16_t *samples, uint16_t len)
{
    uint16_t i;
    uint16_t max_v;
    uint16_t min_v;
    uint32_t sum;

    if (samples == 0)
    {
        return;
    }

    if (len == 0)
    {
        return;
    }

    max_v = samples[0];
    min_v = samples[0];
    sum = 0;

    for (i = 0; i < len; i++)
    {
        if (samples[i] > max_v)
        {
            max_v = samples[i];
        }

        if (samples[i] < min_v)
        {
            min_v = samples[i];
        }

        sum += samples[i];
    }

    mvalue.max_code = max_v;
    mvalue.min_code = min_v;
    mvalue.vpp_code = max_v - min_v;
    mvalue.avg_code = (uint16_t)(sum / len);
}


void Measure_Update_ch2(const uint16_t *samples, uint16_t len)
{
    uint16_t i;
    uint16_t max_v;
    uint16_t min_v;
    uint32_t sum;

    if (samples == 0)
    {
        return;
    }

    if (len == 0)
    {
        return;
    }

    max_v = samples[0];
    min_v = samples[0];
    sum = 0;

    for (i = 0; i < len; i++)
    {
        if (samples[i] > max_v)
        {
            max_v = samples[i];
        }

        if (samples[i] < min_v)
        {
            min_v = samples[i];
        }

        sum += samples[i];
    }

    mvalue_ch2.max_code = max_v;
    mvalue_ch2.min_code = min_v;
    mvalue_ch2.vpp_code = max_v - min_v;
    mvalue_ch2.avg_code = (uint16_t)(sum / len);
}




	
float freq_Measure(void)
{
    uint32_t sample_rate;
    float freq_hz;

    sample_rate = ch1_GetSampleRate();

    if (sample_rate == 0)
    {
        return 0.0f;
    }

    // Spectrum_GetMainFreq 返回的是 Hz
    freq_hz = Spectrum_GetMainFreq(sample_rate);

    return freq_hz;
}

	
//float freq_Measure_ch2(void)
//{
//    uint32_t sample_rate;
//    float freq_hz;

//    sample_rate = ch2_GetSampleRate();

//    if (sample_rate == 0)
//    {
//        return 0.0f;
//    }

//    // Spectrum_GetMainFreq 返回的是 Hz
//    freq_hz = Spectrum_GetMainFreq(sample_rate);

//    return freq_hz;
//}

void DrawMeasureMenu(void)
{
    char buf[100];
    const Mvalue_t *mv;

    mv = &mvalue;
		
		float max,min,vpp,avg = 0.0;
	
	if(vdiv == 0){
//			 max = (float)mv->max_code/4095.0*8.0-4.0;
//			 min = (float)mv->min_code/4095.0*8.0-4.0;
//			 vpp = max-min;
				max = Calib_AdcToVolt(mvalue.max_code);
				max = max*(0.9377f)-0.0403f;
				min = Calib_AdcToVolt(mvalue.min_code);
				min = min*(0.9377f)+0.0403f;
		
				vpp = max - min;
						
				avg = (float)mv->avg_code/4095.0*8.0-4.0;
		}
		else if(vdiv == 1){
//			 max = (float)mv->max_code/4095.0*0.8-0.4;
//			 min = (float)mv->min_code/4095.0*0.8-0.4;

//			 vpp = max-min;
				max = Calib_AdcToVolt(mvalue.max_code);
				max = max*(0.9377f)-0.00403f;
				min = Calib_AdcToVolt(mvalue.min_code);
				min = min*(0.9377f)+0.00403f;
			
					vpp = max - min;
			
					avg = (float)mv->avg_code/4095.0*0.8-0.4;
		}
		else if(vdiv == 2){
//			 max = (float)mv->max_code/4095.0*0.08-0.04;
//			 min = (float)mv->min_code/4095.0*0.08-0.04;

//			 vpp = max-min;
				max = Calib_AdcToVolt(mvalue.max_code);
				max = max*(0.9377f)-0.000403f;
				min = Calib_AdcToVolt(mvalue.min_code);
				min = min*(0.9377f)+0.000403f;
			
					vpp = max - min;
			
					avg = (float)mv->avg_code/4095.0*0.08-0.04;			
		}
		
		sprintf(buf, "MAX:%.4fV", max);
    ST7796_DrawStringMono(220, 34,
                          buf,
                          (uint8_t *)font_8x8_basic,
                          WHITE, BLACK);

    sprintf(buf, "MIN:%.4fV", min);
    ST7796_DrawStringMono(220, 58,
                          buf,
                          (uint8_t *)font_8x8_basic,
                          WHITE, BLACK);

    sprintf(buf, "VPP:%.4fV", vpp);
    ST7796_DrawStringMono(220, 82,
                          buf,
                          (uint8_t *)font_8x8_basic,
                          WHITE, BLACK);

//    sprintf(buf, "AVG:%.4fV",avg);
//    ST7796_DrawStringMono(220, 106,
//                          buf,
//                          (uint8_t *)font_8x8_basic,
//                          WHITE, BLACK);
													
		float freq = freq_Measure();
		sprintf(buf, "F:%.4fK", freq / 1000.0f);

		ST7796_DrawStringMono(220, 130,
                      buf,
                      (uint8_t *)font_8x8_basic,
                      WHITE, BLACK);								
}


void DrawMeasureMenu_ch2(void)
{
    char buf[100];
    const Mvalue_t *mv;

    mv = &mvalue_ch2;
		
		float max,min,vpp,avg = 0.0;
	
	if(vdiv == 0){
//			 max = (float)mv->max_code/4095.0*8.0-4.0;
//			 min = (float)mv->min_code/4095.0*8.0-4.0;
//			 vpp = max-min;
				max = Calib_AdcToVolt(mvalue_ch2.max_code);
				max = max*(0.9377f)-0.0403f;
				min = Calib_AdcToVolt(mvalue_ch2.min_code);
				min = min*(0.9377f)+0.0403f;
		
				vpp = max - min;
						
				avg = (float)mv->avg_code/4095.0*8.0-4.0;
		}
		else if(vdiv == 1){
//			 max = (float)mv->max_code/4095.0*0.8-0.4;
//			 min = (float)mv->min_code/4095.0*0.8-0.4;

//			 vpp = max-min;
				max = Calib_AdcToVolt(mvalue_ch2.max_code);
				max = max*(0.9377f)-0.00403f;
				min = Calib_AdcToVolt(mvalue_ch2.min_code);
				min = min*(0.9377f)+0.00403f;
			
					vpp = max - min;
			
					avg = (float)mv->avg_code/4095.0*0.8-0.4;
		}
		else if(vdiv == 2){
//			 max = (float)mv->max_code/4095.0*0.08-0.04;
//			 min = (float)mv->min_code/4095.0*0.08-0.04;

//			 vpp = max-min;
				max = Calib_AdcToVolt(mvalue_ch2.max_code);
				max = max*(0.9377f)-0.000403f;
				min = Calib_AdcToVolt(mvalue_ch2.min_code);
				min = min*(0.9377f)+0.000403f;
			
					vpp = max - min;
			
					avg = (float)mv->avg_code/4095.0*0.08-0.04;			
		}
		
		sprintf(buf, "MAX:%.4fV", max);
    ST7796_DrawStringMono(350, 34,
                          buf,
                          (uint8_t *)font_8x8_basic,
                          WHITE, BLACK);

    sprintf(buf, "MIN:%.4fV", min);
    ST7796_DrawStringMono(350, 58,
                          buf,
                          (uint8_t *)font_8x8_basic,
                          WHITE, BLACK);

    sprintf(buf, "VPP:%.4fV", vpp);
    ST7796_DrawStringMono(350, 82,
                          buf,
                          (uint8_t *)font_8x8_basic,
                          WHITE, BLACK);
	}
