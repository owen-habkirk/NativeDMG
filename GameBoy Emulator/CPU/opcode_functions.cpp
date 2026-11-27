//
//  opcode_functions.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/14/26.
//

#include "cpu.hpp"

int CPU::executeCBOpcode(std::uint16_t opcode){
    const int opGroup = (opcode >> 3) & 0x1F;
    const int target = opcode & 0x07;
    switch(opGroup){
        case 0: case 1:
        case 2: case 3:
            rotate(opcode);
            break;
            
        case 4: case 5:
        case 7:
            shift(opcode);
            break;
            
        case 6:
            swap(opcode);
            break;
            
        case 8: case 9:
        case 10: case 11:
        case 12: case 13:
        case 14: case 15:
            bit(opcode);
            return target == 6 ? 12 : 8;
            
        case 16: case 17:
        case 18: case 19:
        case 20: case 21:
        case 22: case 23:
            res(opcode);
            break;
            
        case 24: case 25:
        case 26: case 27:
        case 28: case 29:
        case 30: case 31:
            set(opcode);
            break;
    }
    return target == 6 ? 16 : 8;
}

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
        
        flags.set_Z(result == 0x00);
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

void CPU::swap(std::uint16_t opcode){
    auto swap_bit = [this](std::uint8_t value) -> std::uint8_t{
        std::uint8_t result = ((value & 0x0F) << 4) | ((value & 0xF0) >> 4);
        
        flags.set_Z(result == 0x00);
        flags.set_N(false);
        flags.set_H(false);
        flags.set_C(false);
        
        return result;
    };
    
    switch(opcode){
        case 0xCB30: registers.b = swap_bit(registers.b); break;
        case 0xCB31: registers.c = swap_bit(registers.c); break;
        case 0xCB32: registers.d = swap_bit(registers.d); break;
        case 0xCB33: registers.e = swap_bit(registers.e); break;
        case 0xCB34: registers.h = swap_bit(registers.h); break;
        case 0xCB35: registers.l = swap_bit(registers.l); break;
        case 0xCB36:{
            std::uint8_t value = memory.read(registers.hl);
            memory.write(registers.hl, swap_bit(value));
            break;
        }
        case 0xCB37: registers.a = swap_bit(registers.a); break;
    }
}

void CPU::bit(std::uint16_t opcode){
    std::uint8_t bit_index = (opcode >> 3) & 0x07;
    std::uint8_t value = 0;
    
    switch(opcode & 0x07){
        case 0: value = registers.b; break;
        case 1: value = registers.c; break;
        case 2: value = registers.d; break;
        case 3: value = registers.e; break;
        case 4: value = registers.h; break;
        case 5: value = registers.l; break;
        case 6: value = memory.read(registers.hl); break;
        case 7: value = registers.a; break;
    }
    
    flags.set_Z((value & (1 << bit_index)) == 0);
    flags.set_N(false);
    flags.set_H(true);
}

void CPU::res(std::uint16_t opcode){
    std::uint16_t bit_index = (opcode >> 3) & 0x07;
    auto reset = [bit_index](std::uint8_t value) -> std::uint8_t{
        return value & ~(1U << bit_index);
    };
    switch(opcode & 0x07){
        case 0: registers.b = reset(registers.b); break;
        case 1: registers.c = reset(registers.c); break;
        case 2: registers.d = reset(registers.d); break;
        case 3: registers.e = reset(registers.e); break;
        case 4: registers.h = reset(registers.h); break;
        case 5: registers.l = reset(registers.l); break;
        case 6:{
            std::uint8_t value = memory.read(registers.hl);
            memory.write(registers.hl, reset(value));
            break;
        }
        case 7: registers.a = reset(registers.a); break;
    }
}

void CPU::set(std::uint16_t opcode){
    std::uint16_t bit_index = (opcode >> 3) & 0x07;
    auto set_bit = [bit_index](std::uint8_t value) -> std::uint8_t{
        return value | (1U << bit_index);
    };
    switch(opcode & 0x07){
        case 0: registers.b = set_bit(registers.b); break;
        case 1: registers.c = set_bit(registers.c); break;
        case 2: registers.d = set_bit(registers.d); break;
        case 3: registers.e = set_bit(registers.e); break;
        case 4: registers.h = set_bit(registers.h); break;
        case 5: registers.l = set_bit(registers.l); break;
        case 6:{
            std::uint8_t value = memory.read(registers.hl);
            memory.write(registers.hl, set_bit(value));
            break;
        }
        case 7: registers.a = set_bit(registers.a); break;
    }
}
