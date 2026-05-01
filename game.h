// game.h
// Determines game constants and parameters
// Team Epsilon 4/20/2026

#ifndef _GAME_H
#define _GAME_H

#include <stdbool.h>
#include <stdint.h>

// Font constants

#define FONT_WIDTH 6
#define FONT_HEIGHT 8
#define LINE_PAD 2
#define LINE_HEIGHT (FONT_HEIGHT + LINE_PAD)
#define GUI_ROW_MIN 0
#define GUI_ROW_MAX 12
#define GUI_COL_MIN 0
#define GUI_COL_MAX 20
// This is used as the argument `size` when interacting with BSP_LCD_* functions
// We never scale.
// This is always going to be 1. Might as well have a macro for it.
#define GUI_PIXEL_SCALING_FACTOR 1

// LCD Screen

/*
 * The horizontal size of the playable game area in pixels
 */
#define GAME_WIDTH 128

/*
 * The vertical size of the playable game area in pixels
 */
#define GAME_HEIGHT 120

// Game Grid

/*
 * The number of columns in the game grid
 */
#define GRID_COLS 6

/*
 * The number of rows in the game grid
 */
#define GRID_ROWS 6

/*
 * The horizontal size of a cell in pixels
 */
#define CELL_WIDTH SCREEN_WIDTH / GRID_COLS

/*
 * The vertical size of a cell in pixels
 */
#define CELL_HEIGHT SCREEN_HEIGHT / GRID_ROWS

// Cube Directions

/*
 * The negative-x direction
 */
#define UP 0
/*
 * The negative-y direction
 */
#define LEFT 1

/*
 * The positive-y direction
 */
#define RIGHT 2

/*
 * The positive-x direction
 */
#define DOWN 3

/*
 * The number of cardinal directions
 */
#define NUM_DIRECTIONS 4

#define CROSSHAIR_ARM_LEN 4
#define CROSSHAIR_TOTAL_LEN (2 * CROSSHAIR_ARM_LEN + 1)
#define CROSSHAIR_XMIN CROSSHAIR_ARM_LEN
#define CROSSHAIR_XMAX (127 - CROSSHAIR_ARM_LEN)
#define CROSSHAIR_YMIN CROSSHAIR_ARM_LEN
// TODO: Use macros instead of hardcoding this
// 110 is the coord of the first gutter line
// 109, 108 would be the legs of the crosshair
// 107 would be the center
#define CROSSHAIR_YMAX (127 - FONT_HEIGHT - CROSSHAIR_ARM_LEN)

// Game States

extern bool running;

/*
 * The start menu state
 */
#define STATE_START 0

/*
 * The main game state
 */
#define STATE_PLAY 1

/*
 * The game over menu state
 */
#define STATE_END 2

#endif
