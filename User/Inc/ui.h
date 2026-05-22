#ifndef __UI_H
#define __UI_H

#include "main.h"
#include "st7796.h"
#include "stdint.h"
#include "math.h"
#include "measure.h"
#include "stdio.h"


//菜单ID定义
typedef enum
{
    UI_MENU_MAIN = 0,
    UI_MENU_TRIGGER,
    UI_MENU_MEASURE,
    UI_MENU_AUTO,
    UI_MENU_FFT,
    UI_MENU_VERTICAL,
    UI_MENU_HORIZONTAL,
    UI_MENU_CALIB,
    UI_MENU_A_DC,
		UI_MENU_RUN
} UI_MenuId_m;

//按钮ID定义
typedef enum
{
    UI_BUTTON_BACK = 0,
    UI_BUTTON_TRIGGER,
    UI_BUTTON_MEASURE,
    UI_BUTTON_AUTO,
    UI_BUTTON_FFT,
    UI_BUTTON_VERTICAL,
    UI_BUTTON_HORIZONTAL,
    UI_BUTTON_CALIB,
    UI_BUTTON_A_DC,
    UI_BUTTON_RUN,
	
	
    UI_BUTTON_COUNT,
    UI_BUTTON_NONE = 0xFF
} UI_ButtonId_m;

//对外接口
void UI_Init(void);
void UI_DrawAll(void);

//三个区域刷新
void UI_RefreshWaveArea(void);

void UI_RefreshMenuArea(void);
void UI_RefreshBottomArea(void);

//处理按钮点击逻辑
void UI_HandleButton(UI_ButtonId_m button);

//判断是否点中了按钮 
UI_ButtonId_m UI_HitTestButton(uint16_t x, uint16_t y);

//状态查询 
UI_MenuId_m UI_GetCurrentMenu(void);
UI_ButtonId_m UI_GetSelectedButton(void);

//画波形
void DrawWave(const uint16_t *samples, uint16_t color);


//当前菜单状态变量
extern UI_MenuId_m ui_current_menu;


void channel_Change(uint8_t flag);


#endif