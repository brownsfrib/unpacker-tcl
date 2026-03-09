#ifndef EVENTREADER_H
#define EVENTREADER_H

// C++ includes
#include <iostream>
#include <fstream>
#include <vector>

class EventReader{
	public:
		bool open(const std::string& fileName);
		bool nextEvent(std::vector<unsigned short>& buffer, int& type);
		void close();

		long long currentPosition();
		long long fileSize() const;

	private:
		std::ifstream m_file;
		long long m_fileSize;
};
#endif

