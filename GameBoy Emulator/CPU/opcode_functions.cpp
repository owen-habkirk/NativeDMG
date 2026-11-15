//
//  opcode_functions.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/14/26.
//

#include "cpu.hpp"

void CPU::rotate(std::uint16_t opcode) {
    switch ((opcode >> 3) & 0x03) {
        case 0: RLC(opcode); break;
        case 1: RRC(opcode); break;
        case 2: RL(opcode); break;
        case 3: RR(opcode); break;
    }
}

void CPU::RLC(std::uint16_t opcode){
    auto rotate = [this](std::uint8_t value) -> std::uint8_t{
        std::uint8_t carry = (value >> 7) & 1;
        std::uint8_t result = (value << 1) | carry;

        flags.set_Z(result == 0x00);
        flags.set_N(false);
        flags.set_H(false);
        flags.set_C(carry == 1);

        return result;
    };

    switch(opcode){
        case 0xCB00: registers.b = rotate(registers.b); break;
        case 0xCB01: registers.c = rotate(registers.c); break;
        case 0xCB02: registers.d = rotate(registers.d); break;
        case 0xCB03: registers.e = rotate(registers.e); break;
        case 0xCB04: registers.h = rotate(registers.h); break;
        case 0xCB05: registers.l = rotate(registers.l); break;
        case 0xCB06: {
            std::uint8_t value = memory.read(registers.hl);
            memory.write(registers.hl, rotate(value));
            break;
        }
        case 0xCB07: registers.a = rotate(registers.a); break;
    }
}

void CPU::RRC(std::uint16_t opcode){
    auto rotate = [this](std::uint8_t value) -> std::uint8_t{
        std::uint8_t carry = value & 1;
        std::uint8_t result = (value >> 1) | (carry << 7);
        
        flags.set_Z(result == 0x00);
        flags.set_N(false);
        flags.set_H(false);
        flags.set_C(carry != 0);
        
        return result;
    };
    
    switch(opcode){
        case 0xCB08: registers.b = rotate(registers.b); break;
        case 0xCB09: registers.c = rotate(registers.c); break;
        case 0xCB0A: registers.d = rotate(registers.d); break;
        case 0xCB0B: registers.e = rotate(registers.e); break;
        case 0xCB0C: registers.h = rotate(registers.h); break;
        case 0xCB0D: registers.l = rotate(registers.l); break;
        case 0xCB0E: {
            std::uint8_t value = memory.read(registers.hl);
            memory.write(registers.hl, rotate(value));
            break;
        }
        case 0xCB0F: registers.a = rotate(registers.a); break;
    }
}

void CPU::RL(std::uint16_t opcode){
    auto rotate = [this](std::uint8_t value) -> std::uint8_t{
        std::uint8_t old_carry = flags.get_C() ? 1 : 0;
        std::uint8_t new_carry = (value >> 7) & 1;
        std::uint8_t result = (value << 1) | old_carry;
        
        flags.set_Z(result == 0x00);
        flags.set_N(0);
        flags.set_H(0);
        flags.set_C(new_carry);
        
        return result;
    };
    
    switch(opcode){
        case 0xCB10: registers.b = rotate(registers.b); break;
        case 0xCB11: registers.c = rotate(registers.c); break;
        case 0xCB12: registers.d = rotate(registers.d); break;
        case 0xCB13: registers.e = rotate(registers.e); break;
        case 0xCB14: registers.h = rotate(registers.h); break;
        case 0xCB15: registers.l = rotate(registers.l); break;
        case 0xCB16:{
            std::uint8_t value = memory.read(registers.hl);
            memory.write(registers.hl, rotate(value));
            break;
        }
        case 0xCB17: registers.a = rotate(registers.a); break;
    }
}

void CPU::RR(std::uint16_t opcode){
    auto rotate = [this](std::uint8_t value) -> std::uint8_t{
        std::uint8_t old_carry = flags.get_C() ? 1 : 0;
        std::uint8_t new_carry = value & 1;
        std::uint8_t result = (value >> 1) | (old_carry << 7);
        
        flags.set_Z(result == 0x00);
        flags.set_N(false);
        flags.set_H(false);
        flags.set_C(new_carry != 0);
        
        return result;
    };
    
    switch(opcode){
        case 0xCB18: registers.b = rotate(registers.b); break;
        case 0xCB19: registers.c = rotate(registers.c); break;
        case 0xCB1A: registers.d = rotate(registers.d); break;
        case 0xCB1B: registers.e = rotate(registers.e); break;
        case 0xCB1C: registers.h = rotate(registers.h); break;
        case 0xCB1D: registers.l = rotate(registers.l); break;
        case 0xCB1E: {
            std::uint8_t value = memory.read(registers.hl);
            memory.write(registers.hl, rotate(value));
            break;
        }
        case 0xCB1F: registers.a = rotate(registers.a); break;
    }
}


void CPU::shift(std::uint16_t opcode){
    switch(((opcode & 0x00FF) >> 3) & 0x1F){
        case 4: SLA(opcode); break;
        case 5: SRA(opcode); break;
        case 7: SRL(opcode); break;
    }
}

void CPU::SLA(std::uint16_t opcode){
    auto shift = [this](std::uint8_t value) -> std::uint8_t{
        std::uint8_t carry = (value & 0x80) != 0;
        
        std::uint8_t result = value << 1;
        
        flags.set_Z(result == 0);
        flags.set_N(false);
        flags.set_H(false);
        flags.set_C(carry);
        
        return result;
    };
    
    switch(opcode){
        case 0xCB20: registers.b = shift(registers.b); break;
        case 0xCB21: registers.c = shift(registers.c); break;
        case 0xCB22: registers.d = shift(registers.d); break;
        case 0xCB23: registers.e = shift(registers.e); break;
        case 0xCB24: registers.h = shift(registers.h); break;
        case 0xCB25: registers.l = shift(registers.l); break;
        case 0xCB26:{
            std::uint8_t value = memory.read(registers.hl);
            memory.write(registers.hl, shift(value));
            break;
        }
        case 0xCB27: registers.a = shift(registers.a); break;
    }
}

void CPU::SRA(std::uint16_t opcode){
    auto shift = [this](std::uint8_t value) -> std::uint8_t{
        std::uint8_t carry = (value & 0x01) != 0;
        std::uint8_t result = (value >> 1) | (value & 0x80);
        
        flags.set_Z(result == 0);
        flags.set_N(false);
        flags.set_H(false);
        flags.set_C(carry);
        
        return result;
    };
    
    switch(opcode){
        case 0xCB28: registers.b = shift(registers.b); break;
        case 0xCB29: registers.c = shift(registers.c); break;
        case 0xCB2A: registers.d = shift(registers.d); break;
        case 0xCB2B: registers.e = shift(registers.e); break;
        case 0xCB2C: registers.h = shift(registers.h); break;
        case 0xCB2D: registers.l = shift(registers.l); break;
        case 0xCB2E:{
            std::uint8_t value = memory.read(registers.hl);
            memory.write(registers.hl, shift(value));
            break;
        }
        case 0xCB2F: registers.a = shift(registers.a); break;
    }
}

void CPU::SRL(std::uint16_t opcode){
    auto shift = [this](std::uint8_t value) -> std::uint8_t {
        std::uint8_t carry = (value & 0x01) != 0;
        std::uint8_t result = value >> 1;

        flags.set_Z(result == 0);
        flags.set_N(false);
        flags.set_H(false);
        flags.set_C(carry);

        return result;
    };

    switch(opcode){
        case 0xCB38: registers.b = shift(registers.b); break;
        case 0xCB39: registers.c = shift(registers.c); break;
        case 0xCB3A: registers.d = shift(registers.d); break;
        case 0xCB3B: registers.e = shift(registers.e); break;
        case 0xCB3C: registers.h = shift(registers.h); break;
        case 0xCB3D: registers.l = shift(registers.l); break;
        case 0xCB3E:{
            std::uint8_t value = memory.read(registers.hl);
            memory.write(registers.hl, shift(value));
            break;
        }
        case 0xCB3F: registers.a = shift(registers.a); break;
    }
}
