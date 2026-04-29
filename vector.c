#include "vector.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool vector_push(vector_entry vector[], size_t len, uint8_t x, uint8_t y)
{
	for (size_t i = 0; i < len; i++) {
		if (vector[i].available) {
			vector[i].x = x;
			vector[i].y = y;
			vector[i].lifetime = 10;
			vector[i].available = false;
			return true;
		}
	}
	return false;
}

void vector_init(vector_entry vector[], size_t len)
{
	for (size_t i = 0; i < len; i++) {
		vector[i].available = true;
	}
}
