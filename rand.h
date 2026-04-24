// rand.h
// Provides pseudorandom number generation functions
// See more: https://en.wikipedia.org/wiki/List_of_random_number_generators
// Team Epsilon 4/21/2026

#include <stdint.h>

#ifndef _RAND_H_
#define _RAND_H_

// Functions

/*
 * Set the seed for the random number generator.
 * Accepts an unsigned integer.
 */
void Random_Set_Seed(uint32_t seed);

/*
 * Generate the next raw random number, unbounded.
 * Returns an unsigned integer.
 */
uint32_t Random_Next(void);

/*
 * Generate the next random number, bounded to [min, max).
 * Note that min is inclusive and max is exclusive.
 * Returns a signed integer.
 */
int32_t Random_Next_Range(int32_t min, int32_t max);

/*
 * Generate a random xy-position, with each component bounded to [0, GRID_SIZE).
 * Note that this function assumes the array is at least two elements long.
 * Accepts an array of 2 signed integers.
 */
void Random_Position(int32_t *pos);

/*
 * Generate a random cardinal direction. Returns a signed integer.
 */
int32_t Random_Direction(void);

#endif
