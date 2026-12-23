#include "chip8.hpp"

#include <cstddef>
#include <initializer_list>
#include <iostream>
#include <stdexcept>

static int failures = 0;

//prints the line that failed and keeps going. assert() would stop at the first one
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::cerr << __func__ << ", line " << __LINE__ << ": " << #condition << '\n'; \
            ++failures; \
        } \
    } while (false)

//puts instructions at 0x200 like a ROM
static Chip8 withProgram(std::initializer_list<uint16_t> program){
    Chip8 chip8;
    std::size_t address = chip8.PC;
    for (uint16_t instruction : program){
        chip8.memory[address++] = instruction >> 8;
        chip8.memory[address++] = instruction & 0xFF;
    }
    return chip8;
}

//runs one 8xyN instruction with V1 and V2, then checks V1 and VF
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
    checkMath(0x8125, 8, 8, 0, 1); //equal means no borrow
    checkMath(0x8127, 8, 10, 2, 1);
    checkMath(0x8127, 10, 8, 254, 0);
    checkMath(0x8127, 8, 8, 0, 1);
    checkMath(0x8116, 5, 0, 2, 1);
    checkMath(0x811E, 0x81, 0, 2, 1);
    checkMath(0x8126, 0, 5, 2, 1); //shifts V2 and puts it in V1
    checkMath(0x812E, 0, 0x81, 2, 1);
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
    chip8.tickTimers(); //next frame, so it can draw again
    chip8.step(); //drawing it again erases it
    CHECK(chip8.display[0] == 0);
    CHECK(chip8.registers[0xF] == 1);
}

static void testAddToIndex(){ //Fx1E
    Chip8 chip8 = withProgram({0xF11E});
    chip8.indexRegister = 0x300;
    chip8.registers[1] = 0x25;
    chip8.registers[0xF] = 7;
    chip8.step();
    CHECK(chip8.indexRegister == 0x325);
    CHECK(chip8.registers[0xF] == 7); //VF shouldn't change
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

//runs one skip instruction and checks if it skipped
static void checkSkip(uint16_t instruction, int v1, int v2, bool skips){
    Chip8 chip8 = withProgram({instruction});
    chip8.registers[1] = v1;
    chip8.registers[2] = v2;
    chip8.step();
    CHECK(chip8.PC == (skips ? 0x204 : 0x202));
}

static void testSkips(){
    checkSkip(0x3142, 0x42, 0, true);
    checkSkip(0x3142, 0x41, 0, false);
    checkSkip(0x4142, 0x42, 0, false);
    checkSkip(0x4142, 0x41, 0, true);
    checkSkip(0x5120, 7, 7, true);
    checkSkip(0x5120, 7, 8, false);
    checkSkip(0x9120, 7, 7, false);
    checkSkip(0x9120, 7, 8, true);
}

static void testJumpWithOffset(){ //BNNN
    Chip8 chip8 = withProgram({0xB300});
    chip8.registers[0] = 0x10;
    chip8.registers[3] = 0x20; //SUPER-CHIP would use this one
    chip8.step();
    CHECK(chip8.PC == 0x310);
}

static void testRandom(){ //Cxkk
    bool sawDifferentValues = false;
    uint8_t seen = 0;
    Chip8 chip8 = withProgram({0xC10F});
    chip8.rng.seed(1); //same random numbers every run
    for (int i = 0; i < 100; i++){
        chip8.PC = 0x200;
        uint8_t previous = chip8.registers[1];
        chip8.step();
        CHECK((chip8.registers[1] & 0xF0) == 0); //kk should mask these off
        seen |= chip8.registers[1];
        if (i > 0 && chip8.registers[1] != previous){
            sawDifferentValues = true;
        }
    }
    CHECK(sawDifferentValues);
    CHECK(seen == 0x0F); //all 4 bits showed up at some point
}

static void testTimerOpcodes(){ //Fx15, Fx18, Fx07
    Chip8 chip8 = withProgram({0xF115, 0xF218, 0xF307});
    chip8.registers[1] = 60;
    chip8.registers[2] = 30;
    chip8.step();
    chip8.step();
    chip8.step();
    CHECK(chip8.delayTimer == 60); //step() shouldn't count down
    CHECK(chip8.soundTimer == 30);
    CHECK(chip8.registers[3] == 60);
}

static void checkDigits(int value, int hundreds, int tens, int ones){ //Fx33
    Chip8 chip8 = withProgram({0xF133});
    chip8.registers[1] = value;
    chip8.indexRegister = 0x300;
    chip8.step();
    CHECK(chip8.memory[0x300] == hundreds);
    CHECK(chip8.memory[0x301] == tens);
    CHECK(chip8.memory[0x302] == ones);
    CHECK(chip8.indexRegister == 0x300);
}

static void testDecimalDigits(){
    checkDigits(0, 0, 0, 0);
    checkDigits(7, 0, 0, 7);
    checkDigits(105, 1, 0, 5);
    checkDigits(255, 2, 5, 5);
}

static void testStoreRegisters(){ //Fx55
    Chip8 chip8 = withProgram({0xF255});
    chip8.indexRegister = 0x300;
    for (int i = 0; i < 16; i++){
        chip8.registers[i] = i + 1;
    }
    chip8.step();
    CHECK(chip8.memory[0x300] == 1);
    CHECK(chip8.memory[0x301] == 2);
    CHECK(chip8.memory[0x302] == 3); //V2 is included
    CHECK(chip8.memory[0x303] == 0); //V3 isn't
    CHECK(chip8.indexRegister == 0x303); //moved past the 3 bytes
}

static void testLoadRegisters(){ //Fx65
    Chip8 chip8 = withProgram({0xF265});
    chip8.indexRegister = 0x300;
    for (int i = 0; i < 16; i++){
        chip8.memory[0x300 + i] = i + 1;
    }
    chip8.step();
    CHECK(chip8.registers[0] == 1);
    CHECK(chip8.registers[1] == 2);
    CHECK(chip8.registers[2] == 3);
    CHECK(chip8.registers[3] == 0);
    CHECK(chip8.indexRegister == 0x303);
}

//true if the instruction threw out_of_range
static bool goesOutOfBounds(uint16_t instruction, uint16_t index){
    Chip8 chip8 = withProgram({instruction});
    chip8.indexRegister = index;
    try {
        chip8.step();
    } catch (const std::out_of_range&){
        return true;
    }
    return false;
}

static void testMemoryBounds(){
    CHECK(!goesOutOfBounds(0xF133, 0xFFD)); //last address that fits 3 bytes
    CHECK(goesOutOfBounds(0xF133, 0xFFE));
    CHECK(!goesOutOfBounds(0xF255, 0xFFD));
    CHECK(goesOutOfBounds(0xF255, 0xFFE));
    CHECK(!goesOutOfBounds(0xF265, 0xFFD));
    CHECK(goesOutOfBounds(0xF265, 0xFFE));
}

static void testFontDigits(){ //Fx29
    Chip8 chip8 = withProgram({0xF129, 0xD235});
    chip8.registers[1] = 0xA;
    chip8.step();
    CHECK(chip8.indexRegister == Chip8::FONT_START + 50); //10 digits before A, 5 bytes each
    chip8.step(); //draw it at 0,0
    const char* expected[5] = {
        "####",
        "#..#",
        "####",
        "#..#",
        "#..#"
    };
    for (int row = 0; row < 5; row++){
        for (int col = 0; col < 4; col++){
            CHECK(chip8.display[row * Chip8::DISPLAY_WIDTH + col] == (expected[row][col] == '#'));
        }
    }

    Chip8 last = withProgram({0xF129});
    last.registers[1] = 0xFF; //only the low digit counts, so this is F
    last.step();
    CHECK(last.indexRegister == Chip8::FONT_START + 75);
    CHECK(last.memory[last.indexRegister + 4] == 0x80); //bottom row of F, last byte of the font
}

//runs one key skip instruction with V1 = 5 and checks if it skipped
static void checkKeySkip(uint16_t instruction, bool keyDown, bool skips){
    Chip8 chip8 = withProgram({instruction});
    chip8.registers[1] = 5;
    chip8.keys[5] = keyDown;
    chip8.step();
    CHECK(chip8.PC == (skips ? 0x204 : 0x202));
}

static void testKeySkips(){ //Ex9E, ExA1
    checkKeySkip(0xE19E, true, true);
    checkKeySkip(0xE19E, false, false);
    checkKeySkip(0xE1A1, true, false);
    checkKeySkip(0xE1A1, false, true);
}

static void testWaitForKey(){ //Fx0A
    Chip8 chip8 = withProgram({0xF10A});
    chip8.registers[1] = 0xFF;

    chip8.step(); //nothing pressed, so it stays on the same instruction
    CHECK(chip8.PC == 0x200);

    chip8.keys[7] = true;
    chip8.step(); //pressed but not released yet, still waiting
    CHECK(chip8.PC == 0x200);
    CHECK(chip8.registers[1] == 0xFF);

    chip8.keys[7] = false;
    chip8.step(); //released, so now it finishes
    CHECK(chip8.PC == 0x202);
    CHECK(chip8.registers[1] == 7);
    CHECK(chip8.waitingKey == -1); //ready for the next Fx0A
}

//true if the instruction threw invalid_argument
static bool isUnknown(uint16_t instruction){
    Chip8 chip8 = withProgram({instruction});
    chip8.stackPointer = 1; //so a return would work if it got treated as one
    try {
        chip8.step();
    } catch (const std::invalid_argument&){
        return true;
    }
    return false;
}

static void testUnknownInstructions(){
    CHECK(isUnknown(0x8128)); //there's no 8xy8
    CHECK(isUnknown(0x01EE)); //only 00EE is a return
    CHECK(!isUnknown(0x00EE));
}

//draws a solid sprite 8 wide and 2 tall at x, y
static Chip8 drawBlock(int x, int y){
    Chip8 chip8 = withProgram({0xD122});
    chip8.registers[1] = x;
    chip8.registers[2] = y;
    chip8.indexRegister = 0x300;
    chip8.memory[0x300] = 0xFF;
    chip8.memory[0x301] = 0xFF;
    chip8.step();
    return chip8;
}

static int litPixels(const Chip8& chip8){
    int lit = 0;
    for (uint8_t pixel : chip8.display){
        lit += pixel;
    }
    return lit;
}

static void testDrawAtEdges(){
    Chip8 corner = drawBlock(62, 31); //only 2 columns and 1 row fit
    CHECK(corner.display[31 * Chip8::DISPLAY_WIDTH + 62] == 1);
    CHECK(corner.display[31 * Chip8::DISPLAY_WIDTH + 63] == 1);
    CHECK(litPixels(corner) == 2); //nothing showed up on the other side

    Chip8 offScreen = drawBlock(64 + 3, 32 + 2); //starts off screen, so it wraps to 3, 2
    CHECK(offScreen.display[2 * Chip8::DISPLAY_WIDTH + 3] == 1);
    CHECK(litPixels(offScreen) == 16);
}

static void testTickTimers(){
    Chip8 chip8;
    chip8.delayTimer = 2;
    chip8.soundTimer = 1;
    chip8.tickTimers();
    CHECK(chip8.delayTimer == 1);
    CHECK(chip8.soundTimer == 0);
    chip8.tickTimers();
    chip8.tickTimers();
    CHECK(chip8.delayTimer == 0); //stops at 0, doesn't wrap around to 255
    CHECK(chip8.soundTimer == 0);
}

//runs 8xy1, 8xy2 or 8xy3 and checks that VF gets reset
static void checkLogic(uint16_t instruction, int expected){
    Chip8 chip8 = withProgram({instruction});
    chip8.registers[1] = 0b1100;
    chip8.registers[2] = 0b1010;
    chip8.registers[0xF] = 7;
    chip8.step();
    CHECK(chip8.registers[1] == expected);
    CHECK(chip8.registers[0xF] == 0);
}

static void testLogicResetsVF(){
    checkLogic(0x8121, 0b1110);
    checkLogic(0x8122, 0b1000);
    checkLogic(0x8123, 0b0110);
}

static void testOneDrawPerFrame(){
    Chip8 chip8 = withProgram({0xD121, 0xD121});
    chip8.indexRegister = 0x300;
    chip8.memory[0x300] = 0x80;
    chip8.step();
    chip8.step(); //same frame, so this one waits
    CHECK(chip8.PC == 0x202);
    CHECK(chip8.display[0] == 1);
    chip8.tickTimers();
    chip8.step(); //new frame, so it draws
    CHECK(chip8.PC == 0x204);
    CHECK(chip8.display[0] == 0);
}

int main(){
    testMathFlags();
    testFlagWinsWhenXIsVF();
    testCallAndReturn();
    testDrawCollision();
    testAddToIndex();
    testUnknownFThrows();
    testSkips();
    testJumpWithOffset();
    testRandom();
    testTimerOpcodes();
    testDecimalDigits();
    testStoreRegisters();
    testLoadRegisters();
    testMemoryBounds();
    testFontDigits();
    testKeySkips();
    testWaitForKey();
    testUnknownInstructions();
    testDrawAtEdges();
    testTickTimers();
    testLogicResetsVF();
    testOneDrawPerFrame();

    if (failures > 0){
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "All tests passed\n";
    return 0;
}
