#include "../include/ADCV792.h"

using namespace std;

ADCV792::ADCV792(){
    resetEventState();
}

void ADCV792::resetEventState(){
    convertedChannels = 0;
    crate = 0;
    geoAddr = 0;

    for (int i = 0; i < 32; i++){
        channel[i] = 0;
        data[i] = 0;
        underflow[i] = 0;
        overflow[i] = 0;
    }
}

bool ADCV792::looksLikeHeader(unsigned short* point, unsigned short* end) const{
    if (point + 1 >= end){
        return false;
    }

    // The V792 header marker word (0x2000, encoding nch=32) appears either:
    //   - at point[0] when there is no size-prefix  (e.g. iQDC block)
    //   - at point[1] when point[0] is a byte-count prefix  (e.g. cQDC block)
    unsigned short headerWord = 0;
    if (point[0] == 0x2000) {
        headerWord = point[0];
    } else if (point[1] == 0x2000) {
        headerWord = point[1];
    } else {
        return false;
    }

    unsigned short nch = headerWord >> 8;
    if (nch == 0 || nch > 34){
        return false;
    }

    return true;
}

int ADCV792::peekSlot(unsigned short* point, unsigned short* end) const{
    if (!looksLikeHeader(point, end)){
        return -1;
    }
    // geoAddr is in the header word's upper bits
    unsigned short headerWord = (point[0] == 0x2000) ? point[0] : point[1];
    return (headerWord >> 11);
}

unsigned short* ADCV792::parseEvent(unsigned short* point, unsigned short*){
        // The V792 header marker 0x2000 may be preceded by a byte-count prefix word.
        // Skip the prefix if present so that `headerWord` always holds the 0x2000 word.
        unsigned short headerWord;
        if (*point == 0x2000) {
            headerWord = *point++;          // one-word header (no size prefix)
        } else {
            ++point;                        // skip byte-count size prefix
            headerWord = *point++;          // read the actual 0x2000 header word
        }

        convertedChannels = headerWord >> 8;
        geoAddr           = headerWord >> 11;
        crate             = 0;              // not separately encoded in this stream format

        // Loop over channel data words.
        // The stream stores each 32-bit V792 data word as two consecutive 16-bit words:
        //   first word  -> channel-info word (data1): channel = data1 & 0x1F
        //   second word -> value word        (data2): ADC value = data2 & 0xFFF
        // Use convertedChannels+2 as the ceiling so the break on the EOB marker
        // terminates the loop even when the hardware emits one extra entry.
        int j = 0;
        unsigned short bit = 0;
        for (int i = 0; i < convertedChannels + 2; i++){
                unsigned short data1 = *point++;   // channel-info word (first in stream)
                unsigned short data2 = *point++;   // value word        (second in stream)

                bit = (data1 >> 10) & 0x1;
                if (bit){
                        // Not a data word – back up and let the EOB reader handle it
                        point -= 2;
                        convertedChannels = j;
                        break;
                }

                // bit9 set = out-of-range/overflow word, not a valid data entry
                if ((data1 >> 9) & 0x1){
                        continue;
                }

                unsigned short Ichan = data1 & 0x1F;
                unsigned short value = data2 & 0xFFF;
                channel[j] = Ichan;
                underflow[j] = (data2 >> 13) & 0x1;
                overflow[j]  = (data2 >> 12) & 0x1;
                data[j]      = value;
                j++;
        }
        convertedChannels = j;

        // Read the single-word End-of-Block marker (bit 10 set)
        unsigned short eob = *point++;
        bit = (eob >> 10) & 0x1;
        if (bit == 0) {
                std::cout << "ADCV792 End-of-Block not found for slot " << geoAddr << '\n';
        }
        return point;
}

bool ADCV792::readPhysicsEvent(unsigned short*& point, unsigned short* /*end*/){
        unsigned short sentinel0 = *point;
        unsigned short sentinel1 = *(point+1);
        unsigned short sentinel2 = *(point+2);
        unsigned short sentinel3 = *(point+3);
        if (
                (sentinel0 == 0xffff) &&
                (sentinel1 == 0xffff) &&
                (sentinel2 == 0xffff) &&
                (sentinel3 == 0xffff)
        ){
                point += 4;
                return true; // no blocking
        }

        if ((sentinel0 == 0xffff) && (sentinel1 == 0xffff)){
                point += 2;
        }

        // Parse the module data block and advance the pointer past it
        point = parseEvent(point, nullptr);

        // After the EOB, expect two 0xffff sentinel words
        unsigned short exitCall0 = *point;
        unsigned short exitCall1 = *(point+1);

        if ((exitCall0 != 0xffff) || (exitCall1 != 0xffff)){
                return false;
        }
        point += 2;
        return true;
}



bool ADCV792::decode(unsigned short*& point, unsigned short* end, EventData& event, const std::string& moduleName){
    if (!readPhysicsEvent(point, end)){
        return false;
    }

    for (int j = 0; j < convertedChannels; j++){
        event.setValue(moduleName, channel[j], data[j]);
    }
    return true;
}
