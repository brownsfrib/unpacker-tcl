#ifndef V2740_H
#define V2740_H

// V2740 DPP-PHA waveform digitizer decoder for NSCLDAQ glom-built event data.
//
// EventReader strips the outer ring item header (size+type, 8 bytes).
// EventReader::parseBodyHeader reads the body header size field (uint32). For
// glom-built PHYSICS_EVENT items there is no body header; the field is 0x0000.
// parseBodyHeader falls to the no-header branch and advances only 2 uint16
// (the size field itself). decode() therefore receives a pointer to the buffer
// starting at the body-header-size word.
//
// Buffer layout as seen by decode():
//
//   [0..1]  outer body header size = 0 (uint32) -- parseBodyHeader leftover
//   [2..3]  built-event body size in bytes (uint32, inclusive) -- NSCLDAQ glom prefix
//   --- per fragment (190 uint16 each) ---
//   CEventFragment header (10 uint16 = 20 bytes):
//     [0..3]   fragment timestamp (uint64, ns)  <-- used as hardware timestamp
//     [4..5]   sourceID (uint32)
//     [6..7]   payload size in bytes (uint32) = 360
//     [8..9]   barrier type (uint32)
//   Embedded ring item header (4 uint16 = 8 bytes):
//     [10..11] ring item size (uint32)
//     [12..13] ring item type (uint32) = 30 (PHYSICS_EVENT)
//   Embedded body header (10 uint16 = 20 bytes):
//     [14..15] body header size (uint32) = 0x14
//     [16..19] body header timestamp (uint64)
//     [20..21] body header sourceID (uint32)
//     [22..23] body header barrier type (uint32)
//   V2740 payload (166 uint16):
//     uint32 [0]  : payload size in uint16 words (166)
//     uint32 [1]  : module name tag (ASCII LE, "adc1" = 0x31636461)
//     uint32 [2]  : high16 = physical channel number
//     uint32 [3]  : timestamp ns (32-bit; prefer fragment timestamp)
//     uint32 [4]  : raw timestamp lo  (0 if readrawtimes not enabled)
//     uint32 [5]  : raw timestamp hi  (0 if readrawtimes not enabled)
//     uint32 [6]  : fine timestamp / flags
//     uint32 [7]  : high16 = DPP-PHA energy
//     uint32 [8]  : reserved
//     uint32 [9]  : reserved
//     uint32 [10 .. 10+nSamples-1] : waveform (ADC value in low16 of each uint32)
//     uint32 [10+nSamples]         : tail energy word
//     uint32 [10+nSamples+1 ..]    : padding zeros

#include <iostream>
#include <iomanip>
#include <sstream>
#include <cstdint>
#include <vector>
#include <string>

#include "Module.h"

class V2740 : public Module {
    public:
        V2740(int nSamples=64, int nsPerSample=8);
        virtual ~V2740() {}

        int nSamples;       // recordsamples from configuration.tcl
        int nsPerSample;    // ns per sample: Res8=8, Res16=16, Res32=32, Res64=64

        bool readFragment(unsigned short*& point, unsigned short* end,
                          uint32_t& outChannel, uint64_t& outFragTimestamp,
                          uint32_t& outEnergy, std::vector<uint32_t>& outSamples);

        virtual bool decode(unsigned short*& point,
                            unsigned short* end,
                            EventData& event,
                            const std::string& moduleName) override;

    private:
        static const int N_HEADER_WORDS = 10;  // V2740 payload header uint32 words [0..9]

        inline uint32_t read32(unsigned short*& point) {
            uint32_t lo = *point++;
            uint32_t hi = *point++;
            return lo | (hi << 16);
        }
};

#endif // V2740_H
