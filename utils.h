// utils.h
// Team Epsilon 4/26/2025

#include <stdbool.h>
#include <stddef.h>
#define DEADBAND 0.1
#define CUBIC_GAIN_COEFF_A 0.1
#define CUBIC_GAIN_COEFF_B 0.2

/**
 * Call utils_cubic_gain_() with default args.
 * If you want the use the base function pass in the args yourself
 */
#define utils_cubic_gain(x) \
	utils_cubic_gain_(x, CUBIC_GAIN_COEFF_A, CUBIC_GAIN_COEFF_B, DEADBAND)

int utils_clip(const int a, const int min, const int max);
float utils_cubic_gain_(float x, float a, float b, float deadband);
bool utils_inclusive_range(int a, int left, int right);
bool utils_arr_equal(int *a, int *b, size_t len);
