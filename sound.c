// sound.c
// Plays sound effects
// Team Epsilon 4/29/2026

#include <float.h>
#include <stdbool.h>
#include <stdint.h>

#include "config.h"
#include "game.h"
#include "os.h"
#include "PLL.h"
#include "sound.h"
#include "tm4c123gh6pm.h"
#include "tone_pitch.h"

Sema4Type buzzerFree;

// Sound Effects

static const uint32_t pitches1[] = {
	NOTE_NONE, NOTE_C5, NOTE_NONE, NOTE_C5, NOTE_NONE, NOTE_G5, NOTE_NONE
};
static const uint32_t durations1[] = {
	150, 50, 50, 50, 50, 100, 150
};

static const soundEffect goodSoundEffect = {
	.num_notes = 7,
	.pitches = (uint32_t *)pitches1,
	.durations = (uint32_t *)durations1,
};

static const uint32_t pitches2[] = {
	NOTE_NONE, NOTE_C5, NOTE_NONE, NOTE_C5, NOTE_NONE, NOTE_G5, NOTE_NONE
};
static const uint32_t durations2[] = {
	150, 50, 50, 50, 50, 100, 150
};

static const soundEffect badSoundEffect = {
	.num_notes = 7,
	.pitches = (uint32_t *)pitches2,
	.durations = (uint32_t *)durations2,
};

static const uint32_t pitches3[] = {
	NOTE_NONE, NOTE_FS5, NOTE_NONE, NOTE_C5, NOTE_NONE, NOTE_A4, NOTE_NONE
};
static const uint32_t durations3[] = {
	150, 150, 50, 150, 50, 200, 150
};

static const soundEffect loseSoundEffect = {
	.num_notes = 7,
	.pitches = (uint32_t *)pitches3,
	.durations = (uint32_t *)durations3,
};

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
	
	Sound_Set_Enabled(0);
	OS_InitSemaphore(&buzzerFree, 1);
}

void Sound_Set_Pitch(uint32_t pitch)
{
	int mute = pitch == 0;
	Sound_Set_Enabled(!mute);
	if (mute)
	{
		return;
	}

	// PWM_CLK is SystemClock
	uint32_t load = (20000000 / pitch) - 1;

	if (load > 65535) load = 65535; // Cap at 16-bit max

	PWM1_3_LOAD_R = load;
	PWM1_3_CMPA_R = load / 2;  // Maintain 50% duty cycle for best sound
	PWM1_3_CTL_R |= 0x01;      // Ensure generator is enabled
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

void Sound_Play_Effect(soundEffect *effect) {
	Sound_Play_Notes(effect->num_notes, effect->pitches, effect->durations);
}

int melody[] = {
	NOTE_NONE,
  NOTE_GS4, NOTE_G4, NOTE_GS4, NOTE_B3, NOTE_GS4, NOTE_GS4, NOTE_FS4, NOTE_E4, NOTE_FS4, NOTE_DS4, 
  NOTE_A4, NOTE_GS4, NOTE_A4, NOTE_FS4, NOTE_A4, NOTE_A4, NOTE_GS4, NOTE_FS4, NOTE_GS4, NOTE_E4, NOTE_B3, 
  NOTE_GS4, NOTE_G4, NOTE_GS4, NOTE_E4, NOTE_GS4, NOTE_GS4, NOTE_FS4, NOTE_E4, NOTE_FS4, NOTE_DS4, 
  NOTE_A4, NOTE_GS4, NOTE_A4, NOTE_FS4, NOTE_B3, NOTE_B3, NOTE_CS4, NOTE_DS4, NOTE_E4, NOTE_GS4, 
  NOTE_E4, NOTE_GS4, NOTE_B4, NOTE_E5, NOTE_GS4, NOTE_B4, NOTE_E5, NOTE_GS5, NOTE_B4, NOTE_E5, NOTE_GS5, NOTE_B5, NOTE_GS5, 
  NOTE_B5, NOTE_GS5, NOTE_E5, NOTE_B4, NOTE_GS5, NOTE_E5, NOTE_B4, NOTE_GS4, NOTE_GS5, NOTE_E5, NOTE_B4, NOTE_FS4, NOTE_B4, 
  NOTE_FS4, NOTE_B4, NOTE_DS5, NOTE_FS5, NOTE_B4, NOTE_DS5, NOTE_FS5, NOTE_B5, NOTE_B4, NOTE_DS5, NOTE_FS5, NOTE_B5, NOTE_DS6, 
  NOTE_DS6, NOTE_CS6, NOTE_B5, NOTE_A5, NOTE_DS6, NOTE_CS6, NOTE_B5, NOTE_A5, NOTE_CS6, NOTE_B5, NOTE_A5, NOTE_FS5, NOTE_E5, 
  NOTE_E4, NOTE_GS4, NOTE_B4, NOTE_E5, NOTE_GS4, NOTE_B4, NOTE_E5, NOTE_GS5, NOTE_B4, NOTE_E5, NOTE_GS5, NOTE_B5, NOTE_GS5, 
  NOTE_B5, NOTE_GS5, NOTE_E5, NOTE_B4, NOTE_GS5, NOTE_E5, NOTE_B4, NOTE_GS4, NOTE_E5, NOTE_B4, NOTE_GS4, NOTE_E5, NOTE_B4, 
  NOTE_FS4, NOTE_B4, NOTE_DS5, NOTE_FS5, NOTE_B4, NOTE_DS5, NOTE_FS5, NOTE_A5, NOTE_B4, NOTE_DS5, NOTE_FS5, NOTE_A5, NOTE_DS6, 
  NOTE_DS6, NOTE_CS6, NOTE_B5, NOTE_A5, NOTE_CS6, NOTE_B5, NOTE_A5, NOTE_GS5, NOTE_FS5, NOTE_GS5, NOTE_FS5, NOTE_DS5, NOTE_E5
};

int noteDurations[] = {
	500,
  500, 250, 500, 500, 250, 250, 250, 250, 500, 750, 
  500, 250, 500, 500, 250, 250, 250, 250, 
  500, 500, 250, 500, 250, 500, 500, 250, 250, 250, 250, 500, 750, 
  500, 250, 500, 500, 250, 250, 250, 250, 500, 500, 
  125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 500, 
  125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 500, 
  125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 500, 
  125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 500, 
  125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 500, 
  125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 500, 
  125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 500, 
  125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 125, 1000
};

float duration = 0;
int note_index = 0;
int oscillaiton_period = 60;

void fthread_play_good_sound(void)
{
	OS_bWait(&buzzerFree);
	Sound_Play_Effect((soundEffect *)&goodSoundEffect);
	OS_bSignal(&buzzerFree);
	OS_Kill();
}

void fthread_play_bad_sound(void)
{
	OS_bWait(&buzzerFree);
	Sound_Play_Effect((soundEffect *)&badSoundEffect);
	OS_bSignal(&buzzerFree);
	OS_Kill();
}

void fthread_play_lose_sound(void)
{
	OS_bWait(&buzzerFree);
	Sound_Play_Effect((soundEffect *)&loseSoundEffect);
	OS_bSignal(&buzzerFree);
	OS_Kill();
}

void Sound_SW1Push(void)
{
	if (OS_MsTime() > 20) { // debounce
		OS_AddThread(&fthread_play_good_sound, 128, 1);
		OS_ClearMsTime(); // at least 20ms between touches
	}
}

void Sound_SW2Push(void)
{
	if (OS_MsTime() > 20) { // debounce
		OS_AddThread(&fthread_play_bad_sound, 128, 1);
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

void fthread_play_background_song(void)
{
	do 
	{
			uint32_t noteStartTime = OS_MsTime();
			uint32_t lastOscillateTime = noteStartTime;
			uint32_t duration = noteDurations[note_index];
			int oscillation_state = 0;

			// Set initial pitch
			Sound_Set_Pitch(melody[note_index]);
			Sound_Set_Enabled(1);

			while ((OS_MsTime() - noteStartTime) < duration)
			{
					uint32_t currTime = OS_MsTime();
					
					if ((currTime - lastOscillateTime) >= oscillation_period)
					{
							OS_bWait(&buzzerFree);
							oscillation_state ^= 0x01; 
							Sound_Set_Pitch(melody[note_index] * (oscillation_state + 1));
							
							lastOscillateTime = currTime;
							OS_bSignal(&buzzerFree);
					}
					//OS_Sleep(1);
					OS_Suspend();
			}

			note_index = (note_index + 1) % 146; // Move to next note after duration expires
			Sound_Set_Enabled(0); // Turn off sound after melody finishes
	} while(running);
	
	note_index = 0;
	OS_Kill();
}

#if WHICH_MAIN == soundMain

int main(void)
{
	OS_Init(); // initialize to 80 MHz
	Sound_Init();
	Sound_Set_Pitch(melody[0]); // Load generator pitch
	
	OS_AddThread(&ThreadFunc, 128, 3); // add thread

	//OS_AddThread(&fthread_play_good_sound, 128, 1); // main thread
	//OS_AddThread(&fthread_play_bad_sound, 128, 1); // main thread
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
