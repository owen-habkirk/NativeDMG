//
//  emulator.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 12/6/26.
//

#include "emulator.hpp"
#include "app.hpp"


emulator::emulator(const char* filepath, Window* windowInstance)
    : cartridge(MakeCartridge(filepath)),
    memory(std::move(cartridge)),
    timer(memory),
    cpu(memory)
{
    window = windowInstance;
    memory.setObjects(&timer, &ppu, &pad, &apu);
}

void emulator::update(std::vector<SDL_Event> events){
    for(const SDL_Event& event : events){
        if(event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
           event.type == SDL_EVENT_GAMEPAD_BUTTON_UP){
            handleInput(event);
        }
    }

    constexpr int targetQueuedBytes = static_cast<int>(
        gb::Apu::kSampleRate * 2 * sizeof(std::int16_t) / 10);
    
    if(SDL_GetAudioStreamQueued(window->audioStream) > targetQueuedBytes){
        SDL_Delay(1);
        return;
    }

    cpu.executeInstruction();
    std::vector<std::int16_t> audio;
    audio = apu.take_samples();

    if (!audio.empty() &&
        !SDL_PutAudioStreamData(
            window->audioStream,
            audio.data(),
            static_cast<int>(audio.size() * sizeof(std::int16_t)))) {
        throw std::runtime_error(SDL_GetError());
    }
    
    if(ppu.frame_ready()){
        window->drawFrame(ppu.framebuffer());
    }
}


void emulator::handleInput(SDL_Event button){
    if(button.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN){
        if(button.gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_RIGHT){
            pad.press(buttons::right);
        }
        
        if(button.gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_LEFT){
            pad.press(buttons::left);
        }
        
        if(button.gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_UP){
            pad.press(buttons::up);
        }
        
        if(button.gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_DOWN){
            pad.press(buttons::down);
        }
        
        if(button.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH){
            pad.press(buttons::a);
        }
        
        if(button.gbutton.button == SDL_GAMEPAD_BUTTON_EAST){
            pad.press(buttons::b);
        }
        
        if(button.gbutton.button == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER){
            pad.press(buttons::select);
        }
        
        if(button.gbutton.button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER){
            pad.press(buttons::start);
        }
    }
    
    if(button.type == SDL_EVENT_GAMEPAD_BUTTON_UP){
        if(button.gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_RIGHT){
            pad.release(buttons::right);
        }
        
        if(button.gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_LEFT){
            pad.release(buttons::left);
        }
        
        if(button.gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_UP){
            pad.release(buttons::up);
        }
        
        if(button.gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_DOWN){
            pad.release(buttons::down);
        }
        
        if(button.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH){
            pad.release(buttons::a);
        }
        
        if(button.gbutton.button == SDL_GAMEPAD_BUTTON_EAST){
            pad.release(buttons::b);
        }
        
        if(button.gbutton.button == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER){
            pad.release(buttons::select);
        }
        
        if(button.gbutton.button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER){
            pad.release(buttons::start);
        }
    }
}
