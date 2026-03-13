#include "../include/V2740.h"
#include <iostream>

bool V2740::decode(unsigned short*& point, unsigned short* end,
                   EventData& event, const std::string& moduleName)
{
    if (end - point < 1) { std::cerr << "V2740: buffer too short\n"; return false; }
    point += 1;

    bool anyDecoded = false;

    while (point + FRAGMENT_UINT16 <= end) {
        uint32_t  fragChannel, fragEnergy;
        uint64_t  fragTimestamp;
        std::vector<uint32_t> fragSamples;

        if (!readFragment(point, end, fragChannel, fragTimestamp, fragEnergy, fragSamples))
            break;

        std::vector<int> samplesInt(fragSamples.begin(), fragSamples.end());
        event.setWaveform(moduleName, (int)fragChannel, samplesInt);
        event.setValue(moduleName + "_energy",    (int)fragChannel, (double)fragEnergy);
        event.setValue(moduleName + "_timestamp", (int)fragChannel, (double)fragTimestamp);
        anyDecoded = true;
    }

    return anyDecoded;
}

bool V2740::readFragment(unsigned short*& point, unsigned short* end,
                         uint32_t& outChannel, uint64_t& outFragTimestamp,
                         uint32_t& outEnergy,  std::vector<uint32_t>& outSamples)
{
    if (point + FRAGMENT_UINT16 > end)
        return false;

    unsigned short* const fragStart = point;

    // --- CEventFragment header [+0..+11] ---
    // timestamp(4) + srcID(2) + unknown(2) + payloadBytes(2) + barrier(2) = 12 uint16
    uint32_t tsLo    = read32(point);               // [+0..+1]
    uint32_t tsHi    = read32(point);               // [+2..+3]
    outFragTimestamp = ((uint64_t)tsHi << 32) | tsLo;
    skip16(point, 8);                               // [+4..+11]: srcID, unknown, payloadBytes, barrier

    // --- Ring item header [+12..+15] ---
    skip16(point, 4);                               // ring size, ring type

    // --- Ring body header [+16..+25] ---
    // size(2) + timestamp(4) + srcID(2) + barrier(2) = 10 uint16
    skip16(point, 10);

    // --- V2740 payload starts at [+26] ---
    uint32_t payloadWords = read32(point);          // word[0]: payload size in uint16s

    if ((int)payloadWords != EXPECTED_PAYLOAD_WORDS) {
        std::cerr << "V2740: unexpected payloadWords=" << payloadWords
                  << " (expected " << EXPECTED_PAYLOAD_WORDS << "), skipping fragment\n";
        point = fragStart + FRAGMENT_UINT16;
        return false;
    }

    skip16(point, 2);                               // word[1]: nameTag "adc1" (skip)
    uint32_t word2      = read32(point);            // word[2]: high16 = channel number
    skip16(point, 8);                               // word[3..6]: timestamps/flags (skip)
    uint32_t energyWord = read32(point);            // word[7]: high16 = DPP-PHA energy
    skip16(point, 4);                               // word[8..9]: reserved (skip)

    outChannel = (word2 >> 16) & 0xFFFF;
    outEnergy  = (energyWord >> 16) & 0xFFFF;

    // --- Waveform samples word[10..10+nSamples-1] ---
    outSamples.resize(nSamples);
    for (int i = 0; i < nSamples; i++)
        outSamples[i] = read32(point) & 0xFFFF;    // ADC value in low16

    point = fragStart + FRAGMENT_UINT16;
    return true;
}
