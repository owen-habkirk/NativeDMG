//
//  main.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/7/26.
//

#include <SDL3/SDL.h>
#include <iostream>

#include "Cartridge/Cartridge.hpp"
#include "CPU/cpu.hpp"
#include "Memory Bus/bus.hpp"

int main(){
    std::unique_ptr<CartridgeImage> myCartridge(MakeCartridge("/Users/Owen/Downloads/cpu_instrs.gb"));
    Bus myBus(std::move(myCartridge));
    CPU myCPU(myBus);
    
    for (int i = 0x0743; i <= 0x074C; ++i) {
        std::cout << "0x" << std::hex << i << ": 0x" << static_cast<int>(myBus.read(i)) << '\n';
    }
    while(true){
        myCPU.executeInstruction();
    }
}
