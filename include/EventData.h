#ifndef EVENTDATA_H
#define EVENTDATA_H

// C++ includes
#include <iostream>
#include <iomanip>
#include <map>
#include <string>
#include <tcl.h>

// ROOT includes
#include "TSystem.h"
#include "TH1.h"
#include "TH2.h"

class EventData{
	public:
		EventData();
		~EventData();

		// Iterates over m_channelCounts and resets
		void clear();

		void setRunNumber(int run);
		int getRunNumber() const;
		void setEventIndex(int index);
		int getEventIndex() const;
		void setValue(const std::string& _module, int channel, int value);

		bool hasModule(const std::string& _module) const;
		bool hasValue(const std::string& _module, int channel) const;
		int getValue(const std::string& _module, int channel, int defaultValue = -10000) const;
		const std::map<int, int>& getModuleData(const std::string& _module) const;

		// multi hit storage (TDC1190 stuff)
		void addHit(const std::string& _module, int channel, int value);
		bool hasMultiHitModule(const std::string& _module) const;
		bool hasMultiHitData(const std::string& _module, int channel) const;
		const std::vector<int>& getMultiHitChannel(const std::string& _module, int channel) const;
		const std::map<int, std::vector<int>>& getMultiHitData(const std::string& _module) const;

		// Waveform storage: (module, channel) -> vector of samples
		void setWaveform(const std::string& _module, int channel, const std::vector<int>& samples);
		bool hasWaveform(const std::string& _module, int channel) const;
		const std::vector<int>& getWaveform(const std::string& _module, int channel) const;
		const std::map<int, std::vector<int>>& getWaveformData(const std::string& _module) const;
		bool hasWaveformModule(const std::string& _module) const;
		void setValueDouble(const std::string& _mdoule, int channel, double value);
		bool hasModuleDouble(const std::string& _module) const;
		double getValueDouble(const std::string& _module, int channel, double defaultValue = -1e6) const;
		const std::map<int, double>& getModuleDataDouble(const std::string& _module) const;

	private:
		int m_runNumber;
		int m_eventIndex;
		std::map<std::string, std::map<int, int>> m_data; // ADCV792 style
		std::map<std::string, std::map<int, std::vector<int>>> m_multiHit; //TDC1190 style
		std::map<std::string, std::map<int, double>> m_dataDouble; // V2740 timestamp
		std::map<std::string, std::map<int, std::vector<int>>> m_waveforms; //V2740 digitizer style

};

#endif
