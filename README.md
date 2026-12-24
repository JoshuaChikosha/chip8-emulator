# CHIP-8 emulator

A CHIP-8 emulator in C++20, using SDL2 for the window, keyboard and sound.

CHIP-8 is a small virtual machine from the 1970s that people wrote simple games for. It has 4 KB of memory, 16 registers, a 64x32 black and white screen and a 16-key keypad. I'm an ECE student and I wanted to strengthen my C++ by building osmething low-level and also use some of the stuff I learned in ECE 306 and ECE 319k lol.

![Breakout running in the emulator](screenshot.png)

## Building

I build it on Ubuntu (through WSL):

```
sudo apt install g++ make libsdl2-dev
make
./chip8 path/to/game.ch8
```

`make test` runs the tests. They don't need SDL. Honestly used AI for the tests but I had it explain them to me so that they make sense.

ROMs aren't included. The game in the screenshot is `br8kout.ch8` from the [CHIP-8 Archive](https://github.com/JohnEarnest/chip8Archive).

## Controls

The original keypad is mapped to the left side of the keyboard:

```
CHIP-8        keyboard
1 2 3 C       1 2 3 4
4 5 6 D       Q W E R
7 8 9 E       A S D F
A 0 B F       Z X C V
```

For Breakout, A and D move the paddle.

## How it works

`chip8.cpp` is the machine itself: memory, registers, stack, timers and `step()`, which runs one instruction. I seperately used SDL for making things show up on screen. `main.cpp` has the window, keyboard and sound.

The main loop runs 60 times a second. Each time around it reads the keyboard, runs 10 instructions, updates the sound and timers, and draws the screen.

The timers have to count down at 60 Hz no matter how fast the CPU runs. My first version slept 16 ms after every frame, which ignored the time the frame itself took, so a 3 second timer took 3.51 seconds. Now it sleeps until the time the next frame is due, and the same timer takes 2.99.

## Things that tripped me up

The first thing I got stuck on was that instructions are 16 bits but memory is stored in bytes. You have to shift the first byte left by 8 and OR in the second.


## Accuracy

CHIP-8 interpreters don't all agree on what some instructions do. I followed the original one, for the COSMAC VIP. The details are in [notes.md](notes.md).

It passes these ROMs from the [Timendus test suite](https://github.com/Timendus/chip8-test-suite): `3-corax+`, `4-flags`, `5-quirks` (on the CHIP-8 setting) and `6-keypad`.

Some games written for later versions like SUPER-CHIP won't run properly.
