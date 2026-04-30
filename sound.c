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
	PWM1_3_LOAD_R = (20000000 / pitch) - 1;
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

int num_notes = 5;
uint32_t notes[] = {NOTE_C5, NOTE_NONE, NOTE_C5, NOTE_NONE, NOTE_G5};
uint32_t durations[] = {100, 50, 100, 50, 150};

void PlayNotes(void)
{
	uint32_t lastTime, currTime, timeDiff;
	uint32_t currNote, currDuration;
	
	for (int i = 0; i < num_notes; i++)
	{
		// Play new pitch every duration
		lastTime = OS_MsTime();
		currNote = notes[i];
		currDuration = durations[i];
		
		if (currNote != NOTE_NONE)
		{
			Sound_Set_Enabled(1); // Play
			Sound_Set_Pitch(notes[i]);
		}
		else
		{
			Sound_Set_Enabled(0); // Don't play
		}
		do
		{
			currTime = OS_MsTime();
			timeDiff = currTime - lastTime;
		} while (timeDiff < currDuration);
	}
	
	// Turn off sound when done
	Sound_Set_Enabled(0);
	OS_Kill();
}

void Sound_SW1Push(void)
{
	if (OS_MsTime() > 20) { // debounce
		if (OS_AddThread(&PlayNotes, 128, 1)) {
			OS_ClearMsTime();
		}
		OS_ClearMsTime(); // at least 20ms between touches
	}
}

void Dummy(void)
{
	while (1)
	{
		OS_Suspend();
	}
}

#if WHICH_MAIN == soundMain
int main(void)
{
	OS_Init(); // initialize to 80 MHz
	Sound_Init();
	
	OS_AddThread(&PlayNotes, 128, 2); // main thread
	//OS_AddThread(&Dummy, 128, 3); // dummy thread
	//OS_AddSW1Task(&Sound_SW1Push, 1); // button listener
	OS_Launch(TIME_2MS); // doesn't return
	return 0;
}
#endif
