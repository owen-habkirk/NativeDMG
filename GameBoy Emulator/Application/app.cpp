//
//  app.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/26/26.
//
#include "app.hpp"
#include <iostream>

application::application(const char* filepath, bool printDebug)
    : cartridge(MakeCartridge(filepath)),
      memory(std::move(cartridge)),
      timer(memory),
      cpu(memory, printDebug),
      ppu(memory),
      window("Pocket Emulator", SCREEN_WIDTH, SCREEN_HEIGHT)
{
    memory.setTimerPPU(&timer, &ppu);
}

void application::update(){
    window.pollEvents();
    cpu.executeInstruction();
    if(ppu.isFrameComplete()){
        window.drawFrame(ppu.getFrameBuffer());
    }
    
}
