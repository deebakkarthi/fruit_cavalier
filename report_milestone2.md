# Milestone 2 Report

Team: Epsilon
Date: Fri 4/24/25

## Team Members
- Kenny Duong (tna5vw)
- Isaias Guillen (gvg9ca)
- Deebakkarthi Chinnasame Rani (brg8ve)
- Eric Weng (qgt7zm)

### Progress
1. Joystick, crosshair: WIP
2. Score, life, UI: WIP
3. RNG: Done
4. Cubes, collision, restart: WIP

### Task Division
1. Joystick, crosshair: Deebak
2. Score, life, UI: Kenny
3. RNG: Done
4. Cubes, collision, restart: Isaias & Eric
5. Sound: Isaias & Kenny
6. Deadlock prevention: Deebak & Eric
7. Bonus: All members (first come, first serve)
8. Video: All members
9. Slides: All members
10. Report: All members

### Timeline
1. Finish Task 1: Sun 4/26
2. Finish Task 2: Sun 4/26
3. Finish Task 4: Sun 4/26
4. Task 5: Tue 4/28
5. Task 6: Tue 4/28
6. Bonus: Wed 4/29
7. Record video demo: Thur 4/30
8. Create presentation slides: Thur 4/30 
9. Write final report: Sat 5/2

### Meeting Notes
- Screen dimensions are not divisible by 6
- How large do we want playable area to be? (see [grid diagram](grid.png))
- Keep all of crosshair inside playable area to avoid overlapping with UI panel
- Scheduling: Give priority to player input, then UI, possibly use aging
- Need to decide whether we want signed or unsigned random values
- Make sure to announce pushes and merges so group members don't fork stale code

### Bonus Ideas
- Click on blocks to break them
- Hitting special 1-up blocks add life
- Multiplier block that increases score gain
- Increase streak if player hits blocks quickly
- Immortal snail block that chases crosshair
- Track player high score across restarts
