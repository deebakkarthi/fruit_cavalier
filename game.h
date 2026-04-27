// game.h
// Determines game constants and parameters
// Team Epsilon 4/20/2026

#ifndef _GAME_H
#define _GAME_H

// LCD Screen

/*
 * The horizontal size of the playable game area in pixels
 */
#define SCREEN_WIDTH 126

/*
 * The vertical size of the playable game area in pixels
 */
#define SCREEN_HEIGHT 108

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

#define CROSSHAIR_SIZE 5
#define CROSSHAIR_XMIN 0
#define CROSSHAIR_XMAX 127
#define CROSSHAIR_YMIN 0
#define CROSSHAIR_YMAX 107

#endif
