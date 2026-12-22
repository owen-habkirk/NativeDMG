//
//  emulator.hpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 12/6/26.
//

#pragma once

#include "../Cartridge/Cartridge.hpp"
#include "../CPU/cpu.hpp"
#include "../Memory Bus/bus.hpp"
#include "../Timing/timer.hpp"
#include "../cppu-main/include/cppu/ppu.hpp"
#include "../Joypad/joypad.hpp"
#include "../APU/apu.h"

//#include "app.hpp"
class Window;
#include <SDL3/SDL.h>
#include <chrono>

class emulator{
private:
    std::unique_ptr<CartridgeImage> cartridge;
    gb::Apu apu;
    Bus memory;
    Timer timer;
    CPU cpu;
    cppu::PPU ppu;
    joypad pad;
    
    Window* window;
    std::chrono::steady_clock::time_point lastBatterySave =
        std::chrono::steady_clock::now();
    
    void handleInput(SDL_Event button);
    
    void keyboardDown(SDL_Event key);
    void keyboardUp(SDL_Event key);
    
    void gamepadDown(SDL_Event button);
    void gamepadUp(SDL_Event button);
    
public:
    emulator(const char* filepath, Window* window);
    ~emulator();
    
    void update(std::vector<SDL_Event> events, bool paused);
    void save();
    
    const std::uint8_t* getFrame(){ return ppu.framebuffer(); }
    const bool frameReady(){ return ppu.frame_ready(); }
};
