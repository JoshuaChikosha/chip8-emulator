#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

int main(){
    std::array<uint8_t, 4096> memory{};
    std::array<uint8_t, 16> registers{};
    
    uint16_t indexRegister{};
    uint16_t PC{0x200}; //programCounter
    uint8_t* start = memory.data() + PC;
    std::array<uint16_t, 16> stack{};
    uint8_t stackPointer{};

    constexpr int DISPLAY_WIDTH{64};
    constexpr int DISPLAY_HEIGHT{32};

    std::array<uint8_t, DISPLAY_WIDTH * DISPLAY_HEIGHT> display{};
        

    
    std::ifstream rom{
        "subtraction.ch8",
        std::ios::binary | std::ios::ate //Opens the file and positions the cursor at the end.
    };

    if (!rom.is_open()) {
        throw std::runtime_error{"Failed to open ROM"};
    }
    
    auto romSize = rom.tellg(); //returns value type of std::streampos which reps a pos within a stream. if it fails it returns t returns std::streampos(-1).

    if (romSize == std::streampos(-1)) {
        throw std::runtime_error{"Failed to determine ROM size"};
    }
    else if (romSize > memory.size() - PC ){ //	Returns the current read position (since It got moved to the end we now know the size of the file.)
        throw std::runtime_error("File too large: exceeds maximum allowed size.");
    }
    
    if (!rom.seekg(0, std::ios::beg)) //moves cursor back to the beginning to actually read the contents.
        throw std::runtime_error{"Failed to move cursor to start of the file"};

    if (!rom.read(reinterpret_cast<char*>(start), romSize)){ //use this for converting pointers?
        throw std::runtime_error{"Failed to read contents of the ROM"};
    } //C++ provides the following member function for reading unformatted data from a stream:



    for (int i = 0; i < 13; i++){
        //Thinking about putting if PC <= memory.size()- 2 here
        uint16_t fetchedInstruction{};
        if (PC <= memory.size()- 2){
        fetchedInstruction = (memory[PC] << 8) | memory[PC+1];}
        else{        
            std::cerr << "Error: PC Out of Bounds!\n";
            throw std::out_of_range{"Program counter out of bounds"};
        }

    
        std::cout << "Fetched Instruction: 0x";
        std::cout << std::hex << fetchedInstruction << '\n';
        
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
                else if (kk == 0xEE){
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
                switch (n){
                    case 0x0:
                        registers[x] = registers[y];
                        break;
                    case 0x1:
                        registers[x] |= registers[y];
                        break;
                    case 0x2:
                        registers[x] &= registers[y];
                        break;
                    case 0x3:
                        registers[x] ^= registers[y];
                        break;
                    case 0x4:{  
                        uint16_t sum = registers[x] + registers[y]; //avoid overflow by using a larger type for the sum
                        registers[x] = static_cast<uint8_t>(sum);
                        registers[0xF] = (sum > 255) ? 1 : 0; // Set carry flag
                        break;
                    }
                    case 0x5:{
                        bool noBorrow = registers[x] >= registers[y]; // compare before Vx is overwritten

                        registers[x] = registers[x] - registers[y];
                        registers[0xF] = noBorrow;

                        break;
                    }
                    case 0x6:{
                        uint8_t shiftedOut = registers[x] & 0x1; // Save least significant bit before shifting
                        registers[x] >>= 1;
                        registers[0xF] = shiftedOut; // Set VF last so it's correct even when x is 0xF
                        break;
                    }
                    case 0x7:{
                        bool noBorrow = registers[y] >= registers[x];

                        registers[x] = registers[y] - registers[x];
                        registers[0xF] = noBorrow;

                        break;
                    }
                    case 0xE:{
                        uint8_t shiftedOut = (registers[x] & 0x80) >> 7; // Save most significant bit before shifting
                        registers[x] <<= 1;
                        registers[0xF] = shiftedOut; // Set VF last so it's correct even when x is 0xF
                        break;
                    }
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
            
            case 0x000D:{ //there's only one D instruction. 
                uint8_t startY = registers[y];
                uint8_t startX = registers[x];
                registers[0xF] = 0; // Reset collision flag before drawing

                if ( memory.size()< indexRegister + n){ //	Returns the current read position (since It got moved to the end we now know the size of the file.)
                    throw std::runtime_error("sprite too large: exceeds maximum allowed size.");
                }
                for (int row  = 0; row <  n; ++row){
                    uint8_t spriteByte = memory[indexRegister + row];
                    uint8_t mask{0x80};
                    for (int  col = 0; col < 8; col++){
                        if (spriteByte & mask){
                            uint8_t pixelY = (startY + row) % 32;
                            uint8_t pixelX = (startX + col) % 64;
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
            default:

                throw std::invalid_argument("Unknown opcode: " + std::to_string(opcode));

        }
    }
    for (int i = 1; i <= 15; i++){
    std::cout << "Register V" <<  std::dec << static_cast<int>(i)<<": " << static_cast<int>(registers[i]) << '\n';
    }
    std::cout << "PC: 0x" << std::hex << PC << '\n';


    std::cout << "IR:" << std::hex << indexRegister << '\n';

    // std::cout << "display:" << '\n';;
    
    // for (int i = 0; i < DISPLAY_HEIGHT; i++){
    //     for (int j  = 0; j < DISPLAY_WIDTH; j++){
    //         size_t index = i * DISPLAY_WIDTH + j;
    //         if (display[index] == 1){
    //             std::cout << "█";
    //         }
    //         else{
    //             std::cout << " ";
    //         }
    //         std::cout << display[index];
    //     }
    //     std::cout << '\n';
    // }

    return 0;
    }