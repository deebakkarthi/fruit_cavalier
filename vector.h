#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
	uint8_t x;
	uint8_t y;
	uint8_t lifetime;
	bool available;
} vector_entry;

bool vector_push(vector_entry vector[], size_t len, uint8_t x, uint8_t y);
void vector_init(vector_entry vector[], size_t len);
