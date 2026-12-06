//
//  joypad.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 12/4/26.
//

#include "joypad.hpp"


void joypad::press(buttons button){
    auto oldState = getInputLines();
    
    std::uint8_t mask = 1u << static_cast<unsigned>(button);
    values &= ~mask;
    
    checkInterrupt(oldState);
}

void joypad::release(buttons button){
    auto oldState = getInputLines();
    
    std::uint8_t mask = 1u << static_cast<unsigned>(button);
    values |= mask;
    
    checkInterrupt(oldState);
}

std::uint8_t joypad::getInputLines() const {
    std::uint8_t result = 0x0F;
    
    if(!(selection & 0x10)){
        result &= values & 0x0F;
    }
    
    if(!(selection & 0x20)){
        result &= (values >> 4) & 0x0F;
    }
    
    return result;
}

void joypad::checkInterrupt(std::uint8_t oldState){
    std::uint8_t newState = getInputLines();
    
    if((oldState & ~newState) & 0x0F){
        if(interruptCallback){
            interruptCallback();
        }
    }
}

void joypad::setInterruptCallback(std::function<void()> callback){
    interruptCallback = callback;
}

void joypad::write(std::uint8_t value){
    auto oldState = getInputLines();
    
    selection = value & 0x30;
    
    checkInterrupt(oldState);
}

std::uint8_t joypad::read() const {
    return 0xC0 | selection | getInputLines();
}
