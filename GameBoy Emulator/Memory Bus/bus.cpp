//
//  bus.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/14/26.
//
#include "bus.hpp"
#include <iostream>

std::uint8_t Bus::read(std::uint16_t address){
    if(address == 0xFF0F){ return interrupts.read_IF(); }
    if(address == 0xFFFF){ return interrupts.IE; }
    if(address >= 0x0000 && address <= 0x7FFF){
        return cartridge->read(address);
    }else if(address >= 0x8000 && address <= 0x9FFF){
        return vram[address - 0x8000];
    }else if(address >= 0xA000 && address <= 0xBFFF){
        return cartridge->read(address);
    }else if(address >= 0xC000 && address <= 0xDFFF){
        return wram[address - 0xC000];
    }else if(address >= 0xE000 && address <= 0xFDFF){
        return wram[address - 0xE000];
    }else if(address >= 0xFE00 && address <= 0xFE9F){
        return oam[address - 0xFE00];
    }else if(address >= 0xFEA0 && address <= 0xFEFF){
        return 0x00;
    }else if(address >= 0xFF00 && address <= 0xFF7F){
        if(address == 0xFF44){
            //once ppu added this returns the current ly
            return 0x90;
        }
        return ioRegisters[address - 0xFF00];
    }else if(address >= 0xFF80 && address <= 0xFFFE){
        return hram[address - 0xFF80];
    }else{ //(address == 0xFFFF)
        return interrupts.IE;
    }
}

void Bus::write(std::uint16_t address, std::uint8_t value){
    if(address == 0xFF0F){
        interrupts.write_IF(value);
        return;
    }
    if(address == 0xFFFF){
        interrupts.IE = value;
        return;
    }
    if(address >= 0x0000 && address <= 0x7FFF){
        cartridge->write(address, value);
    }else if(address >= 0x8000 && address <= 0x9FFF){
        vram[address - 0x8000] = value;
    }else if(address >= 0xA000 && address <= 0xBFFF){
        cartridge->write(address, value);
    }else if(address >= 0xC000 && address <= 0xDFFF){
        wram[address - 0xC000] = value;
    }else if(address >= 0xE000 && address <= 0xFDFF){
        wram[address - 0xE000] = value;
    }else if(address >= 0xFE00 && address <= 0xFE9F){
        oam[address - 0xFE00] = value;
    }else if(address >= 0xFEA0 && address <= 0xFEFF){
    }else if(address >= 0xFF00 && address <= 0xFF7F){
        ioRegisters[address - 0xFF00] = value;
        if(address == 0xFF02 && (value & 0x81) == 0x81){
            std::cout << (char)ioRegisters[0x01] << std::flush;
        }
    }else if(address >= 0xFF80 && address <= 0xFFFE){
        hram[address - 0xFF80] = value;
    }else{ //(address == 0xFFFF)

    }
}
