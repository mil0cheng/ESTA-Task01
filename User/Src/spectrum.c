#include "spectrum.h"
#include "ch.h"
#include "st7796.h"
#include "arm_math.h"
#include "math.h"
#include "stdio.h"

static arm_rfft_fast_instance_f32 fft_handle;

static uint16_t fft_adc_buf[FFT_N];

static float fft_input[FFT_N];
static float fft_output[FFT_N];
static float fft_window[FFT_N];

static float spectrum_mag[FFT_BIN_N];

volatile uint8_t spectrum_ready = 0;
static volatile uint8_t spectrum_busy = 0;

void Spectrum_Init(void)
{
    uint16_t i;

    arm_rfft_fast_init_f32(&fft_handle, FFT_N);

    for (i = 0; i < FFT_N; i++)
    {
        fft_window[i] = 0.5f - 0.5f * cosf(2.0f * 3.1415926f * (float)i / (float)(FFT_N - 1));
    }
}

void Spectrum_CopyHalf(uint16_t start_idx)
{
    uint16_t i;
    uint16_t *adc;

    if (spectrum_busy)
    {
        return;
    }

    if (spectrum_ready)
    {
        return;
    }

    adc = get_Adc_Ring();

    if (adc == 0)
    {
        return;
    }

    if (start_idx == 0)
    {
        for (i = 0; i < 512; i++)
        {
            fft_adc_buf[i] = adc[i];
        }
    }
    else
    {
        for (i = 0; i < 512; i++)
        {
            fft_adc_buf[512 + i] = adc[512 + i];
        }

        spectrum_ready = 1;
    }
}

void Spectrum_Process(uint32_t sample_rate)
{
    uint16_t i;
    float avg = 0.0f;

    if (sample_rate == 0)
    {
        return;
    }

    spectrum_busy = 1;

    // 1. 求平均值，去掉直流分量
    for (i = 0; i < FFT_N; i++)
    {
        avg += (float)fft_adc_buf[i];
    }

    avg = avg / (float)FFT_N;

    // 2. 去直流 + 加窗
    for (i = 0; i < FFT_N; i++)
    {
        fft_input[i] = ((float)fft_adc_buf[i] - avg) * fft_window[i];
    }

    // 3. 实数 FFT
    arm_rfft_fast_f32(&fft_handle, fft_input, fft_output, 0);

    // 4. 求幅值
    spectrum_mag[0] = fabsf(fft_output[0]) / (float)FFT_N;

    for (i = 1; i < FFT_BIN_N; i++)
    {
        float real;
        float imag;
        float mag;

        real = fft_output[2 * i];
        imag = fft_output[2 * i + 1];

        mag = sqrtf(real * real + imag * imag);

        spectrum_mag[i] = 2.0f * mag / (float)FFT_N;
    }

    spectrum_busy = 0;
}

float Spectrum_GetMainFreq(uint32_t sample_rate)
{
    uint16_t i;
    uint16_t max_i = 1;
    float max_v = spectrum_mag[1];

    for (i = 2; i < FFT_BIN_N; i++)
    {
        if (spectrum_mag[i] > max_v)
        {
            max_v = spectrum_mag[i];
            max_i = i;
        }
    }

    return (float)max_i * (float)sample_rate / (float)FFT_N;
}

void Spectrum_Draw(uint32_t sample_rate)
{
    uint16_t x;
    uint16_t k;
    uint16_t bin_start;
    uint16_t bin_end;
    uint16_t bin_limit;

    float max_mag = 1.0f;
    float main_freq;

    char buf[32];

    if (sample_rate == 0)
    {
        return;
    }

    // 显示 0 ~ 200kHz
    bin_limit = (uint16_t)((200000UL * FFT_N) / sample_rate);

    if (bin_limit >= FFT_BIN_N)
    {
        bin_limit = FFT_BIN_N - 1;
    }

    if (bin_limit < 2)
    {
        bin_limit = 2;
    }

    // 找显示范围内最大幅值，用来自动缩放频谱高度
    for (k = 1; k < bin_limit; k++)
    {
        if (spectrum_mag[k] > max_mag)
        {
            max_mag = spectrum_mag[k];
        }
    }

    // 清空左上波形区
    ST7796_FillRectDMA(1, 1, 200, 256, BLACK);

    // 画200列频谱
    for (x = 0; x < 200; x++)
    {
        float col_max = 0.0f;
        uint16_t h;
        uint16_t y0;
        uint16_t y1;

        bin_start = (uint16_t)((uint32_t)x * bin_limit / 200U);
        bin_end   = (uint16_t)((uint32_t)(x + 1U) * bin_limit / 200U);

        if (bin_end <= bin_start)
        {
            bin_end = bin_start + 1;
        }

        for (k = bin_start; k < bin_end; k++)
        {
            if (spectrum_mag[k] > col_max)
            {
                col_max = spectrum_mag[k];
            }
        }

        h = (uint16_t)(col_max * 240.0f / max_mag);

        if (h > 240)
        {
            h = 240;
        }

        y0 = 255;
        y1 = 255 - h;

        ST7796_DrawLine(x + 1, y0, x + 1, y1, YELLOW);
    }

    main_freq = Spectrum_GetMainFreq(sample_rate);

//    sprintf(buf, "F:%.1fkHz", main_freq / 1000.0f);

//    ST7796_DrawStringMono(220, 40,
//                          buf,
//                          (uint8_t *)font_8x8_basic,
//                          WHITE, BLACK);
}

extern volatile uint8_t vdiv;

static float FFT_CodeToVolt(float code_amp)
{
    if (vdiv == 0)
    {
        return code_amp * 8.0f / 4095.0f;
    }
    else if (vdiv == 1)
    {
        return code_amp * 0.8f / 4095.0f;
    }
    else
    {
        return code_amp * 0.08f / 4095.0f;
    }
}

static uint16_t FFT_FindPeakNear(uint16_t center_bin, uint16_t search_range)
{
    uint16_t start_bin;
    uint16_t end_bin;
    uint16_t i;
    uint16_t max_bin;

    if (center_bin < search_range)
    {
        start_bin = 1;
    }
    else
    {
        start_bin = center_bin - search_range;
    }

    end_bin = center_bin + search_range;
    if (end_bin >= FFT_BIN_N)
    {
        end_bin = FFT_BIN_N - 1;
    }

    max_bin = start_bin;

    for (i = start_bin + 1; i <= end_bin; i++)
    {
        if (spectrum_mag[i] > spectrum_mag[max_bin])
        {
            max_bin = i;
        }
    }

    return max_bin;
}

void Spectrum_DrawHarmonics(uint32_t sample_rate)
{
    char buf[40];
    uint16_t i;
    uint16_t base_bin;
    float base_freq;

    if (sample_rate == 0)
    {
        return;
    }

    base_bin = 2;
    for (i = 3; i < FFT_BIN_N; i++)
    {
        if (spectrum_mag[i] > spectrum_mag[base_bin])
        {
            base_bin = i;
        }
    }

    base_freq = (float)base_bin * (float)sample_rate / (float)FFT_N;


    for (i = 1; i <= 5; i++)
    {
        uint16_t target_bin;
        uint16_t peak_bin;
        float freq;
        float amp_v;

        target_bin = (uint16_t)(base_bin * i);

        if (target_bin >= FFT_BIN_N)
        {
            break;
        }

        peak_bin = FFT_FindPeakNear(target_bin, 2);

        freq = (float)peak_bin * (float)sample_rate / (float)FFT_N;
        amp_v = FFT_CodeToVolt(spectrum_mag[peak_bin]);

        sprintf(buf, "H%d:%5.1fK %.3fV", i, freq / 1000.0f, amp_v);

        ST7796_DrawStringMono(220,
                              (uint16_t)(34 + (i - 1) * 24),
                              buf,
                              (uint8_t *)font_8x8_basic,
                              WHITE,
                              BLACK);
    }
}