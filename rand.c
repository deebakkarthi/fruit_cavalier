// rand.c
// Provides pseudorandom number generation functions
// Note that algorithms must be 32-bit and not use any floats
// Team Epsilon 4/21/2026

#include <stdint.h>

#include "config.h"
#include "game.h"
#include "os.h"
#include "rand.h"

// Macros

/*
 * The linear congruential generator (LGC) algorithm
 * Source: https://en.wikipedia.org/wiki/Linear_congruential_generator
 */
#define lcgAlg 0

/*
 * The xorshift linear-feedback shift register (LFSR) algorithm
 * Source: https://en.wikipedia.org/wiki/Xorshift
 */
#define xorshiftAlg 1

/*
 * Which RNG algorithm to use (xorshift is faster and more accurate)
 */
#define WHICH_ALG xorshiftAlg

// Whether to use rejection sampling to debias generators (slower)
// Only needed if bounded range is large compared to raw sample space
//#define rejection

// Variables and Constants
static uint32_t state = 1;

#if WHICH_ALG == xorshiftAlg
#define xorInc 362437
//#define xorwow  // Use the xorwow extension (slower)

#ifdef xorwow
static uint32_t counter = xorInc;
#endif

#else
#define lcgMod (2 << 30) - 1 // 2^31 - 1
#define lcgMult 8271
#define lcgInc 0
#endif

// Functions

void Random_Set_Seed(uint32_t seed)
{
	// We probably don't need to protect this function since it is only called on (re)start
	// However it could be possible that a cube thread races with the restart thread
	long sr = StartCritical();
#if WHICH_ALG == xorshiftAlg
	if (seed == 0) {
		// Note that xorshift state must never be zero
		seed = 0xdeadbeef;
	}
#endif
	state = seed;
	EndCritical(sr);
}

uint32_t Random_Next()
{
	uint32_t next;
	// Must be thread safe since multiple cubes may modify state
	long sr = StartCritical();
#if WHICH_ALG == xorshiftAlg
	next = state;
	next ^= next << 13;
	next ^= next >> 17;
	next ^= next << 5;
#ifdef xorwow
	next += counter; // Xorwow: Add a non-linear scrambler
	counter += xorInc;
#endif
#else // Default LCG
	next = ((lcgMult * state) + lcgInc) % lcgMod;
#endif
	state = next;
	EndCritical(sr);
	return next;
}

// Note that we prefer an unbiased (uniform) and quick (few or no divisions) bounding method
// Source: https://pcg-random.org/posts/bounded-rands.html
int32_t Random_Next_Range(int32_t min, int32_t max)
{
	uint32_t next;
	uint32_t range = max - min;
#ifdef rejection
	uint32_t remainder;
	// Method 2 Modulus + Rejection Sampling (unbiased)
	do {
		next = Random_Next();
		remainder = next % range;
	} while (next - remainder > (uint32_t)(-range));
	return remainder + min;
#else
	// Method 1: Modulus (biased)
	next = (int32_t)(Random_Next() % range);
	return next + min;
#endif
}

void Random_Position(int32_t *pos)
{
	pos[0] = Random_Next_Range(0, GRID_COLS);
	pos[1] = Random_Next_Range(0, GRID_ROWS);
}

int32_t Random_Direction(void)
{
	return Random_Next_Range(0, NUM_DIRECTIONS);
}

#if WHICH_ALG == lcgAlg
#endif

// Test Functions
#if WHICH_MAIN == randMain
uint32_t sum, rand, time;
int samples = 100000;
int trials = 10;

void ThreadFunc()
{
	uint32_t start, end;
	for (int j = 0; j < trials; j++) {
		Random_Set_Seed(OS_Time() + j); // Test with different seeds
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

int main()
{
	OS_Init(); // initialize, disable interrupts
	OS_AddThread(&ThreadFunc, 128, 3); // add thread

	OS_Launch(TIME_2MS); // doesn't return, interrupts enabled in here
	return 0;
}

#endif
