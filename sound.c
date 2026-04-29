// sound.c
// Plays sound effects
// Team Epsilon 4/29/2026

#include <stdint.h>

#include "config.h"
#include "os.h"
#include "sound.h"
#include "tm4c123gh6pm.h"

/*
 * Initialize the pulse width modulator (PWM)
 * See datasheet p. 1239
 */
void Sound_Init(void)
{
	SYSCTL_RCGCPWM_R |= 0x02; // activate PWM1
}

#if WHICH_MAIN == soundMain
int main(void)
{
	// TODO pll_init();
	Sound_Init();
	// TODO play sound in loop
	return 0;
}
#endif