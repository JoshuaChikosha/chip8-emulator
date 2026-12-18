#pragma once

#include <array>
#include <cstdint>
#include <random>
#include <string>

//public so main and the tests can read the registers and display
struct Chip8 {
    static constexpr int DISPLAY_WIDTH{64};
    static constexpr int DISPLAY_HEIGHT{32};

    std::array<uint8_t, 4096> memory{};
    std::array<uint8_t, 16> registers{};

    uint16_t indexRegister{};
    uint16_t PC{0x200}; //programCounter
    std::array<uint16_t, 16> stack{};
    uint8_t stackPointer{};

    //step() doesn't count these down, main loop has to do it at 60 Hz
    uint8_t delayTimer{};
    uint8_t soundTimer{};

    std::mt19937 rng{std::random_device{}()}; //random numbers for Cxkk

    std::array<uint8_t, DISPLAY_WIDTH * DISPLAY_HEIGHT> display{};

    void loadRom(const std::string& path);
    void step(); //runs one instruction
};
