//
//  bus.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/14/26.
//
#include "bus.hpp"
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <algorithm>
#include <iterator>

#include "../Timing/timer.hpp"

std::vector<std::uint8_t> loadBootRom(){
    std::vector<std::uint8_t> boot_rom;
    std::ifstream file("Assets/dmg_boot.bin", std::ios::binary);
    
    if(!file.is_open()){
        throw std::runtime_error("COULD NOT OPEN BOOT ROM");
    }
    
    char byte;
    
    while(file.get(byte)){
        boot_rom.push_back(static_cast<std::uint8_t>(static_cast<unsigned char>(byte)));
    }
    
    if(boot_rom.size() != 256){
        throw std::runtime_error("INVALID BOOT ROM SIZE");
    }
    
    std::cout << "SUCCESSFUL BOOT ROM LOAD" << '\n';
    
    return boot_rom;
}

std::uint8_t Bus::read(std::uint16_t address){
    if(dmaActive && (address < 0xFF80 || address > 0xFFFE)){
        return 0xFF;
    }

    return readMapped(address);
}
    
std::uint8_t Bus::readMapped(std::uint16_t address){
    if(bootRomEnabled && address <= 0x00FF){
        return bootRom[address];
    }
    
    if(address == 0xFF00){
        return pad->read();
    }
    
    if(address == 0xFF0F){
        return interrupts.read_IF();
    }
    
    if(address == 0xFFFF){
        return interrupts.IE;
    }
    
    if(address >= 0xFF10 && address <= 0xFF3F){
        return apu->read(address);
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
        /*
        if(ppu->cpuCanAccessVRAM()){
            return vram[address - 0x8000];
        }else{
            return 0xFF;
        }*/
        return ppu->read_vram(address - 0x8000);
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
        /*
        if(ppu->cpuCanAccessOAM()){
            return oam[address - 0xFE00];
        }else{
            return 0xFF;
        }*/
        return ppu->read_oam(address - 0xFE00);
    }
    
    if(address <= 0xFEFF){
        return 0xFF;
    }
    
    if(address <= 0xFF7F){
        if(address == 0xFF4D){
            return 0x7E | (speedSwitchPrepared ? 1 : 0);
        }
        if(address >= 0xFF40 && address <= 0xFF4B && address != 0xFF46){
            cppu::Reg reg = static_cast<cppu::Reg>(address - 0xFF40);
            return ppu->read_register(reg);
        }
        return ioRegisters[address - 0xFF00];
    }
    
    if(address <= 0xFFFE){
        return hram[address - 0xFF80];
    }
    
    return interrupts.IE;
}

void Bus::write(std::uint16_t address, std::uint8_t value){
    if(dmaActive && (address < 0xFF80 || address > 0xFFFE)){
        return;
    }
    
    if(address == 0xFF00){
        pad->write(value);
    }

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
            case 0xFF04:{
                if(timer->writeDIV()){
                    apu->step_frame_sequencer();
                };
                return;
            }
            case 0xFF05: timer->writeTIMA(value); return;
            case 0xFF06: timer->writeTMA(value); return;
            case 0xFF07: timer->writeTAC(value); return;
        }
    }
    
    if(address >= 0xFF10 && address <= 0xFF3F){
        apu->write(address, value);
        return;
    }

    if(address <= 0x7FFF){
        cartridge->write(address, value);
        return;
    }

    if(address <= 0x9FFF){
        /*
        if(ppu->cpuCanAccessVRAM()){
            vram[address - 0x8000] = value;
        }*/
        ppu->write_vram(address - 0x8000, value);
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
        /*if(ppu->cpuCanAccessOAM()){
            oam[address - 0xFE00] = value;
        }*/
        ppu->write_oam(address - 0xFE00, value);
        return;
    }

    if(address <= 0xFEFF){
        return;
    }
    
    if(address == 0xFF50){
        if(value != 0){
            bootRomEnabled = false;
        }
        return;
    }

    if(address <= 0xFF7F){
        if(address == 0xFF4D){
            speedSwitchPrepared = (value & 1) != 0;
        }
        if(address >= 0xFF40 && address <= 0xFF4B && address != 0xFF46){
            cppu::Reg reg = static_cast<cppu::Reg>(address - 0xFF40);
            ppu->write_register(reg, value);
            return;
        }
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
        //char byte = static_cast<char>(ioRegisters[0x01]);
        //std::cout << byte << std::flush;
    }
    
    if(address == 0xFF46){
        dmaSource = static_cast<std::uint16_t>(value) << 8;
        dmaIndex = 0;
        dmaCycleRemainder = 0;
        dmaActive = true;
    }
}

void Bus::tickDevices(int cycles){
    for(int cycle = 0; cycle < cycles; ++cycle){
        if(timer->tick()){
            apu->step_frame_sequencer();
        }
        ppu->tick();
        apu->tick(1);
        
        const auto raised = ppu->take_interrupts();
        if(raised & cppu::kIntVBlank){
            interrupts.requestInterrupt(0);
        }
        if(raised & cppu::kIntStat){
            interrupts.requestInterrupt(1);
        }

        if(!dmaActive){
            continue;
        }

        ++dmaCycleRemainder;
        if(dmaCycleRemainder == 4){
            dmaCycleRemainder = 0;
            const auto sourceAddress = static_cast<std::uint16_t>(dmaSource + dmaIndex);
            ppu->write_oam_dma(dmaIndex, readMapped(sourceAddress));
            //oam[dmaIndex] = readMapped(sourceAddress);

            ++dmaIndex;
            if(dmaIndex == ppu->get_oam_size()){
                dmaActive = false;
            }
        }
    }
}

void Bus::saveBatterySave(){
    if(cartridge){
        cartridge->saveBatterySave();
    }
}
