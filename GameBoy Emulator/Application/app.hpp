//
//  app.hpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/26/26.
//

#pragma once

#include "../Cartridge/Cartridge.hpp"
#include "../CPU/cpu.hpp"
#include "../Memory Bus/bus.hpp"
#include "../Timing/timer.hpp"

class application{
private:
    std::unique_ptr<CartridgeImage> cartridge;
    Bus memory;
    Timer timer;
    CPU cpu;

    
public:
    application(const char* filepath);
    
    void update();
};
