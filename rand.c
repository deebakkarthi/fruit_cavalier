// rand.c
// Provides pseudorandom number generation functions
// Note that algorithms must be 32-bit and not use any floats
// Team Epsilon 4/21/2026

#include <stdint.h>
#include "rand.h"
#include "os.h"
#include "config.h"

// Macros

/*
 * The linear congruential generator (LGC) algorithm
 * Source: https://en.wikipedia.org/wiki/Linear_congruential_generator
 */
#define lcgAlg  0

#define WHICH_ALG lcgAlg

#define lcgMod  (2 << 30) - 1 // 2^31 - 1
#define lcgMult 8271
#define lcgInc  0

// Variables

static uint32_t state = 1;

// Functions

void Random_Set_Seed(uint32_t seed) {
	state = seed;
}

uint32_t Random_Next() {
	uint32_t next;
	// Must be thread safe since multiple cubes may modify state
	long sr = StartCritical();
	next = ((lcgMult * state) + lcgInc) % lcgMod;
	state = next;
	EndCritical(sr);
	return next;
}

// Note that we prefer an unbiased (uniform) and quick (few or no divisions) bounding method
// Source: https://pcg-random.org/posts/bounded-rands.html
int32_t Random_Next_Range(int32_t min, int32_t max) {
	int32_t range, random;
	range = max - min;
	// Method 1: Modulus (biased)
	random = (int32_t) (Random_Next() % range) + min;
	return random + min;
}

#if WHICH_ALG == lcgAlg
#endif

// Test Functions
#if WHICH_MAIN == randMain
uint32_t sum, rand, time;
int samples = 100000;
int trials = 10;

void ThreadFunc() {
	uint32_t start, end;
	for (int j = 0; j < trials; j++) {
		Random_Set_Seed(j); // Test with different seeds
		start = OS_Time();
		
		for (int i = 0; i < samples; i++) {
			rand = Random_Next_Range(0, 10);
			sum += rand;
		}
		
		end = OS_Time();
		time += OS_TimeDifference(start, end);
	}
	// Calculate the average in the watch window with (float) sum / (samples * trials)
	// Expected value = (min + max - 1) / 2 = 4.5
}

int main() {
	OS_Init(); // initialize, disable interrupts
	OS_AddThread(&ThreadFunc, 128, 3); // add thread

	OS_Launch(TIME_2MS); // doesn't return, interrupts enabled in here
	return 0;
}

#endif
