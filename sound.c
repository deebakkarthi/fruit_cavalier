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

Sema4Type buzzerFree;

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
	
	OS_InitSemaphore(&buzzerFree, 1);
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

void Sound_Play_Notes(int num, uint32_t *pitches, uint32_t *durations)
{
	uint32_t lastTime, currTime, timeDiff;
	uint32_t currNote, currDuration;
	
	for (int i = 0; i < num; i++)
	{
		// Play new pitch every duration
		lastTime = OS_Time();
		currNote = pitches[i];
		currDuration = durations[i] * 80000;
		// Divide 12.5 ns cycles by 12.5e-6 to get ms
		
		if (currNote != NOTE_NONE)
		{
			Sound_Set_Enabled(1); // Play
			Sound_Set_Pitch(currNote);
		}
		else
		{
			Sound_Set_Enabled(0); // Don't play
		}
		do
		{
			currTime = OS_Time();
			timeDiff = OS_TimeDifference(lastTime, currTime);
		} while (timeDiff < currDuration);
	}
	
	// Turn off sound when done
	Sound_Set_Enabled(0);
}

#if WHICH_MAIN == soundMain

//static Sema4Type playSound1, playSound2;

void PlayGoodSound(void)
{
	static int num_notes = 5;
	static uint32_t pitches[] = {NOTE_C5, NOTE_NONE, NOTE_C5, NOTE_NONE, NOTE_G5};
	static uint32_t durations[] = {50, 50, 50, 50, 100, 50};
	
  //while (1)
	//{
		// Wait until sound should play
		//OS_bWait(&playSound1);
		OS_bWait(&buzzerFree);
		Sound_Play_Notes(num_notes, pitches, durations);
		OS_bSignal(&buzzerFree);
	//}
	OS_Kill();
}

void PlayBadSound(void)
{
	static int num_notes = 5;
	static uint32_t pitches[] = {NOTE_C5, NOTE_NONE, NOTE_B4, NOTE_NONE, NOTE_A4};
	static uint32_t durations[] = {50, 50, 50, 50, 100, 50};
	
	//while (1)
	//{
		//OS_bWait(&playSound2);
		OS_bWait(&buzzerFree);
		Sound_Play_Notes(num_notes, pitches, durations);
		OS_bSignal(&buzzerFree);
	//}
	OS_Kill();
}

void Sound_SW1Push(void)
{
	if (OS_MsTime() > 20) { // debounce
		OS_AddThread(&PlayGoodSound, 128, 1);
		// Signal should play sound
		//OS_bSignal(&playSound1);
		OS_ClearMsTime(); // at least 20ms between touches
	}
}

void Sound_SW2Push(void)
{
	if (OS_MsTime() > 20) { // debounce
		OS_AddThread(&PlayBadSound, 128, 1);
		//OS_bSignal(&playSound2);
		OS_ClearMsTime(); // at least 20ms between touches
	}
}

void Dummy(void)
{
	int a = 0;
	int b = 1;
	
	while (1)
	{
		a += 1;
		b *= a;
		OS_Suspend();
	}
}

int main(void)
{
	OS_Init(); // initialize to 80 MHz
	Sound_Init();
	
	//OS_InitSemaphore(&playSound1, 0);
	//OS_InitSemaphore(&playSound2, 0);
	
	OS_AddThread(&PlayGoodSound, 128, 1); // main thread
	OS_AddThread(&PlayBadSound, 128, 1); // main thread
	OS_AddThread(&Dummy, 128, 3); // dummy foreground thread
	
	// Playing sound with buttons
	// Seems to have a lot of issues
	// Works fine when debugging breakpoints
	// Sound may get stuck in middle
	// or may not get played at all
	// Multiple threads being added
	// or old threads not dying
	// due to GPIO_PortD_Handler and DebouncePD6/DebouncePD7
	//OS_AddSW1Task(&Sound_SW1Push, 2); // button listener
	//OS_AddSW2Task(&Sound_SW2Push, 2); // button listener
	OS_Launch(TIME_2MS); // doesn't return
	return 0;
}
#endif
