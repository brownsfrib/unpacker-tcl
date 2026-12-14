#ifndef HINP_H
#define HINP_H

// C++ includes
#include <cstdlib>
#include <iostream>
#include <iomanip>

// Unpacker includes
#include "Module.h"

#define DEFAULT -10000
class HINP : public Module{
	public:
		HINP(unsigned short mbAddress0 = 0x1ff3, unsigned short firstChipAddress0 = 1);
		virtual ~HINP(){}
	
		unsigned short NWords;
		unsigned short NWords2;
		int NstripsRead;
		unsigned short mbAddress;        // XLM motherboard marker word (e.g. 0x1ff3, 0x2ff3)
		unsigned short firstChipAddress; // ASIC address of the first chip board's first ASIC -> chip 0
		
		//max length of the packet. increase if event rate is high or coincidence is high
		static const int maxlen = 500;
		unsigned short chip[maxlen];     // physical chip (chip board) position, 0 = first slot
		unsigned short chan[maxlen];     // strip on the chip board, 0-31
		unsigned short highGain[maxlen];
		unsigned short lowGain[maxlen];
		unsigned short time[maxlen];

                bool readPhysicsEvent(unsigned short*& point, unsigned short* end);
		virtual bool decode(unsigned short*& point, unsigned short* end, EventData& event, const std::string& moduleName);

        private:
                void resetEventState();
};
#endif
