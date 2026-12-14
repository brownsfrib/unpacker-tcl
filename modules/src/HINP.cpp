#include "../include/HINP.h"
using namespace std;

HINP::HINP(unsigned short mbAddress0, unsigned short firstChipAddress0){
	mbAddress        = mbAddress0;
	firstChipAddress = firstChipAddress0;
	resetEventState();
}

void HINP::resetEventState(){
	NstripsRead = 0;
	for (int i=0; i < maxlen; i++){
		chip[i]		= DEFAULT;
		chan[i]		= DEFAULT;
		highGain[i]	= DEFAULT;
		lowGain[i]	= DEFAULT;
		time[i]		= DEFAULT;
        }
}

bool HINP::readPhysicsEvent(unsigned short*& point, unsigned short* end){
	if (point + 2 > end){
		return false;              // words + marker
	}
	
	// Find this motherboard's XLM block. A bare match on the marker word is not
	// enough: the event header in front of the HINP data holds a copy of the
	// timestamp, and any timestamp word can equal 0x1ff3 (374 events in run 3).
	// A real block header is
	//   [marker] [NWords lo] [NWords hi = 0] [4*Nstrips lo] [4*Nstrips hi = 0]
	// with NWords >= 8 (an empty block), so require that shape.
	while (point < end){
		if ((*point == mbAddress) && (point + 5 <= end) &&
		    (point[1] >= 8) && (point[1] < 2048) &&
		    (point[2] == 0) && (point[4] == 0)){
			break;
		}
		point++;
	}
	
	if (point >= end){
		return false;
	}
	point++;
	unsigned short* endpos = point;
	NWords = *point;
	
	if (NWords >= 2048){
		return false;
	}
	
	endpos += NWords + 2;
	if (endpos > end){ // whole block must fit the payload 
		return false; 
	}
	
	point += 2; // step to the NstripsRead word
	if (point >= endpos){ // header too short to be valid 
		return false;
	}
	
	NstripsRead = *point;
	
	// On every bail-out below, NstripsRead is set to the number of strips
	// actually stored; otherwise decode() would emit the unfilled DEFAULT slots
	// as hits (chip = chan = 55536 after the unsigned short wrap).
	if (NstripsRead % 4 != 0){ // malformed strip count: skip block, keep event 
		NstripsRead = 0;
		point = endpos; 
		return true; 
	}
	NstripsRead /= 4;
	
	if (NstripsRead > 512){ 
		NstripsRead = 0;
		point = endpos; 
		return true; 
	}
	if (NstripsRead > maxlen){
		std::cout << "please increase maxlen; must be at least " << NstripsRead << '\n';
		NstripsRead = 0;
		point = endpos; 
		return true;
	}
	
	//if (Verb){
	//	std::cout << "HINP words: " << words << "  Nwords: " << NWords
	//	<< "  NstripsRead: " << NstripsRead << '\n';
	//}
	
	point += 5;
	
	for (int stripIdx = 0; stripIdx < NstripsRead; stripIdx++){
		if ((point + 4) > endpos){ // strips overrun block 
			NstripsRead = stripIdx;
			point = endpos; 
			return true; 
		}   
		
		unsigned short id          = *point++;
		unsigned short chipNum     = (id & 0x1FE0) >> 5;
		unsigned short chanNum     = id & 0x1F;
		unsigned short highGainVal = *point++;
		unsigned short lowGainVal  = *point++;
		unsigned short cfdTime	   = *point++;
		
		// Store the physical chip (chip board) position, not the hardware address.
		// Each chip board carries two 16-channel HINP ASICs with consecutive
		// addresses; together they read out the board's 32 strips interleaved:
		//   1st ASIC (offset even) -> odd strips  1, 3, ..., 31
		//   2nd ASIC (offset odd)  -> even strips 0, 2, ..., 30
		// Addresses increase with slot, so addresses firstChipAddress and
		// firstChipAddress+1 are chip 0, the next two are chip 1, and so on.
		if ((chipNum < firstChipAddress) || (chanNum > 15)){
			std::cout << "HINP: bad strip id 0x" << std::hex << id << std::dec << '\n';
			NstripsRead = stripIdx;
			point = endpos; 
			return true; 
		}
		unsigned short offset  = chipNum - firstChipAddress;
		unsigned short chipPos = offset / 2;
		chanNum = (offset % 2 == 0) ? (2*chanNum + 1) : (2*chanNum);
		
		chip[stripIdx] 		= chipPos;
		chan[stripIdx]  	= chanNum;
		highGain[stripIdx]  	= highGainVal;
		lowGain[stripIdx]   	= lowGainVal;
		time[stripIdx]  	= cfdTime;
		//std::cout << "high Gain: " << highGainVal << '\t';
		//std::cout << "channel: " << chanNum << '\n';
	}
	
	point = endpos;
	return true;
}

bool HINP::decode(unsigned short*& point, unsigned short* end, EventData& event, const std::string& moduleName){
	resetEventState();
	if (!readPhysicsEvent(point, end)){
		return false;
	}
	for (int i=0; i < NstripsRead; i++){
		HINPHit hit;
		hit.chip 	= chip[i];
		hit.chan 	= chan[i];
		hit.highGain 	= highGain[i];
		hit.lowGain	= lowGain[i];
		hit.time	= time[i];
		event.addHINPHit(moduleName, hit);
	}
	return true;

}
