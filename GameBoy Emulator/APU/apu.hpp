//
//  apu.hpp
//  GameBoy Emulator
//
//  Created by Owen Habkirk on 12/5/26.
//

#pragma once

#include <array>
#include <cstdint>
#include <vector>
#include <deque>

class APU{
private:
    struct squareChannel{
        std::uint16_t frequency = 0;
        std::uint16_t timer = 0;
        
        std::uint8_t duty = 0;
        std::uint8_t dutyPosition = 0;
        
        std::uint8_t volume = 0;
        std::uint8_t initialVolume = 0;
        std::uint8_t envelopePeriod = 0;
        std::uint8_t envelopeTimer = 0;
        
        std::uint8_t length = 0;
        bool lengthEnabled = false;
        
        bool envelopeIncrease = false;
        bool dacEnabled = false;
        bool enabled = false;
    };
    
    struct waveChannel{
        std::uint16_t frequency = 0;
        std::uint16_t timer = 0;
        
        std::uint8_t position = 0;
        std::uint8_t volumeCode = 0;
        std::uint16_t length = 0;
        
        std::uint8_t sampleBuffer = 0;
        
        bool lengthEnabled = false;
        bool dacEnabled = false;
        bool enabled = false;
    };
    
    struct noiseChannel{
        std::uint32_t timer = 0;
        std::uint16_t lfsr = 0x7FFF;
        
        std::uint8_t divisorCode = 0;
        std::uint8_t clockShift = 0;
        bool widthMode = false;
        
        std::uint8_t volume = 0;
        std::uint8_t initialVolume = 0;
        std::uint8_t envelopePeriod = 0;
        std::uint8_t envelopeTimer = 0;
        bool envelopeIncrease = false;
        
        std::uint8_t length = 0;
        
        bool lengthEnabled = false;
        bool dacEnabled = false;
        bool enabled = false;
    };
    
private:
    bool powered = false;
    bool waveRamAccessThisCycle = false;
    
    squareChannel square1;
    squareChannel square2;
    waveChannel wave;
    noiseChannel noise;
    
    std::array<std::uint8_t, 0x17> registers {};
    std::array<std::uint8_t, 16> waveRam {};
    
    std::uint8_t frameStep = 0;
    
    std::uint64_t sampleAccumalator = 0;
    
    std::deque<std::array<float, 2>> samples;
    
private:
    std::uint8_t channelRouting = 0;
    
    std::uint8_t masterVolumeLeft = 0;
    std::uint8_t masterVolumeRight = 0;
    
    bool vinLeft = false;
    bool vinRight = false;
    
private:
    std::uint16_t sweepShadowFrequency = 0;
    
    std::uint8_t sweepTimer = 0;
    std::uint8_t sweepPeriod = 0;
    std::uint8_t sweepShift = 0;
    
    bool sweepNegate = false;
    bool sweepEnabled = false;
    bool sweepNegateUsed = false;
    
    bool calculateSweepFrequency(std::uint16_t& result);
    
private:
    void tickSquare(squareChannel& channel);
    void tickWave();
    void tickNoise();
    
    float outputSquare(squareChannel& channel) const;
    float outputWave() const;
    float outputNoise() const;
    
private:
    void clockLengthCounters();
    void clockSweep();
    void clockEnvelopes();
    
private:
    void triggerSquare(squareChannel& channel, bool isSquare1);
    void triggerWave();
    void triggerNoise();
    
private:
    void generateSample();
    void mixAudio(float& left, float& right);
    
private:
    float previousInputLeft = 0.0f;
    float previousOutputLeft = 0.0f;
    float previousInputRight = 0.0f;
    float previousOutputRight = 0.0f;
    
public:
    static constexpr std::uint32_t CLOCK_HZ = 4194304;
    static constexpr std::uint32_t SAMPLE_RATE = 48000;
    static constexpr std::size_t MAX_QUEUED_FRAMES = SAMPLE_RATE / 4;
    
    void tick();
    void write(std::uint16_t address, std::uint8_t value);
    std::uint8_t read(std::uint16_t address) const;
    
    void clockFrameSequencer();
    
    void getSamples(std::vector<float>& output);
    
};
