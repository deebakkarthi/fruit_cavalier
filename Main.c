// Main.c
// Runs on LM4F120/TM4C123
// You may use, edit, run or distribute this file
// You are free to change the syntax/organization of this file

// Jonathan W. Valvano 2/20/17, valvano@mail.utexas.edu
// Modified by Sile Shu 10/4/17, ss5de@virginia.edu
// Modified by Mustafa Hotaki 7/29/18, mkh3cf@virginia.edu
// Created Team Epsilon 4/20/2026

#include <stdint.h>
#if defined(DEBUG)
#include <stdio.h>
#endif

#include "OS.h"
#include "tm4c123gh6pm.h"
#include "LCD.h"
#include <string.h>
#include "UART.h"
#include "FIFO.h"
#include "joystick.h"
#include "PORTE.h"
#include "config.h"
#include "game.h"
#include "rand.h"
#include "utils.h"

// Constants
#define BGCOLOR LCD_BLACK
#define PANELCOLOR	LCD_RED
#define CROSSSIZE 5
#define PERIOD 4000000 // DAS 20Hz sampling period in system time units

extern Sema4Type LCDFree;
// The original ADC value of x,y if the joystick is not touched, used as reference
uint16_t origin[2];
int16_t x = 63; // horizontal position of the crosshair, initially 63
int16_t y = 63; // vertical position of the crosshair, initially 63
int16_t prevx, prevy; // Previous x and y values of the crosshair
uint8_t select; // joystick push

/**
 * A periodic task to update crosshair to match the current joystick input
 */
void pthread_crosshair_update(void)
{
	uint16_t raw_x, raw_y;
	float raw_dx, raw_dy;
	uint8_t select;
	jsDataType data;

	// Read analog values
	BSP_Joystick_Input(&raw_x, &raw_y, &select);

	// Scale to [-1, +1]
	raw_dx = (float)(raw_x - origin[0]) / 2048.0;
	raw_dy = (float)(raw_y - origin[1]) / 2048.0;

	// Non-linear map
	raw_dx = utils_cubic_gain(raw_dx);
	raw_dy = utils_cubic_gain(raw_dy);

	// Scale by SENSITIVITY as utils_cubic_gain's range is [-1, 1] which is too small
	x = utils_clip(x + JOYSTICK_SENSITIVITY * raw_dx, CROSSHAIR_XMIN,
		       CROSSHAIR_XMAX);
	y = utils_clip(y - JOYSTICK_SENSITIVITY * raw_dy, CROSSHAIR_YMIN,
		       CROSSHAIR_YMAX);

	data.x = x;
	data.y = y;

	JsFifo_Put(data);
}

//******** Consumer ***************
// foreground thread, accepts data from producer
// Display crosshair and its positions
// inputs:  none
// outputs: none
void fthread_render(void)
{
	jsDataType data;
	JsFifo_Get(&data);
	OS_bWait(&LCDFree);

	BSP_LCD_DrawCrosshair(prevx, prevy,
			      LCD_BLACK); // Draw a black crosshair
	BSP_LCD_DrawCrosshair(data.x, data.y,
			      LCD_RED); // Draw a red crosshair

	BSP_LCD_Message(1, 5, 3, "X: ", x, LCD_WHITE);
	BSP_LCD_Message(1, 5, 12, "Y: ", y, LCD_WHITE);
	OS_bSignal(&LCDFree);
	prevx = data.x;
	prevy = data.y;
	//OS_Suspend();
}

// Initialize the random seed from some source of entropy
void Random_Init(void)
{
	Random_Set_Seed(OS_Time());
}

//******************* Main Function**********
#if WHICH_MAIN == gameMain
int main(void)
{
	OS_Init(); // initialize, disable interrupts
	UART_Init();
	BSP_LCD_OutputInit();
	BSP_Joystick_Init();
	Random_Init();
	JsFifo_Init();

	BSP_LCD_FillScreen(BGCOLOR);
	BSP_Joystick_Input(&origin[0], &origin[1], &select);

#if defined(DEBUG)
	char buffer[19];
	snprintf(buffer, sizeof(buffer), "Origin %4d,%4d\r\n", origin[0],
		 origin[1]);
	UART_OutCRLF();
	UART_OutString(buffer);
#endif

	// 2 kHz real time sampling of PD3
	OS_AddPeriodicThread(&pthread_crosshair_update, PERIOD, 3);

	OS_AddThread(&fthread_render, 128, 1);

	OS_Launch(TIME_2MS); // doesn't return, interrupts enabled in here
	return 0; // this never executes
}
#endif
