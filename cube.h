// cube.h
// Defines the functions and paramters for cube
// Team Epsilon 4/29/2026

#ifndef CUBE_H
#define CUBE_H

#include <stdint.h>
#include <stdbool.h>

#define MAX_CUBES 5

void Cube_Init(void);
void Cube_Update(void);
int8_t Cube_Hit(uint8_t x, uint8_t y);
void Cube_RenderAll(uint8_t hit_index, uint16_t *score, uint8_t *hearts);
//void Cube_Respawn(int index);

#endif
