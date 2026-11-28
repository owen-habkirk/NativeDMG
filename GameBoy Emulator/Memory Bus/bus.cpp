//
//  bus.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/14/26.
//
#include "bus.hpp"
#include <iostream>

#include "../Timing/timer.hpp"

std::uint8_t Bus::read(std::uint16_t address){
    if(address == 0xFF0F){
        return interrupts.read_IF();
    }
    
    if(address == 0xFFFF){
        return interrupts.IE;
    }
    
    if(address >= 0xFF04 && address <= 0xFF07){
        switch(address){
            case 0xFF04: return timer->readDIV();
            case 0xFF05: return timer->readTIMA();
            case 0xFF06: return timer->readTMA();
            case 0xFF07: return timer->readTAC();
        }
    }
    
    if(address <= 0x7FFF){
        return cartridge->read(address);
    }
    
    if(address <= 0x9FFF){
        return vram[address - 0x8000];
    }
    
    if(address <= 0xBFFF){
        return cartridge->read(address);
    }
    
    if(address <= 0xDFFF){
        return wram[address - 0xC000];
    }
    
    if(address <= 0xFDFF){
        return wram[address - 0xE000];
    }
    
    if(address <= 0xFE9F){
        return oam[address - 0xFE00];
    }
    
    if(address <= 0xFEFF){
        return 0xFF;
    }
    
    if(address <= 0xFF7F){
        return address == 0xFF44 ? 0x90 : ioRegisters[address - 0xFF00];
    }
    
    if(address <= 0xFFFE){
        return hram[address - 0xFF80];
    }
    
    return interrupts.IE;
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

    if(address >= 0xFF04 && address <= 0xFF07){
        switch(address){
            case 0xFF04: timer->writeDIV(); return;
            case 0xFF05: timer->writeTIMA(value); return;
            case 0xFF06: timer->writeTMA(value); return;
            case 0xFF07: timer->writeTAC(value); return;
        }
    }

    if(address <= 0x7FFF){
        cartridge->write(address, value);
        return;
    }

    if(address <= 0x9FFF){
        vram[address - 0x8000] = value;
        return;
    }

    if(address <= 0xBFFF){
        cartridge->write(address, value);
        return;
    }

    if(address <= 0xDFFF){
        wram[address - 0xC000] = value;
        return;
    }

    if(address <= 0xFDFF){
        wram[address - 0xE000] = value;
        return;
    }

    if(address <= 0xFE9F){
        oam[address - 0xFE00] = value;
        return;
    }

    if(address <= 0xFEFF){
        return;
    }

    if(address <= 0xFF7F){
        ioRegisters[address - 0xFF00] = value;
        writeIO(address, value);
        return;
    }

    if(address <= 0xFFFE){
        hram[address - 0xFF80] = value;
        return;
    }
}

void Bus::writeIO(std::uint16_t address, std::uint8_t value){
    if(address == 0xFF02 && (value & 0x81) == 0x81){
        char byte = static_cast<char>(ioRegisters[0x01]);
        std::cout << byte << std::flush;
    }
    
    if(address == 0xFF46){
        const std::uint16_t source = static_cast<std::uint16_t>(value) << 8;
        for(std::uint16_t offset = 0; offset < 0xA0; ++offset){
            oam[offset] = read(source + offset);
        }
    }
}
