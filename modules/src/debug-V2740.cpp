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

    if (point >= end) return false;

    std::cout << "---- fragment words ----" << std::endl;

    int i = 0;
    while (point < end) {
        unsigned short w = *point;

        char c = ((w & 0xFF) >= 32 && (w & 0xFF) <= 126) ? (char)(w & 0xFF) : '.';

        std::cout << "[" << i << "] "
                  << "0x" << std::hex
                  << ((w >> 12) & 0xF)
                  << ((w >> 8)  & 0xF)
                  << ((w >> 4)  & 0xF)
                  << ((w >> 0)  & 0xF)
                  << std::dec
                  << "  dec=" << (unsigned int)w
                  << "  ascii='" << c << "'"
                  << std::endl;

        ++point;
        ++i;
    }

    std::cout << "---- end fragment ----" << std::endl;
    return true;
}

bool V2740::decode(unsigned short*& point,
                   unsigned short* end,
                   EventData& event,
                   const std::string& moduleName)
{
    (void)event;
    (void)moduleName;

    if (point >= end) return false;

    std::cout << "==== V2740 event dump ====" << std::endl;

    unsigned short* p = point;
    int i = 0;
    while (p < end) {
        unsigned short w = *p;

        char c = ((w & 0xFF) >= 32 && (w & 0xFF) <= 126) ? (char)(w & 0xFF) : '.';

        std::cout << "[" << i << "] "
                  << "0x" << std::hex
                  << ((w >> 12) & 0xF)
                  << ((w >> 8)  & 0xF)
                  << ((w >> 4)  & 0xF)
                  << ((w >> 0)  & 0xF)
                  << std::dec
                  << "  dec=" << (unsigned int)w
                  << "  ascii='" << c << "'"
                  << std::endl;

        ++p;
        ++i;
    }

    // consume the whole event so the parser advances
    point = end;
    return true;
}
