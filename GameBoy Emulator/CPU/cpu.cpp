//
//  cpu.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/7/26.
//
#include "cpu.hpp"
#include <iostream>

void CPU_Flags::setFlag(std::uint8_t flag, bool value){
    if(value){
        registers.f |= flag;
    }else{
        registers.f &= ~flag;
    }
    registers.f &= 0xF0;
}





std::uint8_t CPU::fetch8(){
    const auto value = memory.read(registers.PC);
    ++registers.PC;
    return value;
}

std::uint16_t CPU::fetch16(){
    const auto low = fetch8();
    const auto high = fetch8();
    return static_cast<std::uint16_t>(low | (high << 8));
}

void CPU::executeInstruction(){
    if(registers.halted){
        return;
    }
    
    const std::uint8_t opcode = fetch8();
    
    if(opcode == 0xCB){
        executeCBOpcode(fetch8());
        return;
    }
    
    if(opcode >= 0x40 && opcode <= 0x7F){
        if(opcode == 0x76){
            registers.halted = true;
        }else{
            execute8BitLoads(opcode);
        }
        return;
    }
    
    if(opcode >= 0x80 && opcode <= 0xBF){
        executeArithmetic(opcode);
        return;
    }
    
    switch(opcode){
        case 0x00:
            return;
            
        case 0x01:
        case 0x11:
        case 0x21:
        case 0x31:
        case 0x08:
            execute16BitLoads(opcode);
            return;
            
        case 0x02: case 0x12:
        case 0x06: case 0x16:
        case 0x0A: case 0x1A:
        case 0x0E: case 0x1E:
        case 0x2E: case 0x3E:
        case 0x2A: case 0x3A:
        case 0x26: case 0x36:
        case 0x22: case 0x32:
            execute8BitLoads(opcode);
            return;
            
        case 0x18: case 0x20:
        case 0x28: case 0x30:
        case 0x38: case 0xC2:
        case 0xC3: case 0xCA:
        case 0xD2: case 0xDA:
        case 0xE9:
            executeJumps(opcode);
            return;
            
        default:
            std::cerr << "UNIMPLEMENTED OPCODE: " << opcode << '\n';
            return;
    }
}

void CPU::executeCBOpcode(std::uint8_t opcode){
    const int regIndex = opcode & 0x07;
    const int opGroup = (opcode >> 3) & 0x1F;
    
    auto readReg8 = [&](std::uint8_t index) -> std::uint8_t{
        switch(index){
            case 0: return registers.b;
            case 1: return registers.c;
            case 2: return registers.d;
            case 3: return registers.e;
            case 4: return registers.h;
            case 5: return registers.l;
            case 6: return memory.read(registers.hl);
            case 7: return registers.a;
        }
        return 0;
    };
    
    auto writeReg8 = [&](std::uint8_t index, std::uint8_t value){
        switch(index){
            case 0: registers.b = value; break;
            case 1: registers.c = value; break;
            case 2: registers.d = value; break;
            case 3: registers.e = value; break;
            case 4: registers.h = value; break;
            case 5: registers.l = value; break;
            case 6: memory.write(registers.hl, value); break;
            case 7: registers.a = value; break;
        }
    };
    
    switch(opGroup){
        case 0xCB:
            rotate(opcode);
        
            
    }
    
}
