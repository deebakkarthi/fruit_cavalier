#include "tm4c123gh6pm.h"
#include "PLL.h"
#include "os.h"
#include "tone_pitch.h"

void initialize_buzzer(void){
	PLL_Init(Bus80MHz);
	SYSCTL_RCGCPWM_R |= SYSCTL_RCGCPWM_R1;	// enable PWM reg;
	while ((SYSCTL_RCGCGPIO_R & SYSCTL_RCGCPWM_R1) == 0) {
	}
	SYSCTL_RCPCGPIO_R |= SYSCTL_RCGCGPIO_R5;
	GPIO_PORTF_AFSEL_R |= 0x04;		//set bit 2
	GPIO_PORTF_PCTL_R |= 0x500;
	GPIO_PORTF_DEN_R |= 0x04;  //set but 2;
	SYSCTL_RCC_R |= SYSCTL_RCC_USEPWMDIV;
	SYSCTL_RCC_R |= SYSCTL_RCC_PWMDIV_2; //divisior ??
	PWM1_3_CTL_R |= 0x0;
	(PWM_0_GENA_ACTLOAD_ONE | PWM_0_GENA_ACTCMPAD_ZERO); //High on load, low on compare a down
	PWM1_3_LOAD_R |= (40000000/NOTE_C4)-1; // Load sample note
	PWM1_3_CMPA_R |= 25000 - 1			// Set duty cycle of 50%
	PWM1_3_CTL_R |= PWM_1_CTL_ENABLE;
	PWM1_ENABLE_R |= PWM_1_ENABLE_PWM6EN;
}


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
	PLL_Init(Bus80MHz);
	SYSCTL_RCGCPWM_R |= SYSCTL_RCGCPWM_R1;	// enable PWM reg;
	while ((SYSCTL_RCGCGPIO_R & SYSCTL_RCGCPWM_R1) == 0) {
	}
	SYSCTL_RCPCGPIO_R |= SYSCTL_RCGCGPIO_R5;
	GPIO_PORTF_AFSEL_R |= 0x04;		//set bit 2
	GPIO_PORTF_PCTL_R &= ~0x00000F00; // Clear PCTL for PF2
	GPIO_PORTF_PCTL_R |= 0x500;
	GPIO_PORTF_DEN_R |= 0x04;  //set but 2;
	SYSCTL_RCC_R &= ~SYSCTL_RCC_PWMDIV_M; //Clear divisor bits;
	SYSCTL_RCC_R |= SYSCTL_RCC_USEPWMDIV;
	SYSCTL_RCC_R |= SYSCTL_RCC_PWMDIV_2; //divisior ??
	PWM1_3_CTL_R |= 0x0;
	(PWM_0_GENA_ACTLOAD_ONE | PWM_0_GENA_ACTCMPAD_ZERO); //High on load, low on compare a down
	PWM1_3_LOAD_R |= (40000000/NOTE_C4)-1; // Load sample note
	PWM1_3_CMPA_R |= 25000 - 1			// Set duty cycle of 50%
	PWM1_3_CTL_R |= PWM_1_CTL_ENABLE;
	PWM1_ENABLE_R |= PWM_1_ENABLE_PWM6EN;
}

int main(void)
{
	// TODO pll_init();
	Sound_Init();
	// TODO play sound in loop
	return 0;
}