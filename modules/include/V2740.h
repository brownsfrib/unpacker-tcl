#ifndef V2740_H
#define V2740_H

// C++ includes
#include <iostream>
#include <sstream>
#include <cstdint>
#include <vector>
#include <string>

// Unpacker includes
#include "Module.h"

class V2740 : public Module {
	public:
	    V2740(int nSamples = 64, int nsPerSample = 8);
	    virtual ~V2740() {}
	
	    // Configuration metadata (set at construction, not decoded from data)
	    int nSamples;       // recordsamples from configuration.tcl
	    int nsPerSample;    // ns per sample: Res8=8, Res16=16, Res32=32, Res64=64
	
	    bool readFragment(unsigned short*& point, unsigned short* end,
	                      uint32_t& outChannel, uint32_t& outTimestamp,
	                      uint32_t& outEnergy, std::vector<uint32_t>& outSamples);
	
	    virtual bool decode(unsigned short*& point,
	                        unsigned short* end,
	                        EventData& event,
	                        const std::string& moduleName) override;
	
	private:
	    static const int N_HEADER_WORDS = 10;
	
	    inline uint32_t read32(unsigned short*& point) {
	        uint32_t lo = *point++;
	        uint32_t hi = *point++;
	        return lo | (hi << 16);
	    }
};

#endif // V2740_H
