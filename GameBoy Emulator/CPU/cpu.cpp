//
//  cpu.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/7/26.
//
#include "cpu.hpp"


void CPU_Flags::setFlag(std::uint8_t flag, bool value){
    if(value){
        registers.f |= flag;
    }else{
        registers.f &= ~flag;
    }
    
    registers.f &= 0xF0;
}
