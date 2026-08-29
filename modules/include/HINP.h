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
		HINP();
		virtual ~HINP(){}
	
		unsigned short NWords;
		unsigned short NWords2;
		int NstripsRead;
		
		//max length of the packet. increase if event rate is high or coincidence is high
		static const int maxlen = 500;
		unsigned short board[maxlen];
		unsigned short chan[maxlen];
		unsigned short highGain[maxlen];
		unsigned short lowGain[maxlen];
		unsigned short time[maxlen];

                bool readPhysicsEvent(unsigned short*& point, unsigned short* end);
		virtual bool decode(unsigned short*& point, unsigned short* end, EventData& event, const std::string& moduleName);

        private:
                void resetEventState();
};
#endif
