//
//  app.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/26/26.
//
#include "app.hpp"
#include <iostream>

application::application(): window("NativeDMG", cppu::kScreenWidth * scale, cppu::kScreenHeight * scale) {}

void application::update(){
    const auto event = window.pollEvents();
    
    for(std::size_t i = 0; i < event.size(); ++i){
        if(event[i].gbutton.button == SDL_GAMEPAD_BUTTON_TOUCHPAD){
            bool isFullscreen = (SDL_GetWindowFlags(window.getWindow()) & SDL_WINDOW_FULLSCREEN) != 0;
            SDL_SetWindowFullscreen(window.getWindow(), !isFullscreen);
        }
        if(event[i].type == SDL_EVENT_DROP_FILE){
            if(!emulating){
                nativeDMG = new emulator(event[i].drop.data, &window);
                emulating = true;
                continue;
            }
        }
        if(emulating){
            if(event[i].type == SDL_EVENT_GAMEPAD_BUTTON_DOWN){
                if(event[i].gbutton.button == SDL_GAMEPAD_BUTTON_WEST){
                    delete nativeDMG;
                    emulating = false;
                    continue;
                }
            }
        }
    }
    
    if(emulating){
        nativeDMG->update(event);
    }else{
        window.drawHomeScreen();
    }
    
    
}

