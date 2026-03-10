#include "../include/TDC1190.h"

TDC1190::TDC1190(int depth0, int referenceChannel0, int Nchannels0){
    depth = depth0;
    referenceChannel = referenceChannel0;
    Nchannels = Nchannels0;
    order = new int [Nchannels];
    dataOut = new tdcStuff [Nchannels * depth];
    resetEventState();
}

TDC1190::~TDC1190(){
    delete [] order;
    delete [] dataOut;
}

void TDC1190::resetEventState(){
    eventCount = 0;
    geographic = 0;
    bunchID = 0;
    eventID = 0;
    channel = 0;
    data = 0;
    leading = 0;
    wordCount = 0;
    errorFlag = 0;
    TDC = 0;
    status = 0;
    referenceTime = 0;
    Ndata = 0;

    for (int i = 0; i < Nchannels; i++){
        order[i] = 0;
    }
    for (int i = 0; i < Nchannels * depth; i++){
        dataOut[i].channel = -1;
        dataOut[i].time = 0;
        dataOut[i].order = 0;
    }
}

bool TDC1190::looksLikeGlobalHeader(unsigned short* point, unsigned short* end) const{
    if (point + 1 >= end){
        return false;
    }

    unsigned short header2 = point[0];
    unsigned short header1 = point[1];

    // Your current parser identifies a global header by bit 14 of word2.
    unsigned short bit = (header1 >> 14) & 0x1;
    if (bit != 1){
        return false;
    }

    // Geographic is 5 bits; this is just a sanity read, not a strict filter.
    unsigned short geo = header2 & 0x1F;
    (void)geo;

    return true;
}

int TDC1190::peekGeo(unsigned short* point, unsigned short* end) const{
    if (!looksLikeGlobalHeader(point, end)){
        return -1;
    }
    return (point[0] & 0x1F);
}

void TDC1190::readGlobalHeader(unsigned short header2, unsigned short header1){
    unsigned short bit =  (header1 >> 14) & 0x1;
    if (bit == 0) {
        cout << "TDC1190 global header not found" << endl;
        abort();
    }
    geographic = header2 & 0x1F;
    eventCount = (header1 & 0x7FF) << 10;
    eventCount += (header2 >> 5);

    Ndata = 0;
    for (int i = 0; i < Nchannels; i++){
        order[i] = 0;
    }
}

void TDC1190::readTDCheader(unsigned short header2, unsigned short header1){
    unsigned short bit = (header1 >> 11) & 0x1;
    if (bit == 0){
        cout << "TDC1190 TDC header not found" << endl;
    }
    bunchID = header2 & 0x7FF;
    eventID = (header1 & 0xFF) << 4;
    eventID += (header2 >> 12) & 0xF;
    TDC = (header1 >> 8) & 0x3;
}

void TDC1190::readTDCmeasurement(unsigned short data2, unsigned short data1){
    unsigned short front = data1 >> 12;
    if (front != 0){
        cout << " not a TDC1190 measurement" << endl;
    }

    channel = (data1 >> 3) & 0x7F;
    data = data2 + ((data1 & 0x7) << 16);
    leading = (data1 >> 10) & 0x1;

    if (channel >= Nchannels){
        return;
    }

    if (channel == referenceChannel && order[channel] == 0){
        referenceTime = data;
    }

    if (order[channel] < depth){
        dataOut[Ndata].time = data;
        dataOut[Ndata].channel = channel;
        dataOut[Ndata].order = order[channel];
        Ndata++;
    }
    order[channel]++;
}

void TDC1190::readTDCtrailer(unsigned short trailer2, unsigned short trailer1){
    unsigned short bit = (trailer1 >> 11);
    if (bit != 0x3){
        cout << " not a TDC trailer " << endl;
    }
    wordCount = trailer2 & 0xFFF;
    eventID = trailer2 >> 12;
    eventID += (trailer1 & 0xFF) << 8;
}

void TDC1190::readTDCerror(unsigned short error2, unsigned short error1){
    unsigned short bit = (error2 >> 14);
    if (bit != 0x1){
        cout << " not a TDC error " << endl;
    }
    errorFlag = error1;
}

void TDC1190::readTrailer(unsigned short trailer2, unsigned short trailer1){
    int geo = trailer2 & 0x1F;
    if (geo != geographic){
        cout << "geographic address in trailer doesn't match one in header" << endl;
    }

    unsigned short bit = trailer1 >> 15;
    if (!bit){
        cout << "not a trailer buffer for TDC1190 " << endl;
    }

    status = (trailer1 >> 8) & 0x7;

    for (int i = 0; i < Ndata; i++){
        dataOut[i].time -= referenceTime;
    }
}

unsigned short* TDC1190::parseEvent(unsigned short* point, unsigned short* /*end*/){
        unsigned short word1 = *point++;
        unsigned short word2 = *point++;
        readGlobalHeader(word1,word2);
        for (;;){
                word1 = *point++;
                word2 = *point++;
                unsigned short word3 = word2 >> 11;

                if (word3 ==0x10){ //if trailer then leave
                        readTrailer(word1,word2);
                        break;
                }
                else if (word3 == 0){
                        readTDCmeasurement(word1,word2);
                }

                else if (word3 == 0x1){
                        readTDCheader(word1,word2);
                }
                else if (word3 == 0x3){
                        readTDCtrailer(word1,word2);
                }
                else if (word3 == 0x4){
                        readTDCerror(word1,word2);
                }
        }
        return point;
}


bool TDC1190::readPhysicsEvent(unsigned short*& point, unsigned short* end){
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

        // Save physics data to class variables
        point = parseEvent(point, end);

        unsigned short exitCall0 = *point;
        unsigned short exitCall1 = *(point+1);

        if ((exitCall0 != 0xffff) || (exitCall1 != 0xffff)){
                return false;
        }
        point += 2;
        return true;
}

int TDC1190::getNdata() const{
    return Ndata;
}

tdcStuff TDC1190::getHit(int i) const{
    return dataOut[i];
}

bool TDC1190::decode(unsigned short*& point, unsigned short* end, EventData& event, const std::string& moduleName){
    if (!readPhysicsEvent(point, end)){
        return false;
    }

    for (int j = 0; j < getNdata(); j++){
        tdcStuff hit = getHit(j);
        event.setValue(moduleName, hit.channel, hit.time);
    }

    return true;
}
