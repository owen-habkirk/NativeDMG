//
//  emulator.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 12/6/26.
//

#include "emulator.hpp"
#include "app.hpp"
#include "controlBindings.hpp"


emulator::emulator(const char* filepath, Window* windowInstance)
    : cartridge(MakeCartridge(filepath)),
    memory(std::move(cartridge)),
    timer(memory),
    cpu(memory)
{
    window = windowInstance;
    memory.setObjects(&timer, &ppu, &pad, &apu);
}

emulator::~emulator(){
    save();
}

void emulator::save(){
    memory.saveBatterySave();
}

void emulator::update(std::vector<SDL_Event> events, bool paused){
    for(const SDL_Event& event : events){
        if(event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || event.type == SDL_EVENT_GAMEPAD_BUTTON_UP || event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP){
            handleInput(event);
        }
    }

    const auto now = std::chrono::steady_clock::now();
    if(now - lastBatterySave >= std::chrono::seconds(5)){
        save();
        lastBatterySave = now;
    }

    if(paused){
        window->drawFrame(ppu.framebuffer(), true);
        return;
    }

    constexpr int targetQueuedBytes = static_cast<int>(gb::Apu::kSampleRate * 2 * sizeof(std::int16_t) / 10);

    if(SDL_GetAudioStreamQueued(window->audioStream) > targetQueuedBytes){
        SDL_Delay(1);
        return;
    }

    cpu.executeInstruction();
    std::vector<std::int16_t> audio = apu.take_samples();

    if(!audio.empty() &&
       !SDL_PutAudioStreamData(
           window->audioStream,
           audio.data(),
           static_cast<int>(audio.size() * sizeof(std::int16_t)))){
        throw std::runtime_error(SDL_GetError());
    }

    if(ppu.frame_ready()){
        window->drawFrame(ppu.framebuffer());
    }
}

void emulator::handleInput(SDL_Event button){
    if(button.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN){
        gamepadDown(button);
    }else if(button.type == SDL_EVENT_GAMEPAD_BUTTON_UP){
        gamepadUp(button);
    }else if(button.type == SDL_EVENT_KEY_DOWN){
        keyboardDown(button);
    }else if(button.type == SDL_EVENT_KEY_UP){
        keyboardUp(button);
    }
}

void emulator::keyboardDown(SDL_Event key){
    if(key.key.key == keyboardBinding_DPAD_RIGHT){
        pad.press(buttons::right);
    }
    
    if(key.key.key == keyboardBinding_DPAD_LEFT){
        pad.press(buttons::left);
    }
    
    if(key.key.key == keyboardBinding_DPAD_UP){
        pad.press(buttons::up);
    }
    
    if(key.key.key == keyboardBinding_DPAD_DOWN){
        pad.press(buttons::down);
    }
    
    if(key.key.key == keyboardBinding_A){
        pad.press(buttons::a);
    }
    
    if(key.key.key == keyboardBinding_B){
        pad.press(buttons::b);
    }
    
    if(key.key.key == keyboardBinding_SELECT){
        pad.press(buttons::select);
    }
    
    if(key.key.key == keyboardBinding_START){
        pad.press(buttons::start);
    }
}

void emulator::keyboardUp(SDL_Event key){
    if(key.key.key == keyboardBinding_DPAD_RIGHT){
        pad.release(buttons::right);
    }
    
    if(key.key.key == keyboardBinding_DPAD_LEFT){
        pad.release(buttons::left);
    }
    
    if(key.key.key == keyboardBinding_DPAD_UP){
        pad.release(buttons::up);
    }
    
    if(key.key.key == keyboardBinding_DPAD_DOWN){
        pad.release(buttons::down);
    }
    
    if(key.key.key == keyboardBinding_A){
        pad.release(buttons::a);
    }
    
    if(key.key.key == keyboardBinding_B){
        pad.release(buttons::b);
    }
    
    if(key.key.key == keyboardBinding_SELECT){
        pad.release(buttons::select);
    }
    
    if(key.key.key == keyboardBinding_START){
        pad.release(buttons::start);
    }
}

void emulator::gamepadDown(SDL_Event button){
    if(button.gbutton.button == gamepadBinding_DPAD_RIGHT){
        pad.press(buttons::right);
    }
    
    if(button.gbutton.button == gamepadBinding_DPAD_LEFT){
        pad.press(buttons::left);
    }
    
    if(button.gbutton.button == gamepadBinding_DPAD_UP){
        pad.press(buttons::up);
    }
    
    if(button.gbutton.button == gamepadBinding_DPAD_DOWN){
        pad.press(buttons::down);
    }
    
    if(button.gbutton.button == gamepadBinding_A){
        pad.press(buttons::a);
    }
    
    if(button.gbutton.button == gamepadBinding_B){
        pad.press(buttons::b);
    }
    
    if(button.gbutton.button == gamepadBinding_SELECT){
        pad.press(buttons::select);
    }
    
    if(button.gbutton.button == gamepadBinding_START){
        pad.press(buttons::start);
    }
}

void emulator::gamepadUp(SDL_Event button){
    if(button.gbutton.button == gamepadBinding_DPAD_RIGHT){
        pad.release(buttons::right);
    }
    
    if(button.gbutton.button == gamepadBinding_DPAD_LEFT){
        pad.release(buttons::left);
    }
    
    if(button.gbutton.button == gamepadBinding_DPAD_UP){
        pad.release(buttons::up);
    }
    
    if(button.gbutton.button == gamepadBinding_DPAD_DOWN){
        pad.release(buttons::down);
    }
    
    if(button.gbutton.button == gamepadBinding_A){
        pad.release(buttons::a);
    }
    
    if(button.gbutton.button == gamepadBinding_B){
        pad.release(buttons::b);
    }
    
    if(button.gbutton.button == gamepadBinding_SELECT){
        pad.release(buttons::select);
    }
    
    if(button.gbutton.button == gamepadBinding_START){
        pad.release(buttons::start);
    }
}
