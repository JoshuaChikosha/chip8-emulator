#include <array>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>

int main(){
    std::array<uint8_t, 4096> memory{};
    std::array<uint8_t, 16> registers{};
    
    uint16_t indexRegister{};
    uint16_t PC{0x200}; //programCounter
    uint8_t stackPointer{};
    
    memory[0x200] = 0x61;
    memory[0x201] = 0x05;

    memory[0x202] = 0x62;
    memory[0x203] = 0x09;
    memory[0x204] = 0x63;
    memory[0x205] = 0x07;
    memory[0x206] = 0x71;
    memory[0x207] = 0x03;


    
    //Thinking about putting if PC <= memory.size()- 2 here
    uint16_t fetchedInstruction{};
    if (PC <= memory.size()- 2){
     fetchedInstruction = (memory[PC] << 8) | memory[PC+1];}
    else{        
        std::cerr << "Error: PC Out of Bounds!\n";
        throw std::out_of_range{"Program counter out of bounds"};
    }

    for (int i = 0; i < 4; i++){
        std::cout << "Fetched Instruction: 0x";
        std::cout << std::hex << fetchedInstruction << '\n';
        
        PC += 0x2;
        
        uint8_t opcode = (fetchedInstruction & 0xF000) >> 12; // can just do uint8_t opcode = fetchedInstruction >> 12; since the 12 bits go away when shifting
        uint8_t x = (fetchedInstruction & 0x0F00) >> 8;
        uint8_t kk = (fetchedInstruction & 0x00FF);

        switch (opcode){
            case 6: //6xkk set register Vx to the value kk. 
                registers[x] = kk;
                std::cout << "Register V" <<  static_cast<int>(x)<<": " << static_cast<int>(registers[x]) << '/n';
                break;
            case 7:

            default:
                throw std::invalid_argument("Unknown opcode: " + std::to_string(opcode));
                break;

        }
    }

    return 0;
}