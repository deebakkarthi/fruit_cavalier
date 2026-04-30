// sound.h
// Plays sound effects
// Team Epsilon 4/29/2026

#ifndef _SOUND_H_
#define _SOUND_H_

#include <stdint.h>

/*
 * Initialize the pulse width modulator (PWM)
 * See datasheet p. 1239
 */
void Sound_Init(void);

/*
 * Set the buzzer pitch
 */
void Sound_Set_Pitch(uint32_t pitch);

/*
 * Set whether the buzzer should play sound
 */
void Sound_Set_Enabled(int enabled);

#endif
