//
//  cart.hpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/7/26.
//

#pragma once

#include <cstdint>
#include <iostream>
#include <array>
#include <vector>
#include <cstddef>
#include <utility>

constexpr std::size_t MAX_CART_SIZE = 1024 * 1024;





struct GameFileHeader{
    std::array<std::uint8_t, 4>         entry_point;
    std::array<std::uint8_t, 48>        nintendo_logo;
    std::array<char, 11>                game_title;
    std::array<char, 4>                 developer;
    std::uint8_t                        cgb_flag;
    std::array<char, 2>                 new_license;
    std::uint8_t                        sgb_flag;
    std::uint8_t                        cartridge_type;
    std::uint8_t                        rom_size;
    std::uint8_t                        ram_size;
    std::uint8_t                        destination_code;
    std::uint8_t                        old_license;
    std::uint8_t                        version_number;
    std::uint8_t                        header_checksum;
    std::uint16_t                       global_checksum;
};



struct Rom{
    std::vector<uint8_t> byte_string;
};


Rom load_rom(const char* filepath);
GameFileHeader parse_header(const Rom& rom);

struct Cartridge{
    Rom game_rom;
    GameFileHeader header;

    
    Cartridge(Rom rom);

    
};



