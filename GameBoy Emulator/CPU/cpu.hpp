//
//  cpu.hpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/7/26.
//
#pragma once
#include <cstdint>

struct CPU_Registers{
    
    union{
        std::uint16_t af; // Main accumalator, flags register
        struct{ std::uint8_t a; std::uint8_t f; };
    };
    
    union{
        std::uint16_t bc; // General purpose
        struct{ std::uint8_t c; std::uint8_t b; };
    };
    
    union{
        std::uint16_t de; // General Purpose
        struct{ std::uint8_t e; std::uint8_t d; };
    };
    
    union{
        std::uint16_t hl; // General purpose
        struct{ std::uint8_t l; std::uint8_t h; };
    };
    
    std::uint16_t SP; // stack pointer
    std::uint16_t PC; // program counter
    
    bool IME_state;
    bool halted;
    
};

class CPU_Flags{
private:
    
    static constexpr std::uint8_t Z = 1 << 7;
    static constexpr std::uint8_t N = 1 << 6;
    static constexpr std::uint8_t H = 1 << 5;
    static constexpr std::uint8_t C = 1 << 4;
    
    CPU_Registers& registers;
    
public:
    
    CPU_Flags(CPU_Registers& regs)
    : registers(regs) {}
    
    bool get_Z() const { return registers.f & Z; }
    bool get_N() const { return registers.f & N; }
    bool get_H() const { return registers.f & H; }
    bool get_C() const { return registers.f & C; }
    
    void setFlag(std::uint8_t flag, bool value);
    void clearFlags(){ registers.f = 0; }
    
};
