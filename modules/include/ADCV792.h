#ifndef ADCV792_H
#define ADCV792_H

#include <cstdlib>
#include <iostream>
#include <iomanip>
#include "Module.h"

class ADCV792 : public Module{
    public:
        ADCV792();
        virtual ~ADCV792(){}

        unsigned short convertedChannels;
        unsigned short crate;
        unsigned short geoAddr;
        unsigned short channel[32];
        unsigned short data[32];
        unsigned short underflow[32];
        unsigned short overflow[32];

        unsigned short* parseEvent(unsigned short* point, unsigned short* end);
        bool readPhysicsEvent(unsigned short*& point, unsigned short* end);
        virtual bool decode(unsigned short*& point,
                            unsigned short* end,
                            EventData& event,
                            const std::string& moduleName);

    private:
        void resetEventState();
        bool looksLikeHeader(unsigned short* point, unsigned short* end) const;
        int  peekSlot(unsigned short* point, unsigned short* end) const;
};

#endif
