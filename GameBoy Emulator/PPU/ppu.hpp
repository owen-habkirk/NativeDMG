//
//  ppu.hpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/27/26.
//

#pragma once

class Bus;

#include <cstdint>
#include <array>

static constexpr int SCREEN_WIDTH = 160;
static constexpr int SCREEN_HEIGHT = 144;
    
using frame_t = std::array<std::uint8_t, (SCREEN_WIDTH * SCREEN_HEIGHT)>;


class PPU{
private:
    Bus& memory;
    
private:
    std::uint16_t dot = 0;
    std::uint8_t mode = 2;
    
    std::uint8_t ly = 0;
    
private:
    std::uint8_t lcdc = 0x91;
    std::uint8_t stat = 0x00;
    
    std::uint8_t scy = 0;
    std::uint8_t scx = 0;
    
    std::uint8_t lyc = 0;
    
    std::uint8_t bgp = 0xFC;
    std::uint8_t obp0 = 0xFF;
    std::uint8_t obp1 = 0xFF;
    
    std::uint8_t wy = 0;
    std::uint8_t wx = 0;
    
    bool STATInterruptLine = false;
    bool mode0InterruptEnabled = false;
    bool mode1InterruptEnabled = false;
    bool mode2InterruptEnabled = false;
    bool coincidenceInterruptEnabled = false;
    
    
private:
    std::uint8_t windowLine = 0;
    
    std::uint8_t spriteCount = 0;
    
    struct Sprite{
        std::uint8_t y;
        std::uint8_t x;
        std::uint8_t tile;
        std::uint8_t flags;
        std::uint8_t index;
    };
    
    std::array<Sprite, 10> selectedSprites {};
    
    frame_t framebuffer {};
    
    int prevCompletedFrames = 0;
    int completedFrames = 0;
    
private:
    static constexpr std::uint8_t HBLANK = 0;
    static constexpr std::uint8_t VBLANK = 1;
    static constexpr std::uint8_t OAM_SCAN = 2;
    static constexpr std::uint8_t DRAWING = 3;
    
private:
    bool isLCDEnabled() const {
        return lcdc & 0x80;
    }
    bool isVBLANK() const {
        return mode == 1;
    }
    
    std::uint8_t decodeTilePixel(std::uint16_t tile, std::uint8_t row, std::uint8_t columnn) const;
    std::uint8_t renderBackgroundPixel(std::uint8_t x, std::uint8_t y);
    void renderScanLine();
    
    void updateSTAT();
        
public:
    explicit PPU(Bus& memory_instance): memory(memory_instance) {};
    
    void tick(int cycles);
    
    std::uint8_t readRegister(std::uint16_t address);
    void writeRegister(std::uint16_t address, std::uint8_t value);
    
    bool isFrameComplete(){
        if(completedFrames != prevCompletedFrames){
            prevCompletedFrames = completedFrames;
            return true;
        }
        return false;
    }
    
    const frame_t& getFrameBuffer() const { return framebuffer; }
    
    bool cpuCanAccessVRAM() const {
        return !isLCDEnabled() || (mode != OAM_SCAN && mode != DRAWING);
    }
    bool cpuCanAccessOAM() const {
        return !isLCDEnabled() || (mode != OAM_SCAN && mode != DRAWING);
    }
};
