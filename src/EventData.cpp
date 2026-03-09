#include "../include/EventData.h"


EventData::EventData() : m_runNumber(-1), m_eventIndex(-1){
}

EventData::~EventData(){
}

void EventData::clear(){
	m_runNumber = -1;
	m_eventIndex = -1;
	m_data.clear();
}

void EventData::setRunNumber(int run){
	m_runNumber = run;
}

void EventData::setEventIndex(int index){
	m_eventIndex = index;
}

void EventData::setValue(const std::string& _module, int channel, int value){
	m_data[_module][channel] = value;
}

int EventData::getRunNumber() const{
	return m_runNumber;
}

int EventData::getEventIndex() const{
	return m_eventIndex;
}

bool EventData::hasModule(const std::string& _module) const{
	return m_data.find(_module) != m_data.end();
}

bool EventData::hasValue(const std::string& _module, int channel) const{
	std::map<std::string, std::map<int, int> >::const_iterator modIt = m_data.find(_module);
	if (modIt == m_data.end()){
		return false;
	}

	return modIt->second.find(channel) != modIt->second.end();
}

int EventData::getValue(const std::string& _module, int channel, int defaultValue) const{
	std::map<std::string, std::map<int, int> >::const_iterator modIt = m_data.find(_module);
	if (modIt == m_data.end()){
		return defaultValue;
	}
	
	std::map<int, int>::const_iterator chIt = modIt->second.find(channel);
	if (chIt == modIt->second.end()){
		return defaultValue;
	}
	
	return chIt->second;
}

const std::map<int, int>& EventData::getModuleData(const std::string& _module) const{
	return m_data.find(_module)->second;
}
