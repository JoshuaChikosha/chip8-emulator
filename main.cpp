#include "chip8.hpp"

#include <SDL2/SDL.h>
#include <array>
#include <chrono>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <thread>

static constexpr int SCALE{10}; //each CHIP-8 pixel is a 10x10 square in the window
static constexpr int STEPS_PER_FRAME{10};
static constexpr std::chrono::microseconds FRAME_TIME{16667}; //1 second / 60

//KEYMAP[5] is the keyboard key that acts as CHIP-8 key 5
//CHIP-8 keypad    keyboard
//1 2 3 C          1 2 3 4
//4 5 6 D          Q W E R
//7 8 9 E          A S D F
//A 0 B F          Z X C V
static constexpr SDL_Scancode KEYMAP[16]{
    SDL_SCANCODE_X, SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3, //0 1 2 3
    SDL_SCANCODE_Q, SDL_SCANCODE_W, SDL_SCANCODE_E, SDL_SCANCODE_A, //4 5 6 7
    SDL_SCANCODE_S, SDL_SCANCODE_D, SDL_SCANCODE_Z, SDL_SCANCODE_C, //8 9 A B
    SDL_SCANCODE_4, SDL_SCANCODE_R, SDL_SCANCODE_F, SDL_SCANCODE_V  //C D E F
};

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

    //square wave: 50 samples high, 50 low, so it repeats 441 times a second
    std::array<int16_t, 1600> beep{};
    for (std::size_t i = 0; i < beep.size(); i++){
        beep[i] = (i % 100 < 50) ? 3000 : -3000;
    }

    SDL_AudioSpec format{};
    format.freq = 44100; //samples per second
    format.format = AUDIO_S16SYS; //each sample is an int16_t
    format.channels = 1;
    format.samples = 512;

    SDL_AudioDeviceID audio = 0;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0){
        audio = SDL_OpenAudioDevice(nullptr, 0, &format, nullptr, 0);
    }
    if (audio == 0){ //games still work without sound, so don't stop
        std::cerr << "No sound: " << SDL_GetError() << '\n';
    }
    SDL_PauseAudioDevice(audio, 0); //devices start paused, 0 means unpause

    auto nextFrame = std::chrono::steady_clock::now();
    bool running = true;
    while (running){
        SDL_Event event;
        while (SDL_PollEvent(&event)){
            if (event.type == SDL_QUIT){ //the X button
                running = false;
            }
            else if (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP){
                for (int i = 0; i < 16; i++){
                    if (KEYMAP[i] == event.key.keysym.scancode){
                        chip8.keys[i] = (event.type == SDL_KEYDOWN);
                    }
                }
            }
        }

        for (int i = 0; i < STEPS_PER_FRAME; i++){
            chip8.step();
        }

        if (chip8.soundTimer == 0){
            SDL_ClearQueuedAudio(audio);
        }
        else if (SDL_GetQueuedAudioSize(audio) < sizeof(beep)){ //running low, so add more
            SDL_QueueAudio(audio, beep.data(), sizeof(beep));
        }
        chip8.tickTimers();

        draw(renderer, chip8);

        nextFrame += FRAME_TIME;
        std::this_thread::sleep_until(nextFrame);
    }

    SDL_CloseAudioDevice(audio);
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
