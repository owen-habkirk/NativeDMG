//
//  app.hpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/26/26.
//

#pragma once

#include "emulator.hpp"

#include "../Game Library/gameLoading.hpp"

#include <SDL3/SDL.h>
#include <optional>
#include <string>

//auto width = cppu::kScreenWidth * 4;
//auto height = cppu::kScreenHeight * 4;

constexpr float scale = 6.0f;

class Window{
private:
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_Texture* texture = nullptr;

    bool drawHomeScreenBackground();
    
    SDL_Gamepad* gamepad = nullptr;
    
    int width;
    int height;
    std::string title;
    
    bool windowIsOpen = false;

public:
    SDL_AudioStream* audioStream = nullptr;
    
    Window(const std::string& title, int width, int height);
    ~Window();
    
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    
    std::vector<SDL_Event> pollEvents();
    void clear();
    void present();
    
    bool isOpen();
    
    SDL_Window* getWindow() const;
    SDL_Renderer* getRenderer() const;
    SDL_Texture* getTexture() const;
    
    void drawFrame(const std::uint8_t* frame, bool paused = false);
    void drawHomeScreen();
    void drawLibraryWheel(const gameLibrary& library, std::size_t index);
    
};

class application{
private:
    Window window;
    gameLibrary library;
    
    emulator* nativeDMG = nullptr;

    void handleInput(SDL_Event button);
    std::optional<std::size_t> getGameIndexAtMousePosition(float x, float y) const;
    
    bool emulating = false;
    bool paused = false;
    
public:
    application();
    ~application();
    
    void update();
    
    bool isOpen(){ return window.isOpen(); }
};
