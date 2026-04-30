// sound.c
// Plays sound effects
// Team Epsilon 4/29/2026

#include <stdint.h>
#include <float.h>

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
	if (pitch == 0) {
        PWM1_3_CTL_R &= ~0x01; // Disable generator (Silence)
        return;
    }
    
    // PWM_CLK is SystemClock / 4. Let's assume 80MHz / 4 = 20MHz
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

void PWM1Generator3_Handler(void)
{
	foo++;
}

int melody[] = {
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

int playSound = 1;
float duration = 0;
int note_index = 0;
int curr_pitch = 10;
int oscillation_period = 60;

void ThreadFunc(void)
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
							oscillation_state ^= 0x01; 
							Sound_Set_Pitch(melody[note_index] * (oscillation_state + 1));
							
							lastOscillateTime = currTime;
					}
					//OS_Sleep(1);
					//OS_Suspend();
			}

			note_index = (note_index + 1)%145; // Move to next note after duration expires
			Sound_Set_Enabled(0); // Turn off sound after melody finishes
	} while(1);
}

#if WHICH_MAIN == soundMain
int main(void)
{
	OS_Init(); // initialize to 80 MHz
	Sound_Init();
	Sound_Set_Pitch(melody[0]); // Load generator pitch
	
	OS_AddThread(&ThreadFunc, 128, 3); // add thread
	OS_Launch(TIME_2MS); // doesn't return
	return 0;
}
#endif