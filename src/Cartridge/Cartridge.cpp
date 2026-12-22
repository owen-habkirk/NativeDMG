//
//  Cartridge.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/9/26.
//
#include "Cartridge.hpp"
#include "CartridgeFunctions.hpp"
#include <iostream>
#include <fstream>
#include <system_error>

CartridgeImage::CartridgeImage(const char* filepath)
   :rom_filepath(filepath),
    save_filepath(
        std::filesystem::path("saves") /
        std::filesystem::path(filepath).filename().replace_extension(".sav")),
    game_rom(load_rom(filepath)),
    header(parse_header(game_rom)),
    rom_size(get_header_rom_size(header.rom_size)),
    external_ram_size(get_ram_size(header.ram_size)),
    total_rom_banks(rom_size / 0x4000),
    total_ram_banks(external_ram_size / 0x2000)
{
    const CartridgeInfo temp_info = get_cartridge_info(header.cartridge_type);
    type = temp_info.mapper_type;
    capabilities = temp_info.capabilities;
    
    if(type == MapperType::MBC2){
        internal_ram_size = 512;
    }
    
    if(capabilities.has_ram && external_ram_size > 0){
        external_ram.resize(external_ram_size, 0xFF);
    }
    
    check_errors();
    
    capabilities.has_battery ? std::cout << "HAS BATTERY \n" : std::cout << "NO BATTERY \n";
    capabilities.has_ram ? std::cout << "HAS RAM \n" : std::cout << "NO RAM \n";
    capabilities.has_rtc ? std::cout << "HAS RTC \n" : std::cout << "NO RTC \n";
    capabilities.has_rumble ? std::cout << "HAS RUMBLE \n" : std::cout << "NO RUMBLE \n";
}

CartridgeImage::~CartridgeImage(){
    saveBatterySave();
}

namespace {
constexpr char kRtcSaveMagic[8] = {'N', 'D', 'M', 'G', 'R', 'T', 'C', '1'};

void writeUint32(std::ofstream& file, std::uint32_t value){
    const std::array<std::uint8_t, 4> bytes{
        static_cast<std::uint8_t>(value),
        static_cast<std::uint8_t>(value >> 8),
        static_cast<std::uint8_t>(value >> 16),
        static_cast<std::uint8_t>(value >> 24)
    };
    file.write(reinterpret_cast<const char*>(bytes.data()),
               static_cast<std::streamsize>(bytes.size()));
}

void writeUint64(std::ofstream& file, std::uint64_t value){
    std::array<std::uint8_t, 8> bytes{};
    for(std::size_t i = 0; i < bytes.size(); ++i){
        bytes[i] = static_cast<std::uint8_t>(value >> (i * 8));
    }
    file.write(reinterpret_cast<const char*>(bytes.data()),
               static_cast<std::streamsize>(bytes.size()));
}

bool readUint32(std::ifstream& file, std::uint32_t& value){
    std::array<std::uint8_t, 4> bytes{};
    if(!file.read(reinterpret_cast<char*>(bytes.data()),
                  static_cast<std::streamsize>(bytes.size()))){
        return false;
    }
    value = static_cast<std::uint32_t>(bytes[0]) |
            (static_cast<std::uint32_t>(bytes[1]) << 8) |
            (static_cast<std::uint32_t>(bytes[2]) << 16) |
            (static_cast<std::uint32_t>(bytes[3]) << 24);
    return true;
}

bool readUint64(std::ifstream& file, std::uint64_t& value){
    std::array<std::uint8_t, 8> bytes{};
    if(!file.read(reinterpret_cast<char*>(bytes.data()),
                  static_cast<std::streamsize>(bytes.size()))){
        return false;
    }
    value = 0;
    for(std::size_t i = 0; i < bytes.size(); ++i){
        value |= static_cast<std::uint64_t>(bytes[i]) << (i * 8);
    }
    return true;
}
}

void CartridgeImage::saveBatterySave() const{
    if(!capabilities.has_battery || external_ram.empty()){
        return;
    }

    std::error_code directoryError;
    std::filesystem::create_directories(save_filepath.parent_path(), directoryError);
    if(directoryError){
        std::cerr << "Could not create save directory: "
                  << directoryError.message() << '\n';
        return;
    }

    std::ofstream file(save_filepath, std::ios::binary | std::ios::trunc);
    if(!file){
        std::cerr << "Could not open save file: "
                  << save_filepath.string() << '\n';
        return;
    }

    file.write(
        reinterpret_cast<const char*>(external_ram.data()),
        static_cast<std::streamsize>(external_ram.size()));
    if(!file){
        std::cerr << "Could not write save file: "
                  << save_filepath.string() << '\n';
    }
}

void CartridgeImage::loadBatterySave(){
    if(!capabilities.has_battery || external_ram.empty()){
        return;
    }

    std::ifstream file(save_filepath, std::ios::binary);
    if(!file){
        return;
    }

    file.read(
        reinterpret_cast<char*>(external_ram.data()),
        static_cast<std::streamsize>(external_ram.size()));
    if(!file && !file.eof()){
        std::cerr << "Could not read save file: "
                  << save_filepath.string() << '\n';
    }
}


CartridgeData::CartridgeData(const char* file)
: filepath(file){
    type = get_cartridge_info(read_cartridge_type(filepath)).mapper_type;
}



void CartridgeImage::check_errors(){
    
    if(calculate_header_checksum(game_rom) != header.header_checksum){
        std::cerr << "WARNING: INVALID HEADER CHECKSUM" << '\n';
    }
        
    if(!capabilities.has_ram && external_ram_size != 0){
        std::cerr << "WARNING: CARTRIDGE TYPE DOES NOT SUPPORT EXTERNAL RAM" << '\n';
    }
    
    if(type == MapperType::MBC2 && header.ram_size != 0x00){
        std::cerr << "WARNING: INVALID MBC2 RAM SIZE" << '\n';
    }
    
    if(game_rom.byte_string.size() != rom_size){
        std::cerr << "WARNING: ROM FILE DOES NOT MATCH HEADER" << '\n';
    }
    
    if(header.nintendo_logo != OfficialNintendoLogo){
        std::cerr << "WARNING: INVALID NINTENDO LOGO. "
                  << "BOOT ROM MAY REJECT THE CARTRIDGE"
                  << '\n';
    }
    
}

std::uint8_t CartridgeImage::read_rom(std::size_t address) const {
    if(address >= game_rom.byte_string.size()){
        return 0xFF;
    }
    return game_rom.byte_string[address];
}

std::uint8_t ROM_ONLY_Cartridge::read(std::uint16_t address){
    if(address <= 0x7FFF){
        return read_rom(address);
    }
    
    if(address >= 0xA000 && address <= 0xBFFF){
        if(external_ram.empty()){
            return 0xFF;
        }
        
        std::size_t index = address - 0xA000;
        if(index >= external_ram.size()){
            return 0xFF;
        }
        
        return external_ram[index];
    }

    return 0xFF;
}

bool ROM_ONLY_Cartridge::write(std::uint16_t address, std::uint8_t value){
    if(address >= 0xA000 && address <= 0xBFFF){
        if(!external_ram.empty()){
            std::size_t index = address - 0xA000;
            if(index < external_ram.size()){
                external_ram[index] = value;
            }
        }
    }
    return true;
}

std::uint8_t MBC1_Cartridge::read(std::uint16_t address){
    MemoryRegions region = find_bank(address);
    switch(region){
        case MemoryRegions::ROM_BANK_0:{
            std::size_t bank = 0;
            if(banking_mode == 1){
                if(total_rom_banks != 0){
                    bank = (bank_upper << 5) % total_rom_banks;
                }
            }
            return read_rom(bank * 0x4000 + address);
        }
            
        case MemoryRegions::ROM_BANK_N:{
            std::size_t bank = get_rom_bank();
            
            if(total_rom_banks != 0){
                bank %= total_rom_banks;
            }
            
            return read_rom(bank * 0x4000 + address - 0x4000);
        }
            
        case MemoryRegions::EXTERNAL_RAM:{
            if(!ram_enabled || external_ram.empty()){
                return 0xFF;
            }
            
            std::size_t bank = get_ram_bank();
            std::size_t offset = address - 0xA000;
            std::size_t index = (bank * 0x2000 + offset) % external_ram.size();
            
            if(external_ram.empty()){
                return 0xFF;
            }
            
            return external_ram[index];
        }
            
        default:{
            return 0xFF;
        }
    }
}

bool MBC1_Cartridge::write(std::uint16_t address, std::uint8_t value){
    if(address <= 0x1FFF){
        ram_enabled = (value & 0x0F) == 0x0A;
    }else if(address <= 0x3FFF){
        rom_bank_low = value & 0x1F;
        if(rom_bank_low == 0){
            rom_bank_low = 1;
        }
    }else if(address <= 0x5FFF){
        bank_upper = (value & 0x03);
    }else if(address <= 0x7FFF){
        banking_mode = (value & 0x01);
    }else if(address >= 0xA000 && address <= 0xBFFF){
        if(!(ram_enabled) || external_ram.empty()){
            return true;
        }
        
        std::size_t bank = get_ram_bank();
        std::size_t offset = address - 0xA000;
        std::size_t index = (bank * 0x2000 + offset) % external_ram.size();
        
        if(index < external_ram.size()){
            external_ram[index] = value;
        }
    }
    return true;
}

MemoryRegions MBC1_Cartridge::find_bank(std::uint16_t address){
    if(address <= 0x3FFF){
        return MemoryRegions::ROM_BANK_0;
    }
    
    if(address <= 0x7FFF){
        return MemoryRegions::ROM_BANK_N;
    }
    
    if(address >= 0xA000 && address <= 0xBFFF){
        return MemoryRegions::EXTERNAL_RAM;
    }
    
    return MemoryRegions::UNKNOWN;
}

MBC2_Cartridge::~MBC2_Cartridge(){
    saveBatterySave();
}

void MBC2_Cartridge::saveBatterySave() const{
    if(!capabilities.has_battery){
        return;
    }

    std::error_code directoryError;
    std::filesystem::create_directories(save_filepath.parent_path(), directoryError);
    if(directoryError){
        std::cerr << "Could not create save directory: "
                  << directoryError.message() << '\n';
        return;
    }

    std::ofstream file(save_filepath, std::ios::binary | std::ios::trunc);
    if(!file){
        std::cerr << "Could not open save file: "
                  << save_filepath.string() << '\n';
        return;
    }

    file.write(
        reinterpret_cast<const char*>(internal_ram.data()),
        static_cast<std::streamsize>(internal_ram.size()));
    if(!file){
        std::cerr << "Could not write save file: "
                  << save_filepath.string() << '\n';
    }
}

void MBC2_Cartridge::loadBatterySave(){
    if(!capabilities.has_battery){
        return;
    }

    std::ifstream file(save_filepath, std::ios::binary);
    if(!file){
        return;
    }

    file.read(
        reinterpret_cast<char*>(internal_ram.data()),
        static_cast<std::streamsize>(internal_ram.size()));
    if(!file && !file.eof()){
        std::cerr << "Could not read save file: "
                  << save_filepath.string() << '\n';
    }
}

std::uint8_t MBC2_Cartridge::read(std::uint16_t address){
    if(address <= 0x3FFF){
        return read_rom(address);
    }

    if(address <= 0x7FFF){
        std::size_t bank = rom_bank % total_rom_banks;
        std::size_t index = bank * 0x4000 + (address - 0x4000);

        if(index >= game_rom.byte_string.size()){
            return 0xFF;
        }

        return game_rom.byte_string[index];
    }

    if(address >= 0xA000 && address <= 0xBFFF){
        if(!ram_enabled){
            return 0xFF;
        }
        std::size_t index = address & 0x01FF;

        return 0xF0 | (internal_ram[index] & 0x0F);
    }
    return 0xFF;
}

bool MBC2_Cartridge::write(std::uint16_t address, std::uint8_t value){
    if(address <= 0x3FFF){
        int bit_8 = (address & (1 << 8)) != 0;
        if(bit_8 == 0){
            ram_enabled = (value & 0x0F) == 0x0A;
        }else{
            rom_bank = value & 0x0F;
            if(rom_bank == 0){
                rom_bank = 1;
            }
        }
    }else if(address >= 0x4000 && address <= 0x7FFF){
    }else if(address >= 0xA000 && address <= 0xBFFF){
        if(!ram_enabled){
            return true;
        }
        std::size_t index = address & 0x01FF;
        internal_ram[index] = value & 0x0F;
    }
    
    return true;
}

void MBC3_Cartridge::advance_rtc(){
    const auto now = std::chrono::steady_clock::now();
    if(!capabilities.has_rtc){
        last_rtc_update = now;
        return;
    }

    if(rtc_registers[4] & 0x40){
        last_rtc_update = now;
        return;
    }

    const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
        now - last_rtc_update).count();
    if(elapsed <= 0){
        return;
    }
    last_rtc_update += std::chrono::seconds(elapsed);

    const std::uint64_t total_seconds =
        rtc_registers[0] +
        static_cast<std::uint64_t>(rtc_registers[1]) * 60 +
        static_cast<std::uint64_t>(rtc_registers[2]) * 3600 +
        static_cast<std::uint64_t>(rtc_registers[3] | ((rtc_registers[4] & 1) << 8)) * 86400 +
        static_cast<std::uint64_t>(elapsed);

    std::uint64_t days = total_seconds / 86400;
    const std::uint64_t day_seconds = total_seconds % 86400;
    if(days >= 512){
        rtc_registers[4] |= 0x80;
        days %= 512;
    }
    rtc_registers[0] = static_cast<std::uint8_t>(day_seconds % 60);
    rtc_registers[1] = static_cast<std::uint8_t>((day_seconds / 60) % 60);
    rtc_registers[2] = static_cast<std::uint8_t>(day_seconds / 3600);
    rtc_registers[3] = static_cast<std::uint8_t>(days & 0xFF);
    rtc_registers[4] = static_cast<std::uint8_t>(
        (rtc_registers[4] & 0xC0) | ((days >> 8) & 1));
}

std::uint8_t MBC3_Cartridge::read_rtc_register(std::uint8_t selector){
    if(!capabilities.has_rtc || selector < 0x08 || selector > 0x0C){
        return 0xFF;
    }
    advance_rtc();
    const auto index = static_cast<std::size_t>(selector - 0x08);
    return rtc_latched ? latched_rtc_registers[index] : rtc_registers[index];
}

void MBC3_Cartridge::write_rtc_register(std::uint8_t selector, std::uint8_t value){
    if(!capabilities.has_rtc || selector < 0x08 || selector > 0x0C){
        return;
    }
    advance_rtc();
    const auto index = static_cast<std::size_t>(selector - 0x08);
    switch(selector){
        case 0x08:
            rtc_registers[index] = (value & 0x3F) % 60;
            break;
        case 0x09:
            rtc_registers[index] = (value & 0x3F) % 60;
            break;
        case 0x0A:
            rtc_registers[index] = (value & 0x1F) % 24;
            break;
        case 0x0B:
            rtc_registers[index] = value;
            break;
        case 0x0C:
            rtc_registers[index] = value & 0xC1;
            break;
    }
    last_rtc_update = std::chrono::steady_clock::now();
}

std::uint8_t MBC3_Cartridge::read(std::uint16_t address){
    switch(find_bank(address)){
        case MemoryRegions::ROM_BANK_0:
            return read_rom(address);
        case MemoryRegions::ROM_BANK_N: {
            if(total_rom_banks == 0){
                return 0xFF;
            }
            const auto bank = static_cast<std::size_t>(rom_bank) % total_rom_banks;
            return read_rom(bank * 0x4000 + (address - 0x4000));
        }
        case MemoryRegions::EXTERNAL_RAM:
            if(!ram_rtc_enabled){
                return 0xFF;
            }
            if(ram_rtc_bank <= 0x03){
                if(external_ram.empty()){
                    return 0xFF;
                }
                const auto offset = static_cast<std::size_t>(address - 0xA000);
                const auto index =
                    (static_cast<std::size_t>(ram_rtc_bank) * 0x2000 + offset) %
                    external_ram.size();
                return external_ram[index];
            }
            return read_rtc_register(ram_rtc_bank);
        default:
            return 0xFF;
    }
}

bool MBC3_Cartridge::write(std::uint16_t address, std::uint8_t value){
    if(address <= 0x1FFF){
        ram_rtc_enabled = (value & 0x0F) == 0x0A;
    }else if(address <= 0x3FFF){
        rom_bank = value & 0x7F;
        if(rom_bank == 0){
            rom_bank = 1;
        }
    }else if(address <= 0x5FFF){
        ram_rtc_bank = value;
    }else if(address <= 0x7FFF){
        if(value == 0){
            latch_armed = true;
        }else if(value == 1 && latch_armed){
            advance_rtc();
            latched_rtc_registers = rtc_registers;
            rtc_latched = true;
            latch_armed = false;
        }else{
            latch_armed = false;
        }
    }else if(address >= 0xA000 && address <= 0xBFFF && ram_rtc_enabled){
        if(ram_rtc_bank <= 0x03){
            if(!external_ram.empty()){
                const auto offset = static_cast<std::size_t>(address - 0xA000);
                const auto index =
                    (static_cast<std::size_t>(ram_rtc_bank) * 0x2000 + offset) %
                    external_ram.size();
                external_ram[index] = value;
            }
        }else{
            write_rtc_register(ram_rtc_bank, value);
        }
    }
    return true;
}

MemoryRegions MBC3_Cartridge::find_bank(std::uint16_t address){
    if(address <= 0x3FFF){
        return MemoryRegions::ROM_BANK_0;
    }
    if(address <= 0x7FFF){
        return MemoryRegions::ROM_BANK_N;
    }
    if(address >= 0xA000 && address <= 0xBFFF){
        return MemoryRegions::EXTERNAL_RAM;
    }
    return MemoryRegions::UNKNOWN;
}

void MBC3_Cartridge::saveBatterySave() const{
    if(!capabilities.has_battery){
        return;
    }

    std::error_code directoryError;
    std::filesystem::create_directories(save_filepath.parent_path(), directoryError);
    if(directoryError){
        std::cerr << "Could not create save directory: "
                  << directoryError.message() << '\n';
        return;
    }

    const_cast<MBC3_Cartridge*>(this)->advance_rtc();

    std::ofstream file(save_filepath, std::ios::binary | std::ios::trunc);
    if(!file){
        std::cerr << "Could not open save file: "
                  << save_filepath.string() << '\n';
        return;
    }

    file.write(kRtcSaveMagic, sizeof(kRtcSaveMagic));
    writeUint32(file, static_cast<std::uint32_t>(external_ram.size()));
    if(!external_ram.empty()){
        file.write(
            reinterpret_cast<const char*>(external_ram.data()),
            static_cast<std::streamsize>(external_ram.size()));
    }

    const auto savedUnixSeconds =
        std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
    writeUint64(file, static_cast<std::uint64_t>(savedUnixSeconds));
    file.write(reinterpret_cast<const char*>(rtc_registers.data()),
               static_cast<std::streamsize>(rtc_registers.size()));
    file.write(reinterpret_cast<const char*>(latched_rtc_registers.data()),
               static_cast<std::streamsize>(latched_rtc_registers.size()));

    const std::array<std::uint8_t, 2> flags{
        static_cast<std::uint8_t>(rtc_latched),
        static_cast<std::uint8_t>(latch_armed)
    };
    file.write(reinterpret_cast<const char*>(flags.data()),
               static_cast<std::streamsize>(flags.size()));

    if(!file){
        std::cerr << "Could not write save file: "
                  << save_filepath.string() << '\n';
    }
}

void MBC3_Cartridge::loadBatterySave(){
    if(!capabilities.has_battery){
        return;
    }

    std::ifstream file(save_filepath, std::ios::binary);
    if(!file){
        return;
    }

    std::array<char, 8> magic{};
    if(!file.read(magic.data(), static_cast<std::streamsize>(magic.size()))){
        return;
    }

    if(std::equal(magic.begin(), magic.end(), kRtcSaveMagic)){
        std::uint32_t savedRamSize = 0;
        if(!readUint32(file, savedRamSize)){
            std::cerr << "Invalid save file: "
                      << save_filepath.string() << '\n';
            return;
        }
        if(savedRamSize != external_ram.size()){
            std::cerr << "Save file RAM size does not match cartridge: "
                      << save_filepath.string() << '\n';
            return;
        }
        if(!external_ram.empty()){
            file.read(
                reinterpret_cast<char*>(external_ram.data()),
                static_cast<std::streamsize>(external_ram.size()));
        }

        std::uint64_t savedUnixSeconds = 0;
        if(!readUint64(file, savedUnixSeconds) ||
           !file.read(reinterpret_cast<char*>(rtc_registers.data()),
                      static_cast<std::streamsize>(rtc_registers.size())) ||
           !file.read(reinterpret_cast<char*>(latched_rtc_registers.data()),
                      static_cast<std::streamsize>(latched_rtc_registers.size()))){
            std::cerr << "Invalid RTC save data: "
                      << save_filepath.string() << '\n';
            return;
        }

        std::array<std::uint8_t, 2> flags{};
        if(!file.read(reinterpret_cast<char*>(flags.data()),
                      static_cast<std::streamsize>(flags.size()))){
            std::cerr << "Invalid RTC save flags: "
                      << save_filepath.string() << '\n';
            return;
        }
        rtc_latched = flags[0] != 0;
        latch_armed = flags[1] != 0;
        last_rtc_update = std::chrono::steady_clock::now();

        const auto nowSeconds =
            std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::system_clock::now().time_since_epoch()).count();
        if(savedUnixSeconds <= static_cast<std::uint64_t>(nowSeconds) &&
           !(rtc_registers[4] & 0x40)){
            std::uint64_t elapsed =
                static_cast<std::uint64_t>(nowSeconds) - savedUnixSeconds;

            std::uint64_t totalSeconds =
                rtc_registers[0] +
                static_cast<std::uint64_t>(rtc_registers[1]) * 60 +
                static_cast<std::uint64_t>(rtc_registers[2]) * 3600 +
                static_cast<std::uint64_t>(
                    rtc_registers[3] |
                    ((rtc_registers[4] & 1) << 8)) * 86400 +
                elapsed;

            std::uint64_t days = totalSeconds / 86400;
            const std::uint64_t daySeconds = totalSeconds % 86400;
            if(days >= 512){
                rtc_registers[4] |= 0x80;
                days %= 512;
            }
            rtc_registers[0] = static_cast<std::uint8_t>(daySeconds % 60);
            rtc_registers[1] = static_cast<std::uint8_t>((daySeconds / 60) % 60);
            rtc_registers[2] = static_cast<std::uint8_t>(daySeconds / 3600);
            rtc_registers[3] = static_cast<std::uint8_t>(days & 0xFF);
            rtc_registers[4] = static_cast<std::uint8_t>(
                (rtc_registers[4] & 0xC0) | ((days >> 8) & 1));
        }
        return;
    }

    file.clear();
    file.seekg(0);
    if(!external_ram.empty()){
        file.read(
            reinterpret_cast<char*>(external_ram.data()),
            static_cast<std::streamsize>(external_ram.size()));
    }
}

std::uint8_t MBC5_Cartridge::read(std::uint16_t address){
    switch(find_bank(address)){
        case MemoryRegions::ROM_BANK_0:
            return read_rom(address);
        case MemoryRegions::ROM_BANK_N: {
            if(total_rom_banks == 0){
                return 0xFF;
            }
            const auto bank = static_cast<std::size_t>(rom_bank) % total_rom_banks;
            return read_rom(bank * 0x4000 + (address - 0x4000));
        }
        case MemoryRegions::EXTERNAL_RAM: {
            if(!ram_enabled || external_ram.empty()){
                return 0xFF;
            }
            const auto offset = static_cast<std::size_t>(address - 0xA000);
            const auto index =
                (static_cast<std::size_t>(ram_bank) * 0x2000 + offset) %
                external_ram.size();
            return external_ram[index];
        }
        default:
            return 0xFF;
    }
}

bool MBC5_Cartridge::write(std::uint16_t address, std::uint8_t value){
    if(address <= 0x1FFF){
        ram_enabled = (value & 0x0F) == 0x0A;
    }else if(address <= 0x2FFF){
        rom_bank = static_cast<std::uint16_t>((rom_bank & 0x100) | value);
    }else if(address <= 0x3FFF){
        rom_bank = static_cast<std::uint16_t>(
            (rom_bank & 0x0FF) | ((value & 1) << 8));
    }else if(address <= 0x5FFF){
        if(capabilities.has_rumble){
            rumble_enabled = (value & 0x08) != 0;
            ram_bank = value & 0x07;
        }else{
            ram_bank = value & 0x0F;
        }
    }else if(address >= 0xA000 && address <= 0xBFFF &&
             ram_enabled && !external_ram.empty()){
        const auto offset = static_cast<std::size_t>(address - 0xA000);
        const auto index =
            (static_cast<std::size_t>(ram_bank) * 0x2000 + offset) %
            external_ram.size();
        external_ram[index] = value;
    }
    return true;
}

MemoryRegions MBC5_Cartridge::find_bank(std::uint16_t address){
    if(address <= 0x3FFF){
        return MemoryRegions::ROM_BANK_0;
    }
    if(address <= 0x7FFF){
        return MemoryRegions::ROM_BANK_N;
    }
    if(address >= 0xA000 && address <= 0xBFFF){
        return MemoryRegions::EXTERNAL_RAM;
    }
    return MemoryRegions::UNKNOWN;
}




std::unique_ptr<CartridgeImage> MakeCartridge(const char* filepath){
    CartridgeData temp_data(filepath);
    std::unique_ptr<CartridgeImage> cartridge;
    
    switch(temp_data.type){
        case MapperType::ROM_ONLY:
            std::cout << "ROM_ONLY CARTRIDGE" << '\n';
            cartridge = std::make_unique<ROM_ONLY_Cartridge>(std::move(temp_data));
            break;
            
        case MapperType::MBC1:
            std::cout << "MBC1 CARTRIDGE" << '\n';
            cartridge = std::make_unique<MBC1_Cartridge>(std::move(temp_data));
            break;
            
        case MapperType::MBC2:
            std::cout << "MBC2 Cartridge" << '\n';
            cartridge = std::make_unique<MBC2_Cartridge>(std::move(temp_data));
            break;
            
        case MapperType::MBC3:
            std::cout << "MBC3 Cartridge" << '\n';
            cartridge = std::make_unique<MBC3_Cartridge>(std::move(temp_data));
            break;
            
        case MapperType::MBC5:
            std::cout << "MBC5 Cartridge" << '\n';
            cartridge = std::make_unique<MBC5_Cartridge>(std::move(temp_data));
            break;
            
        default:
            throw std::runtime_error("UNKNOWN CARTRIDGE TYPE");
    }

    cartridge->loadBatterySave();
    return cartridge;
}
