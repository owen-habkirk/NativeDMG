//
//  cpu.hpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/7/26.
//
#pragma once
#include <cstdint>
#include "../Memory Bus/bus.hpp"

struct CPU_Registers{
    union{
        std::uint16_t af = 0x01B0;
        struct{ std::uint8_t f; std::uint8_t a; };
    };
    
    union{
        std::uint16_t bc = 0x0013;
        struct{ std::uint8_t c; std::uint8_t b; };
    };
    
    union{
        std::uint16_t de = 0x00D8;
        struct{ std::uint8_t e; std::uint8_t d; };
    };
    
    union{
        std::uint16_t hl = 0x014D;
        struct{ std::uint8_t l; std::uint8_t h; };
    };
    
    std::uint16_t sp = 0xFFFE;
    std::uint16_t pc = 0x0100;
    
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
    
    void set_Z(bool value) { setFlag(Z, value); }
    void set_N(bool value) { setFlag(N, value); }
    void set_H(bool value) { setFlag(H, value); }
    void set_C(bool value) { setFlag(C, value); }
    
};




class CPU{
private:
    CPU_Registers registers;
    CPU_Flags flags;
    Bus& memory;
    interruptController& interrupts;

    std::uint8_t imeEnableDelay = 0;
    bool halted = false;
    bool haltBug = false;
    bool stopped = false;
    bool printDebug;
    
private:
    void RLC(std::uint16_t opcode);
    void RRC(std::uint16_t opcode);
    void RL(std::uint16_t opcode);
    void RR(std::uint16_t opcode);
    
    void SLA(std::uint16_t opcode);
    void SRA(std::uint16_t opcode);
    void SRL(std::uint16_t opcode);
    
    void rotate(std::uint16_t opcode);
    void shift(std::uint16_t opcode);
    void swap(std::uint16_t opcode);
    void bit(std::uint16_t opcode);
    void res(std::uint16_t opcode);
    void set(std::uint16_t opcode);
    
    
private:
    void write_r16_sp(std::uint8_t index, std::uint16_t value);
    std::uint16_t read_r16_af(std::uint8_t index);
    void write_r16_af(std::uint8_t index, std::uint16_t value);
    void push16(std::uint16_t value);
    std::uint16_t pop16();
    

    void ADD(std::uint8_t opcode);
    void ADC(std::uint8_t opcode);
    void SUB(std::uint8_t opcode);
    void SBC(std::uint8_t opcode);
    
    void INC16(std::uint8_t opcode);
    void INC8(std::uint8_t opcode);
    void DEC16(std::uint8_t opcode);
    void DEC8(std::uint8_t opcode);
    void ADD_HL16(std::uint16_t value);
    void DAA();
    void SCF();
    void CCF();
    
    void CP(std::uint8_t opcode);
    
    void AND(std::uint8_t value);
    void XOR(std::uint8_t value);
    void OR(std::uint8_t value);
    void CPL();
    
    void RLCA();
    void RRCA();
    void RLA();
    void RRA();
    
    void ADD_SP();
    
    bool JR(bool value);
    bool JP(bool value);
    bool CALL(bool value);
    void RST(std::uint16_t target);
    bool RET(bool value, bool conditional);
    bool RETI(bool value);
    
    std::uint16_t addSPSigned(std::int8_t offset);
    
private:
    int executeCBOpcode(std::uint16_t opcode);
    bool handleInterrupts();
    
private:
    bool execute8BitLoads(std::uint8_t opcode);
    bool execute16BitLoads(std::uint8_t opcode);
    
    void executeArithmetic(std::uint8_t opcode);
    void executeBitwise(std::uint8_t opcode);
    
    bool executeJumps(std::uint8_t opcode);
    bool executeCalls(std::uint8_t opcode);
    bool executeReturns(std::uint8_t opcode);
    
    void executeStackOperations(std::uint8_t opcode);

    void write_r8(std::uint8_t index, std::uint8_t value);
    std::uint8_t read_r8(std::uint8_t index);
    
    
    void write16(std::uint16_t address, std::uint16_t value);
    std::uint8_t fetch8();
    std::uint16_t fetch16();
    
private:
    int instructionCycles = 0;
    
    void tickMachineCycle(){
        memory.tickDevices(4);
        instructionCycles += 4;
    }
    
    std::uint8_t readCycle(std::uint16_t address){
        tickMachineCycle();
        return memory.read(address);
    }
    
    void writeCycle(std::uint16_t address, std::uint8_t value){
        tickMachineCycle();
        memory.write(address, value);
    }
    
    void idleMachineCycle(){
        tickMachineCycle();
    }
    
    int finishInstruction(int expectedCycles, std::uint16_t startPC, std::uint8_t opcode);
    
public:
    CPU(Bus& bus, bool printDebug_b) : flags(registers), memory(bus), interrupts(bus.interrupts), printDebug(printDebug_b) {}
    
    int executeInstruction();
    
    const CPU_Registers getRegisters() const {
        return registers;
    }
};
