#include "chip8.hpp"

#include <SDL2/SDL.h>
#include <chrono>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <thread>

static constexpr int SCALE{10}; //each CHIP-8 pixel is a 10x10 square in the window
static constexpr int STEPS_PER_FRAME{10};
static constexpr std::chrono::microseconds FRAME_TIME{16667}; //1 second / 60

static void draw(SDL_Renderer* renderer, const Chip8& chip8){
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    for (int y = 0; y < Chip8::DISPLAY_HEIGHT; y++){
        for (int x = 0; x < Chip8::DISPLAY_WIDTH; x++){
            if (chip8.display[y * Chip8::DISPLAY_WIDTH + x] == 1){
                SDL_Rect square{x * SCALE, y * SCALE, SCALE, SCALE};
                SDL_RenderFillRect(renderer, &square);
            }
        }
    }

    SDL_RenderPresent(renderer); //everything above was drawn off screen, this shows it
}

static void run(const char* romPath){
    Chip8 chip8;
    chip8.loadRom(romPath);

    if (SDL_Init(SDL_INIT_VIDEO) != 0){
        throw std::runtime_error{SDL_GetError()};
    }
    SDL_Window* window = SDL_CreateWindow("CHIP-8", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        Chip8::DISPLAY_WIDTH * SCALE, Chip8::DISPLAY_HEIGHT * SCALE, 0);
    if (window == nullptr){
        throw std::runtime_error{SDL_GetError()};
    }
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, 0);
    if (renderer == nullptr){
        throw std::runtime_error{SDL_GetError()};
    }

    auto nextFrame = std::chrono::steady_clock::now();
    bool running = true;
    while (running){
        SDL_Event event;
        while (SDL_PollEvent(&event)){
            if (event.type == SDL_QUIT){ //the X button
                running = false;
            }
        }

        for (int i = 0; i < STEPS_PER_FRAME; i++){
            chip8.step();
        }
        chip8.tickTimers();

        draw(renderer, chip8);

        nextFrame += FRAME_TIME;
        std::this_thread::sleep_until(nextFrame);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
}

int main(int argc, char* argv[]){
    int exitCode = 0;
    try {
        run(argc > 1 ? argv[1] : "ibm-logo.ch8");
    } catch (const std::exception& error){
        std::cerr << "Error: " << error.what() << '\n';
        exitCode = 1;
    }
    SDL_Quit(); //also closes the window if run() threw
    return exitCode;
}
