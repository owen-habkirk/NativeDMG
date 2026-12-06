//
//  bus.hpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/14/26.
//
#pragma once
#include <cstdint>
#include <memory>

#include "../Cartridge/Cartridge.hpp"
#include "../cppu-main/include/cppu/ppu.hpp"
#include "../Joypad/joypad.hpp"
#include "../APU/apu.h"

std::vector<std::uint8_t> loadBootRom(const char* filepath);

class Timer;

struct interruptController{
    std::uint8_t IE = 0;
    std::uint8_t IF = 0xE1;
    bool IME = false;
    
    
    std::uint8_t read_IF(){ return (IF | 0xE0); }
    void write_IF(std::uint8_t value){ IF = value & 0x1F; }
    void requestInterrupt(std::uint8_t bit){ IF |= (1 << bit); }
};

class Bus{
private:
    std::vector<std::uint8_t> bootRom;
    bool bootRomEnabled = true;
    
    std::unique_ptr<CartridgeImage> cartridge;
    Timer* timer = nullptr;
    cppu::PPU* ppu = nullptr;
    joypad* pad = nullptr;
    gb::Apu* apu = nullptr;
    
    //std::array<std::uint8_t, 0x2000>    vram{};
    std::array<std::uint8_t, 0x2000>    wram{};
    //std::array<std::uint8_t, 0xA0>      oam{};
    std::array<std::uint8_t, 0x80>      ioRegisters{};
    std::array<std::uint8_t, 0x7F>      hram{};
    
    bool speedSwitchPrepared = false;
    bool dmaActive = false;
    std::uint16_t dmaSource = 0;
    std::uint16_t dmaIndex = 0;
    int dmaCycleRemainder = 0;

    std::uint8_t readMapped(std::uint16_t address);
    
public:
    interruptController interrupts;
    
    Bus(std::unique_ptr<CartridgeImage> cart) : cartridge(std::move(cart)) {
        bootRom = loadBootRom("Documents/dmg_boot.bin");
    }
    
    void setObjects(Timer* timerInstance, cppu::PPU* ppuInstance, joypad* joypadInstance, gb::Apu* apuInstance){
        timer = timerInstance;
        ppu = ppuInstance;
        pad = joypadInstance;
        pad->setInterruptCallback([&](){
            interrupts.requestInterrupt(4);
        });
        apu = apuInstance;
    }
    
    bool consumeSpeedSwitchRequest(){
        const bool prepared = speedSwitchPrepared;
        speedSwitchPrepared = false;
        return prepared;
    }
    
    std::uint8_t read(std::uint16_t address);
    void write(std::uint16_t address, std::uint8_t value);
    
    void writeIO(std::uint16_t address, std::uint8_t value);
    
    void requestInterrupt(std::uint8_t bit){ interrupts.requestInterrupt(bit); }
    
    //const std::uint8_t ppuReadVram(std::uint16_t address) const { return vram[address - 0x8000]; }
    //const std::uint8_t ppuReadOam(std::uint16_t address) const { return oam[address - 0xFE00]; }
    
    void tickDevices(int cycles);
    
};
