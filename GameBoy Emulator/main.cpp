//
//  main.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/7/26.
//

#include <SDL3/SDL.h>
#include <iostream>
/*
#include "Cartridge/Cartridge.hpp"
#include "CPU/cpu.hpp"
#include "Memory Bus/bus.hpp"
*/

#include "Application/app.hpp"


int main(){
    application app("/Users/Owen/Downloads/cpu_instrs.gb");
    while(true){
        app.update();
    }
    
}
