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

class Bus{
private:
    
    std::unique_ptr<CartridgeImage> cartridge;
    
    std::array<std::uint8_t, 0x2000>    vram{};
    std::array<std::uint8_t, 0x2000>    wram{};
    std::array<std::uint8_t, 0xA0>      oam{};
    std::array<std::uint8_t, 0x80>      ioRegisters{};
    std::array<std::uint8_t, 0x7F>      hram{};
    
    std::uint8_t interruptEnable = 0;
    
public:
    
    Bus(std::unique_ptr<CartridgeImage> cart) : cartridge(std::move(cart)) {}
    
    std::uint8_t read(std::uint16_t address);
    void write(std::uint16_t address, std::uint8_t value);
};
