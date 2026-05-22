#ifndef __SPECTRUM_H
#define __SPECTRUM_H

#include "main.h"

#define FFT_N        1024
#define FFT_BIN_N    512

extern volatile uint8_t spectrum_ready;

void Spectrum_Init(void);
void Spectrum_CopyHalf(uint16_t start_idx);
void Spectrum_Process(uint32_t sample_rate);
void Spectrum_Draw(uint32_t sample_rate);
float Spectrum_GetMainFreq(uint32_t sample_rate);

void Spectrum_DrawHarmonics(uint32_t sample_rate);

#endif