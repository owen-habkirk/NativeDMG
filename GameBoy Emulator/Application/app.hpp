//
//  app.hpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/26/26.
//

#pragma once

#include "../Cartridge/Cartridge.hpp"
#include "../CPU/cpu.hpp"
#include "../Memory Bus/bus.hpp"
#include "../Timing/timer.hpp"
//#include "../PPU/ppu.hpp"
#include "../cppu-main/include/cppu/ppu.hpp"

#include <SDL3/SDL.h>
#include <string>

class Window{
private:
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_Texture* texture = nullptr;
    
    int width;
    int height;
    std::string title;
    
    bool windowIsOpen = false;

public:
    Window(const std::string& title, int width, int height);
    ~Window();
    
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    
    void pollEvents();
    void clear();
    void present();
    
    bool isOpen();
    
    SDL_Window* getWindow() const;
    SDL_Renderer* getRenderer() const;
    SDL_Texture* getTexture() const;
    
    void drawFrame(const std::uint8_t* frame);
    
};

class application{
private:
    std::unique_ptr<CartridgeImage> cartridge;
    Bus memory;
    Timer timer;
    CPU cpu;
    cppu::PPU ppu;
    Window window;
    

    
public:
    application(const char* filepath, bool printDebug);
    
    void update();
    
    bool isOpen(){ return window.isOpen(); }
};
