//
//  apu.cpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 12/5/26.
//

#include "apu.hpp"

void APU::tickSquare(squareChannel& channel){
    if(!channel.enabled){
        return;
    }
    
    if(channel.timer > 0){
        channel.timer--;
    }
    
    if(channel.timer == 0){
        channel.timer = (2048 - channel.frequency) * 4;
        
        channel.dutyPosition = (channel.dutyPosition + 1) & 7;
    }
}

float APU::outputSquare(squareChannel& channel) const {
    if(!channel.enabled || !channel.dacEnabled){
        return 0.0f;
    }
    
    static constexpr std::array<std::uint8_t, 4> DUTY_PATTERNS = {
        0b00000001,
        0b10000001,
        0b10000111,
        0b01111110
    };
    
    std::uint8_t bit = (DUTY_PATTERNS[channel.duty] >> (7 - channel.dutyPosition)) & 1;
    
    return bit ? static_cast<float>(channel.volume) : 0.0f;
}


void APU::triggerSquare(squareChannel& channel, bool isSquare1){
    channel.enabled = channel.dacEnabled;

    channel.timer = (2048 - channel.frequency) * 4;
    channel.volume = channel.initialVolume;
    channel.envelopeTimer =
    channel.envelopePeriod == 0 ? 8 : channel.envelopePeriod;

    if(channel.length == 0){
        channel.length = 64;
        if(channel.lengthEnabled && (frameStep & 1)){
            --channel.length;
        }
    }
    
    if(isSquare1){
        sweepShadowFrequency = square1.frequency;
        
        sweepTimer = sweepPeriod == 0 ? 8 : sweepPeriod;
        
        sweepEnabled = sweepPeriod != 0 || sweepShift != 0;
        
        sweepNegateUsed = false;
        
        if(sweepShift != 0){
            std::uint16_t result;
            if(!calculateSweepFrequency(result)){
                square1.enabled = false;
            }
        }
    }
}


void APU::tickWave(){
    if(!wave.enabled){
        return;
    }

    if(wave.timer > 0){
        wave.timer--;
    }

    if(wave.timer == 0){
        wave.timer = (2048 - wave.frequency) * 2;

        wave.position = (wave.position + 1) & 31;
        
        const std::uint8_t byte = waveRam[wave.position / 2];
        wave.sampleBuffer = (wave.position & 1) ? (byte & 0x0F) : (byte >> 4);
        waveRamAccessThisCycle = true;
    }
}

float APU::outputWave() const {
    if(!wave.enabled || !wave.dacEnabled){
        return 0.0f;
    }
    
    switch(wave.volumeCode){
        case 0: return 0.0f;
        case 1: return static_cast<float>(wave.sampleBuffer);
        case 2: return static_cast<float>(wave.sampleBuffer >> 1);
        case 3: return static_cast<float>(wave.sampleBuffer >> 2);
    }
    
    return 0.0f;
}


void APU::triggerWave(){
    const bool wasActive = wave.enabled;
    const std::size_t byteIndex = wave.position / 2;

    if(wasActive && waveRamAccessThisCycle){
        if(byteIndex < 4){
            waveRam[0] = waveRam[byteIndex];
        }else{
            const std::size_t sourceStart = (byteIndex / 4) * 4;
            const std::array<std::uint8_t, 4> copiedBytes = {
                waveRam[sourceStart],
                waveRam[sourceStart + 1],
                waveRam[sourceStart + 2],
                waveRam[sourceStart + 3]
            };

            for(std::size_t i = 0; i < copiedBytes.size(); ++i){
                waveRam[i] = copiedBytes[i];
            }
        }
    }

    wave.enabled = wave.dacEnabled;

    if(wave.length == 0){
        if(wave.lengthEnabled && (frameStep % 2) == 1){
            wave.length = 255;
        }else{
            wave.length = 256;
        }
    }

    wave.position = 0;
    wave.timer = (2048 - wave.frequency) * 2;
}

void APU::tickNoise(){
    if(!noise.enabled){
        return;
    }
    
    if(noise.timer > 0){
        noise.timer--;
    }
    
    if(noise.timer == 0){
        static constexpr std::array<std::uint8_t, 8> divisors = { 8, 16, 32, 48, 64, 80, 96, 112 };
        
        noise.timer = divisors[noise.divisorCode] << noise.clockShift;
        
        if(noise.clockShift >= 14){
            return;
        }
        
        std::uint16_t feedback = (noise.lfsr & 1) ^ ((noise.lfsr >> 1) & 1);
        
        noise.lfsr >>= 1;
        noise.lfsr |= feedback << 14;
        
        if(noise.widthMode){
            noise.lfsr &= ~(1 << 6);
            noise.lfsr |= feedback << 6;
        }
    }
}

float APU::outputNoise() const {
    if(!noise.enabled || !noise.dacEnabled){
        return 0.0f;
    }
    
    std::uint8_t bit = noise.lfsr & 1;
    
    return bit == 0 ? static_cast<float>(noise.volume) : 0.0f;
}

void APU::triggerNoise(){
    noise.enabled = noise.dacEnabled;
    
    if(noise.length == 0){
        if(noise.lengthEnabled && (frameStep % 2) == 1){
            noise.length = 63;
        }else{
            noise.length = 64;
        }
    }
    
    noise.lfsr = 0x7FFF;
    
    noise.volume = noise.initialVolume;
    
    noise.envelopeTimer = noise.envelopePeriod == 0 ? 8 : noise.envelopePeriod;
    
    static constexpr std::array<std::uint8_t, 8> divisors = { 8, 16, 32, 48, 64, 80, 96, 112 };
    
    noise.timer = divisors[noise.divisorCode] << noise.clockShift;
}

void APU::clockLengthCounters(){
    if(square1.lengthEnabled && square1.length > 0){
        square1.length--;
        
        if(square1.length == 0){
            square1.enabled = false;
        }
    }
    
    if(square2.lengthEnabled && square2.length > 0){
        square2.length--;
        
        if(square2.length == 0){
            square2.enabled = false;
        }
    }
    
    if(wave.lengthEnabled && wave.length > 0){
        wave.length--;
        
        if(wave.length == 0){
            wave.enabled = false;
        }
    }
    
    if(noise.lengthEnabled && noise.length > 0){
        noise.length--;
        
        if(noise.length == 0){
            noise.enabled = false;
        }
    }
}

void APU::clockEnvelopes(){
    auto clockEnvelope = [](auto& channel){
        if(!channel.enabled || channel.envelopePeriod == 0){
            return;
        }
        
        if(channel.envelopeTimer > 0){
            channel.envelopeTimer--;
        }
        
        if(channel.envelopeTimer == 0){
            channel.envelopeTimer = channel.envelopePeriod;
            
            if(channel.envelopeIncrease){
                if(channel.volume < 15){
                    channel.volume++;
                }
            }else{
                if(channel.volume > 0){
                    channel.volume--;
                }
            }
        }
    };
    
    clockEnvelope(square1);
    clockEnvelope(square2);
    clockEnvelope(noise);
}

bool APU::calculateSweepFrequency(std::uint16_t& result){
    int delta = sweepShadowFrequency >> sweepShift;

    int newFrequency;

    if(sweepNegate){
        newFrequency = sweepShadowFrequency - delta;
        sweepNegateUsed = true;
    }else{
        newFrequency = sweepShadowFrequency + delta;
    }

    if(newFrequency < 0 || newFrequency > 2047){
        return false;
    }

    result = static_cast<std::uint16_t>(newFrequency);
    return true;
}

void APU::clockSweep(){
    if(sweepTimer > 0){
        sweepTimer--;
    }

    if(sweepTimer != 0){
        return;
    }

    sweepTimer = sweepPeriod == 0 ? 8 : sweepPeriod;

    if(!sweepEnabled || sweepPeriod == 0){
        return;
    }

    if(sweepShift == 0){
        return;
    }

    std::uint16_t newFrequency;

    if(!calculateSweepFrequency(newFrequency)){
        square1.enabled = false;
        return;
    }

    sweepShadowFrequency = newFrequency;
    square1.frequency = newFrequency;

        // Perform the second overflow check.
    std::uint16_t ignored;

    if(!calculateSweepFrequency(ignored)){
        square1.enabled = false;
    }
}

void APU::write(std::uint16_t address, std::uint8_t value){
    if(address >= 0xFF30 && address <= 0xFF3F){
        if(!wave.enabled || waveRamAccessThisCycle){
            waveRam[address - 0xFF30] = value;
        }
        return;
    }
    
    if(address < 0xFF10 || address > 0xFF26){
        return;
    }
    
    if(address == 0xFF26){
        bool newPower = (value & 0x80) != 0;
        if(powered && !newPower){
            powered = false;
            
            registers.fill(0);
            
            square1 = {};
            square2 = {};
            wave = {};
            noise = {};
            
            channelRouting = 0;
            masterVolumeLeft = 0;
            masterVolumeRight = 0;
            vinLeft = false;
            vinRight = false;

            sweepShadowFrequency = 0;
            sweepTimer = 0;
            sweepPeriod = 0;
            sweepShift = 0;
            sweepNegate = false;
            sweepEnabled = false;
            sweepNegateUsed = false;
            
            frameStep = 0;
        }else if(!powered && newPower){
            powered = true;
            frameStep = 0;
        }
        return;
    }
    
    if(!powered){
        switch(address){
            case 0xFF11:
                square1.length = 64 - (value & 0x3F);
                break;
                
            case 0xFF16:
                square2.length = 64 - (value & 0x3F);
                break;
                
            case 0xFF1B:
                wave.length = 256 - value;
                break;
                
            case 0xFF20:
                noise.length = 64 - (value & 0x3F);
                break;
        }
        return;
    }
    
    registers[address - 0xFF10] = value;
    
    switch(address){
        case 0xFF10:{
            const bool newNegate = (value & 0x08) != 0;
            
            if(sweepNegate && !newNegate && sweepNegateUsed){
                square1.enabled = false;
            }
            
            sweepPeriod = (value >> 4) & 7;
            sweepNegate = value & 0x08;
            sweepShift = value & 7;
            break;
        }
            
        case 0xFF11:
            square1.duty = value >> 6;
            square1.length = 64 - (value & 0x3F);
            break;
            
        case 0xFF12:
            square1.initialVolume = value >> 4;
            square1.envelopeIncrease = value & 0x08;
            square1.envelopePeriod = value & 7;
            square1.dacEnabled = (value & 0xF8) != 0;
            if(!square1.dacEnabled){
                square1.enabled = false;
            }
            break;
            
        case 0xFF13:
            square1.frequency = (square1.frequency & 0x700) | value;
            break;
            
        case 0xFF14: {
            const bool trigger = (value & 0x80) != 0;
            const bool newLengthEnabled = (value & 0x40) != 0;

            if(!square1.lengthEnabled && newLengthEnabled && (frameStep & 1) && square1.length > 0){
                --square1.length;

                if(square1.length == 0 && !trigger){
                    square1.enabled = false;
                }
            }

            square1.frequency = (square1.frequency & 0xFF) | ((value & 7) << 8);
            square1.lengthEnabled = newLengthEnabled;

            if(trigger){
                triggerSquare(square1, true);
            }
            break;
        }
            
            
        case 0xFF16:
            square2.duty = value >> 6;
            square2.length = 64 - (value & 0x3F);
            break;
            
        case 0xFF17:
            square2.initialVolume = value >> 4;
            square2.envelopeIncrease = value & 0x08;
            square2.envelopePeriod = value & 7;
            square2.dacEnabled = (value & 0xF8) != 0;
            if(!square2.dacEnabled){
                square2.enabled = false;
            }
            break;
            
        case 0xFF18:
            square2.frequency = (square2.frequency & 0x700) | value;
            break;
            
        case 0xFF19:{
            const bool trigger = (value & 0x80) != 0;
            const bool newLengthEnabled = (value & 0x40) != 0;
            
            if(!square2.lengthEnabled && newLengthEnabled && (frameStep & 1) && square2.length > 0){
                --square2.length;
                
                if(square2.length == 0 && !trigger){
                    square2.enabled = false;
                }
            }
            
            square2.frequency = (square2.frequency & 0xFF) | ((value & 7) << 8);
            square2.lengthEnabled = newLengthEnabled;
            
            if(trigger){
                triggerSquare(square2, false);
            }
            break;
        }
            
            
        case 0xFF1A:
            wave.dacEnabled = value & 0x80;
            if(!wave.dacEnabled){
                wave.enabled = false;
            }
            break;
            
        case 0xFF1B:
            wave.length = 256 - value;
            break;
            
        case 0xFF1C:
            wave.volumeCode = (value >> 5) & 3;
            break;
            
        case 0xFF1D:
            wave.frequency = (wave.frequency & 0x700) | value;
            break;
            
        case 0xFF1E:{
            const bool trigger = (value & 0x80) != 0;
            const bool newLengthEnabled = (value & 0x40) != 0;
            
            if(!wave.lengthEnabled && newLengthEnabled && (frameStep & 1) && wave.length > 0){
                --wave.length;
                
                if(wave.length == 0 && !trigger){
                    wave.enabled = false;
                }
            }
            
            wave.frequency = (wave.frequency & 0xFF) | ((value & 7) << 8);
            wave.lengthEnabled = newLengthEnabled;
            
            if(trigger){
                triggerWave();
            }
            break;
        }
            
            
        case 0xFF20:
            noise.length = 64 - (value & 0x3F);
            break;
            
        case 0xFF21:
            noise.initialVolume = value >> 4;
            noise.envelopeIncrease = value & 0x08;
            noise.envelopePeriod = value & 7;
            noise.dacEnabled = (value & 0xF8) != 0;
            if(!noise.dacEnabled){
                noise.enabled = false;
            }
            break;
            
        case 0xFF22:
            noise.clockShift = value >> 4;
            noise.widthMode = value & 0x08;
            noise.divisorCode = value & 7;
            break;
            
        case 0xFF23:{
            const bool trigger = (value & 0x80) != 0;
            const bool newLengthEnabled = (value & 0x40) != 0;
            
            if(!noise.lengthEnabled && newLengthEnabled && (frameStep & 1) && noise.length > 0){
                --noise.length;
                
                if(noise.length == 0 && !trigger){
                    noise.enabled = false;
                }
            }
            
            //noise.frequency = (noise.frequency & 0xFF) | ((value & 7) << 8);
            noise.lengthEnabled = newLengthEnabled;
            
            if(trigger){
                triggerNoise();
            }
            break;
        }
            
        case 0xFF24:
            vinLeft = (value & 0x80) != 0;
            masterVolumeLeft = (value >> 4) & 0x07;
            
            vinRight = (value & 0x08) != 0;
            masterVolumeRight = value & 0x07;
            break;
            
        case 0xFF25:
            channelRouting = value;
            break;
    }
}


std::uint8_t APU::read(std::uint16_t address) const {
    if(address >= 0xFF30 && address <= 0xFF3F){
        if(wave.enabled && !waveRamAccessThisCycle){
            return 0xFF;
        }
        return waveRam[address - 0xFF30];
    }
    
    if(address < 0xFF10 || address > 0xFF26){
        return 0xFF;
    }
    
    if(address == 0xFF26){
        return (powered ? 0x80 : 0x00)
        | 0x70
        | (noise.enabled ? 0x08 : 0)
        | (wave.enabled ? 0x04 : 0)
        | (square2.enabled ? 0x02 : 0)
        | (square1.enabled ? 0x01 : 0);
    }
    
    static constexpr std::array<std::uint8_t, 0x17> readMasks = {
        0x80, 0x3F, 0x00, 0xFF, 0xBF,
        0xFF, 0x3F, 0x00, 0xFF, 0xBF,
        0x7F, 0xFF, 0x9F, 0xFF, 0xBF,
        0xFF, 0x3F, 0x00, 0x00, 0xBF,
        0x00, 0x00, 0x00
    };
    
    std::uint8_t index = address - 0xFF10;
    
    return  registers[index] | readMasks[index];
}

void APU::mixAudio(float& left, float& right){
    std::array<float, 4> channels = {
        outputSquare(square1),
        outputSquare(square2),
        outputWave(),
        outputNoise()
    };
    
    const std::array<bool, 4> dacEnabled = { square1.dacEnabled, square2.dacEnabled, wave.dacEnabled, noise.dacEnabled };
    
    float leftMix = 0.0f;
    float rightMix = 0.0f;
    //int leftActiveCount = 0;
    //int rightActiveCount = 0;
    
    for(int i = 0; i < 4; i++){
        if(!dacEnabled[i]){
            continue;
        }
        
        const float analogOutput = 1.0f - (2.0f * channels[i] / 15.0f);
        
        if(channelRouting & (1 << (i + 4))){
            leftMix += analogOutput;
            //leftActiveCount++;
        }
        
        if(channelRouting & (1 << i)){
            rightMix += analogOutput;
            //rightActiveCount++;
        }
    }
    
    /*if(leftActiveCount > 0){
        leftMix /= static_cast<float>(leftActiveCount);
    }
    
    if(rightActiveCount > 0){
        rightMix /= static_cast<float>(rightActiveCount);
    }*/
    constexpr float channelMixGain = 0.25f;
    left = leftMix * channelMixGain * ((masterVolumeLeft + 1) / 8.0f);
    right = rightMix * channelMixGain * ((masterVolumeRight + 1) / 8.0f);
}

void APU::generateSample(){
    float left = 0.0f;
    float right = 0.0f;
    
    mixAudio(left, right);
    
    constexpr float kHighPass = 0.997385f;
    const float filteredLeft = left - previousInputLeft + kHighPass * previousOutputLeft;
    const float filteredRight = right - previousInputRight + kHighPass * previousOutputRight;
    
    previousInputLeft = left;
    previousOutputLeft = filteredLeft;
    previousInputRight = right;
    previousOutputRight = filteredRight;
    
    if(samples.size() == MAX_QUEUED_FRAMES){
        samples.pop_front();
    }
    
    samples.push_back({filteredLeft, filteredRight});
}

void APU::tick(){
    waveRamAccessThisCycle = false;
    
    if(powered){
        tickSquare(square1);
        tickSquare(square2);
        tickWave();
        tickNoise();
    }
    
    sampleAccumalator += SAMPLE_RATE;
    
    if(sampleAccumalator >= CLOCK_HZ){
        sampleAccumalator -= CLOCK_HZ;
        generateSample();
    }
}


void APU::getSamples(std::vector<float>& output){
    for(const auto& frame : samples){
        output.push_back(frame[0]);
        output.push_back(frame[1]);
    }
    samples.clear();
}

void APU::clockFrameSequencer(){
    if(!powered){
        return;
    }
    
    switch(frameStep){
        case 0:
        case 4:
            clockLengthCounters();
            break;
            
        case 2:
        case 6:
            clockLengthCounters();
            clockSweep();
            break;
            
        case 7:
            clockEnvelopes();
            break;
    }
    
    frameStep = (frameStep + 1) & 7;
}
