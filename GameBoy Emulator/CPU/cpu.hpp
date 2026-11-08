//
//  cpu.hpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/7/26.
//
#pragma once
#include <cstdint>

struct CPU_REGISTERS{
    
    union{
        std::uint16_t af;
        struct{ std::uint8_t f; std::uint8_t a; };
    };
    
    union{
        std::uint16_t bc;
        struct{ std::uint8_t c; std::uint8_t b; };
    };
    
    union{
        std::uint16_t de;
        struct{ std::uint8_t e; std::uint8_t d; };
    };
    
    union{
        std::uint16_t hl;
        struct{ std::uint8_t l; std::uint8_t h; };
    };
    
    std::uint16_t SP;
    std::uint16_t PC;
    
};
