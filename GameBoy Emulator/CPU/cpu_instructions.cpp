//
//  cpu_instructions.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/15/26.
//

#include "cpu.hpp"

bool CPU::execute8BitLoads(std::uint8_t opcode){
    if((opcode & 0xC0) == 0x40 && opcode != 0x76){
        std::uint8_t index = (opcode >> 3) & 0x07;
        std::uint8_t src = opcode & 0x07;
        write_r8(index, read_r8(src));
        return true;
    }
    
    if((opcode & 0xC7) == 0x06){
        std::uint8_t index = (opcode >> 3) & 0x07;
        write_r8(index, fetch8());
        return true;
    }
    
    switch(opcode){
        case 0x02: memory.write(registers.bc, registers.a); return true;
        case 0x0A: registers.a = memory.read(registers.bc); return true;
        case 0x12: memory.write(registers.de, registers.a); return true;
        case 0x1A: registers.a = memory.read(registers.de); return true;
            
        case 0x22: memory.write(registers.hl, registers.a); registers.hl = registers.hl + 1; return true;
        case 0x2A: registers.a = memory.read(registers.hl); registers.hl = registers.hl + 1; return true;
        case 0x32: memory.write(registers.hl, registers.a); registers.hl = registers.hl - 1; return true;
        case 0x3A: registers.a = memory.read(registers.hl); registers.hl = registers.hl - 1; return true;
            
        case 0xE0: memory.write(0xFF00 | fetch8(), registers.a);    return true;
        case 0xF0: registers.a = memory.read(0xFF00 | fetch8());    return true;
        case 0xE2: memory.write(0xFF00 | registers.c, registers.a); return true;
        case 0xF2: registers.a = memory.read(0xFF00 | registers.c); return true;
            
        case 0xEA:{
            std::uint8_t value_1 = fetch8();
            std::uint8_t value_2 = fetch8();
            std::uint16_t address = value_1 | (value_2 << 8);
            memory.write(address, registers.a);
            return true;
        }
        case 0xFA:{
            std::uint16_t address = fetch8() | (fetch8() << 8);
            registers.a = memory.read(address);
            return true;
        }
    }
    
    return false;
}

bool CPU::execute16BitLoads(std::uint8_t opcode){
    {
        std::uint8_t index = (opcode >> 4) & 0x03;
        auto opcode_value = opcode & 0xCF;
        
        switch(opcode_value){
            case 0x01:
                write_r16_sp(index, fetch16());
                return true;
                
            case 0xC1:
                write_r16_af(index, pop16());
                return true;
                
            case 0xC5:
                push16(read_r16_af(index));
                return true;
        }
    }
    
    switch(opcode){
        case 0x08:
            write16(fetch16(), registers.sp);
            return true;
            
        case 0xF8:{
            std::int8_t offset = static_cast<std::int8_t>(fetch8());
            std::uint16_t sp = registers.sp;
            
            flags.set_Z(false);
            flags.set_N(false);
            flags.set_H(((sp & 0x0F) + (offset & 0x0F)) > 0x0F);
            flags.set_C(((sp & 0x0F) + (offset & 0xFF)) > 0x0F);
            
            registers.hl = sp + offset;
            return true;
        }
            
        case 0xF9:
            registers.sp = registers.hl;
            return true;
    }
    
    return false;
}
