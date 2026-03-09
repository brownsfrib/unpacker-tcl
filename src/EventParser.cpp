#include "../include/EventParser.h"

#include "../modules/include/ADCV792.h"
#include "../modules/include/TDC1190.h"

#include "../include/EventParser.h"

#include "../modules/include/ADCV792.h"
#include "../modules/include/TDC1190.h"

bool EventParser::parse(const unsigned short* data, int nWords, const UnpackerContext& context, EventData& event){
    unsigned short* point = const_cast<unsigned short*>(data);
    unsigned short* end   = point + nWords;

    if (point >= end){
        std::cout << "Parser: empty physics payload\n";
        return false;
    }

    // Match LANA::Unpack()
    point++;

    for (size_t i = 0; i < context.classOrder.size(); i++){
        const std::string& classType = context.classOrder[i];
        const std::string& name      = context.className[i];

        if (point >= end){
            std::cout << "Parser: ran out of words before " << name << '\n';
            return false;
        }

        if (classType == "ADCV792"){
            ADCV792 mod;

            // leading separator before this module
            if ((point + 1 < end) && point[0] == 0xffff && point[1] == 0xffff){
                point += 2;
            }

            point = mod.parseEvent(point);

            if (point + 1 >= end){
                std::cout << "Parser: missing ADCV792 trailer for " << name << '\n';
                return false;
            }

            // LANA expects the separator to be 0xffff 0xffff here
            if (point[0] != 0xffff || point[1] != 0xffff){
                std::cout << "Parser: bad ADCV792 trailer for " << name << '\n';
                return false;
            }

            // IMPORTANT: do NOT consume it here.
            // The next module consumes it as its leading separator.

            for (int j = 0; j < mod.convertedChannels; ++j){
                event.setValue(name, mod.channel[j], mod.data[j]);
            }
        }
        else if (classType == "TDC1190"){
            // Match old LANA exactly
            TDC1190 mod(1, 2, 32);

            // no-TDC case
            if (
                (point + 3 < end) &&
                (point[0] == 0xffff) &&
                (point[1] == 0xffff) &&
                (point[2] == 0xffff) &&
                (point[3] == 0xffff)
            ){
                point += 4;
                continue;
            }

            // normal separator before TDC
            if (
                (point + 1 < end) &&
                (point[0] == 0xffff) &&
                (point[1] == 0xffff)
            ){
                point += 2;
            }

            point = mod.parseEvent(point);

            if (point + 1 >= end){
                std::cout << "Parser: missing TDC trailer for " << name << '\n';
                return false;
            }

            if (point[0] != 0xffff || point[1] != 0xffff){
                std::cout << "Parser: bad TDC trailer for " << name << '\n';
                return false;
            }

            // LANA consumes the closing TDC separator
            point += 2;

            for (int j = 0; j < mod.getNdata(); j++){
                tdcStuff hit = mod.getHit(j);
                event.setValue(name, hit.channel, hit.time);
            }
        }
        else{
            std::cout << "Unsupported module class: " << classType << '\n';
            return false;
        }
    }

    return true;
}


