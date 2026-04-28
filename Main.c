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
#include <string.h>

#include "config.h"
#include "FIFO.h"
#include "game.h"
#include "joystick.h"
#include "LCD.h"
#include "os.h"
#include "PORTE.h"
#include "rand.h"
#include "tm4c123gh6pm.h"
#include "UART.h"
#include "utils.h"

// Constants
#define BGCOLOR LCD_BLACK
#define PANELCOLOR	LCD_RED
#define CROSSSIZE 5
#define PERIOD 4000000 // DAS 20Hz sampling period in system time units

extern Sema4Type LCDFree;
// The original ADC value of x,y if the joystick is not touched, used as reference
uint16_t origin[2];
int16_t x = SCREEN_WIDTH / 2 - 1; // horizontal position of the crosshair
int16_t y = SCREEN_HEIGHT / 2 - 1; // vertical position of the crosshair
int16_t prevx, prevy; // Previous x and y values of the crosshair
uint8_t select; // joystick push

static int GameRunning; // Whether the game is running (should be protected)
// Whether the restart function is running (should be protected)
// Can maybe make this a blocking semaphore
static int Restarting;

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
	while (GameRunning) {
		JsFifo_Get(&data);
		OS_bWait(&LCDFree);

		BSP_LCD_DrawCrosshair(prevx, prevy,
				      LCD_BLACK); // Draw a black crosshair
		BSP_LCD_DrawCrosshair(data.x, data.y,
				      LCD_RED); // Draw a red crosshair

		BSP_LCD_Message(1, 5, 3, "X: ", x, PANELCOLOR);
		BSP_LCD_Message(1, 5, 12, "Y: ", y, PANELCOLOR);
		OS_bSignal(&LCDFree);
		prevx = data.x;
		prevy = data.y;
		//OS_Suspend();
	}
	OS_Kill(); // done
}

// Draw the player stats
void ui_render(void)
{
	while (GameRunning) {
		OS_bWait(&LCDFree);
		BSP_LCD_Message(1, 4, 1, "Scr: ", 0, PANELCOLOR);
		BSP_LCD_Message(1, 4, 12, "HP: ", 3, PANELCOLOR);
		OS_bSignal(&LCDFree);
		//OS_Sleep(1);
		OS_Suspend();
	}
	OS_Kill(); // done
}


// End the game (Button 1 temporary task)
void EndGame(void)
{
	long sr;
		
	sr = StartCritical();
	if (!GameRunning) {
		// Only activate if running
		EndCritical(sr);
		OS_Kill();
	}
	// End the game but do not restart
	GameRunning = 0;
	EndCritical(sr);
	OS_Suspend();

	// Draw the game over message
	OS_bWait(&LCDFree);
	BSP_LCD_DrawString(5, 5, "Game over!", LCD_WHITE, BGCOLOR);
	BSP_LCD_DrawString(3, 6, "Restart (Btn 2)", LCD_WHITE, BGCOLOR);
	// Maybe print out the score and high score
	OS_bSignal(&LCDFree);
	while (!GameRunning) {
		// Keep active until other foreground threads restart
		OS_Suspend();
	}
	OS_Kill();
}

// Restart the game (Button 2)
void Restart(void)
{
	uint32_t StartTime, CurrentTime, ElapsedTime;
	long sr;
		
	sr = StartCritical();
	if (Restarting) {
		EndCritical(sr);	
		OS_Kill(); // Don't run duplicate handlers
	}
	
	// Kill other threads and wait
	GameRunning = 0;
	Restarting = 1;
	EndCritical(sr);
	OS_Suspend();
	
	// Reset screen
	StartTime = OS_MsTime();
	ElapsedTime = 0;
	
	OS_bWait(&LCDFree);
	BSP_LCD_FillScreen(BGCOLOR);
	while (ElapsedTime < 500) {
		CurrentTime = OS_MsTime();
		ElapsedTime = CurrentTime - StartTime;
		BSP_LCD_DrawString(5, 6, "Restarting", LCD_WHITE, BGCOLOR);
	}
	BSP_LCD_FillScreen(BGCOLOR);
	BSP_LCD_FillRect(0, SCREEN_HEIGHT, SCREEN_WIDTH, 128-SCREEN_HEIGHT, PANELCOLOR);
	OS_bSignal(&LCDFree);
	
	// Reset joystick
	x = SCREEN_WIDTH / 2 - 1;
	y = SCREEN_HEIGHT / 2 - 1;
	
	// Start foreground threads
	sr = StartCritical();
	OS_AddThread(&fthread_render, 128, 1);
	OS_AddThread(&ui_render, 128, 3);
	
	GameRunning = 1;
	Restarting = 0;
	EndCritical(sr);
	
	OS_Kill();
}

// Button 1 push handler
void SW1Push(void)
{
	if (OS_MsTime() > 20) { // debounce
		if (OS_AddThread(&EndGame, 128, 4)) {
			OS_ClearMsTime();
		}
		OS_ClearMsTime(); // at least 20ms between touches
	}
}

// Button 2 push handler
void SW2Push(void)
{
	if (OS_MsTime() > 20) { // debounce
		if (OS_AddThread(&Restart, 128, 4)) {
			OS_ClearMsTime();
		}
		OS_ClearMsTime(); // at least 20ms between touches
	}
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

	// Reset screen
	BSP_LCD_FillScreen(BGCOLOR);
	BSP_LCD_FillRect(0, SCREEN_HEIGHT, SCREEN_WIDTH, 128-SCREEN_HEIGHT, PANELCOLOR); //Init Display Panel
	
	// Reset joystick
	BSP_Joystick_Input(&origin[0], &origin[1], &select);

#if defined(DEBUG)
	char buffer[19];
	snprintf(buffer, sizeof(buffer), "Origin %4d,%4d\r\n", origin[0],
		 origin[1]);
	UART_OutCRLF();
	UART_OutString(buffer);
#endif	
	// Add background threads
	// 2 kHz real time sampling of PD3
	OS_AddSW1Task(&SW1Push, 4);
	OS_AddSW2Task(&SW2Push, 4);
	OS_AddPeriodicThread(&pthread_crosshair_update, PERIOD, 3);
	
	// Add foreground threads
	GameRunning = 1;
	OS_AddThread(&fthread_render, 128, 1);
	OS_AddThread(&ui_render, 128, 3);

	OS_Launch(TIME_2MS); // doesn't return, interrupts enabled in here
	return 0; // this never executes
}
#endif
