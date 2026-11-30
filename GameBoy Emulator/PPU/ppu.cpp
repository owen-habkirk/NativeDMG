//
//  ppu.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/27/26.
//

#include "ppu.hpp"

#include "../Memory Bus/bus.hpp"

std::uint8_t PPU::decodeTilePixel(std::uint16_t tile, std::uint8_t row, std::uint8_t column) const {
    std::uint16_t address = tile + (row * 2);
    
    std::uint8_t low = memory.ppuReadVram(address);
    std::uint8_t high = memory.ppuReadVram(address + 1);
    
    std::uint8_t bit = 7 - column;
    
    std::uint8_t colorLow = (low >> bit) & 1;
    std::uint8_t colorHigh = (high >> bit) & 1;
    
    return colorLow | (colorHigh << 1);
}

std::uint8_t PPU::renderBackgroundPixel(std::uint8_t x, std::uint8_t y) {
    std::uint8_t colorID = 0;

    // LCDC bit 0 disables the DMG background.
    if(lcdc & 0x01){
        const std::uint8_t bgX = (x + scx) & 0xFF;
        const std::uint8_t bgY = (y + scy) & 0xFF;

        const std::uint16_t mapBase = (lcdc & 0x08) ? 0x9C00 : 0x9800;

        const std::uint8_t tileColumn = bgX / 8;
        const std::uint8_t tileRow = bgY / 8;
        const std::uint16_t mapAddress =
            mapBase + tileRow * 32 + tileColumn;

        const std::uint8_t tileIndex = memory.ppuReadVram(mapAddress);

        std::uint16_t tileAddress;
        if(lcdc & 0x10){
            tileAddress = 0x8000 + tileIndex * 16;
        }else{
            const auto signedTile = static_cast<std::int8_t>(tileIndex);
            tileAddress = static_cast<std::uint16_t>(0x9000 + signedTile * 16);
        }

        colorID = decodeTilePixel(
            tileAddress,
            bgY % 8,
            bgX % 8
        );
    }

    return (bgp >> (colorID * 2)) & 0x03;
}

void PPU::renderScanLine() {
    if (ly >= SCREEN_HEIGHT) {
        return;
    }

    const int height = (lcdc & 0x04) ? 16 : 8;
    spriteCount = 0;

    // Select the first 10 sprites in OAM order that intersect this line.
    if (lcdc & 0x02) {
        for (int i = 0; i < 40 && spriteCount < selectedSprites.size(); ++i) {
            const auto base = static_cast<std::uint16_t>(0xFE00 + i * 4);
            Sprite sprite{
                memory.ppuReadOam(base),
                memory.ppuReadOam(base + 1),
                memory.ppuReadOam(base + 2),
                memory.ppuReadOam(base + 3),
                static_cast<std::uint8_t>(i)
            };

            const int top = static_cast<int>(sprite.y) - 16;
            if (static_cast<int>(ly) >= top &&
                static_cast<int>(ly) < top + height) {
                selectedSprites[spriteCount++] = sprite;
            }
        }
    }

    for (int x = 0; x < SCREEN_WIDTH; ++x) {
        const auto bgID = renderBackgroundPixel(x, ly);
        std::uint8_t shade = (bgp >> (bgID * 2)) & 0x03;

        const Sprite* winner = nullptr;
        std::uint8_t winnerColor = 0;

        for (int i = 0; i < spriteCount; ++i) {
            const auto& sprite = selectedSprites[i];
            const int left = static_cast<int>(sprite.x) - 8;
            int column = x - left;

            if(column < 0 || column >= 8){
                continue;
            }

            int row = static_cast<int>(ly) - (static_cast<int>(sprite.y) - 16);
            int tile = sprite.tile;

            if(sprite.flags & 0x40){
                row = height - 1 - row; // Y flip
            }
            if(sprite.flags & 0x20){
                column = 7 - column;
            } // X flip

            if(height == 16){
                tile &= 0xFE;
                tile += row / 8;
                row %= 8;
            }

            const auto tileAddress = static_cast<std::uint16_t>(0x8000 + tile * 16);
            const auto color = decodeTilePixel(tileAddress, static_cast<std::uint8_t>(row), static_cast<std::uint8_t>(column));

            if (color == 0){
                continue;
            } // Transparent sprite pixel

            if(!winner || sprite.x < winner->x || (sprite.x == winner->x && sprite.index < winner->index)){
                    winner = &sprite;
                    winnerColor = color;
                }
            }

                    // A winning sprite marked "behind BG" loses only to nonzero BG color.
        if (winner && (!(winner->flags & 0x80) || bgID == 0)) {
            const auto palette = (winner->flags & 0x10) ? obp1 : obp0;
            shade = (palette >> (winnerColor * 2)) & 0x03;
        }

        framebuffer[ly * SCREEN_WIDTH + x] = shade;
    }
}

void PPU::updateSTAT(){
    stat &= 0xF8;  // Preserve bits 7–3

    if(ly == lyc){
        stat |= 0x04;
    }

    stat |= (mode & 0x03);

    bool interruptLine =
        ((mode == 0) && (stat & 0x08)) ||
        ((mode == 1) && (stat & 0x10)) ||
        ((mode == 2) && (stat & 0x20)) ||
        ((stat & 0x44) == 0x44);

    if(!STATInterruptLine && interruptLine){
        memory.requestInterrupt(1);
    }

    STATInterruptLine = interruptLine;
}

void PPU::tick(int cycles){
    //cycles *= 4;
    if(!isLCDEnabled()){
        dot = 0;
        ly = 0;
        mode = 0;
        windowLine = 0;
        STATInterruptLine = false;
        updateSTAT();
        return;
    }

    while(cycles-- > 0){
        ++dot;
        bool stateChanged = false;

        if(ly < SCREEN_HEIGHT){
            if(dot == 80){
                mode = 3;
                stateChanged = true;
            }else if(dot == 252){
                renderScanLine();
                mode = 0;
                stateChanged = true;
            }
        }

        if(dot == 456){
            dot = 0;

            if(ly == 143){
                ly = 144;
                mode = 1;
                memory.requestInterrupt(0); // VBlank
            }else if(ly == 153){
                ly = 0;
                mode = 2;
                windowLine = 0;
                ++completedFrames;
            }else{
                ++ly;
                if(ly < SCREEN_HEIGHT){
                    mode = 2;
                }
            }

            stateChanged = true;
        }

        if(stateChanged){
            updateSTAT();
        }
    }
}

std::uint8_t PPU::readRegister(std::uint16_t address){
    switch(address){
        case 0xFF40: return lcdc;
        case 0xFF41: return 0x80 | (stat & 0x78) | (ly == lyc ? 0x04 : 0) | (mode & 0x03);
        case 0xFF42: return scy;
        case 0xFF43: return scx;
        case 0xFF44: return ly;
        case 0xFF45: return lyc;
        case 0xFF47: return bgp;
        case 0xFF48: return obp0;
        case 0xFF49: return obp1;
        case 0xFF4A: return wy;
        case 0xFF4B: return wx;
    }
    return 0xFF;
}

void PPU::writeRegister(std::uint16_t address, std::uint8_t value){
    switch(address){
        case 0xFF40:{
            const bool wasEnabled = isLCDEnabled();
            lcdc = value;
            const bool enabled = isLCDEnabled();
            
            if(wasEnabled != enabled){
                dot = 0;
                ly = 0;
                mode = enabled ? OAM_SCAN : HBLANK;
                windowLine = 0;
                STATInterruptLine = false;
                updateSTAT();
            }
            break;
        }
        case 0xFF41:{
            stat = (stat & 0x07) | (value & 0x78) | 0x80;
            updateSTAT();
            break;
        }
        case 0xFF42: scy = value; break;
        case 0xFF43: scx = value; break;
        case 0xFF44: break;
        case 0xFF45: lyc = value; updateSTAT(); break;
        case 0xFF47: bgp = value; break;
        case 0xFF48: obp0 = value; break;
        case 0xFF49: obp1 = value; break;
        case 0xFF4A: wy = value; break;
        case 0xFF4B: wx = value; break;
    }
}
