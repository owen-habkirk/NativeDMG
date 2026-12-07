//
//  main.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/7/26.
//

#include <SDL3/SDL.h>
#include <chrono>
/*
#include "Cartridge/Cartridge.hpp"
#include "CPU/cpu.hpp"
#include "Memory Bus/bus.hpp"
*/

#include "Application/app.hpp"
#include "Game Library/gameLoading.hpp"
//#include "Timing-Functions-main/timingFunctions.hpp"


int main(){
    application app;
    while(app.isOpen()){
        app.update();
    }
}
