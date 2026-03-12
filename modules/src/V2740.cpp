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
    // Each fragment is 190 uint16:
    //   [0..9]   CEventFragment header (20 bytes):
    //              [0..3] timestamp (uint64)
    //              [4..5] sourceID  (uint32)
    //              [6..7] payload size in bytes (uint32)
    //              [8..9] barrier type (uint32)
    //   [10..13] embedded ring item header: size (uint32) + type (uint32)
    //   [14..23] embedded body header: size(4)+timestamp(8)+sourceID(4)+barrier(4) = 20 bytes
    //   [24..189] V2740 payload (166 uint16):
    //              uint32 [0]  : payload size in uint16 words (166)
    //              uint32 [1]  : module name tag ASCII LE ("adc1" = 0x31636461)
    //              uint32 [2]  : high16 = physical channel number
    //              uint32 [3]  : ns timestamp (32-bit; prefer fragment timestamp)
    //              uint32 [4]  : raw timestamp lo
    //              uint32 [5]  : raw timestamp hi
    //              uint32 [6]  : fine timestamp / flags
    //              uint32 [7]  : high16 = DPP-PHA energy
    //              uint32 [8]  : reserved
    //              uint32 [9]  : reserved
    //              uint32 [10..10+nSamples-1] : waveform samples (ADC value in low16)
    //              uint32 [10+nSamples]        : tail energy word
    //              uint32 [10+nSamples+1..]    : padding zeros

    const int FRAGMENT_SIZE    = 190;
    const int FRAGMENT_WRAPPER = 24;  // CEventFragment(10) + ring hdr(4) + body hdr(10)

    int minWords16 = FRAGMENT_WRAPPER + (N_HEADER_WORDS + nSamples + 1) * 2;
    if ((int)(end - point) < minWords16) {
        return false;
    }

    unsigned short* fragStart = point;

    // Read 64-bit fragment timestamp from CEventFragment header [0..3]
    uint32_t tsLo    = read32(point);
    uint32_t tsHi    = read32(point);
    outFragTimestamp = ((uint64_t)tsHi << 32) | tsLo;

    // Skip remainder of CEventFragment header + embedded ring item header + embedded body header
    // words [4..23]: srcID(2) + payloadBytes(2) + barrier(2) + ringSize(2) + ringType(2)
    //                + bodyHdrSize(2) + bodyHdrTs(4) + bodyHdrSrcID(2) + bodyHdrBarrier(2) = 20
    point += 20;

    // Now at V2740 payload word [0]
    uint32_t payloadWords = read32(point);       // [0] payload size in uint16 words (166)
    uint32_t nameTag      = read32(point);       // [1] ASCII module name ("adc1")
    uint32_t word2        = read32(point);       // [2] high16 = physical channel number
    read32(point);                               // [3] ns timestamp (unused)
    read32(point);                               // [4] raw timestamp lo (unused)
    read32(point);                               // [5] raw timestamp hi (unused)
    read32(point);                               // [6] fine ts / flags (unused)
    uint32_t energyWord   = read32(point);       // [7] high16 = DPP-PHA energy
    read32(point);                               // [8] reserved
    read32(point);                               // [9] reserved

    (void)nameTag;

    outChannel = (word2 >> 16) & 0xFFFF;
    outEnergy  = (energyWord >> 16) & 0xFFFF;

    outSamples.resize(nSamples);
    for (int i = 0; i < nSamples; i++) {
        outSamples[i] = read32(point) & 0xFFFF;
    }

    // Sanity check on declared payload size before advancing
    if ((int)payloadWords != 166) {
        std::cerr << "V2740: unexpected payloadWords=" << payloadWords
                  << " (expected 166) at fragment, skipping event\n";
        point = end;
        return false;
    }

    point = fragStart + FRAGMENT_SIZE;
    return true;
}

bool V2740::decode(unsigned short*& point,
                   unsigned short* end,
                   EventData& event,
                   const std::string& moduleName)
{
    // EventReader::parseBodyHeader reads the outer body header size as a single uint16.
    // For glom-built PHYSICS_EVENT items there is no body header; the field is 0x0000.
    // parseBodyHeader does not match 0x14, falls to the no-header branch, and advances
    // 2 uint16 (the size field itself). So decode() receives a pointer that is 2 uint16
    // into the post-ring-header storage, i.e. at the body-header-size word itself.
    //
    // The buffer decode() sees:
    //   [0..1]  outer body header size = 0 (uint32)         <- parseBodyHeader leftover
    //   [2..3]  built-event body size in bytes (uint32, inclusive) <- NSCLDAQ built-event prefix
    //   [4...]  CEventFragment structs (190 uint16 each)
    const int BUILT_EVENT_SKIP = 4;

    if ((int)(end - point) < BUILT_EVENT_SKIP) {
        std::cerr << "V2740: buffer too short\n";
        return false;
    }
    point += BUILT_EVENT_SKIP;

    bool anyDecoded = false;

    while (point + 190 <= end) {
        uint32_t fragChannel, fragEnergy;
        uint64_t fragTimestamp;
        std::vector<uint32_t> fragSamples;

        if (!readFragment(point, end, fragChannel, fragTimestamp, fragEnergy, fragSamples)) {
            break;
        }

        std::vector<int> samplesInt(fragSamples.begin(), fragSamples.end());
        event.setWaveform(moduleName, (int)fragChannel, samplesInt);
        event.setValue(moduleName + "_energy",    (int)fragChannel, (double)fragEnergy);
        event.setValue(moduleName + "_timestamp", (int)fragChannel, (double)fragTimestamp);

        anyDecoded = true;
    }

    return anyDecoded;
}
