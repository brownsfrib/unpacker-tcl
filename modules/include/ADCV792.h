#ifndef ADCV792_H
#define ADCV792_H

// C/C++ includes
#include <cstdlib>
#include <iostream>
#include <iomanip>

// Unpacker includes
#include "Module.h"

/**
 * !\brief handles the readout from a CAEN ADC,QDC,TDC
 *
 * This class deals with the read out from a number of 
 * CAEN VME modules
 */

class ADCV792 : public Module{
	public:
		unsigned short convertedChannels; // Number of converted channels
		unsigned short crate; // Crate number
		unsigned short geoAddr; // Geographi address of module
		unsigned short channel[32];
		unsigned short data[32];
		unsigned short underflow[32];
		unsigned short overflow[32];


		unsigned short* parseEvent(unsigned short*);
		bool readPhysicsEvent(unsigned short*&);
};
#endif
