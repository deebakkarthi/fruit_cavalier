// config.h
// Determines runtime configuration
// Add your own if you have multiple main files
// Team Epsilon 4/20/2026

#ifndef _CONFIG_H_
#define _CONFIG_H_

#define gameMain 0 // Main.c
#define randMain 1 // rand.c
#define soundMain 2 // sound.c

/*
 * Which main method to use
 */
#define WHICH_MAIN soundMain

/*
 * Whether to print out debug information
 */
#define DEBUG

#define JOYSTICK_SENSITIVITY 10
#endif
