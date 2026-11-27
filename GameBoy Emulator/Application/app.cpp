//
//  app.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/26/26.
//
#include "app.hpp"

application::application(const char* filepath)
: cartridge(MakeCartridge(filepath)), memory(std::move(cartridge)), cpu(memory){
    
}

void application::tick(){
    
}
