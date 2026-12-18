#pragma once

#include <array>
#include <cstdint>
#include <string>

// The whole machine state. Members are public on purpose: the tests and the
// frontend need to look at registers and the display directly.
struct Chip8 {
    static constexpr int DISPLAY_WIDTH{64};
    static constexpr int DISPLAY_HEIGHT{32};

    std::array<uint8_t, 4096> memory{};
    std::array<uint8_t, 16> registers{};

    uint16_t indexRegister{};
    uint16_t PC{0x200}; //programCounter
    std::array<uint16_t, 16> stack{};
    uint8_t stackPointer{};

    std::array<uint8_t, DISPLAY_WIDTH * DISPLAY_HEIGHT> display{};

    void loadRom(const std::string& path);
    void step(); // fetch, decode and execute one instruction
};
