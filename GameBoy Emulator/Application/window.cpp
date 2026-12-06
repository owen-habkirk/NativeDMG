//
//  window.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/29/26.
//

#include "app.hpp"
#include <stdexcept>
#include <iostream>
#include <algorithm>

Window::Window(const std::string& title, int width, int height)
: width(width), height(height), title(title){
    if(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_AUDIO)){
        throw std::runtime_error(SDL_GetError());
    }
    
    SDL_AudioSpec spec{
        SDL_AUDIO_F32,
        2,
        static_cast<int>(APU::SAMPLE_RATE)
    };

    audioStream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);

    if (!audioStream) {
        throw std::runtime_error(SDL_GetError());
    }
    if (!SDL_ResumeAudioStreamDevice(audioStream)) {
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

    SDL_Surface* homeScreen = SDL_LoadPNG("GameBoy Emulator/NativeDMG home screen.png");
    if(!homeScreen){
        throw std::runtime_error(SDL_GetError());
    }

    homeScreenTexture = SDL_CreateTextureFromSurface(renderer, homeScreen);
    SDL_DestroySurface(homeScreen);
    if(!homeScreenTexture){
        throw std::runtime_error(SDL_GetError());
    }
    SDL_SetTextureScaleMode(homeScreenTexture, SDL_SCALEMODE_LINEAR);
    
    windowIsOpen = true;
}

Window::~Window(){
    SDL_DestroyTexture(homeScreenTexture);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

std::vector<SDL_Event> Window::pollEvents(){
    std::vector<SDL_Event> events;
    SDL_Event event {};
    
    while(SDL_PollEvent(&event)){
        if(event.type == SDL_EVENT_QUIT){
            windowIsOpen = false;
        }
        if(event.type == SDL_EVENT_GAMEPAD_ADDED){
            gamepad = SDL_OpenGamepad(event.gdevice.which);
        }
        events.push_back(event);
    }
    
    return events;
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
    
    
    int outputWidth = 0;
    int outputHeight = 0;
    if(!SDL_GetCurrentRenderOutputSize(renderer, &outputWidth, &outputHeight)){
        std::cerr << "SDL_GetCurrentRenderOutputSize failed: " << SDL_GetError() << '\n';
        return;
    }

    const float imageScale = std::min(
        static_cast<float>(outputWidth) / cppu::kScreenWidth,
        static_cast<float>(outputHeight) / cppu::kScreenHeight);
    const float destinationWidth = cppu::kScreenWidth * imageScale;
    const float destinationHeight = cppu::kScreenHeight * imageScale;
    const SDL_FRect destination{
        (outputWidth - destinationWidth) / 2.0f,
        (outputHeight - destinationHeight) / 2.0f,
        destinationWidth,
        destinationHeight
    };
    
    if(!SDL_RenderTexture(renderer, texture, nullptr, &destination)){
        std::cerr << "SDL_RenderTexture failed: " << SDL_GetError() << '\n';
        return;
    }
    
    if(!SDL_RenderPresent(renderer)){
        std::cerr << "SDL_RenderPresent failed: " << SDL_GetError() << '\n';
    }
}

void Window::drawHomeScreen(){
    if(!SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255) || !SDL_RenderClear(renderer)){
        std::cerr << "SDL renderer clear failed: " << SDL_GetError() << '\n';
        return;
    }

    float imageWidth = 0.0f;
    float imageHeight = 0.0f;
    if(!SDL_GetTextureSize(homeScreenTexture, &imageWidth, &imageHeight)){
        std::cerr << "SDL_GetTextureSize failed: " << SDL_GetError() << '\n';
        return;
    }

    int outputWidth = 0;
    int outputHeight = 0;
    if(!SDL_GetCurrentRenderOutputSize(renderer, &outputWidth, &outputHeight)){
        std::cerr << "SDL_GetCurrentRenderOutputSize failed: " << SDL_GetError() << '\n';
        return;
    }

    const float imageScale = std::min(
        static_cast<float>(outputWidth) / imageWidth,
        static_cast<float>(outputHeight) / imageHeight);
    const float destinationWidth = imageWidth * imageScale;
    const float destinationHeight = imageHeight * imageScale;
    const SDL_FRect destination{
        (outputWidth - destinationWidth) / 2.0f,
        (outputHeight - destinationHeight) / 2.0f,
        destinationWidth,
        destinationHeight
    };

    if(!SDL_RenderTexture(renderer, homeScreenTexture, nullptr, &destination)){
        std::cerr << "SDL_RenderTexture failed: " << SDL_GetError() << '\n';
        return;
    }

    if(!SDL_RenderPresent(renderer)){
        std::cerr << "SDL_RenderPresent failed: " << SDL_GetError() << '\n';
    }
}
