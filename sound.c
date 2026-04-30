// sound.c
// Plays sound effects
// Team Epsilon 4/29/2026

#include <stdint.h>

#include "config.h"
#include "os.h"
#include "PLL.h"
#include "sound.h"
#include "tm4c123gh6pm.h"
#include "tone_pitch.h"

void Sound_Init(void)
{
	SYSCTL_RCGCPWM_R |= 0x02;	// enable PWM Mod 1
	SYSCTL_RCGCGPIO_R |= 0x20; // enable port F
	while ((SYSCTL_RCGCGPIO_R & 0x20) == 0) {
	}
	SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R5;
	GPIO_PORTF_AFSEL_R |= 0x04;		// set bit 2 (configure alt func)
	GPIO_PORTF_PCTL_R |= 0x500; // configure GPIO port control
	GPIO_PORTF_DEN_R |= 0x04;  // set bit 2 (configure digital input)
	SYSCTL_RCC_R |= SYSCTL_RCC_USEPWMDIV; // use the PWM divisor
	SYSCTL_RCC_R &= ~SYSCTL_RCC_PWMDIV_M;
	SYSCTL_RCC_R |= SYSCTL_RCC_PWMDIV_4; // set divisior = 4
	PWM1_3_CTL_R |= 0x0;
	PWM1_3_GENA_R = (PWM_0_GENA_ACTLOAD_ONE | PWM_0_GENA_ACTCMPAD_ZERO); // High on load, low on compare a down
	PWM1_3_CMPA_R |= 25000 - 1;			// Set generator duty cycle (volume) of 50%
	PWM1_3_CTL_R &= ~PWM_1_CTL_ENABLE; // PWM generator enable
	PWM1_ENABLE_R |= PWM_ENABLE_PWM6EN; // PWM master enable
	SYSCTL_RCGCPWM_R |= 0x02; // activate PWM1
}

void Sound_Set_Pitch(uint32_t pitch)
{
	PWM1_3_LOAD_R |= (20000000 / pitch) - 1;
}

void Sound_Set_Enabled(int enabled)
{
	if (enabled)
	{
		PWM1_3_CTL_R |= PWM_1_CTL_ENABLE;
	}
	else
	{
		PWM1_3_CTL_R &= ~PWM_1_CTL_ENABLE;
	}
}

#if WHICH_MAIN == soundMain
int main(void)
{
	PLL_Init(Bus80MHz);
	Sound_Init();
	Sound_Set_Pitch(NOTE_C5); // Load generator pitch
	Sound_Set_Enabled(1); // Enable PWM generator
	return 0;
}
#endif
