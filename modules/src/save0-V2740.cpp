#include "../include/V2740.h"
#include <iostream>
#include <sstream>

V2740::V2740(int nSamples_, int nsPerSample_)
    : nSamples(nSamples_),
      nsPerSample(nsPerSample_)
{
}

bool V2740::readFragment(unsigned short*& point, unsigned short* end,
                         uint32_t& outChannel, uint64_t& outFragTimestamp,
                         uint32_t& outEnergy, std::vector<uint32_t>& outSamples)
{
    outChannel = 0;
    outFragTimestamp = 0;
    outEnergy = 0;
    outSamples.clear();

    const int FRAG_HDR_WORDS = 10;   // uint16_t words
    if ((end - point) < FRAG_HDR_WORDS) return false;

    uint32_t tsLo = ((uint32_t)point[0]) | (((uint32_t)point[1]) << 16);
    uint32_t tsHi = ((uint32_t)point[2]) | (((uint32_t)point[3]) << 16);
    uint32_t payloadB = ((uint32_t)point[6]) | (((uint32_t)point[7]) << 16);

    outFragTimestamp = ((uint64_t)tsHi << 32) | tsLo;

    point += FRAG_HDR_WORDS;

    int payloadWords16 = (int)(payloadB / 2);
    if (payloadWords16 <= 0) return false;
    if ((end - point) < payloadWords16) return false;

    unsigned short* payloadStart = point;
    unsigned short* payloadEnd   = point + payloadWords16;

    int adcIdx = -1;
    for (int i = 0; i + 3 < payloadWords16; ++i) {
        if (payloadStart[i] == 0x6461 && payloadStart[i + 1] == 0x3163) {
            adcIdx = i;
            break;
        }
    }

    if (adcIdx >= 0) {
        if (adcIdx + 3 < payloadWords16) {
            uint32_t chWord = ((uint32_t)payloadStart[adcIdx + 2]) |
                              (((uint32_t)payloadStart[adcIdx + 3]) << 16);
            outChannel = (chWord >> 16) & 0xFFFF;
        }

        // Keep this if you do not yet know the real energy field.
        outEnergy = 0;

        // Samples appear after the adc block as 32-bit words with ADC in low 16 bits.
        // Read exactly nSamples, not "everything left".
        int sampleStart16 = adcIdx + 10;

        for (int i = 0; i < nSamples; ++i) {
            int j = sampleStart16 + 2 * i;
            if (j + 1 >= payloadWords16) break;

            uint32_t w32 = ((uint32_t)payloadStart[j]) |
                           (((uint32_t)payloadStart[j + 1]) << 16);
            outSamples.push_back(w32 & 0xFFFF);
        }
    }

    point = payloadEnd;
    return true;
}

bool V2740::decode(unsigned short*& point,
                   unsigned short* end,
                   EventData& event,
                   const std::string& moduleName)
{
    // Your dump shows the first fragment starts 4 uint16 words in.
    const int BUILT_EVENT_SKIP = 4;
    if ((end - point) <= BUILT_EVENT_SKIP) return false;
    point += BUILT_EVENT_SKIP;

    bool anyDecoded = false;

    while (point < end) {
        uint32_t fragChannel = 0, fragEnergy = 0;
        uint64_t fragTimestamp = 0;
        std::vector<uint32_t> fragSamples;

        unsigned short* before = point;
        if (!readFragment(point, end, fragChannel, fragTimestamp, fragEnergy, fragSamples)) {
            break;
        }
        if (point <= before) {
            break;
        }

        //std::cout << "frag channel: " << fragChannel
        //          << " timestamp: " << fragTimestamp
        //          << " nsamples: " << fragSamples.size() << std::endl;

        if (!fragSamples.empty()) {
            std::vector<int> samplesInt(fragSamples.begin(), fragSamples.end());
            event.setWaveform(moduleName, (int)fragChannel, samplesInt);
            event.setValue(moduleName + "_timestamp", (int)fragChannel, (double)fragTimestamp);
            anyDecoded = true;
        }
    }

    return anyDecoded;
}
