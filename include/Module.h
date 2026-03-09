#ifndef MODULE_H
#define MODULE_H

// C++ includes
#include <iostream>
#include <iomanip>

// ROOT includes

// Unpacker includes
#include "EventData.h"

class Module{
	public:
		virtual ~Module(){}

		// defined by your modules, think of this as a place holder?
		virtual bool readPhysicsEvent(unsigned short*& point) = 0;

		// consdier adding a type() method later?
};
#endif
