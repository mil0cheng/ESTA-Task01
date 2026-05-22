#include "ui.h"
#include "string.h"
#include "calib.h"

// 左上波形区
#define UI_WAVE_X                 0
#define UI_WAVE_Y                 0
#define UI_WAVE_W                 203
#define UI_WAVE_H                 260

// 右上菜单区
#define UI_MENU_X                 204
#define UI_MENU_Y                 0
#define UI_MENU_W                 280
#define UI_MENU_H                 256

// 下侧按钮区
#define UI_BOTTOM_X               0
#define UI_BOTTOM_Y               259
#define UI_BOTTOM_W               480
#define UI_BOTTOM_H               64

//// 波形网格参数
//#define UI_GRID_DIV_X             10
//#define UI_GRID_DIV_Y             8
//#define UI_GRID_STEP_X            20
//#define UI_GRID_STEP_Y            32

#define UI_DASH_LEN               4
#define UI_GAP_LEN                4

// 菜单标题区域
#define UI_MENU_TITLE_H           24
#define UI_MENU_SEP_Y             (UI_MENU_Y + UI_MENU_TITLE_H)

// 按钮布局
#define UI_BTN_COUNT              10
#define UI_BTN_W                  48
#define UI_BTN_H                  64
#define UI_BTN_Y                  (UI_BOTTOM_Y + ((UI_BOTTOM_H - UI_BTN_H) / 2))

// 状态量
UI_MenuId_m ui_current_menu = UI_MENU_MAIN;
UI_ButtonId_m ui_selected_button = UI_BUTTON_NONE;


void channel_Change(uint8_t flag){
	if(flag){
		flag = 0;
		return;
	}
	if(flag == 0){
		flag = 1;
		return;
	}
}

// 按钮显示名称
const char *button_texts[UI_BTN_COUNT] =
{
    "BACK",
    "TRIG",
    "MEAS",
    "AUTO",
    "FFT",
    "VERT",
    "HORIZ",
    "CALIB",
    "A/DC",
    "RUN"
};

const char *UI_MenuToTitle(UI_MenuId_m menu)
{
    switch (menu)
    {
    case UI_MENU_MAIN:       return "MAIN";
    case UI_MENU_TRIGGER:    return "TRIGGER";
    case UI_MENU_MEASURE:    return "MEASURE";
    case UI_MENU_AUTO:       return "AUTO";
    case UI_MENU_FFT:        return "FFT";
    case UI_MENU_VERTICAL:   return "VERTICAL";
    case UI_MENU_HORIZONTAL: return "HORIZONTAL";
    case UI_MENU_CALIB:      return "CALIB";
    case UI_MENU_A_DC:       return "A/DC";
			case UI_MENU_RUN:			   return "RUN";
    default:                 return "MAIN";
    }
}

UI_MenuId_m UI_ButtonToMenu(UI_ButtonId_m button)
{
    switch (button)
    {
    case UI_BUTTON_TRIGGER:    return UI_MENU_TRIGGER;
    case UI_BUTTON_MEASURE:    return UI_MENU_MEASURE;
    case UI_BUTTON_AUTO:       return UI_MENU_AUTO;
    case UI_BUTTON_FFT:        return UI_MENU_FFT;
    case UI_BUTTON_VERTICAL:   return UI_MENU_VERTICAL;
    case UI_BUTTON_HORIZONTAL: return UI_MENU_HORIZONTAL;
    case UI_BUTTON_CALIB:      return UI_MENU_CALIB;
    case UI_BUTTON_A_DC:       return UI_MENU_A_DC;
		case UI_BUTTON_RUN:					return UI_MENU_RUN;
    default:                   return UI_MENU_MAIN;
    }
}



uint16_t UI_GetButtonX(UI_ButtonId_m button)
{
    return (uint16_t)(UI_BOTTOM_X + (uint16_t)button * UI_BTN_W);
}

uint16_t UI_GetButtonColor(UI_ButtonId_m button)
{
    if (button == ui_selected_button)
    {
        return YELLOW;
    }

    return WHITE;
}


void UI_RefreshWaveArea(void)
{
    uint16_t i;
    uint16_t gx;
    uint16_t gy;

    // 刷新左上波形区
    ST7796_FillRectDMA(UI_WAVE_X, UI_WAVE_Y, UI_WAVE_W, UI_WAVE_H, BLACK);



    // 波形区外框
    ST7796_DrawRect(UI_WAVE_X, UI_WAVE_Y, UI_WAVE_W, UI_WAVE_H, WHITE);
}

void UI_RefreshMenuArea(void)
{
    // 刷新右上菜单区
    ST7796_FillRectDMA(UI_MENU_X, UI_MENU_Y, UI_MENU_W, UI_MENU_H, BLACK);

    // 菜单标题写在左上角
    ST7796_DrawStringMono((uint16_t)(UI_MENU_X + 6),
                          (uint16_t)(UI_MENU_Y + 6),
                          UI_MenuToTitle(ui_current_menu),
                          (uint8_t*)font_8x8_basic,
                          WHITE,BLACK);

    // 标题下方横向虚线
    UI_DrawDashedHLine((uint16_t)(UI_MENU_X + 2),
                       UI_MENU_SEP_Y,
                       (uint16_t)(UI_MENU_W - 4),
                       UI_DASH_LEN,
                       UI_GAP_LEN,
                       WHITE);

    // 下面区域先空出
	/////////////////////////////////////////////////////////////////
	
}



void UI_RefreshBottomArea(void)
{
    uint16_t i;
    uint16_t btn_x;
    uint16_t color;

    // 刷新底部按钮区
    ST7796_FillRectDMA(UI_BOTTOM_X, UI_BOTTOM_Y, UI_BOTTOM_W, UI_BOTTOM_H, BLACK);
		
    for (i = 0; i < UI_BTN_COUNT; i++)
    {
        btn_x = UI_GetButtonX((UI_ButtonId_m)i);
        color = UI_GetButtonColor((UI_ButtonId_m)i);

        // 画按钮边框
        ST7796_DrawRect(btn_x, UI_BTN_Y, UI_BTN_W, UI_BTN_H, color);

			// 写名字
        ST7796_DrawStringMono((uint16_t)(btn_x + 4),
                              (uint16_t)(UI_BTN_Y + 28),
                              button_texts[i],
                              (uint8_t *)font_8x8_basic,
                              WHITE,BLACK);
    }
}

// 整体初始化 / 全界面刷新
void UI_DrawAll(void)
{
    UI_RefreshWaveArea();
    UI_RefreshMenuArea();
    UI_RefreshBottomArea();
}

void UI_Init(void)
{
    ui_current_menu = UI_MENU_MAIN;
    ui_selected_button = UI_BUTTON_NONE;

    // 第一次整屏清黑用阻塞方式
    ST7796_FillScreen(BLACK);

    UI_DrawAll();
}

// 处理按钮
void UI_HandleButton(UI_ButtonId_m button)
{
    UI_MenuId_m next_menu;

    if ((button >= UI_BTN_COUNT) || (button == UI_BUTTON_NONE))
    {
        return;
    }

    // 第一次按中：仅选中，边框变黄
    if (ui_selected_button != button)
    {
        ui_selected_button = button;
        UI_RefreshBottomArea();
        return;
    }

    // 第二次按中：执行功能
    switch (button)
    {
    case UI_BUTTON_BACK:
        if (ui_current_menu != UI_MENU_MAIN)
        {
            ui_current_menu = UI_MENU_MAIN;
            UI_RefreshMenuArea();
        }

        ui_selected_button = UI_BUTTON_NONE;
        UI_RefreshBottomArea();
        break;

    case UI_BUTTON_RUN:
    case UI_BUTTON_TRIGGER:
    case UI_BUTTON_MEASURE:
    case UI_BUTTON_AUTO:
    case UI_BUTTON_FFT:
    case UI_BUTTON_VERTICAL:
    case UI_BUTTON_HORIZONTAL:
    case UI_BUTTON_CALIB:
    case UI_BUTTON_A_DC:
        next_menu = UI_ButtonToMenu(button);

        if (next_menu != ui_current_menu)
        {
            ui_current_menu = next_menu;
            UI_RefreshMenuArea();
        }
        break;

    default:
        break;
    }
		
		
		//执行对应功能
		switch (ui_current_menu)
		{
			case UI_MENU_HORIZONTAL:
			ST7796_DrawRect(230,30,64,40,WHITE);
			ST7796_DrawRect(230,71,64,40,WHITE);
			ST7796_DrawRect(230,112,64,40,WHITE);
			ST7796_DrawRect(230,153,64,40,WHITE);
			ST7796_DrawRect(230,194,64,40,WHITE);
			
			ST7796_DrawStringMono(240,40,"0P2S",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			ST7796_DrawStringMono(240,81,"0P2MS",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			ST7796_DrawStringMono(240,122,"20US",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			ST7796_DrawStringMono(240,163,"5US",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			ST7796_DrawStringMono(240,204,"continue",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			
			
			ST7796_DrawRect(350,30,64,40,WHITE);
			ST7796_DrawRect(350,71,64,40,WHITE);
			ST7796_DrawRect(350,112,64,40,WHITE);
			
			ST7796_DrawStringMono(350,40,"0P2S",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			ST7796_DrawStringMono(350,81,"0P2MS",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			ST7796_DrawStringMono(350,122,"20US",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			
			
			break;
			
			case UI_MENU_VERTICAL:
			ST7796_DrawRect(230,30,64,40,WHITE);
			ST7796_DrawRect(230,71,64,40,WHITE);
			ST7796_DrawRect(230,112,64,40,WHITE);
			
			ST7796_DrawStringMono(240,40,"VDIV_1V",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			ST7796_DrawStringMono(240,81,"VDIV_0P1V",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			ST7796_DrawStringMono(240,122,"VDIV_0P01V",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			
			
			ST7796_DrawRect(350,30,64,40,WHITE);
			ST7796_DrawRect(350,71,64,40,WHITE);
			ST7796_DrawRect(350,112,64,40,WHITE);
			
			ST7796_DrawStringMono(350,40,"VDIV_1V",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			ST7796_DrawStringMono(350,81,"VDIV_0P1V",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			ST7796_DrawStringMono(350,122,"VDIV_0P01V",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			break;
			
			case UI_MENU_TRIGGER:
			ST7796_DrawRect(230,30,64,40,WHITE);
			ST7796_DrawRect(230,71,64,40,WHITE);
			ST7796_DrawRect(230,112,64,40,WHITE);

			ST7796_DrawStringMono(240,40,"CONT",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			ST7796_DrawStringMono(240,81,"SINGLE",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			ST7796_DrawStringMono(240,122,"LEVEL",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			break;
			

			
			case UI_MENU_A_DC:
			ST7796_DrawRect(230,30,64,40,WHITE);
			ST7796_DrawRect(230,71,64,40,WHITE);

			ST7796_DrawStringMono(240,40,"DC",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			ST7796_DrawStringMono(240,81,"AC",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			
    break;
			
		case UI_MENU_AUTO:
		
			ST7796_DrawRect(230,30,64,40,WHITE);
			ST7796_DrawRect(230,71,64,40,WHITE);
			ST7796_DrawRect(230,112,64,40,WHITE);
			ST7796_DrawRect(230,153,64,40,WHITE);

			ST7796_DrawStringMono(240,40,"LEVEL",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			ST7796_DrawStringMono(240,81,"AMP",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			ST7796_DrawStringMono(240,122,"TIMEBASE",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			ST7796_DrawStringMono(240,163,"ALL",(uint8_t *)font_8x8_basic,WHITE,BLACK);
		
			break;
		
		case UI_MENU_FFT:
    break;
		
		case UI_MENU_CALIB:
//			ST7796_DrawRect(230,30,64,40,WHITE);
			Calib_Run();
			break;
		
		case UI_MENU_RUN:
			ST7796_DrawRect(230,30,64,40,WHITE);
			ST7796_DrawRect(230,71,64,40,WHITE);
		ST7796_DrawStringMono(240,40,"OPEN",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			ST7796_DrawStringMono(240,81,"CLOSE",(uint8_t *)font_8x8_basic,WHITE,BLACK);
			}			
		}		


// 触摸命中检测
UI_ButtonId_m UI_HitTestButton(uint16_t x, uint16_t y)
{
    uint16_t index;

    if ((y < UI_BTN_Y) || (y >= (uint16_t)(UI_BTN_Y + UI_BTN_H)))
    {
        return UI_BUTTON_NONE;
    }

    if ((x < UI_BOTTOM_X) || (x >= (uint16_t)(UI_BOTTOM_X + UI_BOTTOM_W)))
    {
        return UI_BUTTON_NONE;
    }

    index = (uint16_t)((x - UI_BOTTOM_X) / UI_BTN_W);

    if (index >= UI_BTN_COUNT)
    {
        return UI_BUTTON_NONE;
    }

    return (UI_ButtonId_m)index;
}

// 状态查询
UI_MenuId_m UI_GetCurrentMenu(void)
{
    return ui_current_menu;
}

UI_ButtonId_m UI_GetSelectedButton(void)
{
    return ui_selected_button;
}

