//
//  timer.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/26/26.
//

#include "timer.hpp"
#include "../Memory Bus/bus.hpp"

bool Timer::timerSignal(){
    if(!(TAC & 0x04)){
        return false;
    }
    
    int bit = 0;
    
    switch(TAC & 0x03){
        case 0: bit = 9; break;
        case 1: bit = 3; break;
        case 2: bit = 5; break;
        case 3: bit = 7; break;
    }
    return ((divider & (1 << bit)) != 0);
}

void Timer::incrementTIMA(){
    if(overflowDelay >= 0){
        return;
    }
    if(TIMA == 0xFF){
        TIMA = 0x00;
        overflowDelay = 4;
    }else{
        TIMA++;
    }
}

bool Timer::isOverflowPending() const {
    return overflowDelay >= 0;
}

void Timer::tick(){
    if(isOverflowPending()){
        overflowDelay--;
        
        if(overflowDelay == 0){
            TIMA = TMA;
            memory.requestInterrupt(2);
            overflowDelay = -1;
        }
    }
    
    const bool oldTimerSignal = timerSignal();
    const bool oldApuSignal = (divider & 0x1000) != 0;

    ++divider;

    if(oldTimerSignal && !timerSignal()){
        incrementTIMA();
    }

    if(oldApuSignal && (divider & 0x1000) == 0){
        memory.clockApuFrameSequencer();
    }
}

void Timer::writeDIV(){
    const bool oldTimerSignal = timerSignal();
    const bool oldApuSignal = (divider & 0x1000) != 0;

    divider = 0;

    if(oldTimerSignal && !timerSignal()){
        incrementTIMA();
    }

    if(oldApuSignal){
        memory.clockApuFrameSequencer();
    }
}

void Timer::writeTAC(std::uint8_t value){
    bool oldSignal = timerSignal();
    TAC = value & 0x07;
    bool newSignal = timerSignal();
    
    if(oldSignal && !newSignal){
        incrementTIMA();
    }
}

void Timer::writeTIMA(std::uint8_t value){
    if(overflowDelay == 1){
        return;
    }
    
    TIMA = value;
    
    if(overflowDelay > 1){
        overflowDelay = NO_OVERFLOW;
    }
}

void Timer::writeTMA(std::uint8_t value){
    TMA = value;
}

std::uint8_t Timer::readTIMA(){
    return  TIMA;
}

std::uint8_t Timer::readTMA(){
    return TMA;
}

std::uint8_t Timer::readTAC(){
    return TAC | 0xF8;
}

std::uint8_t Timer::readDIV(){
    return divider >> 8;
}
