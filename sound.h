// sound.h
// Plays sound effects
// Team Epsilon 4/29/2026

#ifndef _SOUND_H_
#define _SOUND_H_

#include <stdint.h>
#include "tone_pitch.h"

#define oscillation_period  60

// Sound Effects

/*
 * A sound effect containing notes of varying pitch and duration
 */
typedef struct {
	uint32_t num_notes;
	uint32_t *pitches;
	uint32_t *durations;
} soundEffect;

// Sound Functions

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
 * Play a sequence of notes with given size, pitches, and durations.
 * Note: durations are in ms
 */
void Sound_Play_Notes(int num, uint32_t *pitches, uint32_t *durations);

/*
 * Play a sequence of notes with give size, pitches, and durations.
 * Note: durations are in ms
 */
void Sound_Play_Effect(soundEffect *effect);

/*
 * Play a sound effect when the player gains score.
 */
void fthread_play_good_sound(void);

/*
 * Play a sound effect when the player loses life.
 */
void fthread_play_bad_sound(void);

/*
 * Play a sound effect when the player loses the game.
 */
void fthread_play_lose_sound(void);

/*
 * Play the background song in a loop.
 */
void fthread_play_background_song(void);
	
#endif
