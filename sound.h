// sound.h
// Plays sound effects
// Team Epsilon 4/29/2026


#include <stdint.h>
#include "tone_pitch.h"

#define oscillation_period  60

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

/*
 * Play a sequence of notes with give size, pitches, and durations.
 * Note: durations are in ms
 */
void Sound_Play_Notes(int num, uint32_t *pitches, uint32_t *durations);

/*
 * Plays the Good Notes
 */
void PlayGoodSound(void);

/*
 * Play a sequence of notes for the Background Song
 * Note: durations are in ms
 */
void BackgroundSong(void);

