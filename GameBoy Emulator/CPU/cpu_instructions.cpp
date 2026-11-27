//
//  cpu_instructions.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/15/26.
//

#include "cpu.hpp"
#include <iostream>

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
            std::uint16_t address = fetch16();

            if(address == 0xFF01 || address == 0xFF02){
                std::cout << "\nPC: " << std::hex << registers.pc
                          << " A: " << (int)registers.a
                          << " ADDRESS: " << address
                          << std::dec << '\n';
            }

            memory.write(address, registers.a);
            return true;
        }
        case 0xFA:{
            std::uint8_t value_1 = fetch8();
            std::uint8_t value_2 = fetch8();
            std::uint16_t address = value_1 | (value_2 << 8);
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
            flags.set_C(((sp & 0xFF) + (offset & 0xFF)) > 0xFF);
            
            registers.hl = sp + offset;
            return true;
        }
            
        case 0xE8:{
            std::uint8_t e8 = memory.read(registers.pc++);
            std::uint16_t result = registers.sp + static_cast<std::int8_t>(e8);
            
            flags.set_Z(false);
            flags.set_N(false);
            flags.set_H(((registers.sp & 0x0F) + (e8 & 0x0F)) > 0x0F);
            flags.set_C(((registers.sp & 0xFF) + e8) > 0xFF);
            
            registers.sp = result;
            break;
        }
            
        case 0xF9:
            registers.sp = registers.hl;
            return true;
    }
    
    return false;
}

void CPU::ADD(std::uint8_t operand){
    std::uint16_t result = registers.a + operand;
    
    flags.set_Z((result & 0xFF) == 0);
    flags.set_N(false);
    flags.set_H((((registers.a & 0xF) + (operand & 0xF)) & 0x10) != 0);
    flags.set_C(result > 0xFF);
    
    registers.a = result & 0xFF;
}

void CPU::ADC(std::uint8_t operand){
    std::uint16_t result = registers.a + operand + flags.get_C();
    
    flags.set_Z((result & 0xFF) == 0);
    flags.set_N(false);
    flags.set_H((((registers.a & 0xF) + (operand & 0xF) + flags.get_C()) & 0x10) != 0);
    flags.set_C(result > 0xFF);
    
    registers.a = result & 0xFF;
}

void CPU::SUB(std::uint8_t operand){
    std::int16_t result = registers.a - operand;
    
    flags.set_Z((result & 0xFF) == 0);
    flags.set_N(true);
    flags.set_H((((registers.a & 0xF) - (operand & 0xF)) & 0x10) != 0);
    flags.set_C(result < 0);
    
    registers.a = result & 0xFF;
}

void CPU::SBC(std::uint8_t operand){
    std::int16_t result = registers.a - operand - flags.get_C();
    
    flags.set_Z((result & 0xFF) == 0);
    flags.set_N(true);
    flags.set_H((((registers.a & 0xF) - (operand & 0xF) - flags.get_C()) & 0x10) != 0);
    flags.set_C(result < 0);
    
    registers.a = result & 0xFF;
}

void CPU::INC16(std::uint8_t opcode){
    switch(opcode){
        case 0x03: registers.bc += 1; break;
        case 0x13: registers.de += 1; break;
        case 0x23: registers.hl += 1; break;
        case 0x33: registers.sp += 1; break;
    }
}

void CPU::INC8(std::uint8_t opcode){
    auto inc = [this](std::uint8_t value) -> std::uint8_t{
        std::uint8_t result = value + 1;
        
        flags.set_Z(result == 0x00);
        flags.set_N(false);
        flags.set_H((value & 0x0F) == 0x0F);
        
        return result;
    };
    
    switch(opcode){
        case 0x04: registers.b = inc(registers.b); break;
        case 0x0C: registers.c = inc(registers.c); break;
        case 0x14: registers.d = inc(registers.d); break;
        case 0x1C: registers.e = inc(registers.e); break;
        case 0x24: registers.h = inc(registers.h); break;
        case 0x2C: registers.l = inc(registers.l); break;
        case 0x34:{
            std::uint8_t value = memory.read(registers.hl);
            memory.write(registers.hl, inc(value));
            break;
        }
        case 0x3C: registers.a = inc(registers.a); break;
    }
}

void CPU::DEC16(std::uint8_t opcode){
    switch(opcode){
        case 0x0B: registers.bc -= 1; break;
        case 0x1B: registers.de -= 1; break;
        case 0x2B: registers.hl -= 1; break;
        case 0x3B: registers.sp -= 1; break;
    }
}

void CPU::DEC8(std::uint8_t opcode){
    auto dec = [this](std::uint8_t value) -> std::uint8_t{
        std::uint8_t result = value - 1;
        
        flags.set_Z(result == 0x00);
        flags.set_N(true);
        flags.set_H((value & 0x0F) == 0x00);
        
        return result;
    };
    
    switch(opcode){
        case 0x05: registers.b = dec(registers.b); break;
        case 0x0D: registers.c = dec(registers.c); break;
        case 0x15: registers.d = dec(registers.d); break;
        case 0x1D: registers.e = dec(registers.e); break;
        case 0x25: registers.h = dec(registers.h); break;
        case 0x2D: registers.l = dec(registers.l); break;
        case 0x35:{
            std::uint8_t value = memory.read(registers.hl);
            memory.write(registers.hl, dec(value));
            break;
        }
        case 0x3D: registers.a = dec(registers.a); break;
    }
}

void CPU::ADD_HL16(std::uint16_t value){
    std::uint32_t result = registers.hl + value;
    
    flags.set_N(false);
    flags.set_H(((registers.hl & 0x0FFF) + (value & 0x0FFF)) & 0x1000);
    flags.set_C(result > 0xFFFF);
    
    registers.hl = static_cast<std::uint16_t>(result);
}

void CPU::DAA(){
    std::uint8_t a = registers.a;
    std::uint8_t correction = 0;
    bool carry = flags.get_C();

    if(!flags.get_N()){
        if(flags.get_H() || (a & 0x0F) > 0x09){
            correction |= 0x06;
        }
        if(carry || a > 0x99){
            correction |= 0x60;
            carry = true;
        }

        a += correction;
    }else{
        if(flags.get_H()){
            correction |= 0x06;
        }
        if(carry){
            correction |= 0x60;
        }

        a -= correction;
    }

    registers.a = a;
    flags.set_Z(a == 0);
    flags.set_H(false);
    flags.set_C(carry);
}

void CPU::SCF(){
    flags.set_N(false);
    flags.set_H(false);
    flags.set_C(true);
}

void CPU::CCF(){
    flags.set_N(false);
    flags.set_H(false);
    flags.set_C(!flags.get_C());
}

void CPU::CP(std::uint8_t opcode){
    auto cp = [this](std::uint8_t reg){
        std::uint8_t result = registers.a - reg;
        
        flags.set_Z(result == 0x0000);
        flags.set_N(true);
        flags.set_H((registers.a & 0x0F) < (reg & 0x0F));
        flags.set_C(registers.a < reg);
    };
    
    switch(opcode){
        case 0xB8: cp(registers.b); break;
        case 0xB9: cp(registers.c); break;
        case 0xBA: cp(registers.d); break;
        case 0xBB: cp(registers.e); break;
        case 0xBC: cp(registers.h); break;
        case 0xBD: cp(registers.l); break;
        case 0xBE: cp(memory.read(registers.hl)); break;
        case 0xBF: cp(registers.a); break;
    }
}

void CPU::executeArithmetic(std::uint8_t opcode){
    switch(opcode){
        case 0xB8: CP(opcode); break;
        case 0xB9: CP(opcode); break;
        case 0xBA: CP(opcode); break;
        case 0xBB: CP(opcode); break;
        case 0xBC: CP(opcode); break;
        case 0xBD: CP(opcode); break;
        case 0xBE: CP(opcode); break;
        case 0xBF: CP(opcode); break;
            
        case 0x03: INC16(opcode); break;
        case 0x13: INC16(opcode); break;
        case 0x23: INC16(opcode); break;
        case 0x33: INC16(opcode); break;
            
        case 0x04: INC8(opcode); break;
        case 0x0C: INC8(opcode); break;
        case 0x14: INC8(opcode); break;
        case 0x1C: INC8(opcode); break;
        case 0x24: INC8(opcode); break;
        case 0x2C: INC8(opcode); break;
        case 0x34: INC8(opcode); break;
        case 0x3C: INC8(opcode); break;
            
        case 0x05: DEC8(opcode); break;
        case 0x0D: DEC8(opcode); break;
        case 0x15: DEC8(opcode); break;
        case 0x1D: DEC8(opcode); break;
        case 0x25: DEC8(opcode); break;
        case 0x2D: DEC8(opcode); break;
        case 0x35: DEC8(opcode); break;
        case 0x3D: DEC8(opcode); break;
            
        case 0x0B: DEC16(opcode); break;
        case 0x1B: DEC16(opcode); break;
        case 0x2B: DEC16(opcode); break;
        case 0x3B: DEC16(opcode); break;
            
        case 0x09: ADD_HL16(registers.bc); break;
        case 0x19: ADD_HL16(registers.de); break;
        case 0x29: ADD_HL16(registers.hl); break;
        case 0x39: ADD_HL16(registers.sp); break;
            
        case 0x27: DAA(); break;
        case 0x37: SCF(); break;
        case 0x3F: CCF(); break;
            
        case 0x80: ADD(registers.b); break;
        case 0x81: ADD(registers.c); break;
        case 0x82: ADD(registers.d); break;
        case 0x83: ADD(registers.e); break;
        case 0x84: ADD(registers.h); break;
        case 0x85: ADD(registers.l); break;
        case 0x86: ADD(memory.read(registers.hl)); break;
        case 0x87: ADD(registers.a); break;
            
        case 0x88: ADC(registers.b); break;
        case 0x89: ADC(registers.c); break;
        case 0x8A: ADC(registers.d); break;
        case 0x8B: ADC(registers.e); break;
        case 0x8C: ADC(registers.h); break;
        case 0x8D: ADC(registers.l); break;
        case 0x8E: ADC(memory.read(registers.hl)); break;
        case 0x8F: ADC(registers.a); break;
            
        case 0x90: SUB(registers.b); break;
        case 0x91: SUB(registers.c); break;
        case 0x92: SUB(registers.d); break;
        case 0x93: SUB(registers.e); break;
        case 0x94: SUB(registers.h); break;
        case 0x95: SUB(registers.l); break;
        case 0x96: SUB(memory.read(registers.hl)); break;
        case 0x97: SUB(registers.a); break;
            
        case 0x98: SBC(registers.b); break;
        case 0x99: SBC(registers.c); break;
        case 0x9A: SBC(registers.d); break;
        case 0x9B: SBC(registers.e); break;
        case 0x9C: SBC(registers.h); break;
        case 0x9D: SBC(registers.l); break;
        case 0x9E: SBC(memory.read(registers.hl)); break;
        case 0x9F: SBC(registers.a); break;
            
        case 0xC6: ADD(fetch8()); break;
        case 0xCE: ADC(fetch8()); break;
        case 0xD6: SUB(fetch8()); break;
        case 0xDE: SBC(fetch8()); break;
            
        case 0xFE:{
            std::uint8_t value = fetch8();
            flags.set_Z(registers.a == value);
            flags.set_N(true);
            flags.set_H((registers.a & 0x0F) < (value & 0x0F));
            flags.set_C(registers.a < value);
            break;
        }
    }
}

void CPU::AND(std::uint8_t value){
    registers.a &= value;
    
    flags.set_Z(registers.a == 0);
    flags.set_N(false);
    flags.set_H(true);
    flags.set_C(false);
}

void CPU::OR(std::uint8_t value){
    registers.a |= value;
    
    flags.set_Z(registers.a == 0);
    flags.set_N(false);
    flags.set_H(false);
    flags.set_C(false);
}

void CPU::XOR(std::uint8_t value){
    registers.a ^= value;
    
    flags.set_Z(registers.a == 0);
    flags.set_N(false);
    flags.set_H(false);
    flags.set_C(false);
}

void CPU::CPL(){
    registers.a = ~registers.a;
    
    flags.set_N(true);
    flags.set_H(true);
}

void CPU::RLCA(){
    std::uint8_t carry = (registers.a >> 7) & 1;
    
    registers.a = (registers.a << 1) | carry;
    
    flags.set_Z(false);
    flags.set_N(false);
    flags.set_H(false);
    flags.set_C(carry);
}

void CPU::RRCA(){
    std::uint8_t carry = registers.a & 1;
    
    registers.a = (registers.a >> 1) | (carry << 7);
    
    flags.set_Z(false);
    flags.set_N(false);
    flags.set_H(false);
    flags.set_C(carry);
}

void CPU::RLA(){
    std::uint8_t old_carry = flags.get_C();
    std::uint8_t new_carry = (registers.a >> 7) & 1;
    
    registers.a = (registers.a << 1) | old_carry;
    
    flags.set_Z(false);
    flags.set_N(false);
    flags.set_H(false);
    flags.set_C(new_carry);
}

void CPU::RRA(){
    std::uint8_t old_carry = flags.get_C();
    std::uint8_t new_carry = registers.a & 1;
    
    registers.a = (registers.a >> 1) | (old_carry << 7);
    
    flags.set_Z(false);
    flags.set_N(false);
    flags.set_H(false);
    flags.set_C(new_carry);
}

void CPU::executeBitwise(std::uint8_t opcode){
    switch(opcode){
        case 0xA0: AND(registers.b); break;
        case 0xA1: AND(registers.c); break;
        case 0xA2: AND(registers.d); break;
        case 0xA3: AND(registers.e); break;
        case 0xA4: AND(registers.h); break;
        case 0xA5: AND(registers.l); break;
        case 0xA6: AND(memory.read(registers.hl)); break;
        case 0xA7: AND(registers.a); break;
        case 0xE6: AND(fetch8()); break;
            
        case 0xA8: XOR(registers.b); break;
        case 0xA9: XOR(registers.c); break;
        case 0xAA: XOR(registers.d); break;
        case 0xAB: XOR(registers.e); break;
        case 0xAC: XOR(registers.h); break;
        case 0xAD: XOR(registers.l); break;
        case 0xAE: XOR(memory.read(registers.hl)); break;
        case 0xAF: XOR(registers.a); break;
        case 0xEE: XOR(fetch8()); break;
            
        case 0xB0: OR(registers.b); break;
        case 0xB1: OR(registers.c); break;
        case 0xB2: OR(registers.d); break;
        case 0xB3: OR(registers.e); break;
        case 0xB4: OR(registers.h); break;
        case 0xB5: OR(registers.l); break;
        case 0xB6: OR(memory.read(registers.hl)); break;
        case 0xB7: OR(registers.a); break;
        case 0xF6: OR(fetch8()); break;
            
        case 0x2F: CPL();
            
        case 0x07: RLCA(); break;
        case 0x0F: RRCA(); break;
        case 0x17: RLA(); break;
        case 0x1F: RRA(); break;
    }
}

bool CPU::JR(bool value){
    std::int8_t offset = static_cast<std::int8_t>(memory.read(registers.pc++));
    
    if(value){
        registers.pc += offset;
    }
    return value;
}

bool CPU::JP(bool value){
    std::uint8_t lo = memory.read(registers.pc++);
    std::uint8_t hi = memory.read(registers.pc++);
    std::uint16_t target = (static_cast<std::uint16_t>(hi) << 8) | lo;
    
    if(value){
        registers.pc = target;
    }
    
    return value;
    /*
    std::cout << "JP TARGET: "
              << std::hex << target << '\n';
     */
}

bool CPU::CALL(bool value){
    std::uint8_t lo = memory.read(registers.pc++);
    std::uint8_t hi = memory.read(registers.pc++);
    std::uint16_t target = (static_cast<std::uint16_t>(hi) << 8) | lo;
    
    if(value){
        push16(registers.pc);
        registers.pc = target;
    }
    return value;
}

void CPU::RST(std::uint16_t target){
    push16(registers.pc);
    registers.pc = target;
}

bool CPU::RET(bool value){
    if(value){
        registers.pc = pop16();
    }
    return value;
}

bool CPU::RETI(bool value){
    if(value){
        registers.pc = pop16();
        interrupts.IME = true;
    }
    return value;
}

bool CPU::executeJumps(std::uint8_t opcode){
    switch(opcode){
        case 0x18: return JR(true);
        case 0x20: return JR(!flags.get_Z());
        case 0x28: return JR(flags.get_Z());
        case 0x30: return JR(!flags.get_C());
        case 0x38: return JR(flags.get_C());
            
        case 0xC3: return JP(true);
        case 0xC2: return JP(!flags.get_Z());
        case 0xCA: return JP(flags.get_Z());
        case 0xD2: return JP(!flags.get_C());
        case 0xDA: return JP(flags.get_C());
            
        case 0xE9: registers.pc = registers.hl; break;
    }
    return false;
}

bool CPU::executeCalls(std::uint8_t opcode){
    switch(opcode){
        case 0xCD: return CALL(true);
        case 0xC4: return CALL(!flags.get_Z());
        case 0xCC: return CALL(flags.get_Z());
        case 0xD4: return CALL(!flags.get_C());
        case 0xDC: return CALL(flags.get_C());
            
        case 0xC7: RST(0x0000); break;
        case 0xCF: RST(0x0008); break;
        case 0xD7: RST(0x0010); break;
        case 0xDF: RST(0x0018); break;
        case 0xE7: RST(0x0020); break;
        case 0xEF: RST(0x0028); break;
        case 0xF7: RST(0x0030); break;
        case 0xFF: RST(0x0038); break;
    }
    return false;
}

bool CPU::executeReturns(std::uint8_t opcode){
    switch(opcode){
        case 0xC9: return RET(true);
        case 0xC0: return RET(!flags.get_Z());
        case 0xC8: return RET(flags.get_Z());
        case 0xD0: return RET(!flags.get_C());
        case 0xD8: return RET(flags.get_C());
            
        case 0xD9: return RETI(true);
    }
    return false;
}

std::uint16_t CPU::addSPSigned(std::int8_t offset){
    std::uint16_t sp = registers.sp;
    std::uint16_t result = sp + offset;

    flags.set_Z(false);
    flags.set_N(false);
    flags.set_H(((sp ^ offset ^ result) & 0x10) != 0);
    flags.set_C(((sp ^ offset ^ result) & 0x100) != 0);

    return result;
}

void CPU::executeStackOperations(std::uint8_t opcode){
    switch(opcode){
        case 0xC5: push16(registers.bc); break;
        case 0xD5: push16(registers.de); break;
        case 0xE5: push16(registers.hl); break;
        case 0xF5: push16(registers.af); break;
            
        case 0xC1: registers.bc = pop16(); break;
        case 0xD1: registers.de = pop16(); break;
        case 0xE1: registers.hl = pop16(); break;
        case 0xF1: registers.af = pop16() & 0xFFF0; break;
            
        case 0x31: registers.sp = fetch16(); break;
        case 0x08: write16(fetch16(), registers.sp); break;
        case 0xF9: registers.sp = registers.hl; break;
        case 0xE8: registers.sp = addSPSigned(static_cast<std::int8_t>(fetch8())); break;
        case 0xF8: registers.hl = addSPSigned(static_cast<std::int8_t>(fetch8())); break;
            
        case 0xCD: CALL(true); break;
        case 0xC4: CALL(!flags.get_Z()); break;
        case 0xCC: CALL(flags.get_Z()); break;
        case 0xD4: CALL(!flags.get_C()); break;
        case 0xDC: CALL(flags.get_C()); break;
            
        case 0xC9: registers.pc = pop16(); break;
        case 0xD9: registers.pc = pop16(); interrupts.IME = true; break;
        case 0xC0: if(!flags.get_Z()){ registers.pc = pop16(); } break;
        case 0xC8: if(flags.get_Z()){  registers.pc = pop16(); } break;
        case 0xD0: if(!flags.get_C()){ registers.pc = pop16(); } break;
        case 0xD8: if(flags.get_C()){  registers.pc = pop16(); } break;

        case 0xC7: case 0xCF: case 0xD7: case 0xDF:
        case 0xE7: case 0xEF: case 0xF7: case 0xFF:
            RST(opcode - 0xC7);
            break;
    }
}
