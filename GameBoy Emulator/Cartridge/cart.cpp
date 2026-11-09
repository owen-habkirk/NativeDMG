//
//  cart.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/7/26.
//
#include "cart.hpp"
#include <fstream>
#include <stdexcept>
#include <algorithm>
#include <iostream>

constexpr std::array<std::uint8_t, 48> OfficialNintendoLogo = {
    0xCE, 0xED, 0x66, 0x66, 0xCC, 0x0D, 0x00, 0x0B,
    0x03, 0x73, 0x00, 0x83, 0x00, 0x0C, 0x00, 0x0D,
    0x00, 0x08, 0x11, 0x1F, 0x88, 0x89, 0x00, 0x0E,
    0xDC, 0xCC, 0x6E, 0xE6, 0xDD, 0xDD, 0xD9, 0x99,
    0xBB, 0xBB, 0x67, 0x63, 0x6E, 0x0E, 0xEC, 0xCC,
    0xDD, 0xDC, 0x99, 0x9F, 0xBB, 0xB9, 0x33, 0x3E
};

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



struct CartridgeInfo{ MapperType mapper_type; CartridgeCapabilities capabilities; };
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

Cartridge::Cartridge(Rom rom)
   :game_rom(std::move(rom)),
    header(parse_header(game_rom)),
    rom_size(get_header_rom_size(header.rom_size)),
    external_ram_size(get_ram_size(header.ram_size))
{
    const CartridgeInfo temp_info = get_cartridge_info(header.cartridge_type);
    type = temp_info.mapper_type;
    capabilities = temp_info.capabilities;
    
    if(type == MapperType::MBC2){
        internal_ram_size = 256;
    }
    
    check_errors();

}


void Cartridge::check_errors(){
    
    if(calculate_header_checksum(game_rom) != header.header_checksum){
        throw std::runtime_error("INVALID HEADER CHECKSUM");
    }
        
    if(!capabilities.has_ram && external_ram_size != 0){
        throw std::runtime_error("CARTRIDGE TYPE DOES NOT SUPPORT EXTERNAL RAM");
    }
    
    if(type == MapperType::MBC2 && header.ram_size != 0x00){
        throw std::runtime_error("INVALID MBC2 RAM SIZE");
    }
    
    if(game_rom.byte_string.size() != rom_size){
        throw std::runtime_error("ROM FILE DOES NOT MATCH HEADER");
    }
    
    if(header.nintendo_logo != OfficialNintendoLogo){
        std::cerr << "WARNING: INVALID NINTENDO LOGO. "
                  << "BOOT ROM MAY REJECT THE CARTRIDGE"
                  << '\n';
    }
    
}
