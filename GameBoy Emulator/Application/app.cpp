//
//  app.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/26/26.
//
#include "app.hpp"
#include <iostream>

application::application(const char* filepath)
    : cartridge(MakeCartridge(filepath)),
      memory(std::move(cartridge)),
      timer(memory),
      cpu(memory)
{
    memory.setTimer(&timer);
}

void application::update(){
    const int cycles = cpu.executeInstruction();
    timer.tick(cycles);
}
