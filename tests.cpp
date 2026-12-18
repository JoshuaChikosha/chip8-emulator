#include "chip8.hpp"

#include <cstddef>
#include <initializer_list>
#include <iostream>
#include <stdexcept>

static int failures = 0;

// Not assert(): that is compiled out in release builds and stops at the first failure.
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::cerr << __func__ << ", line " << __LINE__ << ": " << #condition << '\n'; \
            ++failures; \
        } \
    } while (false)

// Put instructions at 0x200, the way a ROM would be loaded.
static Chip8 withProgram(std::initializer_list<uint16_t> program){
    Chip8 chip8;
    std::size_t address = chip8.PC;
    for (uint16_t instruction : program){
        chip8.memory[address++] = instruction >> 8;
        chip8.memory[address++] = instruction & 0xFF;
    }
    return chip8;
}

// Run one 8xyN instruction on V1 and V2, then check V1 and VF.
static void checkMath(uint16_t instruction, int v1, int v2, int expected, int flag){
    Chip8 chip8 = withProgram({instruction});
    chip8.registers[1] = v1;
    chip8.registers[2] = v2;
    chip8.step();
    CHECK(chip8.registers[1] == expected);
    CHECK(chip8.registers[0xF] == flag);
}

static void testMathFlags(){
    checkMath(0x8124, 200, 55, 255, 0);
    checkMath(0x8124, 200, 56, 0, 1);
    checkMath(0x8125, 10, 8, 2, 1);
    checkMath(0x8125, 8, 10, 254, 0);
    checkMath(0x8125, 8, 8, 0, 1); // equal means no borrow
    checkMath(0x8127, 8, 10, 2, 1);
    checkMath(0x8127, 10, 8, 254, 0);
    checkMath(0x8127, 8, 8, 0, 1);
    checkMath(0x8116, 5, 0, 2, 1);
    checkMath(0x811E, 0x81, 0, 2, 1);
}

static void testFlagWinsWhenXIsVF(){
    Chip8 right = withProgram({0x8FF6});
    right.registers[0xF] = 3;
    right.step();
    CHECK(right.registers[0xF] == 1);

    Chip8 left = withProgram({0x8FFE});
    left.registers[0xF] = 0x81;
    left.step();
    CHECK(left.registers[0xF] == 1);
}

static void testCallAndReturn(){
    Chip8 chip8 = withProgram({0x2204, 0x0000, 0x00EE});
    chip8.step();
    CHECK(chip8.PC == 0x204);
    CHECK(chip8.stackPointer == 1);
    chip8.step();
    CHECK(chip8.PC == 0x202);
    CHECK(chip8.stackPointer == 0);
}

static void testDrawCollision(){
    Chip8 chip8 = withProgram({0xD121, 0xD121});
    chip8.indexRegister = 0x300;
    chip8.memory[0x300] = 0x80;
    chip8.step();
    CHECK(chip8.display[0] == 1);
    CHECK(chip8.registers[0xF] == 0);
    chip8.step(); // drawing it again erases it
    CHECK(chip8.display[0] == 0);
    CHECK(chip8.registers[0xF] == 1);
}

static void testAddToIndex(){ // Fx1E
    Chip8 chip8 = withProgram({0xF11E});
    chip8.indexRegister = 0x300;
    chip8.registers[1] = 0x25;
    chip8.registers[0xF] = 7;
    chip8.step();
    CHECK(chip8.indexRegister == 0x325);
    CHECK(chip8.registers[0xF] == 7); // VF is left alone
}

static void testUnknownFThrows(){
    Chip8 chip8 = withProgram({0xF1FF});
    bool threw = false;
    try {
        chip8.step();
    } catch (const std::invalid_argument&){
        threw = true;
    }
    CHECK(threw);
}

int main(){
    testMathFlags();
    testFlagWinsWhenXIsVF();
    testCallAndReturn();
    testDrawCollision();
    testAddToIndex();
    testUnknownFThrows();

    if (failures > 0){
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "All tests passed\n";
    return 0;
}
