// Author: Isaias Guillen
// Set the block behaviors
// Team Epsilon 4/24/2026

#include <stdint.h>
#include "os.h"
#include "PLL.h"
#include "tm4c123gh6pm.h"
#include "LCD.h"
#include "UART.h"
#include "joystick.h"
#include "rand.h"

#define VERTICAL_NUM   6
#define HORIZONTAL_NUM 6
uint32_t Life = 3;
int32_t numX = 1;
int32_t numY = 1;

// Defining what a cube is
typedef struct {
  int32_t   currentPosition[2]; // The current X- and Y-coordinates
  Sema4Type BlockFree; 				 // The Sema4 of the grid it's holding
	uint32_t  hit;
	uint32_t  expired;
	int32_t   nextPosition[2];    // The next X- and Y-coordinates it's going to move to
} block;

//block BlockArray[HORIZONTAL_NUM][VERTICAL_NUM];

block firstBlock;

// This task implements the motions of the cubes
void CubeThread (void) {
   // 1. allocate an idle cube for the object
   // 2. initialize color/shape and the first direction
   // 3. move the cube while it is not hit or expired
   while (Life) { // While the player still has Life
      while (!firstBlock.hit && !firstBlock.expired) {
				if (firstBlock.hit) {
					// Increase the score
					OS_bSignal(&firstBlock.BlockFree); // Free the sema4
				}
				else if (firstBlock.expired) {
					Life--; // Decrement the player's Life
					OS_bSignal(&firstBlock.BlockFree); // Free the sema4
				}
				else {
					// if the object is neither hit nor expired,
					// update the cube information
					// then, display the object
					// last, decide the next direction
					firstBlock.currentPosition[0] = firstBlock.nextPosition[0];
					firstBlock.currentPosition[1] = firstBlock.nextPosition[1];
					// display
					firstBlock.nextPosition[0] = numX; //from rand
					firstBlock.nextPosition[1] = numY; //from rand
				}
			} OS_Kill(); // Cube should disappear, kill the thread
	 } OS_Kill(); // Life = 0, game is over, kill the thread
 }
