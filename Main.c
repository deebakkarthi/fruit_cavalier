// Main.c
// Runs on LM4F120/TM4C123
// You may use, edit, run or distribute this file
// You are free to change the syntax/organization of this file

// Jonathan W. Valvano 2/20/17, valvano@mail.utexas.edu
// Modified by Sile Shu 10/4/17, ss5de@virginia.edu
// Modified by Mustafa Hotaki 7/29/18, mkh3cf@virginia.edu
// Created Team Epsilon 4/20/2026

#include <stdint.h>
#include <stdio.h>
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
#include "dbk_types.h"
#include "vector.h"

// Constants
#define BGCOLOR LCD_BLACK
#define PANELCOLOR LCD_RED
#define CROSSSIZE 5
#define PERIOD 4000000 // DAS 20Hz sampling period in system time units
#define MAX_CUBES 5

extern Sema4Type LCDFree;
// The original ADC value of x,y if the joystick is not touched, used as reference
uint16_t origin[2];
int16_t x = GAME_WIDTH / 2 - 1; // horizontal position of the crosshair
int16_t y = GAME_HEIGHT / 2 - 1; // vertical position of the crosshair
int16_t prevx, prevy; // Previous x and y values of the crosshair
uint8_t select; // joystick push
vector_entry cubes[MAX_CUBES];
uint8_t num_cubes = 0;

// The current game state (should be protected)
static int GameState = STATE_START;
// Whether the game is being initialized (only accessed by initialize method)
// Can maybe make this a blocking semaphore
static int Initializing = 0;
// Whether to pause and show the help screen
static int ShowHelp = 0;

/**
 * A periodic task to update crosshair to match the current joystick input
 */
void pthread_crosshair_update(void)
{
	// TODO don't read when game paused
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
	char buffer[12];
	while (GameState == STATE_PLAY) {
		// Pause if in the help menu
		while (ShowHelp) {
			OS_Suspend();
		}
		JsFifo_Get(&data);
		OS_bWait(&LCDFree);

		BSP_LCD_DrawCrosshair(prevx, prevy,
				      LCD_BLACK); // Draw a black crosshair
		BSP_LCD_DrawCrosshair(data.x, data.y,
				      LCD_RED); // Draw a red crosshair

		for (size_t i = 0; i < ARR_SIZE(cubes); i++) {
			if (!cubes[i].available) {
				cube_render(cubes[i].x, cubes[i].y,
					    LCD_MAGENTA);
			} else {
				cube_render(cubes[i].x, cubes[i].y, BGCOLOR);
			}
		}

		snprintf(buffer, sizeof(buffer), "X:%3d,Y:%3d", data.x, data.y);
		gutter_print_string(0, buffer, 0xffff, PANELCOLOR);
		gutter_print_string(1, "Scr: 0,HP: 3", 0xffff, PANELCOLOR);
		OS_bSignal(&LCDFree);
		prevx = data.x;
		prevy = data.y;
		//OS_Suspend();
	}
	OS_Kill(); // done
}

/*
 * Draw the start menu (foreground)
 */
void fthread_main_menu(void)
{
	OS_bWait(&LCDFree);
	BSP_LCD_FillScreen(BGCOLOR);
	gui_print_string_centered(4, "Start Menu", LCD_WHITE, BGCOLOR);
	gui_print_string_centered(8, "Help (Btn 1)", LCD_WHITE, BGCOLOR);
	gui_print_string_centered(9, "Play (Btn 2)", LCD_WHITE, BGCOLOR);
	OS_bSignal(&LCDFree);

	while (GameState == STATE_START) {
		// Wait until game running so there is an active thread
		OS_Suspend();
	}
	OS_Kill();
}

/*
 * End the game and draw the game over menu (foreground)
 * Triggered by playing losing or manually
 */
void fthread_end_game(void)
{
	long sr;

	sr = StartCritical();
	if (GameState != STATE_PLAY) {
		// Only activate if running
		EndCritical(sr);
		OS_Kill();
	}

	// Kill threads and wait
	GameState = STATE_END;
	EndCritical(sr);
	OS_Suspend();

	// TODO: Crosshair/pos still draws if no joystick input
	// TODO: If joystick input, then may get stuck

	OS_bWait(&LCDFree);
	BSP_LCD_FillScreen(BGCOLOR);
	gui_print_string_centered(4, "Game Over!", LCD_WHITE, BGCOLOR);
	gui_print_string_centered(8, "Score: TODO", LCD_WHITE, BGCOLOR);
	gui_print_string_centered(9, "Menu (Btn 2)", LCD_WHITE, BGCOLOR);

	while (GameState == STATE_END) {
		// Wait until start menu shown so there is an active thread
		OS_Suspend();
	}
	OS_bSignal(&LCDFree);
	OS_Kill();
}

/*
 * Start a new game (foreground)
 */
void fthread_start_game(void)
{
	uint32_t StartTime, CurrentTime, ElapsedTime;
	long sr;

	sr = StartCritical();
	if (Initializing || GameState != STATE_START) {
		// Only activate if in menu
		// Don't run duplicate handlers
		EndCritical(sr);
		OS_Kill();
	}

	// Reset screen
	StartTime = OS_MsTime();
	ElapsedTime = 0;

	OS_bWait(&LCDFree);
	BSP_LCD_FillScreen(BGCOLOR);
	while (ElapsedTime < 500) {
		CurrentTime = OS_MsTime();
		ElapsedTime = CurrentTime - StartTime;
		gui_print_string_centered(7, "Loading ...", LCD_WHITE, BGCOLOR);
	}

	// Clear screen
	BSP_LCD_FillScreen(BGCOLOR);

	// Draw display panel background
	BSP_LCD_FillRect(0, GAME_HEIGHT + 1, GAME_WIDTH,
			 128 - (GAME_HEIGHT + 1), PANELCOLOR);
	// Draw border separating the gutter and game area
	BSP_LCD_FillRect(0, GAME_HEIGHT, GAME_WIDTH, 1, 0xffff);
	OS_bSignal(&LCDFree);

	// Reset joystick
	x = GAME_WIDTH / 2 - 1;
	y = GAME_HEIGHT / 2 - 1;

	// Start foreground threads
	sr = StartCritical();
	OS_AddThread(&fthread_render, 128, 1);

	GameState = STATE_PLAY;
	Initializing = 0;
	EndCritical(sr);

	OS_Kill();
}

/*
 * Toggle the help menu (foreground)
 */
void fthread_toggle_help(void)
{
	long sr;
	int drawHelp, currState;

	sr = StartCritical();
	ShowHelp = !ShowHelp;
	drawHelp = ShowHelp;
	currState = GameState;
	EndCritical(sr);

	// Draw the help menu
	if (drawHelp) {
		if (currState != STATE_END) {
			OS_bWait(&LCDFree);
			BSP_LCD_FillScreen(LCD_RED);
			gui_print_string_centered(0, "Game Rules", LCD_WHITE,
						  BGCOLOR);
			gui_print_string_centered(11, "Back (Btn 1)", LCD_WHITE,
						  BGCOLOR);
			OS_bSignal(&LCDFree);
		}
	}
	// Restore previous screen
	else {
		if (currState == STATE_START) {
			OS_AddThread(&fthread_main_menu, 128, 4);
		} else if (currState == STATE_PLAY) {
			OS_bWait(&LCDFree);
			BSP_LCD_FillScreen(BGCOLOR);
			BSP_LCD_FillRect(0, GAME_HEIGHT, GAME_WIDTH,
					 128 - GAME_HEIGHT, PANELCOLOR);
			OS_bSignal(&LCDFree);
		}
	}
	OS_Kill();
}

/*
 * Go to the next state (foreground)
 */
void fthread_next_state(void)
{
	long sr;
	int drawHelp, currState;

	sr = StartCritical();
	drawHelp = ShowHelp;
	currState = GameState;
	EndCritical(sr);

	// If in help menu, do nothing
	if (drawHelp) {
		OS_Kill();
	}

	// If in main menu, begin game
	if (GameState == STATE_START) {
		OS_AddThread(&fthread_start_game, 128, 4);
	}
	// If in game, stop game
	else if (GameState == STATE_PLAY) {
		OS_AddThread(&fthread_end_game, 128, 4);
	}
	// If in end menu, go to main menu
	else if (GameState == STATE_END) {
		GameState = STATE_START;
		OS_AddThread(&fthread_main_menu, 128, 4);
	}
	OS_Kill();
}

void pthread_game_tick()
{
	int32_t pos[2];
	if (GameState == STATE_PLAY) {
		for (size_t i = 0; i < ARR_SIZE(cubes); i++) {
			if (!cubes[i].available) {
				cubes[i].lifetime--;
				if (cubes[i].lifetime == 0) {
					cubes[i].available = true;
					num_cubes--;
					cube_render(cubes[i].x, cubes[i].y,
						    BGCOLOR);
				}
			}
		}
		if (num_cubes < MAX_CUBES) {
			Random_Position(pos);
			vector_push(cubes, ARR_SIZE(cubes), pos[0], pos[1]);
			num_cubes++;
		}
	}
}

// Button 1 push handler (toggle help menu)
void SW1Push(void)
{
	if (OS_MsTime() > 20) { // debounce
		if (OS_AddThread(&fthread_toggle_help, 128, 1)) {
			OS_ClearMsTime();
		}
		OS_ClearMsTime(); // at least 20ms between touches
	}
}

/*
 * Button 2 push handler (go to next game state)
 */
void SW2Push(void)
{
	if (OS_MsTime() > 20) { // debounce
		if (OS_AddThread(&fthread_next_state, 128, 1)) {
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

	vector_init(cubes, ARR_SIZE(cubes));

	// Reset joystick
	BSP_Joystick_Input(&origin[0], &origin[1], &select);

#if defined(DEBUG)
	char buffer[19];
	snprintf(buffer, sizeof(buffer), "Origin %4d,%4d\r\n", origin[0],
		 origin[1]);
	UART_OutCRLF();
	UART_OutString(buffer);
#endif
	OS_InitSemaphore(&LCDFree, 1);
	// Add background threads
	// 2 kHz real time sampling of PD3
	OS_AddSW1Task(&SW1Push, 4);
	OS_AddSW2Task(&SW2Push, 4);
	OS_AddPeriodicThread(&pthread_crosshair_update, PERIOD, 3);
	OS_AddPeriodicThread(&pthread_game_tick, TIME_1S, 3);

	OS_AddThread(&fthread_main_menu, 128, 3);
	// Press Btn 1 to start the game

	OS_Launch(TIME_2MS); // doesn't return, interrupts enabled in here
	return 0; // this never executes
}
#endif
