// utils.c
// Team Epsilon 4/26/2026

#include "utils.h"
#include <stdbool.h>
#include <stddef.h>

/**
 * Clip a to the range [min, max]
 *
 * min,max are both inclusive
 * Any value < min is set to be min
 * Any value > max is set to be max
 *
 * @param a value to be clipped
 * @param min minimum value that a could have
 * @param max maximum value that a could hav
 */
int utils_clip(const int a, const int min, const int max)
{
	if (a < min)
		return min;
	if (a > max)
		return max;
	return a;
}

/**
 * A non-linear map from [-1, +1] to [-1, +1]
 *
 * Calculate gain using g(x) = b + (1-b)[a*x^3 + (1-a)*x]
 *
 * higher a causes a higher gain even with small x
 * higher b essentially gives the minimum gain even when x=0
 * Stolen from https://www.chiefdelphi.com/t/paper-joystick-sensitivity-gain-adjustment/107280
 *
 * @param x input value to be mapped
 * @param a low input gain
 * @param b inverse deadband
 */
float utils_cubic_gain_(float x, float a, float b, float deadband)
{
	float gain;
	if (x >= deadband) {
		gain = b + (1 - b) * ((a * x * x * x) + (1 - a) * x);
	} else if (x <= -deadband) {
		gain = -b + (1 - b) * ((a * x * x * x) + (1 - a) * x);
	} else {
		gain = 0;
	}
	return gain;
}

bool utils_inclusive_range(int a, int min, int max)
{
	return (a >= min) && (a <= max);
}

bool utils_arr_equal(int *a, int *b, size_t len)
{
	for (int i = 0; i < len; i++) {
		if (a[i] != b[i]) {
			return false;
		}
	}
	return true;
}
