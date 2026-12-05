//
//  main.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/7/26.
//

#include <SDL3/SDL.h>
/*
#include "Cartridge/Cartridge.hpp"
#include "CPU/cpu.hpp"
#include "Memory Bus/bus.hpp"
*/

#include "Application/app.hpp"


int main(){
    application app("/Users/Owen/Downloads/GameBoy Test GB/dmg-acid2.gb", true);
    while(app.isOpen()){
        app.update();
    }
}
