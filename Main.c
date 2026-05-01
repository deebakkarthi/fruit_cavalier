// Main.c
// Runs on LM4F120/TM4C123
// You may use, edit, run or distribute this file
// You are free to change the syntax/organization of this file

// Jonathan W. Valvano 2/20/17, valvano@mail.utexas.edu
// Modified by Sile Shu 10/4/17, ss5de@virginia.edu
// Modified by Mustafa Hotaki 7/29/18, mkh3cf@virginia.edu
// Created Team Epsilon 4/20/2026

#include "Cube_FIFO.h"
#include <stdbool.h>
#include <stddef.h>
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
#include "sound.h"
#include "UART.h"
#include "utils.h"
#include "dbk_types.h"
#include "vector.h"

// Constants
#define BGCOLOR LCD_BLACK
#define PANELCOLOR LCD_RED
#define CROSSSIZE 5
#define PERIOD 4000000 // DAS 20Hz sampling period in system time units
#define NUM_CUBES 5
#define MAX_LIFE 9
#define MIN_LIFE 4

extern Sema4Type LCDFree;
extern Sema4Type buzzerFree;

// The original ADC value of x,y if the joystick is not touched, used as reference
uint16_t origin[2];
int16_t x = GAME_WIDTH / 2 - 1; // horizontal position of the crosshair
int16_t y = GAME_HEIGHT / 2 - 1; // vertical position of the crosshair
int16_t prevx, prevy; // Previous x and y values of the crosshair
uint8_t select; // joystick push

bool running = true;
uint16_t score;
uint16_t hearts;
Sema4Type game_over_done;
Sema4Type crosshair_render_done;
Sema4Type gutter_render_done;
Sema4Type cube_render_done[NUM_CUBES];
Sema4Type background_song_done;

// Semaphore to check if a grid spot is occupied
Sema4Type gridFree[GRID_ROWS][GRID_COLS];
// Semaphore to control access to actual positions
// Both render can read the positions and can get interrupted by cube_update
// which can cause irregularities
Sema4Type position[NUM_CUBES];
uint8_t cube_row[NUM_CUBES];
uint8_t cube_col[NUM_CUBES];
uint8_t prev_cube_row[NUM_CUBES];
uint8_t prev_cube_col[NUM_CUBES];
uint8_t lifetimes[NUM_CUBES];
int directions[NUM_CUBES];
bool cube_hit_status[NUM_CUBES];

CubeFifo cube_fifos[NUM_CUBES];

void game_init(void);
void fthread_game_over(void);
void cube_init();

uint8_t active_cubes;

bool cube_hit(uint8_t crosshair_x, uint8_t crosshair_y, size_t index)
{
	uint8_t cube_x, cube_y;
	cube_x = cube_col_to_x(prev_cube_col[index]);
	cube_y = cube_row_to_y(prev_cube_row[index]);

	return (utils_inclusive_range(crosshair_x, cube_x, cube_x + 20) &&
		(utils_inclusive_range(crosshair_y + CROSSHAIR_ARM_LEN, cube_y,
				       cube_y + 20) ||
		 utils_inclusive_range(crosshair_y - CROSSHAIR_ARM_LEN, cube_y,
				       cube_y + 20))) ||
	       (utils_inclusive_range(crosshair_y, cube_y, cube_y + 20) &&
		(utils_inclusive_range(crosshair_x + CROSSHAIR_ARM_LEN, cube_x,
				       cube_x + 20) ||
		 utils_inclusive_range(crosshair_x - CROSSHAIR_ARM_LEN, cube_x,
				       cube_x + 20)));
}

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

/**
 * Foreground thread to render the crosshair to the LCD
 */
void fthread_crosshair_render(void)
{
	jsDataType data;
	//Wait for gave_over to be killed.
	OS_Wait(&game_over_done);
	OS_bWait(&LCDFree);
	BSP_LCD_FillScreen(BGCOLOR);
	OS_bSignal(&LCDFree);
	while (running) {
		JsFifo_Get(&data);
		OS_bWait(&LCDFree);
		// Don't clear and draw in the same place. It leaves a weird
		// artifact
		if (prevx != data.x || prevy != data.y) {
			// If position changed clear the prev pos
			BSP_LCD_DrawCrosshair(prevx, prevy, LCD_BLACK);
		}
		// Always render the red crosshair
		// If we don't move the crosshair and a cube moves over on us
		// the grid is rendered black. The cube is gone but so will our
		// crosshair. Hence ALWAYS render the crosshair. If you don't
		// move, re-rendering the red on red doesn't leave an artifact
		BSP_LCD_DrawCrosshair(data.x, data.y, LCD_RED);
		for (size_t i = 0; i < NUM_CUBES; i++) {
			if (!cube_hit_status[i]) {
				if (cube_hit(data.x, data.y, i)) {
					score++;
					cube_hit_status[i] |= true;
					cube_render(prev_cube_row[i],
						    prev_cube_col[i], LCD_BLACK);
					OS_AddThread(&fthread_play_good_sound,
						     128, 3);
					// OS_Suspend();
				}
			}
		}
		// Store the current values as prev for next iteration
		prevx = data.x;
		prevy = data.y;
		OS_bSignal(&LCDFree);
	}
	// signal that you are done
	OS_bSignal(&crosshair_render_done);
	OS_Kill(); // done
}

void fthread_gutter_render(void)
{
	char buffer[17];

	OS_Wait(&game_over_done);

	OS_bWait(&LCDFree);
	gutter_fill_screen(PANELCOLOR);
	OS_bSignal(&LCDFree);
	while (running) {
		OS_bWait(&LCDFree);
		snprintf(buffer, sizeof(buffer), "Score:%3d HP:%3d", score,
			 hearts);
		gutter_print_string_centered(buffer, LCD_WHITE, PANELCOLOR);
		OS_bSignal(&LCDFree);
		OS_Suspend();
	}
	OS_bSignal(&gutter_render_done);
	OS_Kill();
}

uint16_t colors[NUM_CUBES] = { LCD_BLUE, LCD_GREEN, LCD_MAGENTA, LCD_ORANGE,
			       LCD_DARKBLUE };

void fthread_cube_render_(size_t index)
{
	cubeDataType currUpdate;
	uint8_t row, col;
	row = prev_cube_row[index];
	col = prev_cube_col[index];

	CubeFifo_Get(&cube_fifos[index], &currUpdate);
	// Only update on change

	// If hit make it black
	if (cube_hit_status[index] || lifetimes[index] == 0) {
		OS_bWait(&LCDFree);
		cube_render(prev_cube_row[index], prev_cube_col[index],
			    LCD_BLACK);
		OS_bSignal(&gridFree[row][col]);
		OS_bSignal(&LCDFree);
		OS_bSignal(&cube_render_done[index]);
		active_cubes--;
		OS_Kill();
	} else {
		if (currUpdate.row == row && currUpdate.col == col) {
			directions[index] = Random_Direction();
			OS_bWait(&LCDFree);
			cube_render(row, col, colors[index]);
			cube_print_lifetime(row, col, lifetimes[index],
					    LCD_WHITE, colors[index]);
			OS_bSignal(&LCDFree);
			prev_cube_row[index] = currUpdate.row;
			prev_cube_col[index] = currUpdate.col;
		} else {
			long sr = StartCritical();
			if (gridFree[currUpdate.row][currUpdate.col].Value ==
			    1) {
				gridFree[currUpdate.row][currUpdate.col].Value =
					0;
				EndCritical(sr);

				OS_bWait(&LCDFree);
				cube_render(row, col, LCD_BLACK);
				cube_render(currUpdate.row, currUpdate.col,
					    colors[index]);
				cube_print_lifetime(currUpdate.row,
						    currUpdate.col,
						    lifetimes[index], LCD_WHITE,
						    colors[index]);
				OS_bSignal(&gridFree[row][col]);
				OS_bSignal(&LCDFree);

				prev_cube_row[index] = currUpdate.row;
				prev_cube_col[index] = currUpdate.col;
			} else {
				EndCritical(sr);
				OS_bWait(&LCDFree);
				cube_render(row, col, colors[index]);
				cube_print_lifetime(row, col, lifetimes[index],
						    LCD_WHITE, colors[index]);
				OS_bSignal(&LCDFree);
				directions[index] = Random_Direction();
			}
		}
	}
	OS_Suspend();
}

void fthread_cube_render0(void)
{
	OS_Wait(&game_over_done);
	while (running) {
		fthread_cube_render_(0);
	}
	active_cubes--;
	OS_bSignal(&cube_render_done[0]);
	OS_Kill();
}

void fthread_cube_render1(void)
{
	OS_Wait(&game_over_done);
	while (running) {
		fthread_cube_render_(1);
	}
	active_cubes--;
	OS_bSignal(&cube_render_done[1]);
	OS_Kill();
}

void fthread_cube_render2(void)
{
	OS_Wait(&game_over_done);
	while (running) {
		fthread_cube_render_(2);
	}
	active_cubes--;
	OS_bSignal(&cube_render_done[2]);
	OS_Kill();
}
void fthread_cube_render3(void)
{
	OS_Wait(&game_over_done);
	while (running) {
		fthread_cube_render_(3);
	}
	active_cubes--;
	OS_bSignal(&cube_render_done[3]);
	OS_Kill();
}
void fthread_cube_render4(void)
{
	OS_Wait(&game_over_done);
	while (running) {
		fthread_cube_render_(4);
	}
	active_cubes--;
	OS_bSignal(&cube_render_done[4]);
	OS_Kill();
}

void fthread_game_over(void)
{
	char buffer[19];
	OS_AddThread(&fthread_play_lose_sound, 128, 4);

	// Wait for render to be killed.
	OS_bWait(&crosshair_render_done);
	OS_bWait(&gutter_render_done);
	OS_bWait(&cube_render_done[0]);
	OS_bWait(&cube_render_done[1]);
	OS_bWait(&cube_render_done[2]);
	OS_bWait(&cube_render_done[3]);
	OS_bWait(&cube_render_done[4]);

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
	// OS_Signal(&game_over_done);
	// OS_Signal(&game_over_done);
	// OS_Signal(&game_over_done);
	// OS_Signal(&game_over_done);
	// OS_Signal(&game_over_done);
	// OS_Signal(&game_over_done);
	// OS_Signal(&game_over_done);
	OS_InitSemaphore(&game_over_done, 7);
	OS_Kill();
}

void pthread_cube_update_(size_t index)
{
	cubeDataType update;

	uint8_t row = prev_cube_row[index];
	uint8_t col = prev_cube_col[index];
	if (!cube_hit_status[index]) {
		lifetimes[index]--;
		if (lifetimes[index] == 0) {
			hearts = hearts -1 <= 0 ? 0 : hearts - 1;

			OS_AddThread(&fthread_play_bad_sound, 128, 4);
		}
	}

	if (index % 2) {
		update.row = utils_clip(row - 1, 0, GRID_ROWS - 1);
		update.col = utils_clip(col - 1, 0, GRID_COLS - 1);
	} else {
		update.row = utils_clip(row + 1, 0, GRID_ROWS - 1);
		update.col = utils_clip(col + 1, 0, GRID_COLS - 1);
	}
	CubeFifo_Put(&cube_fifos[index], &update);
}

void pthread_cube_update(void)
{
	for (size_t i = 0; i < NUM_CUBES; i++) {
		pthread_cube_update_(i);
	}
	if (hearts <= 0) {
		running = false;
		OS_AddThread(&fthread_game_over, 128, 4);
	} else if (active_cubes == 0) {
		cube_init();
	}
}

// Button 1 push handler (toggle help menu)
void SW1Push(void)
{
	if (OS_MsTime() > 20) { // debounce
		if (OS_AddThread(&fthread_play_good_sound, 128, 2)) {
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

void cube_init()
{
	active_cubes = 5;
	// The the grid spots are free at the start
	for (size_t i = 0; i < GRID_ROWS; i++) {
		for (size_t j = 0; j < GRID_COLS; j++) {
			OS_InitSemaphore(&gridFree[i][j], 1);
		}
	}
	for (size_t i = 0; i < NUM_CUBES; i++) {
		cubeDataType init;
		CubeFifo_Init(&cube_fifos[i]);

		do {
			init.row = Random_Next_Range(0, GRID_ROWS);
			init.col = Random_Next_Range(0, GRID_COLS);
		} while (gridFree[init.row][init.col].Value == 0 ||
			 (init.row == 2 && init.col == 3));
		// Can't call OS_Wait now as OS_Launch may not be called yet
		OS_InitSemaphore(&gridFree[init.row][init.col], 0);

		CubeFifo_Put(&cube_fifos[i], &init);

		prev_cube_row[i] = init.row;
		prev_cube_col[i] = init.col;

		OS_InitSemaphore(&cube_render_done[i], 0);
		lifetimes[i] = Random_Next_Range(MIN_LIFE, MAX_LIFE + 1);
		cube_hit_status[i] = false;
		directions[i] = UP;
	}
	OS_AddThread(&fthread_cube_render0, 128, 4);
	OS_AddThread(&fthread_cube_render1, 128, 4);
	OS_AddThread(&fthread_cube_render2, 128, 4);
	OS_AddThread(&fthread_cube_render3, 128, 4);
	OS_AddThread(&fthread_cube_render4, 128, 4);
	OS_InitSemaphore(&game_over_done, 5);
}

void game_init(void)
{
	Random_Init();
	JsFifo_Init();

	cube_init();
	// Make it 7
	OS_Signal(&game_over_done);
	OS_Signal(&game_over_done);

	BSP_Joystick_Input(&origin[0], &origin[1], &select); // Reset joystick

	// LCD is initially free
	OS_InitSemaphore(&LCDFree, 1);
	OS_InitSemaphore(&crosshair_render_done, 0);
	OS_InitSemaphore(&gutter_render_done, 0);

	OS_InitSemaphore(&background_song_done, 0);

	score = 0;
	hearts = 5;
	x = GAME_WIDTH / 2 - 1;
	y = GAME_HEIGHT / 2 - 1;

	OS_AddThread(&fthread_crosshair_render, 128, 4);
	OS_AddThread(&fthread_gutter_render, 128, 4);
	OS_AddThread(&fthread_play_background_song, 128, 5);
}

//******************* Main Function**********
#if WHICH_MAIN == gameMain
int main(void)
{
	OS_Init(); // initialize, disable interrupts
	Sound_Init();
	UART_Init();
	BSP_LCD_OutputInit();
	BSP_Joystick_Init();

	// Add background threads
	// 2 kHz real time sampling of PD3
	//OS_AddSW1Task(&SW1Push, 4);
	OS_AddSW2Task(&SW2Push, 4);
	OS_AddPeriodicThread(&pthread_crosshair_update, PERIOD, 3);
	OS_AddPeriodicThread(&pthread_cube_update, TIME_1S, 3);

	game_init();
	OS_Launch(TIME_2MS); // doesn't return, interrupts enabled in here
	return 0; // this never executes
}
#endif
