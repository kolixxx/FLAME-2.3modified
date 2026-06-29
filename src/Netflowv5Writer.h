/**
 * \class flame::Netflowv5Writer
 * \brief 	Converts flow records from the internal format and writes them to a file in
 * 			Netflowv5 format.
 *
 * Netflowv5Writer implements a FF and takes as input a named pipe.
 * It outputs the records to an uncompressed flow trace file.
 *
 * Takes:
 * -# Input named pipe
 * -# Output file prefix
 *
 * \author 		Dominik Uebersax
 * \date		15.04.2008
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */
#ifndef NETFLOWV5WRITER_H_
#define NETFLOWV5WRITER_H_

#include "FlowForwarder.h"
#include "Buffer.h"
#include "Netflowv5Header.h"
#include "Netflowv5Record.h"
#include "CompressedFileOutput.h"
#include "InvalidDataException.h"
#include "EndOfStreamException.h"
#include <vector>
#include <ctime>

namespace flame{

const int MAX_RECORDS = 30;

class Netflowv5Writer: public FlowForwarder {

public:
	// Constructor _in: name of the input pipe, _out: name of the output file
	Netflowv5Writer(char* _in, char* _out);

	/// Fixed Netflow V5 header length in bytes
	static const int HEADER_LENGTH = 24;
	/// Fixed Netflow V5 record length in bytes
	static const int RECORD_LENGTH = 48;

	void run();

private:
	void flow2record(Netflowv5Record&);
	void writeRecord(Buffer&,Netflowv5Record&) throw(IllegalArgumentException,MemAllocException);
	void writeHeader(Buffer&, Netflowv5Header&) throw (IllegalArgumentException,MemAllocException);
	void putNextHeader(Netflowv5Header&);
	void putNextRecord(Netflowv5Record&);
	void readInitRecord();
	void writePacket();

	// File to write to
	char* outFile_;
	CompressedFileOutput *output;
	Buffer buffer;
	Netflowv5Header header_;
	Netflowv5Record records_[MAX_RECORDS];
	int availableRecords;
	// time in ms since 1970 when export device booted
	long long bootTime;
	std::time_t start_time, end_time;

}; // End class

} // End namespace flame

#endif /*NETFLOWV5WRITER_H_*/
