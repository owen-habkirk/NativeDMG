//
//  cart.hpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/7/26.
//

#pragma once

#include <cstdint>
#include <array>
#include <vector>
#include <cstddef>
#include <utility>

constexpr std::size_t MaxCartSize = 8 * 1024 * 1024;
constexpr std::size_t HeaderEndExclusive = 0x0150;

enum class MapperType{
    ROM_ONLY,
    MBC1,
    MBC2,
    MBC3,
    MBC5,
    //UNKNOWN
};

struct CartridgeCapabilities{
    bool has_ram        = false;
    bool has_battery    = false;
    bool has_rtc        = false;
    bool has_rumble     = false;
};

struct GameFileHeader{
    std::array<std::uint8_t, 4>         entry_point;
    std::array<std::uint8_t, 48>        nintendo_logo;
    std::array<char, 11>                game_title;
    std::array<char, 4>                 manufacturer_code;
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
    std::vector<std::uint8_t> byte_string;
};

class Cartridge{
private:
    Rom game_rom;

    GameFileHeader header;

    std::size_t rom_size = 0;
    std::size_t external_ram_size = 0;
    std::size_t internal_ram_size = 0;
    MapperType type = MapperType::ROM_ONLY;
    CartridgeCapabilities capabilities{};
    
    void check_errors();
    
public:
    explicit Cartridge(Rom rom);
    
    const Rom& get_rom() const { return game_rom; }
    
    const GameFileHeader& get_header() const { return header; }
    
    std::size_t get_rom_size() const { return rom_size; }
    std::size_t get_external_ram_size() const { return external_ram_size; }
    std::size_t get_internal_ram_size() const { return internal_ram_size; }
    MapperType get_mapper_type() const { return type; }
    CartridgeCapabilities get_capabilities() const { return capabilities; }
    
};



