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
    const auto value = memory.read(registers.pc);
    ++registers.pc;
    return value;
}

std::uint16_t CPU::fetch16(){
    const auto low = fetch8();
    const auto high = fetch8();
    return static_cast<std::uint16_t>(low | (high << 8));
}

void CPU::write_r8(std::uint8_t index, std::uint8_t value){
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
}

std::uint8_t CPU::read_r8(std::uint8_t index){
    switch(index){
        case 0: return registers.b;
        case 1: return registers.c;
        case 2: return registers.d;
        case 3: return registers.e;
        case 4: return registers.h;
        case 5: return registers.l;
        case 6: return memory.read(registers.hl);
        case 7: return registers.a;
        default: return 0;
    }
}

void CPU::write16(std::uint16_t address, std::uint16_t value){
    memory.write(address, value & 0xFF);
    memory.write(address + 1, (value >> 8) & 0xFF);
}

void CPU::write_r16_sp(std::uint8_t index, std::uint16_t value){
    switch(index){
        case 0: registers.bc = value; break;
        case 1: registers.de = value; break;
        case 2: registers.hl = value; break;
        case 3: registers.sp = value; break;
    }
}

std::uint16_t CPU::read_r16_af(std::uint8_t index){
    switch(index){
        case 0: return registers.bc;
        case 1: return registers.de;
        case 2: return registers.hl;
        case 3: return registers.af;
    }
    return 0;
}

void CPU::write_r16_af(std::uint8_t index, std::uint16_t value){
    switch(index){
        case 0: registers.bc = value; break;
        case 1: registers.de = value; break;
        case 2: registers.hl = value; break;
        case 3: registers.af = value & 0xFFF0; break;
    }
}

void CPU::push16(std::uint16_t value){
    memory.write(--registers.sp, (value >> 8) & 0xFF);
    memory.write(--registers.sp, value & 0xFF);
}

std::uint16_t CPU::pop16(){
    std::uint8_t lo = memory.read(registers.sp++);
    std::uint8_t hi = memory.read(registers.sp++);
    return lo | (static_cast<std::uint16_t>(hi) << 8);
}


void CPU::executeInstruction(){
    if(registers.halted){
        return;
    }

    const std::uint8_t opcode = fetch8();

    if(opcode == 0xCB){
        const std::uint8_t cbOpcode = fetch8();
        executeCBOpcode(static_cast<std::uint16_t>(0xCB00u | cbOpcode));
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
            std::cerr << "UNIMPLEMENTED OPCODE: 0x" << std::hex << static_cast<int>(opcode) << std::dec << '\n';
            return;
    }
}

