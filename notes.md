First Problem runnign into right now is that CHIP-8 Instructions are 16 bits long. 
UPDATE: Honestly wasn't bad reminded me of intro to Computing class going over instructions. Literally all I had to do was shift the Memory of the first memory address over 8 bits to the left and then or it with the second half.

Something to take note of is that when uint8_t characters are printed out to cout they come out as ASCII characters so if you want them to actually print out as nubmers then cast them to int: static_cast<int>()

In c++ int promotion happens before any operations by the way. For example: if we are adding uint8_t integers then first it will be promoted to a 32 bit int and then the operations will happen. After that then the 24 leading bits are just cut off. 

for file io #include <fstresm>

## Timers and frame timing

The delay and sound timers have to drop by 1, 60 times a second, no matter how fast the CPU runs. So there are two speeds:
- step() runs 10 times per frame (about 600 instructions a second)
- tickTimers() runs once per frame (60 times a second)

That's why the countdown isn't inside step(). If it was, the timers would run 10x too fast.

The timers are uint8_t so 0 - 1 wraps around to 255. That's what the if (timer > 0) check is for.

Waiting between frames: first version was SDL_Delay(16), which sleeps 16 ms from now. But the work in the frame (instructions + drawing) also takes time, so every frame was 16 ms + the work, and it kept adding up.
Changed it to sleep_until(nextFrame), which sleeps until a set time. If the work takes longer, the sleep is just shorter.

Measured with a ROM that waits on the delay timer for 180 ticks (should be 3 seconds):
- SDL_Delay(16): 3.51 s
- sleep_until: 2.99 s

Using steady_clock because it never goes backwards, even if the computer's time gets changed.

## Quirks

CHIP-8 interpreters disagree on some details. This one matches the original machine (COSMAC VIP):
- 8xy1, 8xy2, 8xy3 also set VF to 0
- 8xy6, 8xyE shift Vy and store it in Vx
- BNNN adds V0
- Fx55, Fx65 leave I at I + x + 1
- Dxyn waits for the next frame, so at most 60 sprites a second
- Dxyn cuts sprites off at the screen edge, only the start position wraps

Some later games expect the SUPER-CHIP versions instead. Checked with 5-quirks.ch8 from the Timendus test suite.
