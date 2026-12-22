//
//  CartridgeFunctions.hpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/10/26.
//
#pragma once
#include <stdexcept>
#include <array>
#include <cstdint>
#include <cstddef>
#include "Cartridge.hpp"


#ifdef DEBUG
#define PRINT(x) std::cout << x << '\n'
#else
#define PRINT(x)
#endif

constexpr std::array<std::uint8_t, 48> OfficialNintendoLogo = {
    0xCE, 0xED, 0x66, 0x66, 0xCC, 0x0D, 0x00, 0x0B,
    0x03, 0x73, 0x00, 0x83, 0x00, 0x0C, 0x00, 0x0D,
    0x00, 0x08, 0x11, 0x1F, 0x88, 0x89, 0x00, 0x0E,
    0xDC, 0xCC, 0x6E, 0xE6, 0xDD, 0xDD, 0xD9, 0x99,
    0xBB, 0xBB, 0x67, 0x63, 0x6E, 0x0E, 0xEC, 0xCC,
    0xDD, 0xDC, 0x99, 0x9F, 0xBB, 0xB9, 0x33, 0x3E
};


Rom load_rom(const char* filepath);



GameFileHeader parse_header(const Rom& rom);



struct CartridgeInfo{ MapperType mapper_type; CartridgeCapabilities capabilities; };
CartridgeInfo get_cartridge_info(std::uint8_t type);

std::size_t get_header_rom_size(std::uint8_t size_code);

std::size_t get_ram_size(std::uint8_t size_code);

std::uint8_t calculate_header_checksum(const Rom& rom);

std::uint8_t read_cartridge_type(const char* filepath);



