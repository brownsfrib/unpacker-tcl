#include "../include/V2740.h"
// ---------------------------------------------------------------------------
// CEventFragment layout (190 uint16 = 380 bytes total):
//
//  uint16 offset | uint32 word | content
//  ------------------------------------------------
//  [+0 .. +3]    | —           | timestamp uint64 (tsLo, tsHi)
//  [+4 .. +5]    | —           | sourceID         (skip)
//  [+6 .. +7]    | —           | payloadBytes     (skip)
//  [+8 .. +9]    | —           | barrier          (skip)
//  ---- ring item header (payload starts here) ----
//  [+10.. +11]   | —           | ring item size   (skip)
//  [+12.. +13]   | —           | ring item type   (skip)
//  ---- ring body header -------------------------
//  [+14.. +15]   | —           | body hdr size    (skip)
//  [+16.. +19]   | —           | body hdr ts lo+hi(skip)
//  [+20.. +21]   | —           | body hdr srcID   (skip)  <- note: only 4 uint16 for ts
//  [+22.. +23]   | —           | body hdr barrier (skip)
//  ---- V2740 payload (uint32 words [0..9] then samples) --
//  [+24.. +25]   | word[0]     | payloadWords (expect 166 for nSamples = 64)
//  [+26.. +27]   | word[1]     | nameTag "adc1"
//  [+28.. +29]   | word[2]     | high16 = channel number
//  [+30.. +31]   | word[3]     | ns timestamp      (skip)
//  [+32.. +33]   | word[4]     | raw ts lo         (skip)
//  [+34.. +35]   | word[5]     | raw ts hi         (skip)
//  [+36.. +37]   | word[6]     | fine ts / flags   (skip)
//  [+38.. +39]   | word[7]     | low16 = DPP-PHA energy
//  [+40.. +41]   | word[8]     | reserved          (skip)
//  [+42.. +43]   | word[9]     | reserved          (skip)
//  [+44..]       | word[10..10+nSamples-1] | waveform samples (low16)
//  [+44+nSamples*2 .. +189]    | tail energy + padding zeros
// ---------------------------------------------------------------------------

bool V2740::decode(
		unsigned short*& point, unsigned short* end,
		EventData& event, const std::string& moduleName){

	if (end - point < 1){
		std::cerr << "V2740: buffer too short\n"; 
		return false; 
	}
	point++;
	
	bool anyDecoded = false;

	while (point + FRAGMENT_UINT16 <= end){
		uint32_t fragChannel, fragEnergy;
		uint64_t fragTimestamp;
		std::vector<uint32_t> fragSamples;
		
		if (!readFragment(point, end, fragChannel, fragTimestamp, fragEnergy, fragSamples)){
			break;
		}

		DigiHit hit;
		hit.channel 	= static_cast<int>(fragChannel);
		hit.energy	= static_cast<int>(fragEnergy);
		hit.timestamp	= static_cast<double>(fragTimestamp); // still in ns
		hit.samples.assign(fragSamples.begin(), fragSamples.end());
		event.addDigiHit(moduleName, hit);
		anyDecoded = true;
	}
	
	return anyDecoded;
}

bool V2740::readFragment(
	unsigned short*& point, unsigned short* end,
	uint32_t& outChannel, uint64_t& outFragTimestamp,
	uint32_t& outEnergy, std::vector<uint32_t>& outSamples){
	if (point + FRAGMENT_UINT16 > end) {
		return false;
	}
	
	unsigned short* const fragStart = point;
	
	// -------------------------------
	// Outer NSCLDAQ fragment header
	// -------------------------------
	//  timestamp   : 64-bit  (4 uint16)
	//  sourceID    : 32-bit  (2 uint16)
	//  barrier     : 32-bit  (2 uint16)
	//  payloadBytes: 32-bit  (2 uint16)
	uint32_t tsLo         = read32(point);
	uint32_t tsHi         = read32(point);
	uint32_t sourceID     = read32(point);
	uint32_t barrier      = read32(point);
	uint32_t payloadBytes = read32(point);

	(void)sourceID;
	(void)barrier;
	(void)payloadBytes;
	
	uint64_t outerFragTimestamp = ((uint64_t)tsHi << 32) | tsLo;
	(void)outerFragTimestamp;
	
	// Ring item header
	skip16(point, 4);   // ring item size + type
	
	// Ring body header
	skip16(point, 10);  // body-header size + timestamp + source + barrier
	
	// V2740 payload
	// From your debug dump, the payload begins as:
	// word[0]  = leading/padding word (often 0)
	// word[1]  = payloadWords (166)
	// word[2]  = "adc1" tag
	// word[3]  = channel in high 16 bits
	// word[4]  = timestamp low
	// word[5]  = timestamp high
	// word[6]  = reserved
	// word[7]  = fine time / reserved
	// word[8]  = energy in high 16 bits
	// word[9]  = reserved
	// word[10] = reserved
	// word[11...] = waveform samples
	uint32_t leadingZero  = read32(point);
	uint32_t payloadWords = read32(point);
	uint32_t nameTag      = read32(point);
	(void)leadingZero;
	(void)payloadWords;
	(void)nameTag;
	
	uint32_t channelWord = read32(point);
	outChannel = (channelWord >> 16) & 0xFFFF;
	
	uint32_t rawTimeLo = read32(point);
	uint32_t rawTimeHi = read32(point);
	
	uint32_t reserved0    = read32(point);
	uint32_t fineTimeWord = read32(point);
	(void)reserved0;
	(void)fineTimeWord;
	
	uint32_t energyWord = read32(point);
	outEnergy = (energyWord >> 16) & 0xFFFF;
	
	uint32_t reserved1 = read32(point);
	uint32_t reserved2 = read32(point);
	(void)reserved1;
	(void)reserved2;
	
	// Keep the full 64-bit timestamp 
	outFragTimestamp = ((uint64_t)rawTimeHi << 32) | rawTimeLo;

	skip16(point, 2);
	
	// Waveform samples
	outSamples.resize(nSamples);
	for (int i = 0; i < nSamples; i++){
		outSamples[i] = read32(point) & 0xFFFF;
	}
	
	point = fragStart + FRAGMENT_UINT16;
	return true;
}
