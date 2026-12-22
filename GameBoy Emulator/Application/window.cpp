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
#include <cmath>
#include <cstring>

namespace {
bool renderCenteredDebugText(
    SDL_Renderer* renderer,
    float centerX,
    float y,
    float scale,
    const char* text){
    float renderScaleX = 1.0f;
    float renderScaleY = 1.0f;
    if(!SDL_GetRenderScale(renderer, &renderScaleX, &renderScaleY)){
        return false;
    }

    if(!SDL_SetRenderScale(
           renderer, renderScaleX * scale, renderScaleY * scale)){
        SDL_SetRenderScale(renderer, renderScaleX, renderScaleY);
        return false;
    }

    const float textWidth =
        static_cast<float>(std::strlen(text)) *
        SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * scale;
    const bool textDrawn = SDL_RenderDebugText(
        renderer,
        (centerX - textWidth / 2.0f) / scale,
        y / scale,
        text);
    const bool scaleRestored = SDL_SetRenderScale(
        renderer, renderScaleX, renderScaleY);
    return textDrawn && scaleRestored;
}
}

Window::Window(const std::string& title, int width, int height)
: width(width), height(height), title(title){
    if(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_AUDIO)){
        throw std::runtime_error(SDL_GetError());
    }
    
    SDL_AudioSpec spec{
        SDL_AUDIO_S16,
        2,
        static_cast<int>(gb::Apu::kSampleRate)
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
    
    windowIsOpen = true;
}

Window::~Window(){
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

void Window::drawFrame(const std::uint8_t* frame, bool paused){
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

    if(paused){
        const SDL_FRect overlay = destination;
        if(!SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND) ||
           !SDL_SetRenderDrawColor(renderer, 0, 0, 0, 128) ||
           !SDL_RenderFillRect(renderer, &overlay) ||
           !SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE) ||
           !SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255) ||
           !renderCenteredDebugText(
               renderer,
               outputWidth / 2.0f,
               (outputHeight - 4.0f * SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE) / 2.0f,
               4.0f,
               "PAUSED")){
            std::cerr << "SDL pause overlay draw failed: " << SDL_GetError() << '\n';
            return;
        }
    }
    
    if(!SDL_RenderPresent(renderer)){
        std::cerr << "SDL_RenderPresent failed: " << SDL_GetError() << '\n';
    }
}

bool Window::drawHomeScreenBackground(){
    if(!SDL_SetRenderDrawColor(renderer, 10, 18, 38, 255) ||
       !SDL_RenderClear(renderer)){
        std::cerr << "SDL renderer clear failed: " << SDL_GetError() << '\n';
        return false;
    }

    return true;
}

void Window::drawHomeScreen(){
    if(!drawHomeScreenBackground()){
        return;
    }

    if(!SDL_RenderPresent(renderer)){
        std::cerr << "SDL_RenderPresent failed: " << SDL_GetError() << '\n';
    }
}

void Window::drawLibraryWheel(const gameLibrary& library, std::size_t index){
    if(!drawHomeScreenBackground()){
        return;
    }

    int outputWidth = 0;
    int outputHeight = 0;
    if(!SDL_GetCurrentRenderOutputSize(renderer, &outputWidth, &outputHeight)){
        std::cerr << "SDL_GetCurrentRenderOutputSize failed: " << SDL_GetError() << '\n';
        return;
    }

    if(!SDL_SetRenderClipRect(renderer, nullptr) ||
       !SDL_SetRenderDrawColor(renderer, 150, 215, 255, 255) ||
       !renderCenteredDebugText(
           renderer,
           outputWidth / 2.0f,
           32.0f,
           4.0f,
           "NativeDMG") ||
       !SDL_SetRenderDrawColor(renderer, 225, 233, 247, 255) ||
       !renderCenteredDebugText(
           renderer,
           outputWidth / 2.0f,
       96.0f,
           2.0f,
           "Drag and drop a ROM file, or") ||
       !renderCenteredDebugText(
           renderer,
           outputWidth / 2.0f,
       120.0f,
           2.0f,
           "choose a game from the library below")){
        std::cerr << "SDL home screen text draw failed: " << SDL_GetError() << '\n';
        return;
    }

    constexpr float headerHeight = 40.0f;
    constexpr float horizontalMargin = 16.0f;
    const float viewportHeight = std::min(
        library.panelHeight,
        static_cast<float>(outputHeight) - headerHeight - 2.0f * horizontalMargin);
    

    const float panelX = 0;//static_cast<float>(outputWidth) - panelWidth - horizontalMargin;
    int w, h; SDL_GetWindowSize(window, &w, &h);
    const float panelY = h - library.panelHeight;
    const float panelWidth = w;
        //(static_cast<float>(outputHeight) - viewportHeight - headerHeight) / 2.0f;
    const float listY = panelY + headerHeight;
    const SDL_FRect panel{
        panelX,
        panelY,
        panelWidth,
        viewportHeight + headerHeight
    };
    
    if(panelWidth <= 0.0f || viewportHeight <= 0.0f || library.rowHeight <= 0.0f){
        return;
    }

    if(!SDL_SetRenderDrawColor(renderer, 8, 15, 40, 255) ||
       !SDL_RenderFillRect(renderer, &panel)){
        std::cerr << "SDL library panel draw failed: " << SDL_GetError() << '\n';
        return;
    }

    const SDL_FRect header{panelX, panelY, panelWidth, headerHeight};
    if(!SDL_SetRenderDrawColor(renderer, 34, 65, 120, 255) ||
       !SDL_RenderFillRect(renderer, &header) ||
       !SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255) ||
       !SDL_RenderDebugText(
           renderer,
           panelX + 12.0f,
           panelY + (headerHeight - SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE) / 2.0f,
           "GAME LIBRARY")){
        std::cerr << "SDL library header draw failed: " << SDL_GetError() << '\n';
        return;
    }

    const SDL_Rect clip{
        static_cast<int>(panelX + 8.0f),
        static_cast<int>(listY),
        static_cast<int>(panelWidth - 16.0f),
        static_cast<int>(std::min(
            viewportHeight,
            library.rowHeight * static_cast<float>(gameLibrary::kVisibleRows)))
    };
    if(!SDL_SetRenderClipRect(renderer, &clip)){
        std::cerr << "SDL_SetRenderClipRect failed: " << SDL_GetError() << '\n';
        return;
    }

    const std::size_t first = std::min(index, library.size());
    const auto visibleCount = gameLibrary::kVisibleRows;
    const std::size_t end = std::min(library.size(), first + visibleCount);

    for(std::size_t i = first; i < end; ++i){
        const float y = listY + static_cast<float>(i) * library.rowHeight
                      - library.scrollOffset;
        const SDL_FRect row{
            panelX + 8.0f,
            y,
            panelWidth - 28.0f,
            library.rowHeight
        };

        if(!SDL_SetRenderDrawColor(
               renderer,
               (i % 2 == 0) ? 18 : 13,
               (i % 2 == 0) ? 31 : 25,
               (i % 2 == 0) ? 65 : 54,
               255) ||
           !SDL_RenderFillRect(renderer, &row)){
            SDL_SetRenderClipRect(renderer, nullptr);
            std::cerr << "SDL library row draw failed: " << SDL_GetError() << '\n';
            return;
        }

        const Game game = library.getGameData(i);
        constexpr float titleScale = 2.0f;
        const float titleWidth =
            static_cast<float>(game.name.size()) *
            SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * titleScale;
        const float titleX = row.x + (row.w - titleWidth) / 2.0f;
        const float titleY = row.y +
            (row.h - SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * titleScale) / 2.0f;
        float renderScaleX = 1.0f;
        float renderScaleY = 1.0f;
        if(!SDL_GetRenderScale(renderer, &renderScaleX, &renderScaleY) ||
           !SDL_SetRenderDrawColor(renderer, 235, 240, 255, 255)){
            SDL_SetRenderClipRect(renderer, nullptr);
            std::cerr << "SDL library title draw failed: " << SDL_GetError() << '\n';
            return;
        }

        if(!SDL_SetRenderScale(
               renderer,
               renderScaleX * titleScale,
               renderScaleY * titleScale)){
            SDL_SetRenderScale(renderer, renderScaleX, renderScaleY);
            SDL_SetRenderClipRect(renderer, nullptr);
            std::cerr << "SDL library title draw failed: " << SDL_GetError() << '\n';
            return;
        }

        const SDL_Rect scaledClip{
            static_cast<int>(static_cast<float>(clip.x) / titleScale),
            static_cast<int>(static_cast<float>(clip.y) / titleScale),
            static_cast<int>(static_cast<float>(clip.w) / titleScale),
            static_cast<int>(static_cast<float>(clip.h) / titleScale)
        };
        if(!SDL_SetRenderClipRect(renderer, &scaledClip)){
            SDL_SetRenderScale(renderer, renderScaleX, renderScaleY);
            SDL_SetRenderClipRect(renderer, &clip);
            std::cerr << "SDL library title clip failed: " << SDL_GetError() << '\n';
            return;
        }

        const bool titleDrawn = SDL_RenderDebugText(
            renderer,
            titleX / titleScale,
            titleY / titleScale,
            game.name.c_str());
        const bool scaleRestored = SDL_SetRenderScale(
            renderer, renderScaleX, renderScaleY);
        const bool clipRestored = SDL_SetRenderClipRect(renderer, &clip);
        if(!titleDrawn || !scaleRestored || !clipRestored){
            SDL_SetRenderClipRect(renderer, nullptr);
            std::cerr << "SDL library title draw failed: " << SDL_GetError() << '\n';
            return;
        }
    }

    if(!SDL_SetRenderClipRect(renderer, nullptr)){
        std::cerr << "SDL_SetRenderClipRect failed: " << SDL_GetError() << '\n';
        return;
    }

    const float listViewportHeight = std::min(
        viewportHeight,
        library.rowHeight * static_cast<float>(gameLibrary::kVisibleRows));
    const float contentHeight = static_cast<float>(library.size()) * library.rowHeight;
    if(contentHeight > listViewportHeight){
        const float trackHeight = listViewportHeight - 8.0f;
        const float thumbHeight = std::max(
            20.0f,
            trackHeight * listViewportHeight / contentHeight);
        const float maxScroll = contentHeight - listViewportHeight;
        const float scrollRatio = std::clamp(library.scrollOffset / maxScroll, 0.0f, 1.0f);
        const SDL_FRect thumb{
            panelX + panelWidth - 8.0f,
            listY + 4.0f + scrollRatio * (trackHeight - thumbHeight),
            4.0f,
            thumbHeight
        };
        if(!SDL_SetRenderDrawColor(renderer, 125, 165, 230, 255) ||
           !SDL_RenderFillRect(renderer, &thumb)){
            std::cerr << "SDL library scrollbar draw failed: " << SDL_GetError() << '\n';
            return;
        }
    }

    if(!SDL_RenderPresent(renderer)){
        std::cerr << "SDL_RenderPresent failed: " << SDL_GetError() << '\n';
    }
}
