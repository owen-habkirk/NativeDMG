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
    if(haltBug){
        haltBug = false; // next fetch does not increment PC
    }else{
        ++registers.pc;
    }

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


int CPU::executeInstruction(){
    if(imeEnableDelay != 0 && --imeEnableDelay == 0){
        interrupts.IME = true;
    }
    if(handleInterrupts()){
        return 20;
    }
    if(halted){
        return 4;
    }

    const std::uint8_t opcode = fetch8();
    
    if(registers.pc < 0x0200){
        /*
        std::cout << "PC: " << std::hex
                  << (registers.pc - 1)
                  << " OPCODE: " << (int)opcode
                  << std::dec << '\n';
         */
    }

    if(opcode == 0xCB){
        const std::uint8_t cbOpcode = fetch8();
        return executeCBOpcode(static_cast<std::uint16_t>(0xCB00u | cbOpcode));
    }

    // 8-bit register-to-register loads & HALT (0x40..0x7F)
    if(opcode >= 0x40 && opcode <= 0x7F){
        if(opcode == 0x76){
            const std::uint8_t pending =
                interrupts.IE & interrupts.IF & 0x1F;

            if(!interrupts.IME && pending != 0){
                haltBug = true;
            } else {
                halted = true;
            }

            return 4;
        }

        execute8BitLoads(opcode);

        return ((opcode & 0x07) == 0x06 ||
                ((opcode >> 3) & 0x07) == 0x06) ? 8 : 4;
    }

    // ADD, ADC, SUB, SBC (0x80..0x9F) & CP (0xB8..0xBF)
    if((opcode >= 0x80 && opcode <= 0x9F) || (opcode >= 0xB8 && opcode <= 0xBF)){
        executeArithmetic(opcode);
        return (opcode & 0x07) == 0x06 ? 8 : 4;
    }

    // AND, XOR, OR (0xA0..0xB7)
    if(opcode >= 0xA0 && opcode <= 0xB7){
        executeBitwise(opcode);
        return (opcode & 0x07) == 0x06 ? 8 : 4;
    }

    switch(opcode){
        case 0x00: // NOP
            return 4;

        case 0x10: // STOP
            fetch8();
            return 4;

        // 16-bit loads & SP math
        case 0x01: case 0x11: case 0x21: case 0x31:
        case 0xF8:
            execute16BitLoads(opcode);
            return 12;
            
        case 0xF9:
            execute16BitLoads(opcode);
            return 8;
            
        case 0xE8:
            execute16BitLoads(opcode);
            return 16;
            
        case 0x08:
            execute16BitLoads(opcode);
            return 20;

        // 8-bit loads & High-RAM / I/O loads
        case 0x02: case 0x12:
        case 0x06: case 0x16: case 0x26:
        case 0x0A: case 0x1A:
        case 0x0E: case 0x1E: case 0x2E: case 0x3E:
        case 0x22: case 0x32: case 0x2A: case 0x3A:
        case 0xE2: case 0xF2:
            execute8BitLoads(opcode);
            return 8;
            
        case 0x36: case 0xE0: case 0xF0:
            execute8BitLoads(opcode);
            return 12;
            
        case 0xEA: case 0xFA:
            execute8BitLoads(opcode);
            return 16;
        // Immediate Arithmetic (ADD, ADC, SUB, SBC, CP d8)
        case 0xC6: case 0xCE: case 0xD6: case 0xDE: case 0xFE:
            executeArithmetic(opcode);
            return 8;

        // Immediate Bitwise (AND, XOR, OR d8)
        case 0xE6: case 0xEE: case 0xF6:
            executeBitwise(opcode);
            return 8;

        // 8-bit & 16-bit INC / DEC, ADD HL r16, DAA, SCF, CCF
        case 0x04: case 0x14: case 0x24: case 0x05:
        case 0x15: case 0x25: case 0x0C: case 0x1C:
        case 0x2C: case 0x3C: case 0x0D: case 0x1D:
        case 0x2D: case 0x3D: case 0x27: case 0x37: case 0x3F:
            executeArithmetic(opcode);
            return 4;
            
        case 0x03: case 0x13: case 0x23: case 0x33:
        case 0x09: case 0x19: case 0x29: case 0x39:
        case 0x0B: case 0x1B: case 0x2B: case 0x3B:
            executeArithmetic(opcode);
            return 8;
            
        case 0x34: case 0x35:
            executeArithmetic(opcode);
            return 12;
            
        // Accumulator rotates & CPL
        case 0x07: case 0x0F:
        case 0x17: case 0x1F:
            executeBitwise(opcode);
            return 4;

        case 0x2F: CPL(); return 4;

        // Jumps
        case 0xE9:
            executeJumps(opcode);
            return 4;
            
        case 0x18:
            executeJumps(opcode);
            return 12;
            
        case 0x20: case 0x28: case 0x30: case 0x38:
            return executeJumps(opcode) ? 12 : 8;
            
        case 0xC2: case 0xCA: case 0xD2: case 0xDA:
            return executeJumps(opcode) ? 16 : 12;
            
        case 0xC3: executeJumps(opcode); return 16;

        // Calls & RST
        case 0xCD:
            executeCalls(opcode);
            return 24;
            
        case 0xC4: case 0xCC: case 0xD4: case 0xDC:
            return executeCalls(opcode) ? 24 : 12;
            
        case 0xC7: case 0xCF: case 0xD7: case 0xDF:
        case 0xE7: case 0xEF: case 0xF7: case 0xFF:
            executeCalls(opcode);
            return 16;
            
        // Returns
        case 0xC9: case 0xD9:
            executeReturns(opcode);
            return 16;
            
        case 0xC0: case 0xC8: case 0xD8: case 0xD0:
            return executeReturns(opcode) ? 20 : 8;
            
        // PUSH / POP
        case 0xC1: case 0xD1: case 0xE1: case 0xF1:
            executeStackOperations(opcode);
            return 12;
            
        case 0xC5: case 0xD5: case 0xE5: case 0xF5:
            executeStackOperations(opcode);
            return 16;
            
        // DI / EI
        case 0xF3:
            interrupts.IME = false;
            imeEnableDelay = 0;
            return 4;

        case 0xFB:
            imeEnableDelay = 2;
            return 4;

        default:
            std::cerr << "UNIMPLEMENTED OPCODE: 0x" << std::hex << static_cast<int>(opcode) << std::dec << '\n';
            throw;
    }
}

bool CPU::handleInterrupts(){
    const std::uint8_t pending = interrupts.IE & interrupts.IF & 0x1F;
    
    if(pending == 0){
        return false;
    }
    
    halted = false;
    
    if(!interrupts.IME){
        return false;
    }
    
    interrupts.IME = false;
    
    for(int i = 0; i < 5; i++){
        if(pending & (1 << i)){
            interrupts.IF &= ~(1 << i);
            push16(registers.pc);
            registers.pc = static_cast<std::uint16_t>(0x40 + i * 8);
            
            return true;
        }
    }
    return false;
}

