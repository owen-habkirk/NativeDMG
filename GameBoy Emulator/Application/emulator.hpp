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

//#include "app.hpp"
class Window;
#include <SDL3/SDL.h>

class emulator{
private:
    std::unique_ptr<CartridgeImage> cartridge;
    Bus memory;
    Timer timer;
    CPU cpu;
    cppu::PPU ppu;
    joypad pad;
    APU apu;
    
    Window* window;
    
    void handleInput(SDL_Event button);
    
public:
    emulator(const char* filepath, Window* window);
    
    void update(std::vector<SDL_Event> events);
    
    const std::uint8_t* getFrame(){ return ppu.framebuffer(); }
    const bool frameReady(){ return ppu.frame_ready(); }
};
