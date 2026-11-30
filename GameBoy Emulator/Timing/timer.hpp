//
//  timer.hpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 11/26/26.
//

#pragma once
#include <cstdint>

//#include "../Memory Bus/bus.hpp"
class Bus;


class Timer{
private:
    Bus& memory;

    std::uint16_t divider = 0;
    //std::uint16_t timerCounter = 0;
    
    //std::uint8_t DIV;
    std::uint8_t TIMA = 0;
    std::uint8_t TMA = 0;
    std::uint8_t TAC = 0;
    
    int overflowDelay = -1;
    static constexpr int NO_OVERFLOW = -1;
    
private:
    bool timerSignal();
    void incrementTIMA();
    bool isOverflowPending() const;
    
public:
    explicit Timer(Bus& bus): memory(bus) {}
    
    void tick(int cycles);
    
    void writeDIV();
    void writeTAC(std::uint8_t value);
    void writeTIMA(std::uint8_t value);
    void writeTMA(std::uint8_t value);
    
    std::uint8_t readDIV();
    std::uint8_t readTIMA();
    std::uint8_t readTMA();
    std::uint8_t readTAC();
};
