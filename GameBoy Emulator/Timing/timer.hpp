//
//  timer.hpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/26/26.
//

#pragma once
#include <cstdint>

class Timer{
private:
    std::uint16_t divider;
    
    std::uint8_t TIMA = 0;
    std::uint8_t TMA = 0;
    std::uint8_t TAC = 0;
    
public:
    void tick(int cycles);
};
