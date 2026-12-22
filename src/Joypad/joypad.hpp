//
//  joypad.hpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 12/4/26.
//

#pragma once

#include <functional>
#include <cstdint>

enum class buttons{
    right,
    left,
    up,
    down,
    a,
    b,
    select,
    start
};

class joypad{
private:
    std::uint8_t selection = 0x30;
    std::uint8_t values = 0xFF;
    // 0 right
    // 1 left
    // 2 up
    // 3 down
    // 4 a
    // 5 b
    // 6 select
    // 7 start
    
    std::function<void()> interruptCallback;
    
    std::uint8_t getInputLines() const;
    void checkInterrupt(std::uint8_t oldState);
    
public:
    void setInterruptCallback(std::function<void()> callback);
    
    void press(buttons button);
    void release(buttons button);
    
    void write(std::uint8_t value);
    std::uint8_t read() const;
};
