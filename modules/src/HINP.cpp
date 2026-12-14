#include "../include/HINP.h"
using namespace std;

HINP::HINP(unsigned short mbAddress0){
	mbAddress = mbAddress0;
	resetEventState();
}

void HINP::resetEventState(){
	NstripsRead = 0;
	for (int i=0; i < maxlen; i++){
		board[i]	= DEFAULT;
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
	
	while ((point < end) && (*point != mbAddress)){
	//	std::cout << "Did not read the proper XLM marker. Was " << std::hex << *point 
	//		<< " expected 0x1ff3" << dec << '\n';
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
	
	if (NstripsRead % 4 != 0){ // skip block, keep event 
		point = endpos; 
		return true; 
	}
	NstripsRead /= 4;
	
	if (NstripsRead > 512){ 
		point = endpos; 
		return true; 
	}
	if (NstripsRead > maxlen){
		std::cout << "please increase maxlen; must be at least " << NstripsRead << '\n';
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
			point = endpos; 
			return true; 
		}   
		
		unsigned short id          = *point++;
		unsigned short chipNum     = (id & 0x1FE0) >> 5;
		unsigned short chanNum     = id & 0x1F;
		unsigned short highGainVal = *point++;
		unsigned short lowGainVal  = *point++;
		unsigned short cfdTime	   = *point++;
		unsigned short boardNum;
		
		if (chipNum % 2 == 0){ 
			chanNum = 2*chanNum;
			boardNum = chipNum/2;     
		}
		else{
			chanNum = 2*chanNum+1; 
			boardNum = chipNum/2 + 1; 
		}
		
		if (chanNum > 31){
			std::cout << "chanNum too big"  << '\n';
			point = endpos; 
			return true; 
		}
		//if (boardNum > 8){ // this is specific to each board?
		//	std::cout << "boardNum too big" << '\n';
		//	point = endpos; 
		//	return true; 
		//}
		
		board[stripIdx] 	= boardNum;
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
		hit.board 	= board[i];
		hit.chan 	= chan[i];
		hit.highGain 	= highGain[i];
		hit.lowGain	= lowGain[i];
		hit.time	= time[i];
		event.addHINPHit(moduleName, hit);
	}
	return true;

}
