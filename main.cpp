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

    memory[0x202] = 0x12;
    memory[0x203] = 0x08;
    memory[0x204] = 0x61;
    memory[0x205] = 0x0A;
    memory[0x206] = 0x61;
    memory[0x207] = 0x0F;
    memory[0x208] = 0x71;
    memory[0x209] = 0x03;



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
            case 1: //1NNN - Jump to address NNN
                PC = NNN;
                break;

            case 6: //6xkk set register Vx to the value kk. 
                registers[x] = kk;
                break;
            case 7:
                //7xkk - Add kk to Vx
                registers[x] +=kk;
                break;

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