#include "../include/V2740.h"
#include <iostream>
#include <sstream>

V2740::V2740(int nSamples_, int nsPerSample_)
    : nSamples(nSamples_),
      nsPerSample(nsPerSample_)
{
}

bool V2740::readFragment(unsigned short*& point, unsigned short* end,
                          uint32_t& outChannel, uint32_t& outTimestamp,
                          uint32_t& outEnergy, std::vector<uint32_t>& outSamples)
{
    int minWords16 = (N_HEADER_WORDS + nSamples + 1) * 2;
    if (point + minWords16 > end) {
        std::cerr << "V2740: buffer too short for fragment\n";
        return false;
    }

    // ---- Header (10 uint32 words) ----
    uint32_t fragPayloadWords = read32(point);  // [0] declared size in uint16 words
    uint32_t nameTag          = read32(point);  // [1] ASCII module name (e.g. "adc1")
    uint32_t word2            = read32(point);  // [2] high16 = physical channel number
    outTimestamp              = read32(point);  // [3] ns timestamp
    uint32_t rawTsLo          = read32(point);  // [4] raw timestamp lo (unused)
    uint32_t rawTsHi          = read32(point);  // [5] raw timestamp hi (unused)
    uint32_t flags            = read32(point);  // [6] fine ts / flags  (unused)
    uint32_t energyWord       = read32(point);  // [7] high16 = DPP-PHA energy
    read32(point);                               // [8] reserved
    read32(point);                               // [9] reserved

    (void)nameTag; (void)rawTsLo; (void)rawTsHi; (void)flags;

    outChannel = (word2 >> 16) & 0xFFFF;
    outEnergy  = (energyWord >> 16) & 0xFFFF;

    // ---- Waveform samples ----
    outSamples.resize(nSamples);
    for (int i = 0; i < nSamples; i++) {
        if (point + 2 > end) {
            std::cerr << "V2740: truncated waveform at sample " << i << "\n";
            return false;
        }
        outSamples[i] = read32(point) & 0xFFFF;
    }

    // ---- Tail energy word ----
    if (point + 2 <= end) {
        read32(point); // consume tail, energy already read from header word[7]
    }

    // ---- Skip any remaining padding to end of declared payload ----
    int consumed16 = (N_HEADER_WORDS + nSamples + 1) * 2;
    int remaining  = (int)fragPayloadWords - consumed16;
    if (remaining > 0 && point + remaining <= end) {
        point += remaining;
    }

    return true;
}

bool V2740::decode(unsigned short*& point,
                   unsigned short* end,
                   EventData& event,
                   const std::string& moduleName)
{
    // The event builder output ring item body begins with a 4-byte (2 uint16)
    // built-event body size prefix. Skip it.
    const int BUILT_EVENT_SKIP = 2;

    if (point + BUILT_EVENT_SKIP > end) {
        std::cerr << "V2740: buffer too short for built-event prefix\n";
        return false;
    }
    point += BUILT_EVENT_SKIP;

    // Loop over all fragments packed into this built event.
    // glom (--build mode) packs all coincident channel triggers into one ring item.
    // Each fragment is one channel's complete V2740 payload.
    // The timestamp is the same for all fragments in a coincidence group;
    // we store it once from the first fragment.
    bool firstFragment = true;
    bool anyDecoded    = false;

    while (point < end) {
        uint32_t fragChannel, fragTimestamp, fragEnergy;
        std::vector<uint32_t> fragSamples;

        if (!readFragment(point, end, fragChannel, fragTimestamp, fragEnergy, fragSamples)) {
            break;
        }

        if (firstFragment) {
            event.setValue(moduleName + "_timestamp", 0, (double)fragTimestamp);
            firstFragment = false;
        }

        std::vector<int> samplesInt(fragSamples.begin(), fragSamples.end());
        event.setWaveform(moduleName, (int)fragChannel, samplesInt);
        event.setValue(moduleName + "_energy", (int)fragChannel, (double)fragEnergy);

        anyDecoded = true;
    }

    return anyDecoded;
}
