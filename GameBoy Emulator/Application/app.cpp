//
//  app.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/26/26.
//
#include "app.hpp"
#include <algorithm>
#include <iostream>

application::application(): window("NativeDMG", cppu::kScreenWidth * scale, cppu::kScreenHeight * scale){
    library.loadLibrary();
}

application::~application(){
    if(nativeDMG){
        nativeDMG->save();
        delete nativeDMG;
        nativeDMG = nullptr;
    }
}

void application::update(){
    const auto event = window.pollEvents();

    const float rowHeight = library.rowHeight;
    const float panelHeight = library.panelHeight;

    for(std::size_t i = 0; i < event.size(); ++i){
        if(!emulating){
            if(event[i].type == SDL_EVENT_DROP_FILE){
                nativeDMG = new emulator(event[i].drop.data, &window);
                emulating = true;
                continue;
            }
            if(event[i].type == SDL_EVENT_MOUSE_WHEEL){
                float wheelY = event[i].wheel.y;
                library.scrollOffset -= wheelY * rowHeight;
                continue;
            }
            if(event[i].type == SDL_EVENT_MOUSE_BUTTON_DOWN && event[i].button.button == SDL_BUTTON_LEFT){
                const auto clickedIndex = getGameIndexAtMousePosition(event[i].button.x, event[i].button.y);
                if(clickedIndex){
                    emulating = true;
                    const Game game = library.getGameData(*clickedIndex);
                    nativeDMG = new emulator(game.filepath.c_str(), &window);
                }
                continue;
            }
        }
        if(emulating){
            if((event[i].type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || event[i].type == SDL_EVENT_KEY_DOWN) && !event[i].key.repeat){
                if(event[i].gbutton.button == SDL_GAMEPAD_BUTTON_WEST || event[i].key.key == SDLK_ESCAPE){
                    nativeDMG->save();
                    delete nativeDMG;
                    nativeDMG = nullptr;
                    emulating = false;
                    paused = false;
                    continue;
                }else if(event[i].gbutton.button == SDL_GAMEPAD_BUTTON_START || event[i].key.key == SDLK_F9){
                    paused = !paused;
                }
            }
        }
    }


    
    if(emulating){
        nativeDMG->update(event, paused);
    }else{
        const float contentHeight = static_cast<float>(library.size()) * rowHeight;
        const float visibleHeight = std::min(panelHeight, rowHeight * static_cast<float>(gameLibrary::kVisibleRows));
        const float maxOffset = std::max(0.0f, contentHeight - visibleHeight);
        library.scrollOffset = std::clamp(library.scrollOffset, 0.0f, maxOffset);
        const std::size_t firstVisibleIndex = static_cast<std::size_t>(library.scrollOffset / rowHeight);
        window.drawLibraryWheel(library, firstVisibleIndex);
    }


}

std::optional<std::size_t> application::getGameIndexAtMousePosition(
    float x, float y) const {
    if(library.rowHeight <= 0.0f || library.size() == 0){
        return std::nullopt;
    }

    int windowWidth = 0;
    int windowHeight = 0;
    SDL_GetWindowSize(window.getWindow(), &windowWidth, &windowHeight);

    constexpr float headerHeight = 40.0f;
    constexpr float rowLeft = 8.0f;
    constexpr float rowRightMargin = 20.0f;
    const float panelY = static_cast<float>(windowHeight) - library.panelHeight;
    const float listY = panelY + headerHeight;
    const float listHeight = std::min(
        library.panelHeight,
        library.rowHeight * static_cast<float>(gameLibrary::kVisibleRows));

    if(x < rowLeft ||
       x >= static_cast<float>(windowWidth) - rowRightMargin ||
       y < listY ||
       y >= listY + listHeight){
        return std::nullopt;
    }

    const float rowPosition =
        (y - listY + library.scrollOffset) / library.rowHeight;
    if(rowPosition < 0.0f){
        return std::nullopt;
    }

    const auto index = static_cast<std::size_t>(rowPosition);
    if(index >= library.size()){
        return std::nullopt;
    }

    return index;
}
