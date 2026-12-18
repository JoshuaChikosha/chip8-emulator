#include "chip8.hpp"

#include <iostream>
#include <string>

int main(int argc, char* argv[]){
    Chip8 chip8;
    chip8.loadRom(argc > 1 ? argv[1] : "subtraction.ch8");

    for (int i = 0; i < 13; i++){
        chip8.step();
    }
    for (int i = 1; i <= 15; i++){
    std::cout << "Register V" <<  std::dec << static_cast<int>(i)<<": " << static_cast<int>(chip8.registers[i]) << '\n';
    }
    std::cout << "PC: 0x" << std::hex << chip8.PC << '\n';


    std::cout << "IR:" << std::hex << chip8.indexRegister << '\n';

    // std::cout << "display:" << '\n';;
    
    // for (int i = 0; i < Chip8::DISPLAY_HEIGHT; i++){
    //     for (int j  = 0; j < Chip8::DISPLAY_WIDTH; j++){
    //         size_t index = i * Chip8::DISPLAY_WIDTH + j;
    //         if (chip8.display[index] == 1){
    //             std::cout << "█";
    //         }
    //         else{
    //             std::cout << " ";
    //         }
    //         std::cout << chip8.display[index];
    //     }
    //     std::cout << '\n';
    // }

    return 0;
    }
