#include "handle.h"
volatile uint8_t vdiv = 0;//垂直挡位标志位，0，1，2递减

Ch_t ch1 = {
    .ch_flag = 1,
    .timebase = TB_0P2MS,
    .voltdiv = VDIV_1V,
    .couple = COUPLE_DC
};

Ch_t ch2 = {
    .ch_flag = 0,
    .timebase = TB_0P2MS,
    .voltdiv = VDIV_1V,
};

void handleTimeBt(Ch_t ch)
{ 
	if(ch.ch_flag){
		
		switch(ch.timebase)
		{
			case TB_0P2S:
			ST7796_DrawRect(230,30,64,40,YELLOW);
			ST7796_DrawRect(230,71,64,40,WHITE);
			ST7796_DrawRect(230,112,64,40,WHITE);
			ST7796_DrawRect(230,153,64,40,WHITE);
			ST7796_DrawRect(230,194,64,40,WHITE);
			
			ch1_setSampleRate(100U);	

			break;
			
			case TB_0P2MS:
			ST7796_DrawRect(230,30,64,40,WHITE);
			ST7796_DrawRect(230,71,64,40,YELLOW);
			ST7796_DrawRect(230,112,64,40,WHITE);
			ST7796_DrawRect(230,153,64,40,WHITE);
			ST7796_DrawRect(230,194,64,40,WHITE);
			
			ch1_setSampleRate(100000U);
	
			break;
			
			case TB_20US:
			ST7796_DrawRect(230,30,64,40,WHITE);
			ST7796_DrawRect(230,71,64,40,WHITE);
			ST7796_DrawRect(230,112,64,40,YELLOW);
			ST7796_DrawRect(230,153,64,40,WHITE);
			ST7796_DrawRect(230,194,64,40,WHITE);
			
			ch1_setSampleRate(1000000U);
	
			break;	
			
			case TB_5US:
			ST7796_DrawRect(230,30,64,40,WHITE);
			ST7796_DrawRect(230,71,64,40,WHITE);
			ST7796_DrawRect(230,112,64,40,WHITE);
			ST7796_DrawRect(230,153,64,40,YELLOW);
			ST7796_DrawRect(230,194,64,40,WHITE);
			
			ch1_set36M();
			
			break;
			
			case TB_CONTINUE:
			ST7796_DrawRect(230,30,64,40,WHITE);
			ST7796_DrawRect(230,71,64,40,WHITE);
			ST7796_DrawRect(230,112,64,40,WHITE);
			ST7796_DrawRect(230,153,64,40,WHITE);
			ST7796_DrawRect(230,194,64,40,YELLOW);
			
			timebase_Encoder_Change();
			
			break;			
		}
	}
	else{
		switch(ch.timebase){
			case TB_0P2S:
			ST7796_DrawRect(350,30,64,40,YELLOW);
			ST7796_DrawRect(350,71,64,40,WHITE);
			ST7796_DrawRect(350,112,64,40,WHITE);
			
			ch2_setSampleRate(100U);	

			break;
			
			case TB_0P2MS:
			ST7796_DrawRect(350,30,64,40,WHITE);
			ST7796_DrawRect(350,71,64,40,YELLOW);
			ST7796_DrawRect(350,112,64,40,WHITE);
			
			ch2_setSampleRate(100000U);
	
			break;
			
			case TB_20US:
			ST7796_DrawRect(350,30,64,40,WHITE);
			ST7796_DrawRect(350,71,64,40,WHITE);
			ST7796_DrawRect(350,112,64,40,YELLOW);

			
			ch2_setSampleRate(1000000U);
	
			break;	
		}
	}
			
			
			
			
}

void ch1_setVoltDiv(Voltdiv_m voltdiv)
{
	switch (voltdiv)                               //A:A1   B:A0
    {
        case VDIV_1V:
            HAL_GPIO_WritePin(CH1_VDIV_A_GPIO_Port, CH1_VDIV_A_Pin, GPIO_PIN_SET);
            HAL_GPIO_WritePin(CH1_VDIV_B_GPIO_Port, CH1_VDIV_B_Pin, GPIO_PIN_RESET);
						vdiv = 0;
            break;
 
        case VDIV_0P1V:
            HAL_GPIO_WritePin(CH1_VDIV_A_GPIO_Port, CH1_VDIV_A_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(CH1_VDIV_B_GPIO_Port, CH1_VDIV_B_Pin, GPIO_PIN_SET);
						vdiv = 1;
            break;				

        case VDIV_0P01V:
            HAL_GPIO_WritePin(CH1_VDIV_A_GPIO_Port, CH1_VDIV_A_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(CH1_VDIV_B_GPIO_Port, CH1_VDIV_B_Pin, GPIO_PIN_RESET);
						vdiv = 2;
            break;

        default:
            break;
    }
}

void ch2_setVoltDiv(Voltdiv_m voltdiv)
{
	switch (voltdiv)                               //A:A1   B:A0
    {
        case VDIV_1V:
            HAL_GPIO_WritePin(CH2_VDIV_A_GPIO_Port, CH2_VDIV_A_Pin, GPIO_PIN_SET);
            HAL_GPIO_WritePin(CH2_VDIV_B_GPIO_Port, CH2_VDIV_B_Pin, GPIO_PIN_RESET);
						vdiv = 0;
            break;
 
        case VDIV_0P1V:
            HAL_GPIO_WritePin(CH2_VDIV_A_GPIO_Port, CH2_VDIV_A_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(CH2_VDIV_B_GPIO_Port, CH2_VDIV_B_Pin, GPIO_PIN_SET);
						vdiv = 1;
            break;				

        case VDIV_0P01V:
            HAL_GPIO_WritePin(CH2_VDIV_A_GPIO_Port, CH2_VDIV_A_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(CH2_VDIV_B_GPIO_Port, CH2_VDIV_B_Pin, GPIO_PIN_RESET);
						vdiv = 2;
            break;

        default:
            break;
    }
}


void handleVoltBt(Ch_t ch)
{
	if(ch.ch_flag){
    switch (ch.voltdiv)
    {
        case VDIV_1V:
					ST7796_DrawRect(230,30,64,40,YELLOW);
					ST7796_DrawRect(230,71,64,40,WHITE);
					ST7796_DrawRect(230,112,64,40,WHITE);
				
						ch1_setVoltDiv(VDIV_1V);
				
            break;

        case VDIV_0P1V:
				ST7796_DrawRect(230,30,64,40,WHITE);
				ST7796_DrawRect(230,71,64,40,YELLOW);
				ST7796_DrawRect(230,112,64,40,WHITE);;

            ch1_setVoltDiv(VDIV_0P1V);
				
            break;

        case VDIV_0P01V:
				ST7796_DrawRect(230,30,64,40,WHITE);
				ST7796_DrawRect(230,71,64,40,WHITE);
				ST7796_DrawRect(230,112,64,40,YELLOW);
           
            ch1_setVoltDiv(VDIV_0P01V);
				
            break;

        default:
            break;
    }
	}
	else{
		switch (ch.voltdiv){
			
			case VDIV_1V:
					ST7796_DrawRect(350,30,64,40,YELLOW);
					ST7796_DrawRect(350,71,64,40,WHITE);
					ST7796_DrawRect(350,112,64,40,WHITE);
				
						ch2_setVoltDiv(VDIV_1V);
				
            break;

        case VDIV_0P1V:
				ST7796_DrawRect(350,30,64,40,WHITE);
				ST7796_DrawRect(350,71,64,40,YELLOW);
				ST7796_DrawRect(350,112,64,40,WHITE);;

            ch2_setVoltDiv(VDIV_0P1V);
				
            break;

        case VDIV_0P01V:
				ST7796_DrawRect(350,30,64,40,WHITE);
				ST7796_DrawRect(350,71,64,40,WHITE);
				ST7796_DrawRect(350,112,64,40,YELLOW);
           
            ch2_setVoltDiv(VDIV_0P01V);

				break;
			}	
			
	}
}

void CH1_setCouple(Couple_m couple)
{
    ch1.couple = couple;

    switch (couple)
    {
        case COUPLE_DC:
            // DC
            HAL_GPIO_WritePin(CH1_COUPLE_RELAY_GPIO_Port,
                              CH1_COUPLE_RELAY_Pin,
                              GPIO_PIN_SET);
            break;

        case COUPLE_AC:
            // AC
            HAL_GPIO_WritePin(CH1_COUPLE_RELAY_GPIO_Port,
                              CH1_COUPLE_RELAY_Pin,
                              GPIO_PIN_RESET);
            break;

        default:
            ch1.couple = COUPLE_DC;
            HAL_GPIO_WritePin(CH1_COUPLE_RELAY_GPIO_Port,
                              CH1_COUPLE_RELAY_Pin,
                              GPIO_PIN_RESET);
            break;
    }



	}
