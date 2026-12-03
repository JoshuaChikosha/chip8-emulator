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
    uint8_t stackPointer{};
    

    
    std::ifstream rom{
        "program.ch8",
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



    for (int i = 0; i < 3; i++){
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
        uint8_t kk = (fetchedInstruction & 0x00FF);
        uint16_t NNN = (fetchedInstruction & 0x0FFF);
        
        switch (opcode){
            case 0x0001: //1NNN - Jump to address NNN
                PC = NNN;
                break;

            case 0x0006: //6xkk set register Vx to the value kk. 
                registers[x] = kk;
                break;
            case 0x0007:
                //7xkk - Add kk to Vx
                registers[x] +=kk;
                break;
            case 0x0008:

            case 0x0009:

            case 0x000A:

            default:

                throw std::invalid_argument("Unknown opcode: " + std::to_string(opcode));

        }
    }
    for (int i = 1; i <=1; i++){
    std::cout << "Register V" <<  std::dec << static_cast<int>(i)<<": " << static_cast<int>(registers[i]) << '\n';
    }
    std::cout << "PC: 0x" << std::hex << PC << '\n';
    return 0;
}