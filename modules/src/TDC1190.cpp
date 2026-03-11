#include "../include/TDC1190.h"

// ---------------------------------------------------------------------------
// Word orientation note
// ---------------------------------------------------------------------------
// The V1190 produces 32-bit words.  In the FRIBDAQ/NSCLDAQ evt stream these
// are stored as two consecutive uint16s in BIG-ENDIAN order:
//
//   stream[0] = HIGH 16 bits  (contains the word-type tag in bits 31:27)
//   stream[1] = LOW  16 bits
//
// Every read* helper therefore reconstructs the 32-bit value as:
//   uint32_t v = ((uint32_t)word1 << 16) | word2;
// where word1 = *point++ (high) and word2 = *point++ (low).
//
// V1190 word-type tags (bits 31:27 of the 32-bit word):
//   0x08  Global header
//   0x00  TDC measurement
//   0x01  TDC header
//   0x03  TDC trailer
//   0x04  TDC error
//   0x10  Global trailer
//   0x11  Trigger time tag
//   0x18  Filler
// ---------------------------------------------------------------------------

TDC1190::TDC1190(int depth0, int referenceChannel0, int Nchannels0){
    depth            = depth0;
    referenceChannel = referenceChannel0;
    Nchannels        = Nchannels0;
    order   = new int[Nchannels];
    dataOut = new tdcStuff[Nchannels * depth];
    resetEventState();
}

TDC1190::~TDC1190(){
    delete[] order;
    delete[] dataOut;
}

void TDC1190::resetEventState(){
    eventCount     = 0;
    geographic     = 0;
    bunchID        = 0;
    eventID        = 0;
    channel        = 0;
    data           = 0;
    leading        = 0;
    wordCount      = 0;
    errorFlag      = 0;
    TDC            = 0;
    status         = 0;
    referenceTime  = 0;
    Ndata          = 0;

    for (int i = 0; i < Nchannels; i++){
        order[i] = 0;
    }
    for (int i = 0; i < Nchannels * depth; i++){
        dataOut[i].channel = -1;
        dataOut[i].time    = 0;
        dataOut[i].order   = 0;
    }
}

// ---------------------------------------------------------------------------
// Peek helpers
// ---------------------------------------------------------------------------

bool TDC1190::looksLikeGlobalHeader(unsigned short* point, unsigned short* end) const{
    if (point + 1 >= end){
        return false;
    }
    // High word is point[0]. Bits[31:27] of the 32-bit word live in bits[15:11]
    // of the high uint16. Global header tag = 0x08 = 01000b.
    uint32_t v = ((uint32_t)point[0] << 16) | point[1];
    return (((v >> 27) & 0x1f) == 0x08);
}

int TDC1190::peekGeo(unsigned short* point, unsigned short* end) const{
    if (!looksLikeGlobalHeader(point, end)){
        return -1;
    }
    uint32_t v = ((uint32_t)point[0] << 16) | point[1];
    return (int)((v >> 22) & 0x1f);
}

// ---------------------------------------------------------------------------
// Word readers  (word1 = HIGH, word2 = LOW)
// ---------------------------------------------------------------------------

void TDC1190::readGlobalHeader(unsigned short word1, unsigned short word2){
    uint32_t v = ((uint32_t)word1 << 16) | word2;
    if (((v >> 27) & 0x1f) != 0x08){
        cout << "TDC1190 global header not found" << endl;
        abort();
    }
    geographic = (v >> 22) & 0x1f;
    eventCount =  v        & 0x3fffff;

    Ndata = 0;
    for (int i = 0; i < Nchannels; i++){
        order[i] = 0;
    }
}

void TDC1190::readTDCheader(unsigned short word1, unsigned short word2){
    uint32_t v = ((uint32_t)word1 << 16) | word2;
    if (((v >> 27) & 0x1f) != 0x01){
        cout << "TDC1190 TDC header not found" << endl;
    }
    TDC     = (v >> 24) & 0x3;
    eventID = (v >> 12) & 0xfff;
    bunchID =  v        & 0xfff;
}

void TDC1190::readTDCmeasurement(unsigned short word1, unsigned short word2){
    uint32_t v = ((uint32_t)word1 << 16) | word2;
    if (((v >> 27) & 0x1f) != 0x00){
        cout << "TDC1190: not a measurement word" << endl;
    }
    leading = (v >> 26) & 0x1;
    channel = (v >> 19) & 0x7f;
    data    =  v        & 0x7ffff;

    if (channel >= Nchannels){
        return;
    }

    if (channel == referenceChannel && order[channel] == 0){
        referenceTime = data;
    }

    if (order[channel] < depth){
        dataOut[Ndata].time    = data;
        dataOut[Ndata].channel = channel;
        dataOut[Ndata].order   = order[channel];
        Ndata++;
    }
    order[channel]++;
}

void TDC1190::readTDCtrailer(unsigned short word1, unsigned short word2){
    uint32_t v = ((uint32_t)word1 << 16) | word2;
    if (((v >> 27) & 0x1f) != 0x03){
        cout << "TDC1190: not a TDC trailer" << endl;
    }
    TDC       = (v >> 24) & 0x3;
    eventID   = (v >> 12) & 0xfff;
    wordCount =  v        & 0xfff;
}

void TDC1190::readTDCerror(unsigned short word1, unsigned short word2){
    uint32_t v = ((uint32_t)word1 << 16) | word2;
    if (((v >> 27) & 0x1f) != 0x04){
        cout << "TDC1190: not a TDC error word" << endl;
    }
    errorFlag = v & 0x7fff;
}

void TDC1190::readTrailer(unsigned short word1, unsigned short word2){
    uint32_t v = ((uint32_t)word1 << 16) | word2;
    if (((v >> 27) & 0x1f) != 0x10){
        cout << "TDC1190: not a global trailer" << endl;
    }

    int geo = (v >> 22) & 0x1f;
    if (geo != geographic){
        cout << "TDC1190: geographic address in trailer doesn't match header" << endl;
    }

    status    = (v >> 24) & 0x7;
    wordCount =  v        & 0x7ff;

    for (int i = 0; i < Ndata; i++){
        dataOut[i].time -= referenceTime;
    }
}

// ---------------------------------------------------------------------------
// parseEvent
// ---------------------------------------------------------------------------
unsigned short* TDC1190::parseEvent(unsigned short* point, unsigned short* /*end*/){
    unsigned short word1 = *point++;
    unsigned short word2 = *point++;
    readGlobalHeader(word1, word2);

    for (;;){
        word1 = *point++;

        // Single-word global trailer: 0x8000 with implicit zero low word.
        // 0x80000000 has tag bits[31:27] = 10000 = 0x10 = GLOBAL_TRAILER.
        if (word1 == 0x8000){
            readTrailer(word1, 0x0000);
            break;
        }

        word2 = *point++;
        uint32_t v        = ((uint32_t)word1 << 16) | word2;
        unsigned short wt = (v >> 27) & 0x1f;

        switch (wt){
            case 0x10:  readTrailer(word1, word2);        goto done;
            case 0x00:  readTDCmeasurement(word1, word2); break;
            case 0x01:  readTDCheader(word1, word2);      break;
            case 0x03:  readTDCtrailer(word1, word2);     break;
            case 0x04:  readTDCerror(word1, word2);       break;
            case 0x11:  /* trigger time tag — ignore */   break;
            case 0x18:  /* filler — ignore */             break;
            default:
                cout << "TDC1190: unknown word type 0x" << hex << wt
                     << " (0x" << v << ")" << dec << endl;
                break;
        }
    }
    done:
    return point;
}

// ---------------------------------------------------------------------------
// readPhysicsEvent
// ---------------------------------------------------------------------------
bool TDC1190::readPhysicsEvent(unsigned short*& point, unsigned short* end){
    resetEventState();

    // Skip over non-sentinel, non-header prefix words (at most 4).
    // This handles module-level size/tag prefix words emitted before TDC data
    // (e.g. thgem events begin with [byte_count] [0x0006] before the global header).
    // Stop immediately at 0xffff so we never step over sentinel blocks.
    const int maxSkip = 4;
    for (int i = 0; i < maxSkip && point < end; i++){
        if (point[0] == 0xffff)       break; // sentinel — stop
        if (looksLikeGlobalHeader(point, end)) break; // found it
        point++;
    }

    // Four-word no-data block: ffff ffff ffff ffff  (LANA TDC when no hits)
    if (point + 3 < end &&
        point[0] == 0xffff && point[1] == 0xffff &&
        point[2] == 0xffff && point[3] == 0xffff){
        point += 4;
        return true;
    }

    // Two-word sentinel block with nothing following (thgem empty events:
    // the block is just "ffff ffff" at the end of the payload).
    // Distinguish from the two-word *prefix* sentinels (ffff ffff followed
    // by a global header) by checking whether a header comes after.
    if (point + 1 < end && point[0] == 0xffff && point[1] == 0xffff){
        if (!looksLikeGlobalHeader(point + 2, end)){
            // No header follows — this IS the no-data marker, consume and done.
            point += 2;
            return true;
        }
        // Header follows — these are prefix sentinels, skip them.
        point += 2;
    }

    // Must now be at a global header
    if (!looksLikeGlobalHeader(point, end)){
        cout << "TDC1190: expected global header, got 0x"
             << hex << point[0] << " 0x" << point[1] << dec << endl;
        return false;
    }

    point = parseEvent(point, end);

    // Consume two-word suffix sentinels if present
    if (point + 1 < end && point[0] == 0xffff && point[1] == 0xffff){
        point += 2;
    }

    return true;
}

// ---------------------------------------------------------------------------
// Accessors
// ---------------------------------------------------------------------------
int TDC1190::getNdata() const{
    return Ndata;
}

tdcStuff TDC1190::getHit(int i) const{
    return dataOut[i];
}

// ---------------------------------------------------------------------------
// decode  (called by EventParser)
// ---------------------------------------------------------------------------
bool TDC1190::decode(unsigned short*& point, unsigned short* end,
                     EventData& event, const std::string& moduleName){
    if (!readPhysicsEvent(point, end)){
        return false;
    }

    for (int j = 0; j < getNdata(); j++){
        tdcStuff hit = getHit(j);
        event.setValue(moduleName, hit.channel, hit.time);
    }

    return true;
}
