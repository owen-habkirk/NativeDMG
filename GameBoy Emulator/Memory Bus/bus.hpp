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
    
    std::unique_ptr<CartridgeImage> cartridge;
    Timer* timer = nullptr;
    
    std::array<std::uint8_t, 0x2000>    vram{};
    std::array<std::uint8_t, 0x2000>    wram{};
    std::array<std::uint8_t, 0xA0>      oam{};
    std::array<std::uint8_t, 0x80>      ioRegisters{};
    std::array<std::uint8_t, 0x7F>      hram{};
    
public:
    interruptController interrupts;
    
    Bus(std::unique_ptr<CartridgeImage> cart) : cartridge(std::move(cart)) {}
    void setTimer(Timer* timerInstance){ timer = timerInstance; }
    
    std::uint8_t read(std::uint16_t address);
    void write(std::uint16_t address, std::uint8_t value);
    
    void writeIO(std::uint16_t address, std::uint8_t value);
    
    void requestInterrupt(std::uint8_t bit){ interrupts.requestInterrupt(bit); }
};
