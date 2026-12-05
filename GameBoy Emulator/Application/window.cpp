//
//  window.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/29/26.
//

#include "app.hpp"
#include <stdexcept>
#include <iostream>

Window::Window(const std::string& title, int width, int height)
: width(width), height(height), title(title){
    if(!SDL_Init(SDL_INIT_VIDEO)){
        throw std::runtime_error(SDL_GetError());
    }
    
    if(!SDL_CreateWindowAndRenderer(title.c_str(), width, height, SDL_WINDOW_RESIZABLE, &window, &renderer)){
        SDL_Quit();
        throw std::runtime_error(SDL_GetError());
    }
    
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, cppu::kScreenWidth, cppu::kScreenHeight);
    if(!texture){
        throw std::runtime_error(SDL_GetError());
    }
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    
    windowIsOpen = true;
}

Window::~Window(){
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

void Window::pollEvents(){
    SDL_Event event;
    
    while(SDL_PollEvent(&event)){
        if(event.type == SDL_EVENT_QUIT){
            windowIsOpen = false;
        }
    }
}

void Window::clear(){
    SDL_RenderClear(renderer);
}

void Window::present(){
    SDL_RenderPresent(renderer);
}

bool Window::isOpen(){
    return windowIsOpen;
}

SDL_Window* Window::getWindow() const {
    return window;
}

SDL_Renderer* Window::getRenderer() const {
    return renderer;
}

void Window::drawFrame(const std::uint8_t* frame){
    constexpr std::array<std::uint8_t, 4> shades = {255, 170, 85, 0};
    std::array<std::uint8_t, cppu::kScreenWidth * cppu::kScreenHeight * 4> pixels{};
    
    for(std::size_t i = 0; i < cppu::kScreenWidth * cppu::kScreenHeight; ++i){
        const std::uint8_t gray = shades[frame[i] & 0x03];
        pixels[i * 4]     = gray;
        pixels[i * 4 + 1] = gray;
        pixels[i * 4 + 2] = gray;
        pixels[i * 4 + 3] = 255;
    }
    
    if(!SDL_UpdateTexture(texture, nullptr, pixels.data(), cppu::kScreenWidth * 4)){
        std::cerr << "SDL_UpdateTexture failed: " << SDL_GetError() << '\n';
        return;
    }
    
    if(!SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255) || !SDL_RenderClear(renderer)){
        std::cerr << "SDL renderer clear failed: " << SDL_GetError() << '\n';
        return;
    }
    
    const SDL_FRect destination{ 0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height) };
    
    if(!SDL_RenderTexture(renderer, texture, nullptr, &destination)){
        std::cerr << "SDL_RenderTexture failed: " << SDL_GetError() << '\n';
        return;
    }
    
    if(!SDL_RenderPresent(renderer)){
        std::cerr << "SDL_RenderPresent failed: " << SDL_GetError() << '\n';
    }
}
