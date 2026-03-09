#include "../include/EventReader.h"

bool EventReader::open(const std::string& fileName){
	close();
	m_file.open(fileName.c_str(), std::ios::binary);
	if (!m_file.is_open()){
		return false;
	}

	m_file.seekg(0, std::ios::end);
	m_fileSize = (long long)m_file.tellg();
	m_file.seekg(0, std::ios::beg);

	return true;
}

void EventReader::close(){
	if (m_file.is_open()){
		m_file.close();
	}
}

long long EventReader::currentPosition(){
	if (!m_file.is_open()){
		return 0;
	}
	return (long long)m_file.tellg();
}

long long EventReader::fileSize() const{
	return m_fileSize;
}

bool EventReader::nextEvent(std::vector<unsigned short>& buffer, int& type){
	unsigned short* point;
	
	const int hBufferWords = 4;
	const int hBufferBytes = 8;
	unsigned short hBuffer[hBufferWords];
	
	buffer.clear();
	type = -1;
	
	if (!m_file.is_open()){
		std::cout << "EventReader: file not open\n";
		return false;
	}
	
	std::streampos headerPos = m_file.tellg();
	
	m_file.read((char*)hBuffer, hBufferBytes);
	point = hBuffer;
	
	if (m_file.gcount() != hBufferBytes){
		std::cout << "EventReader: short header read at " << headerPos << " got " << m_file.gcount() << " bytes\n";
		return false;
	}
	
	int nbytes   = *point++;
	int nbytes2  = *point++;
	int itemType = *point++;
	int type2    = *point++;
	(void)nbytes2;
	(void)type2;
	
	if (nbytes < 8){
		std::cout << "EventReader: bad ring item size " << nbytes << " at " << headerPos << '\n';
		return false;
	}
	
	int dBufferBytes = nbytes - 8;
	if (dBufferBytes < 0){
		std::cout << "Bad payload byte count: " << dBufferBytes << '\n';
		return false;
	}
	
	// Round up so odd-byte payloads still fit in the ushort buffer
	int dBufferWords = (dBufferBytes + 1)/2;
	buffer.assign(dBufferWords, 0);
	
	if (dBufferBytes > 0){
		m_file.read((char*)(&buffer[0]), dBufferBytes);
		if (m_file.gcount() != dBufferBytes){
			std::cout << "Short payload read for type " << itemType << ": expected " << dBufferBytes 
				<< " got " << m_file.gcount() << '\n';
			buffer.clear();
			return false;
		}
	}
	type = itemType;
	return true;
}
