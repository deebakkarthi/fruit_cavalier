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

static int foo;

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

void PWM1Generator3_Handler(void)
{
	foo++;
}

int playSound = 0;
int duration = 500;

void ThreadFunc(void)
{
	uint32_t lastTime, currTime, timeDiff;
	
	while (1)
	{
		lastTime = OS_MsTime();
		do
		{
			// Toggle sound every 500 ms
			currTime = OS_MsTime();
			timeDiff = currTime - lastTime;
		} while (timeDiff < duration);
		
		playSound = !playSound;
		Sound_Set_Enabled(playSound);
	}
}

#if WHICH_MAIN == soundMain
int main(void)
{
	OS_Init(); // initialize to 80 MHz
	Sound_Init();
	Sound_Set_Pitch(NOTE_C5); // Load generator pitch
	Sound_Set_Enabled(playSound); // Enable PWM generator
	
	OS_AddThread(&ThreadFunc, 128, 3); // add thread
	OS_Launch(TIME_2MS); // doesn't return
	return 0;
}
#endif
