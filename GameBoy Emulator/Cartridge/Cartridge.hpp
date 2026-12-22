//
//  Cartridge.hpp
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
#include <memory>
#include <stdexcept>
#include <chrono>
#include <filesystem>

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

enum class MemoryRegions{
    ROM_BANK_0,
    ROM_BANK_N,
    EXTERNAL_RAM,
    MBC_REGISTER,
    UNKNOWN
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

struct CartridgeData{
    const char* filepath;
    MapperType type;
    
    CartridgeData(const char* filepath);
};

class CartridgeImage{
protected:
    std::filesystem::path rom_filepath;
    std::filesystem::path save_filepath;
    Rom game_rom;

    GameFileHeader header;

    std::size_t rom_size = 0;
    std::size_t external_ram_size = 0;
    std::size_t internal_ram_size = 0;
    MapperType type = MapperType::ROM_ONLY;
    CartridgeCapabilities capabilities{};
    
    std::vector<std::uint8_t> external_ram;
    
    void check_errors();
    
    std::uint8_t read_rom(std::size_t address) const;
    
    std::size_t total_rom_banks;
    std::size_t total_ram_banks;
    
public:
    explicit CartridgeImage(const char* filepath);
    virtual ~CartridgeImage();
    
    virtual std::uint8_t read(std::uint16_t address) = 0;
    virtual bool write(std::uint16_t address, std::uint8_t value) = 0;
    virtual MemoryRegions find_bank(std::uint16_t address) = 0;
    virtual void saveBatterySave() const;
    virtual void loadBatterySave();
    
    
    const Rom& get_rom() const { return game_rom; }
    
    const GameFileHeader& get_header() const { return header; }
    
    std::size_t get_rom_size() const { return rom_size; }
    std::size_t get_external_ram_size() const { return external_ram_size; }
    std::size_t get_internal_ram_size() const { return internal_ram_size; }
    MapperType get_mapper_type() const { return type; }
    CartridgeCapabilities get_capabilities() const { return capabilities; }
    
};

class ROM_ONLY_Cartridge : public CartridgeImage{
public:
    explicit ROM_ONLY_Cartridge(const CartridgeData& data): CartridgeImage(data.filepath){};
    ~ROM_ONLY_Cartridge() = default;
    
    std::uint8_t read(std::uint16_t address) override;
    bool write(std::uint16_t address, std::uint8_t value) override;
    MemoryRegions find_bank(std::uint16_t address) override { throw std::runtime_error("DO NOT USE 'ROM_ONLY_Cartridge::find_bank' YET"); };
};

class MBC1_Cartridge : public CartridgeImage{
private:
    bool ram_enabled = false;
    
    std::uint8_t rom_bank_low = 1;
    std::uint8_t bank_upper = 0;
    std::uint8_t banking_mode = 0;
    
    std::size_t get_rom_bank() const {
        std::size_t bank = rom_bank_low;
        if(banking_mode == 0){
            bank |= bank_upper << 5;
        }
        if(total_rom_banks != 0){
            bank %= total_rom_banks;
        }
        return bank;
    }
    
    std::size_t get_ram_bank() const {
        if(banking_mode == 0){
            return 0;
        }
        return (bank_upper & 0x03);
    }
    
public:
    explicit MBC1_Cartridge(const CartridgeData& data): CartridgeImage(data.filepath){};
    ~MBC1_Cartridge() = default;
    
    std::uint8_t read(std::uint16_t address) override;
    bool write(std::uint16_t address, std::uint8_t value) override;
    MemoryRegions find_bank(std::uint16_t address) override;
    
};

class MBC2_Cartridge : public CartridgeImage{
private:
    bool ram_enabled = false;
    std::uint8_t rom_bank = 1;
    
    std::array<std::uint8_t, 512> internal_ram{};
public:
    explicit MBC2_Cartridge(const CartridgeData& data): CartridgeImage(data.filepath){};
    ~MBC2_Cartridge() override;
    
    std::uint8_t read(std::uint16_t address) override;
    bool write(std::uint16_t address, std::uint8_t value) override;
    MemoryRegions find_bank(std::uint16_t address) override { throw; /*std::runtime_error("DO NOT USE 'MBC2_Cartridge::find_bank' YET");*/ };
    void saveBatterySave() const override;
    void loadBatterySave() override;
};

class MBC3_Cartridge : public CartridgeImage{
private:
    bool ram_rtc_enabled = false;
    std::uint8_t rom_bank = 1;
    std::uint8_t ram_rtc_bank = 0;

    std::array<std::uint8_t, 5> rtc_registers{};
    std::array<std::uint8_t, 5> latched_rtc_registers{};
    bool rtc_latched = false;
    bool latch_armed = false;
    std::chrono::steady_clock::time_point last_rtc_update = std::chrono::steady_clock::now();

    void advance_rtc();
    std::uint8_t read_rtc_register(std::uint8_t selector);
    void write_rtc_register(std::uint8_t selector, std::uint8_t value);

public:
    explicit MBC3_Cartridge(const CartridgeData& data): CartridgeImage(data.filepath){};
    ~MBC3_Cartridge() = default;
    
    std::uint8_t read(std::uint16_t address) override;
    bool write(std::uint16_t address, std::uint8_t value) override;
    MemoryRegions find_bank(std::uint16_t address) override;
    void saveBatterySave() const override;
    void loadBatterySave() override;
};

class MBC5_Cartridge : public CartridgeImage{
private:
    bool ram_enabled = false;
    bool rumble_enabled = false;
    std::uint16_t rom_bank = 1;
    std::uint8_t ram_bank = 0;

public:
    explicit MBC5_Cartridge(const CartridgeData& data): CartridgeImage(data.filepath){};
    ~MBC5_Cartridge() = default;
    
    std::uint8_t read(std::uint16_t address) override;
    bool write(std::uint16_t address, std::uint8_t value) override;
    MemoryRegions find_bank(std::uint16_t address) override;
};

//This is what ill use in other files to make a cartridge object
std::unique_ptr<CartridgeImage> MakeCartridge(const char* filepath);
