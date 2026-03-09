#include "../include/ADCV792.h"
using namespace std;



//*********************************************************************
unsigned short* ADCV792::parseEvent(unsigned short* point){
	// Reading in header
	unsigned short header2 = *point++;
	unsigned short header1 = *point++;
	
	// Pulling out information woooo
	unsigned short bit =  (header1>>9) & 0x1;
	//if (bit == 0){
	//	std::cout << "header not found" << endl;
	//}
	geoAddr = header1>>11;
	// std::std::cout << "Geographic address: " << geoAddr << " " << crate << " " << convertedChannels << '\n';
	crate = (header1 >> 3) & 0x7F;
	convertedChannels = header2 >> 8;
	
	// Loop over each channel
	int j=0;
	for (int i=0; i < convertedChannels; i++){
		unsigned short data2 = *point++;
		unsigned short data1 = *point++;
		bit = (data1>>10) & 0x1;
		if (bit){
			point -= 2;
			convertedChannels = j;
			break;
		}

		unsigned short Ichan = data1 & 0x1F;
		unsigned short value = data2 & 0xFFF;
		channel[j] = Ichan;
		underflow[j] 	= (data2 >> 13) & 0x1;
		overflow[j] 	= (data2 >> 12) & 0x1;
		
		data[j] = value;
		j++;
	}
	
	// Read end of block
	header2 = *point++;
	header1 = *point++;
	bit = (header1 >> 10) & 0x1;
	if (bit == 0) {
		std::cout << "ADCV792 End-of-Block not found for slot " << geoAddr << '\n';
	}
	return point;
}

bool ADCV792::readPhysicsEvent(unsigned short*& point){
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
	point = parseEvent(point); 

	unsigned short exitCall0 = *point;
	unsigned short exitCall1 = *(point+1);

	if ((exitCall0 != 0xffff) || (exitCall1 != 0xffff)){
		return false;
	}
	return true;
}







