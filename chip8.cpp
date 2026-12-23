#include "chip8.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>

//each digit is 5 rows, only the left 4 bits of a row are used
static constexpr std::array<uint8_t, 16 * 5> FONT{
    0xF0, 0x90, 0x90, 0x90, 0xF0, //0
    0x20, 0x60, 0x20, 0x20, 0x70, //1
    0xF0, 0x10, 0xF0, 0x80, 0xF0, //2
    0xF0, 0x10, 0xF0, 0x10, 0xF0, //3
    0x90, 0x90, 0xF0, 0x10, 0x10, //4
    0xF0, 0x80, 0xF0, 0x10, 0xF0, //5
    0xF0, 0x80, 0xF0, 0x90, 0xF0, //6
    0xF0, 0x10, 0x20, 0x40, 0x40, //7
    0xF0, 0x90, 0xF0, 0x90, 0xF0, //8
    0xF0, 0x90, 0xF0, 0x10, 0xF0, //9
    0xF0, 0x90, 0xF0, 0x90, 0x90, //A
    0xE0, 0x90, 0xE0, 0x90, 0xE0, //B
    0xF0, 0x80, 0x80, 0x80, 0xF0, //C
    0xE0, 0x90, 0x90, 0x90, 0xE0, //D
    0xF0, 0x80, 0xF0, 0x80, 0xF0, //E
    0xF0, 0x80, 0xF0, 0x80, 0x80  //F
};

Chip8::Chip8(){
    std::copy(FONT.begin(), FONT.end(), memory.begin() + FONT_START);
}

void Chip8::loadRom(const std::string& path){
    uint8_t* start = memory.data() + PC;

    std::ifstream rom{
        path,
        std::ios::binary | std::ios::ate //Opens the file and positions the cursor at the end.
    };

    if (!rom.is_open()) {
        throw std::runtime_error{"Failed to open ROM"};
    }
    
    auto romSize = rom.tellg(); //returns value type of std::streampos which reps a pos within a stream. if it fails it returns t returns std::streampos(-1).

    if (romSize == std::streampos(-1)) {
        throw std::runtime_error{"Failed to determine ROM size"};
    }
    else if (romSize > static_cast<std::streamoff>(memory.size() - PC) ){ //	Returns the current read position (since It got moved to the end we now know the size of the file.)
        throw std::runtime_error("File too large: exceeds maximum allowed size.");
    }
    
    if (!rom.seekg(0, std::ios::beg)) //moves cursor back to the beginning to actually read the contents.
        throw std::runtime_error{"Failed to move cursor to start of the file"};

    if (!rom.read(reinterpret_cast<char*>(start), romSize)){ //use this for converting pointers?
        throw std::runtime_error{"Failed to read contents of the ROM"};
    } //C++ provides the following member function for reading unformatted data from a stream:
}

void Chip8::tickTimers(){
    if (delayTimer > 0){
        delayTimer--;
    }
    if (soundTimer > 0){
        soundTimer--;
    }
    drewThisFrame = false; //a new frame starts, so Dxyn can draw again
}

void Chip8::step(){
    //Thinking about putting if PC <= memory.size()- 2 here
    uint16_t fetchedInstruction{};
    if (PC <= memory.size()- 2){
    fetchedInstruction = (memory[PC] << 8) | memory[PC+1];}
    else{        
        std::cerr << "Error: PC Out of Bounds!\n";
        throw std::out_of_range{"Program counter out of bounds"};
    }


    PC += 0x2;
    
    uint8_t opcode = (fetchedInstruction & 0xF000) >> 12; // can just do uint8_t opcode = fetchedInstruction >> 12; since the 12 bits go away when shifting
    uint8_t x = (fetchedInstruction & 0x0F00) >> 8;
    uint8_t y = (fetchedInstruction & 0x00F0) >> 4;
    uint8_t kk = (fetchedInstruction & 0x00FF);
    uint16_t NNN = (fetchedInstruction & 0x0FFF);
    uint8_t n = (fetchedInstruction & 0x000F);
    
    switch (opcode){
        case 0x0000:
            if (NNN == 0x0E0){
                display.fill(0);
                break;
            }
            else if (NNN == 0x0EE){
                if (stackPointer == 0){
                    throw std::underflow_error("Stack underflow: cannot pop from an empty stack");
                }
                PC = stack[--stackPointer];
                break;
            }
            else{
                throw std::invalid_argument("Unknown command 0x0"); 
            }


            break;
        case 0x0001: //1NNN - Jump to address NNN
            PC = NNN;
            break;

        case 0x0002:
            if (stackPointer >= stack.size()){
                throw std::overflow_error("Stack overflow: maximum stack capacity reached");
            }
            stack[stackPointer++] = PC;

            PC = NNN;
            break;
            
        case 0x0003: 
            if (registers[x] == kk){
                PC += 0x2;
            }
            break;
        case 0x0004: 
            if (registers[x] != kk){
                PC += 0x2;
            }
            break;
        case 0x0005: 
            if (n == 0x0){
                if (registers[x] == registers[y]){
                    PC += 0x2;
                }
            }
            else{
                 throw std::invalid_argument("Unknown command starting with opcode 0x5"); 
            }
            break;
        case 0x0006: //6xkk set register Vx to the value kk. 
            registers[x] = kk;
            break;
        case 0x0007:
            //7xkk - Add kk to Vx
            registers[x] +=kk;
            break;
        case 0x0008:
            //quirk: like the original CHIP-8, 8xy1/2/3 set VF to 0 and 8xy6/E shift Vy into Vx
            //SUPER-CHIP leaves VF alone and shifts Vx itself
            switch (n){
                case 0x0:
                    registers[x] = registers[y];
                    break;
                case 0x1:
                    registers[x] |= registers[y];
                    registers[0xF] = 0;
                    break;
                case 0x2:
                    registers[x] &= registers[y];
                    registers[0xF] = 0;
                    break;
                case 0x3:
                    registers[x] ^= registers[y];
                    registers[0xF] = 0;
                    break;
                case 0x4:{  
                    uint16_t sum = registers[x] + registers[y]; //avoid overflow by using a larger type for the sum
                    registers[x] = static_cast<uint8_t>(sum);
                    registers[0xF] = (sum > 255) ? 1 : 0; // Set carry flag
                    break;
                }
                case 0x5:{
                    bool noBorrow = registers[x] >= registers[y]; //check before Vx changes

                    registers[x] = registers[x] - registers[y];
                    registers[0xF] = noBorrow;

                    break;
                }
                case 0x6:{
                    uint8_t shiftedOut = registers[y] & 0x1; //save least significant bit before shifting
                    registers[x] = registers[y] >> 1;
                    registers[0xF] = shiftedOut; //set VF last in case x is 0xF
                    break;
                }
                case 0x7:{
                    bool noBorrow = registers[y] >= registers[x];

                    registers[x] = registers[y] - registers[x];
                    registers[0xF] = noBorrow;

                    break;
                }
                case 0xE:{
                    uint8_t shiftedOut = (registers[y] & 0x80) >> 7; //save most significant bit before shifting
                    registers[x] = registers[y] << 1;
                    registers[0xF] = shiftedOut; //set VF last in case x is 0xF
                    break;
                }
                default:
                    throw std::invalid_argument("Unknown command starting with opcode 0x8");
            }
            break;
        case 0x0009:
            if (n == 0x0){
                if (registers[x] != registers[y]){
                    PC += 0x2;
                }
            }
            else{
                 throw std::invalid_argument("Unknown command starting with opcode 0x9"); 
            }
            break;
        case 0x000A:
            indexRegister = NNN;
            break;
        case 0x000B: //BNNN - Jump to NNN + V0
            //quirk: SUPER-CHIP adds Vx instead of V0
            PC = NNN + registers[0];
            break;
        case 0x000C: //Cxkk - Set Vx to random byte & kk
            registers[x] = rng() & kk;
            break;
        
        case 0x000D:{ //there's only one D instruction. 
            //quirk: the original waits for the next frame, so at most one sprite per frame
            if (drewThisFrame){
                PC -= 0x2; //try this same instruction again next step
                break;
            }
            drewThisFrame = true;

            //quirk: the start position wraps around the screen, but the sprite itself gets cut off at the edges
            uint8_t startY = registers[y] % DISPLAY_HEIGHT;
            uint8_t startX = registers[x] % DISPLAY_WIDTH;
            registers[0xF] = 0; // Reset collision flag before drawing

            if ( memory.size()< indexRegister + n){ //sprite would be read from past the end of memory
                throw std::runtime_error("sprite too large: exceeds maximum allowed size.");
            }
            for (int row  = 0; row <  n; ++row){
                uint8_t spriteByte = memory[indexRegister + row];
                uint8_t mask{0x80};
                for (int  col = 0; col < 8; col++){
                    if (spriteByte & mask){
                        int pixelY = startY + row;
                        int pixelX = startX + col;
                        if (pixelY >= DISPLAY_HEIGHT || pixelX >= DISPLAY_WIDTH){
                            break; //everything further right is off the screen too
                        }
                        size_t index = (pixelY * DISPLAY_WIDTH) + pixelX;

                        if (display[index] == 1) {
                            registers[0xF] = 1;
                        }

                        display[index] ^= 1;
                    }   //1001001
                    mask = mask >> 1;
                }
            }
            break;
        }
        
        case 0x000E:{
            bool keyDown = keys[registers[x] & 0x0F]; //only 16 keys, so only the low digit counts
            if (kk == 0x9E){ //Ex9E - Skip if the key in Vx is down
                if (keyDown){
                    PC += 0x2;
                }
            }
            else if (kk == 0xA1){ //ExA1 - Skip if the key in Vx is up
                if (!keyDown){
                    PC += 0x2;
                }
            }
            else{
                throw std::invalid_argument("Unknown command starting with opcode 0xE");
            }
            break;
        }

        case 0x000F:
            switch (kk){
                case 0x07: //Fx07 - Read the delay timer into Vx
                    registers[x] = delayTimer;
                    break;
                case 0x0A: //Fx0A - Wait for a key to be pressed and released, then put it in Vx
                    if (waitingKey != -1 && !keys[waitingKey]){
                        registers[x] = waitingKey;
                        waitingKey = -1;
                        break;
                    }
                    for (int i = 0; i < 16 && waitingKey == -1; i++){
                        if (keys[i]){
                            waitingKey = i;
                        }
                    }
                    PC -= 0x2; //not done yet, so run this same instruction again next step
                    break;
                case 0x15: //Fx15 - Set the delay timer to Vx
                    delayTimer = registers[x];
                    break;
                case 0x18: //Fx18 - Set the sound timer to Vx
                    soundTimer = registers[x];
                    break;
                case 0x1E:
                    indexRegister += registers[x];
                    break;
                case 0x29: //Fx29 - Point I at the font sprite for the low digit of Vx
                    indexRegister = FONT_START + (registers[x] & 0x0F) * 5;
                    break;
                case 0x33: //Fx33 - Store the hundreds, tens and ones digits of Vx at I, I+1, I+2
                    if (indexRegister + 2u >= memory.size()){
                        throw std::out_of_range("Fx33: write past the end of memory");
                    }
                    memory[indexRegister] = registers[x] / 100;
                    memory[indexRegister + 1] = registers[x] / 10 % 10;
                    memory[indexRegister + 2] = registers[x] % 10;
                    break;
                //quirk: Fx55 and Fx65 leave I just past the last byte, like the original. SUPER-CHIP leaves I alone
                case 0x55: //Fx55 - Store V0 through Vx in memory starting at I
                    if (indexRegister + x >= static_cast<int>(memory.size())){
                        throw std::out_of_range("Fx55: write past the end of memory");
                    }
                    for (int i = 0; i <= x; i++){
                        memory[indexRegister + i] = registers[i];
                    }
                    indexRegister += x + 1;
                    break;
                case 0x65: //Fx65 - Load V0 through Vx from memory starting at I
                    if (indexRegister + x >= static_cast<int>(memory.size())){
                        throw std::out_of_range("Fx65: read past the end of memory");
                    }
                    for (int i = 0; i <= x; i++){
                        registers[i] = memory[indexRegister + i];
                    }
                    indexRegister += x + 1;
                    break;
                default:
                    throw std::invalid_argument("Unknown command starting with opcode 0xF");
            }
            break;

        default:

            throw std::invalid_argument("Unknown opcode: " + std::to_string(opcode));

    }
}
