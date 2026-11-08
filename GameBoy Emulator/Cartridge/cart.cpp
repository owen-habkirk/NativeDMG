//
//  cart.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/7/26.
//
#include "cart.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <algorithm>


Rom load_rom(const char* filepath){
    Rom temp_rom;
    
    std::ifstream file(filepath, std::ios::binary);
    if(!file.is_open()){
        throw std::runtime_error("COULD NOT OPEN ROM");
    }
    
    temp_rom.byte_string = std::vector<uint8_t>(
                                    std::istreambuf_iterator<char>(file),
                                    std::istreambuf_iterator<char>()
                                    );
    
    if(temp_rom.byte_string.size() < 0x0150){
        throw std::runtime_error("ROM IS TOO SMALL");
    }
    
    return temp_rom;
}

GameFileHeader parse_header(const Rom& rom){
    if(rom.byte_string.size() < 0x0150){
        throw std::runtime_error("ROM TOO SMALL TO CONTAIN HEADER");
    }
    const auto* data = rom.byte_string.data();
    
    GameFileHeader temp_header{};
    
    std::copy_n(data + 0x0100, 4, temp_header.entry_point.begin());

    std::copy_n(data + 0x0104, 48, temp_header.nintendo_logo.begin());

    std::copy_n(data + 0x0134, 11, temp_header.game_title.begin());

    std::copy_n(data + 0x013F, 4, temp_header.developer.begin());

    temp_header.cgb_flag = data[0x0143];

    std::copy_n(data + 0x0144, 2, temp_header.new_license.begin());

    temp_header.sgb_flag = data[0x0146];
    temp_header.cartridge_type = data[0x0147];
    temp_header.rom_size = data[0x0148];
    temp_header.ram_size = data[0x0149];
    temp_header.destination_code = data[0x014A];
    temp_header.old_license = data[0x014B];
    temp_header.version_number = data[0x014C];
    temp_header.header_checksum = data[0x014D];
    
    temp_header.global_checksum =
        (static_cast<std::uint16_t>(data[0x014E]) << 8) |
         static_cast<std::uint16_t>(data[0x014F]);
    
    return temp_header;
}


Cartridge::Cartridge(Rom rom)
: game_rom(rom), header(parse_header(game_rom)){

}
