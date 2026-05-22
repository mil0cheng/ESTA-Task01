/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "comp.h"
#include "dac.h"
#include "dma.h"
#include "i2c.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "st7796.h"
#include "ft6336.h"
#include "ui.h"
#include "ch.h"
#include "handle.h"
#include "measure.h"
#include "auto.h"
#include "spectrum.h"
#include "calib.h"

#include "math.h"
#include "stdio.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
int fputc(int ch, FILE *f)
 
{
 
  HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 0xffff);
 
  return ch;
 
}
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
	FT6336_Touch_t g_touch;
	const uint16_t* volatile wave;

	const uint16_t* volatile wave_ch2;
	
	uint32_t encoder_ct = 0;

volatile uint8_t isTwo = 0;//0为非
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */
	__HAL_RCC_D2SRAM1_CLK_ENABLE();
	__HAL_RCC_D2SRAM2_CLK_ENABLE();
	__HAL_RCC_D2SRAM3_CLK_ENABLE();
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_I2C1_Init();
  MX_SPI1_Init();
  MX_TIM6_Init();
  MX_ADC1_Init();
  MX_ADC2_Init();
  MX_DAC1_Init();
  MX_COMP1_Init();
  MX_COMP2_Init();
  MX_TIM4_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  MX_TIM15_Init();
  /* USER CODE BEGIN 2 */
	
	
  ST7796_Init();
  UI_Init();

  FT6336_Init();
  FT6336_SetRotation(1);

	ch1_Init();
	ch1_SetTrigMode(0);
	
	ch2_Init();
	ch2_SetTrigMode(0);
	
	HAL_TIM_Encoder_Start(&htim4,TIM_CHANNEL_ALL);
	__HAL_TIM_SetCounter(&htim4,52);
	
	Measure_Init();
	Spectrum_Init();
	Calib_Init();
	
	CH1_setCouple(COUPLE_DC);
	
	//comp_Init();
	//FreqComp_Init();


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {	
//		 wave = comp_Process();

//    if (wave != 0)
//    {
//        DrawWave(wave, BLUE);
//    }
//}
//		if(isTwo){
//			if(ui_current_menu == UI_MENU_MEASURE){
//				char message[50]; 
//				uint16_t datla = 0;
//				
//				if(frame_ready&&frame_ready_ch2){
//					uint16_t* wave1
//					
//				sprintf(message,"detla:%d rad",detla);
//				ST7796_DrawStringMono(240,230,"detla:rad",(uint8_t *)font_8x8_basic,WHITE,BLACK);
//				
//		
//		
//		
		
	encoder_task();
	
		if (ch1_stop_request)//单次触发
{
    ch1_stop_request = 0;
	
    ch1_Stop_Sample();
}



if(isTwo == 0){
if(frame_ready)
	
{
    uint16_t* raw_wave;

    raw_wave = get_Adc_Group();

    // 测量原始 ADC 数据
    Measure_Update(raw_wave, 200);
		
		
    // 显示时才决定是否自动调幅
    if(auto_amp_flag)
    {
        wave = auto_Amp();
    }
    else
    {
        wave = raw_wave;
    }

    if(ui_current_menu != UI_MENU_FFT)
    {
			
        DrawWave(wave, YELLOW);
				
    }

    frame_ready = 0;
		}
	}

		if(isTwo == 1){
			
			if(frame_ready)
{
    uint16_t* raw_wave;

    raw_wave = get_Adc_Group();

    // 测量原始 ADC 数据
    Measure_Update(raw_wave, 200);
		
		
    // 显示时才决定是否自动调幅
    if(auto_amp_flag)
    {
        wave = auto_Amp();
    }
    else
    {
        wave = raw_wave;
    }

    if(ui_current_menu != UI_MENU_FFT)
    {		
				isTwo = 0;
        DrawWave(wave, YELLOW);
				isTwo = 1;
    }

    frame_ready = 0;
		}
	
		
			if(frame_ready_ch2){

			uint16_t* raw_wave_ch2;
			
//			raw_wave_ch1 = get_Adc_Group();
			raw_wave_ch2 = get_Adc_Group_ch2();
			
//			Measure_Update(raw_wave_ch1, 200);
			Measure_Update_ch2(raw_wave_ch2, 200);
				
//				wave = raw_wave_ch1;
				wave_ch2 = raw_wave_ch2;

			 if(ui_current_menu != UI_MENU_FFT)
    {
      DrawWave(wave_ch2,BLUE);
    }
		
		frame_ready_ch2 = 0;
	}
}
		
		
//测量
	if(ui_current_menu == UI_MENU_MEASURE ){
		static uint32_t last_fft_tick = 0;

    if(spectrum_ready)//测量频率
    {
        spectrum_ready = 0;

        if(HAL_GetTick() - last_fft_tick >= 100)
        {
            uint32_t fs;

            last_fft_tick = HAL_GetTick();

            fs = ch1_GetSampleRate();

            Spectrum_Process(fs);
				}
			}
		
				DrawMeasureMenu();
			
			if(isTwo){
				DrawMeasureMenu_ch2();
			}
			
	}
	
	
	
	//FFT
	if(ui_current_menu == UI_MENU_FFT)
{
    static uint32_t last_fft_tick = 0;

    if(spectrum_ready)
    {
        spectrum_ready = 0;

        if(HAL_GetTick() - last_fft_tick >= 100)
        {
            uint32_t fs;

            last_fft_tick = HAL_GetTick();

            fs = ch1_GetSampleRate();

            Spectrum_Process(fs);
            Spectrum_Draw(fs);
            Spectrum_DrawHarmonics(fs);
        }
    }
}
	
		
		
	

		
    if (FT6336_HasIRQ())
		{
        if (FT6336_ReadTouch(&g_touch))
        {
					if(g_touch.y > 256)//底部按钮区
						{
						
						UI_ButtonId_m btn;
					
            btn = UI_HitTestButton(g_touch.x, g_touch.y);

							if (btn != UI_BUTTON_NONE)
							{
                UI_HandleButton(btn);
							}
						}
						
						if(g_touch.y < 256 && g_touch.x > 200)//菜单区
						{
							switch(ui_current_menu)
							{
								case UI_MENU_HORIZONTAL:
															
									if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y >30 &&g_touch.y < 70)
									{
										ch1.timebase = TB_0P2S;
										handleTimeBt(ch1);
									}
									else if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y >71 &&g_touch.y < 112)
									{
										ch1.timebase = TB_0P2MS;
										handleTimeBt(ch1);
									}
									else if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y >112 &&g_touch.y < 153)
									{
										ch1.timebase = TB_20US;
										handleTimeBt(ch1);
									}
									else if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y >153 &&g_touch.y < 194)
									{
										ch1.timebase = TB_5US;
										handleTimeBt(ch1);
									}
									else if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y >194 &&g_touch.y < 235)
									{
										ch1.timebase = TB_CONTINUE;
										handleTimeBt(ch1);
									}
									else if(g_touch.x > 350 && g_touch.x < 414 && g_touch.y >30 &&g_touch.y < 70)
									{
										ch2.timebase = TB_0P2S;
										handleTimeBt(ch2);
									}
									else if(g_touch.x > 350 && g_touch.x < 414 && g_touch.y >71 &&g_touch.y < 112)
									{
										ch2.timebase = TB_0P2MS;
										handleTimeBt(ch2);
									}
									else if(g_touch.x > 350 && g_touch.x < 414 && g_touch.y >112 &&g_touch.y < 153)
									{
										ch2.timebase = TB_20US;
										handleTimeBt(ch2);
									}
	
								break;
									
							case UI_MENU_TRIGGER:
	
								if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y >30 &&g_touch.y < 70)
								{
									ch1_SetTrigMode(0);
									ST7796_DrawRect(230,30,64,40,YELLOW);
									ST7796_DrawRect(230,71,64,40,WHITE);
									ST7796_DrawRect(230,112,64,40,WHITE);
				
								}
								else if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y >71 &&g_touch.y < 112)
								{
									ch1_SetTrigMode(1);
									ST7796_DrawRect(230,30,64,40,WHITE);
									ST7796_DrawRect(230,71,64,40,YELLOW);
									ST7796_DrawRect(230,112,64,40,WHITE);
								}
								else if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y >112 &&g_touch.y < 153)
								{
									level_Encoder_Change();
									
									ST7796_DrawRect(230,30,64,40,WHITE);
									ST7796_DrawRect(230,71,64,40,WHITE);
									ST7796_DrawRect(230,112,64,40,YELLOW);
								}
																		
								break;
						
							case UI_MENU_VERTICAL:
	
								if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y >30 &&g_touch.y < 70)
								{
								ch1.voltdiv = VDIV_1V;
								handleVoltBt(ch1);
								}
								else if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y >71 &&g_touch.y < 112)
								{
								ch1.voltdiv = VDIV_0P1V;
								handleVoltBt(ch1);
								}
								else if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y >112 &&g_touch.y < 153)
								{
								ch1.voltdiv = VDIV_0P01V;
								handleVoltBt(ch1);
								}
								
								else if(g_touch.x > 350 && g_touch.x < 414 && g_touch.y >30 &&g_touch.y < 70){
									ch2.voltdiv = VDIV_1V;
								handleVoltBt(ch2);
								}
								
								else if(g_touch.x > 350 && g_touch.x < 414 && g_touch.y >71 &&g_touch.y < 112){
									ch2.voltdiv = VDIV_0P1V;
								handleVoltBt(ch2);
								}
									
								else if(g_touch.x > 350 && g_touch.x < 414 && g_touch.y >112 &&g_touch.y < 153){
									ch2.voltdiv = VDIV_0P01V;
								handleVoltBt(ch2);
								}
//								
							
								break;
								
							
								
								case UI_MENU_A_DC:

								if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y > 30 && g_touch.y < 79)
							{
								ST7796_DrawRect(230,30,64,40,YELLOW);
								ST7796_DrawRect(230,71,64,40,WHITE);
								
								CH1_setCouple(COUPLE_DC);
							}
							else if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y > 79 && g_touch.y < 128)
							{
								ST7796_DrawRect(230,30,64,40,WHITE);
								ST7796_DrawRect(230,71,64,40,YELLOW);
								CH1_setCouple(COUPLE_AC);
								
							}

							break;
							
							case UI_MENU_AUTO:

							if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y >30 &&g_touch.y < 70)
									{
											auto_Trig_Level();
										
											ST7796_DrawRect(230,30,64,40,YELLOW);
											ST7796_DrawRect(230,71,64,40,WHITE);
											ST7796_DrawRect(230,112,64,40,WHITE);
											ST7796_DrawRect(230,153,64,40,WHITE);
											
									}
									else if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y >71 &&g_touch.y < 112)
									{
											amp_Auto_Change();
										
											ST7796_DrawRect(230,30,64,40,WHITE);
											ST7796_DrawRect(230,71,64,40,YELLOW);
											ST7796_DrawRect(230,112,64,40,WHITE);
											ST7796_DrawRect(230,153,64,40,WHITE);
										
									}
									else if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y >112 &&g_touch.y < 153)
									{
										auto_TimeBase();

											ST7796_DrawRect(230,30,64,40,WHITE);
											ST7796_DrawRect(230,71,64,40,WHITE);
											ST7796_DrawRect(230,112,64,40,YELLOW);
											ST7796_DrawRect(230,153,64,40,WHITE);
										}
									else if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y >153 &&g_touch.y < 194)
									{
										    auto_Trig_Level();

												auto_amp_flag = 1;

												auto_TimeBase();

										ST7796_DrawRect(230,30,64,40,WHITE);
										ST7796_DrawRect(230,71,64,40,WHITE);
										ST7796_DrawRect(230,112,64,40,WHITE);
										ST7796_DrawRect(230,153,64,40,YELLOW);
										}
									
									break;

							case	UI_MENU_RUN:
							if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y >30 &&g_touch.y < 70)
						{	ST7796_DrawRect(230,30,64,40,YELLOW);
							ST7796_DrawRect(230,71,64,40,WHITE);
								isTwo = 1;
						}
							else if(g_touch.x > 230 && g_touch.x < 294 && g_touch.y >71 &&g_touch.y < 112)
						{	ST7796_DrawRect(230,30,64,40,WHITE);
							ST7796_DrawRect(230,71,64,40,YELLOW);
								isTwo = 0;
						}
						break;
						
					}
				}
		
			}
		}
		
		
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 5;
  RCC_OscInitStruct.PLL.PLLN = 192;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 5;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi)
{
    ST7796_SpiTxCpltCallback(hspi);
}


void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    FT6336_EXTI_Callback(GPIO_Pin);
}


//void HAL_COMP_TriggerCallback(COMP_HandleTypeDef *hcomp)
//{
//    if (hcomp->Instance == COMP1)
//    {		
//			if(show_done){
//        ch1_Start_Sample();
//				HAL_COMP_Stop_IT(&hcomp1);
//				 
//				show_done = 0;
//				
//			}	
//			else{
//			
//				return;
//			
//			}				
//    }
//}


void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef* hadc)
{
    if(hadc->Instance == ADC1)
    {
        // DMA 已经写满 adc_ring[0] ~ adc_ring[511]
        ch1_ProcessHalf(0U);
				Spectrum_CopyHalf(0U);
			
    }
		
		if(hadc == &hadc2){
			ch2_ProcessHalf(0U);
		}
}


void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
    if(hadc->Instance == ADC1)
    {
        // DMA 已经写满 adc_ring[512] ~ adc_ring[1023]
        ch1_ProcessHalf(ADC_HALF_LEN);
				Spectrum_CopyHalf(ADC_HALF_LEN);
    }
			if(hadc == &hadc2){
			ch2_ProcessHalf(ADC_HALF_LEN);
		}
}


//void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
//{
//	comp_ExtiCallback(GPIO_Pin);
//}


//void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
//{
//    FreqComp_IC_Callback(htim);
//}
/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
