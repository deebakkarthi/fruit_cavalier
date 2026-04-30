// cube.c
// Defines the functions and paramters for cube
// Team Epsilon 4/29/2026

#include <stdint.h>
#include <stdbool.h>
#include "cube.h"
#include "os.h"
#include "rand.h"
#include "game.h"
#include "utils.h"
#include "LCD.h"

#define MAX_CUBES 5
#define X 0
#define Y 1
#define BGCOLOR LCD_BLACK

// each cube thread passes their own id to index into the row of the matrix

extern Sema4Type pos_free;

int32_t curr_pos[MAX_CUBES][2];
int32_t prev_pos[MAX_CUBES][2];
uint16_t lifetime[MAX_CUBES];
int32_t dir[MAX_CUBES];
bool hit;
bool overlap;
uint8_t num_cubes; 


void Cube_Init(void){
	num_cubes = Random_Next_Range(1, MAX_CUBES + 1); // Random number of cubes [1, 5]
	uint8_t i, j;
	
	// Initializing each active cube
	for(i = 0; i < num_cubes; i++){ 
		// Pick another position that's not the one the active cubes have
		do {
			overlap = false;
			Random_Position(curr_pos[i]); // Set a random initial position for each cube
			
			for(j = 0; j < i; j++){ // Iterate through all active cubes and check if there's overlap
				if(curr_pos[i][X] == curr_pos[j][X] &&
					 curr_pos[i][Y] == curr_pos[j][Y]){
						 overlap = true;
						 break;
				}
			}
		} while(overlap);
	
		prev_pos[i][X] = curr_pos[i][X];
		prev_pos[i][Y] = curr_pos[i][Y];
	
		dir[i] = Random_Direction();
	
		lifetime[i] = 9;
	}
}

void Cube_Update(void) {
	OS_bWait(&pos_free);
	
	uint8_t i;
	
	for(i = 0; i < num_cubes; i++){
		prev_pos[i][X] = curr_pos[i][X];
		prev_pos[i][Y] = curr_pos[i][Y];
		lifetime[i]--;
		
		switch (dir[i]) {
			case UP: 
				curr_pos[i][X] = utils_clip(curr_pos[i][X] + 1, 0, GRID_ROWS - 1);
				break;
			
			case DOWN: 
				curr_pos[i][X] = utils_clip(curr_pos[i][X] - 1, 0, GRID_ROWS - 1);
				break;
			
			case RIGHT: 
				curr_pos[i][Y] = utils_clip(curr_pos[i][Y] + 1, 0, GRID_COLS - 1);
				break;
			
			case LEFT: 
				curr_pos[i][Y] = utils_clip(curr_pos[i][Y] - 1, 0, GRID_COLS - 1);
				break;
			
		}
		// We are stuck, change direction
		if (curr_pos[i][X] == prev_pos[i][X] && 
			  curr_pos[i][Y] == prev_pos[i][Y]) {
					dir[i] = Random_Direction();
		}
	}
	
	OS_bSignal(&pos_free);
}

int8_t Cube_Hit(uint8_t crosshair_center_x, uint8_t crosshair_center_y){
	uint8_t i;
	for(i = 0; i < num_cubes; i++){
		// generate the cube
		uint8_t cube_beg_x = cube_col_to_x(curr_pos[i][Y]); // Cube's beginning point
		uint8_t cube_beg_y = cube_row_to_y(curr_pos[i][X]);
		
		uint8_t cube_end_x = cube_beg_x + 20; // Cube's end point
		uint8_t cube_end_y = cube_beg_y + 20;		
		
		if((utils_inclusive_range(crosshair_center_x, cube_beg_x, cube_end_x) &&
			 (utils_inclusive_range(crosshair_center_y + CROSSHAIR_ARM_LEN, cube_beg_y, cube_end_y) ||
		    utils_inclusive_range(crosshair_center_y - CROSSHAIR_ARM_LEN, cube_beg_y, cube_end_y))) ||
		
		   (utils_inclusive_range(crosshair_center_y, cube_beg_y, cube_end_y) &&
			 (utils_inclusive_range(crosshair_center_x + CROSSHAIR_ARM_LEN, cube_beg_x, cube_end_x) ||
		    utils_inclusive_range(crosshair_center_x - CROSSHAIR_ARM_LEN, cube_beg_x, cube_end_x)))){
					
			  return i; // Return which cube got hit
		}
	}
	return -1; // No cubes were hit
}

void Cube_RenderAll(uint8_t hit_index, uint16_t *score, uint8_t *hearts){
	uint8_t i;
	for(i = 0; i < num_cubes; i++){
		if (hit_index == i) { 
			(*score)++;
			cube_render(curr_pos[i][X], curr_pos[i][Y], BGCOLOR);
			Random_Position(curr_pos[i]);
			lifetime[i] = 9;
		} 
		else if (lifetime[i] == 0) {
			(*hearts)--;
			cube_render(curr_pos[i][X], curr_pos[i][Y], BGCOLOR);
			Random_Position(curr_pos[i]);
			lifetime[i] = 9;
		}
		// Only re-render on change
		if (curr_pos[i][X] != prev_pos[i][X] ||
			curr_pos[i][Y] != prev_pos[i][Y]) {
			cube_render(prev_pos[i][X], prev_pos[i][Y], BGCOLOR);
		}

		cube_render(curr_pos[i][X], curr_pos[i][Y], LCD_ORANGE);
		//cube_print_lifetime(curr_pos[i][X], curr_pos[i][Y], lifetime[i], LCD_WHITE, LCD_ORANGE);
	}
}
