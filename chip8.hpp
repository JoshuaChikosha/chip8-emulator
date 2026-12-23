#pragma once

#include <array>
#include <cstdint>
#include <random>
#include <string>

//public so main and the tests can read the registers and display
struct Chip8 {
    static constexpr int DISPLAY_WIDTH{64};
    static constexpr int DISPLAY_HEIGHT{32};
    static constexpr uint16_t FONT_START{0x50}; //digit sprites live here, below the ROM at 0x200

    std::array<uint8_t, 4096> memory{};
    std::array<uint8_t, 16> registers{};

    uint16_t indexRegister{};
    uint16_t PC{0x200}; //programCounter
    std::array<uint16_t, 16> stack{};
    uint8_t stackPointer{};

    //step() doesn't count these down, tickTimers() does
    uint8_t delayTimer{};
    uint8_t soundTimer{};

    std::array<bool, 16> keys{}; //true while that key is held down
    bool drewThisFrame{}; //only one sprite can be drawn per frame, tickTimers() resets it
    int waitingKey{-1}; //key Fx0A saw go down, -1 if none yet

    std::mt19937 rng{std::random_device{}()}; //random numbers for Cxkk

    std::array<uint8_t, DISPLAY_WIDTH * DISPLAY_HEIGHT> display{};

    Chip8(); //puts the font in memory
    void loadRom(const std::string& path);
    void step(); //runs one instruction
    void tickTimers(); //main loop calls this 60 times a second
};
