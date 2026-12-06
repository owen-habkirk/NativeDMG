//
//  CartridgeFunctions.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/7/26.
//
#include "Cartridge.hpp"
#include "CartridgeFunctions.hpp"
#include <fstream>
#include <stdexcept>
#include <algorithm>
#include <iostream>

#ifdef DEBUG
#define PRINT(x) std::cout << x << '\n'
#else
#define PRINT(x)
#endif


Rom load_rom(const char* filepath){
    Rom temp_rom;
    
    std::ifstream file(filepath, std::ios::binary);
    if(!file.is_open()){
        throw std::runtime_error("COULD NOT OPEN ROM");
    }
    
    char byte;
    while (file.get(byte)) {
        temp_rom.byte_string.push_back(
            static_cast<std::uint8_t>(
                static_cast<unsigned char>(byte)
            )
        );
    }
    
    if(temp_rom.byte_string.size() < HeaderEndExclusive){
        throw std::runtime_error("ROM IS TOO SMALL");
    }
    
    if(temp_rom.byte_string.size() > MaxCartSize){
        throw std::runtime_error("UNSUPPORTED ROM SIZE");
    }
    
    PRINT("SUCESSFUL ROM LOAD");
    
    std::cout << "ROM SIZE: "
              << temp_rom.byte_string.size()
              << "\n";

    std::cout << std::hex;

    for(int i = 0; i < 16; i++){
        std::cout << (int)temp_rom.byte_string[i] << " ";
    }

    std::cout << std::dec << "\n";
    
    for(int i = 0x100; i < 0x150; i++) {
        std::cout << std::hex
                  << (int)temp_rom.byte_string[i] << " ";
    }
    std::cout << std::endl;
    
    for(int i = 0x210; i <= 0x21A; i++){
        std::cout << i << ": " << std::hex << int(temp_rom.byte_string[i]) << '\n';
    }
    
    return temp_rom;
}




GameFileHeader parse_header(const Rom& rom){
    if(rom.byte_string.size() < HeaderEndExclusive){
        throw std::runtime_error("ROM TOO SMALL TO CONTAIN HEADER");
    }
    const auto* data = rom.byte_string.data();
    
    GameFileHeader temp_header{};
    
    std::copy_n(data + 0x0100, 4, temp_header.entry_point.begin());

    std::copy_n(data + 0x0104, 48, temp_header.nintendo_logo.begin());

    std::copy_n(data + 0x0134, 11, temp_header.game_title.begin());

    std::copy_n(data + 0x013F, 4, temp_header.manufacturer_code.begin());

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


CartridgeInfo get_cartridge_info(std::uint8_t type) {
    switch(type) {
        case 0x00:
            return {MapperType::ROM_ONLY, {}};
            
        case 0x01:
            return {MapperType::MBC1, {}};
            
        case 0x02:
            return {MapperType::MBC1, {.has_ram = true}};
            
        case 0x03:
            return {MapperType::MBC1, {.has_ram = true, .has_battery = true}};
            
        case 0x05:
            return {MapperType::MBC2, {.has_ram = true}};
            
        case 0x06:
            return {MapperType::MBC2, {.has_ram = true, .has_battery = true}};
            
        case 0x08:
            return {MapperType::ROM_ONLY, {.has_ram = true}};
            
        case 0x09:
            return {MapperType::ROM_ONLY, {.has_ram = true, .has_battery = true}};
            
        case 0x0F:
            return {MapperType::MBC3, {.has_battery = true, .has_rtc = true}};
            
        case 0x10:
            return {MapperType::MBC3, {.has_ram = true, .has_battery = true, .has_rtc = true}};
            
        case 0x11:
            return {MapperType::MBC3, {}};
            
        case 0x12:
            return {MapperType::MBC3, {.has_ram = true}};
            
        case 0x13:
            return {MapperType::MBC3, {.has_ram = true, .has_battery = true}};
            
        case 0x19:
            return {MapperType::MBC5, {}};
            
        case 0x1A:
            return {MapperType::MBC5, {.has_ram = true}};
            
        case 0x1B:
            return {MapperType::MBC5, {.has_ram = true, .has_battery = true}};
            
        case 0x1C:
            return {MapperType::MBC5, {.has_rumble = true}};
            
        case 0x1D:
            return {MapperType::MBC5, {.has_ram = true, .has_rumble = true}};
            
        case 0x1E:
            return {MapperType::MBC5, {.has_ram = true, .has_battery = true, .has_rumble = true}};
            
        default:
            throw std::runtime_error("UNSUPPORTED CARTRIDGE TYPE");
    }
}
std::size_t get_header_rom_size(std::uint8_t size_code){
    if(size_code <= 0x08){
        return (std::size_t{32} * 1024) << size_code;
    }
    
    constexpr std::size_t bank_size = 16 * 1024;
    switch(size_code){
        case 0x52:
            return 72 * bank_size;
        case 0x53:
            return 80 * bank_size;
        case 0x54:
            return 96 * bank_size;
        default:
            throw std::runtime_error("UNSUPPORTED ROM SIZE");
    }
}

std::size_t get_ram_size(std::uint8_t size_code){
    switch(size_code){
        case 0x00:
            return 0;
        case 0x01:
            return 2 << 10;
        case 0x02:
            return 8 << 10;
        case 0x03:
            return 32 << 10;
        case 0x04:
            return 128 << 10;
        case 0x05:
            return 64 << 10;
        default:
            throw std::runtime_error("UNSUPPORTED RAM SIZE");
    }
}

std::uint8_t calculate_header_checksum(const Rom& rom){
    std::uint8_t temp_checksum = 0;
    
    for(std::size_t i = 0x0134; i <= 0x014C; ++i){
        temp_checksum = temp_checksum - rom.byte_string[i] - 1;
    }
    
    return temp_checksum;
}

std::uint8_t read_cartridge_type(const char* filepath) {
    std::ifstream file(filepath, std::ios::binary);

    if (!file.is_open()) {
        throw std::runtime_error("COULD NOT OPEN ROM");
    }

    file.seekg(0x0147);

    char byte;
    if (!file.get(byte)) {
        throw std::runtime_error("ROM TOO SMALL");
    }

    return static_cast<std::uint8_t>(
        static_cast<unsigned char>(byte)
    );
}



