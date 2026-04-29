// Main.c
// Runs on LM4F120/TM4C123
// You may use, edit, run or distribute this file
// You are free to change the syntax/organization of this file

// Jonathan W. Valvano 2/20/17, valvano@mail.utexas.edu
// Modified by Sile Shu 10/4/17, ss5de@virginia.edu
// Modified by Mustafa Hotaki 7/29/18, mkh3cf@virginia.edu
// Created Team Epsilon 4/20/2026

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "FIFO.h"
#include "game.h"
#include "joystick.h"
#include "LCD.h"
#include "os.h"
#include "rand.h"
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

bool running = true;
uint16_t score = 0;
uint16_t hearts = 5;
Sema4Type game_over_done;
Sema4Type render_done;

Sema4Type pos_free;
int32_t curr_pos[2];
int32_t prev_pos[2];
uint16_t lifetime = 9;
int dir;
bool hit = false;

void game_init(void);
void fthread_game_over(void);

bool cube_hit(uint8_t x, uint8_t y)
{
	uint8_t cube_x, cube_y;
	cube_x = cube_col_to_x(curr_pos[1]);
	cube_y = cube_row_to_y(curr_pos[0]);

	return (utils_inclusive_range(x, cube_x, cube_x + 20) &&
		(utils_inclusive_range(y + CROSSHAIR_ARM_LEN, cube_y,
				       cube_y + 20) ||
		 utils_inclusive_range(y - CROSSHAIR_ARM_LEN, cube_y,
				       cube_y + 20))) ||
	       (utils_inclusive_range(y, cube_y, cube_y + 20) &&
		(utils_inclusive_range(x + CROSSHAIR_ARM_LEN, cube_x,
				       cube_x + 20) ||
		 utils_inclusive_range(x - CROSSHAIR_ARM_LEN, cube_x,
				       cube_x + 20)));

	// return (utils_inclusive_range(prevx + CROSSHAIR_ARM_LEN, cube_x,
	// 			      cube_x + 20) &&
	// 	utils_inclusive_range(prevy, cube_y, cube_y + 20));
}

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

/**
 * Foreground thread to render the crosshair to the LCD
 */
void fthread_render(void)
{
	jsDataType data;
	char buffer[17];

	//Wait for gave_over to be killed.
	OS_Wait(&game_over_done);

	OS_bWait(&LCDFree);
	BSP_LCD_FillScreen(BGCOLOR);
	gutter_fill_screen(PANELCOLOR);
	OS_bSignal(&LCDFree);
	while (running) {
		// Pause if in the help menu
		JsFifo_Get(&data);
		OS_bWait(&LCDFree);
		OS_bWait(&pos_free);
		// Clear the last position regardless
		if (cube_hit(data.x, data.y)) {
			score++;
			cube_render(prev_pos[0], prev_pos[1], BGCOLOR);
			cube_render(curr_pos[0], curr_pos[1], BGCOLOR);
			Random_Position(curr_pos);
			lifetime = 9;
		} else if (lifetime == 0) {
			hearts--;
			if (hearts == 0) {
				running = false;
				OS_AddThread(&fthread_game_over, 128, 4);
				OS_Suspend();
			}
			cube_render(prev_pos[0], prev_pos[1], BGCOLOR);
			cube_render(curr_pos[0], curr_pos[1], BGCOLOR);
			Random_Position(curr_pos);
			lifetime = 9;
		}
		// Only re-render on change
		if (curr_pos[0] != prev_pos[0] || curr_pos[1] != prev_pos[1]) {
			cube_render(prev_pos[0], prev_pos[1], BGCOLOR);
		}
		cube_render(curr_pos[0], curr_pos[1], LCD_ORANGE);
		cube_print_lifetime(curr_pos[0], curr_pos[1], lifetime,
				    LCD_WHITE, LCD_ORANGE);
		OS_bSignal(&pos_free);
		// Don't clear and draw in the same place. It leaves a weird
		// artifact
		if (prevx != data.x || prevy != data.y) {
			// If position changed clear the prev pos
			BSP_LCD_DrawCrosshair(
				prevx, prevy,
				LCD_BLACK); // Draw a black crosshair
		}
		// Always draw the red crosshair
		BSP_LCD_DrawCrosshair(data.x, data.y, LCD_RED);
		// Store the current values as prev for next iteration
		prevx = data.x;
		prevy = data.y;

		snprintf(buffer, sizeof(buffer), "Score:%3d HP:%3d", score,
			 hearts);
		gutter_print_string_centered(buffer, LCD_WHITE, PANELCOLOR);
		OS_bSignal(&LCDFree);
	}
	// signal that you are done
	OS_bSignal(&render_done);
	OS_Kill(); // done
}

void fthread_game_over(void)
{
	char buffer[19];
	// Wait for render to be killed.
	OS_bWait(&render_done);

	OS_bWait(&LCDFree);
	BSP_LCD_FillScreen(BGCOLOR);
	gui_print_string_centered(7, "Game Over", LCD_WHITE, BGCOLOR);
	snprintf(buffer, sizeof(buffer), "Your Score was %3d", score);
	gui_print_string_centered(9, buffer, LCD_WHITE, BGCOLOR);
	gui_print_string_centered(8, "Press S2 to restart", LCD_WHITE, BGCOLOR);
	OS_bSignal(&LCDFree);
	while (!running) {
	}

	// Signal that you are done so that render can start
	OS_bSignal(&game_over_done);
	OS_Kill();
}

void pthread_cube_update(void)
{
	// If someone else is accessing don't update the position
	if (!pos_free.Value) {
		return;
	}
	prev_pos[0] = curr_pos[0];
	prev_pos[1] = curr_pos[1];
	lifetime--;
	switch (dir) {
	case UP: {
		curr_pos[0] = utils_clip(curr_pos[0] + 1, 0, GRID_ROWS - 1);
		break;
	}
	case DOWN: {
		curr_pos[0] = utils_clip(curr_pos[0] - 1, 0, GRID_ROWS - 1);
		break;
	}
	case RIGHT: {
		curr_pos[1] = utils_clip(curr_pos[1] + 1, 0, GRID_COLS - 1);
		break;
	}
	case LEFT: {
		curr_pos[1] = utils_clip(curr_pos[1] - 1, 0, GRID_COLS - 1);
		break;
	}
	}
	// We are stuck, change direction
	if (curr_pos[0] == prev_pos[0] && curr_pos[1] == prev_pos[1]) {
		dir = Random_Direction();
	}
}

// Button 1 push handler (toggle help menu)
void SW1Push(void)
{
	if (OS_MsTime() > 20) { // debounce
		// if (OS_AddThread(&fthread_toggle_help, 128, 1)) {
		// 	OS_ClearMsTime();
		// }
		OS_ClearMsTime(); // at least 20ms between touches
	}
}

/*
 * Button 2 push handler (go to next game state)
 */
void SW2Push(void)
{
	if (OS_MsTime() > 20) { // debounce
		if (running) {
			OS_AddThread(&fthread_game_over, 128, 4);
		} else {
			game_init();
		}
		running = !running;
		OS_ClearMsTime(); // at least 20ms between touches
	}
}

// Initialize the random seed from some source of entropy
void Random_Init(void)
{
	Random_Set_Seed(OS_Time());
}

void game_init(void)
{
	Random_Init();
	JsFifo_Init();
	// Reset joystick
	BSP_Joystick_Input(&origin[0], &origin[1], &select);

	// LCD is initially free
	OS_InitSemaphore(&LCDFree, 1);
	OS_InitSemaphore(&pos_free, 1);
	OS_InitSemaphore(&game_over_done, 1);
	OS_InitSemaphore(&render_done, 0);

	score = 0;
	lifetime = 9;
	hearts = 5;
	x = GAME_WIDTH / 2 - 1;
	y = GAME_HEIGHT / 2 - 1;

	Random_Position(curr_pos);
	dir = Random_Direction();

	OS_AddThread(&fthread_render, 128, 4);
}

//******************* Main Function**********
int main(void)
{
	OS_Init(); // initialize, disable interrupts
	UART_Init();
	BSP_LCD_OutputInit();
	BSP_Joystick_Init();

	// Add background threads
	// 2 kHz real time sampling of PD3
	OS_AddSW1Task(&SW1Push, 4);
	OS_AddSW2Task(&SW2Push, 4);
	OS_AddPeriodicThread(&pthread_crosshair_update, PERIOD, 3);
	OS_AddPeriodicThread(&pthread_cube_update, TIME_1S, 3);

	game_init();
	OS_Launch(TIME_2MS); // doesn't return, interrupts enabled in here
	return 0; // this never executes
}
