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
    
    const std::uint16_t opcode = fetch16();
    
    if(opcode == 0xCB){
        executeCBOpcode(fetch16());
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


