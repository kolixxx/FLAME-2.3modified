/**
 * \class flame::Netflowv5Reader
 * \brief 	Reads flow record in Netflowv5 format and converts them to the internal format.
 *
 * Netflowv5Reader implements a FF and takes as input a flow records file.
 * It outputs the records to a named pipe. Different files are separated by a
 * special EOF record.
 *
 * Takes:
 * -# Input file(s)
 * -# Output named pipe
 *
 * \author 	Dominik Uebersax
 * \date	15.04.2008
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */

#ifndef NETFLOWV5READER_H_
#define NETFLOWV5READER_H_

#include "FlowForwarder.h"
#include "Buffer.h"
#include "CompressedFileInput.h"
#include "Netflowv5Header.h"
#include "Netflowv5Record.h"
#include "InvalidDataException.h"
#include "EndOfStreamException.h"
#include "byteorder.h"
#include <vector>

namespace flame{

const int MAX_RECORDS = 30;

class Netflowv5Reader: public FlowForwarder {

public:
	// Constructor _in: name of the input file, _out: name of the output pipe
	//Netflowv5Reader(char* _in, char* _out);
	Netflowv5Reader(char* _out, std::vector<char*> _inFile);

	/// Fixed Netflow V5 header length in bytes
	static const int HEADER_LENGTH = 24;
	/// Fixed Netflow V5 record length in bytes
	static const int RECORD_LENGTH = 48;

	void run();

private:
	// Redefines readPacket to read from file
	void readPacket();
	void readHeader(Buffer&, Netflowv5Header&) throw (InvalidDataException, IllegalArgumentException);
	void readRecord(Buffer&, Netflowv5Record&) throw(IllegalArgumentException);
	void getNextHeader(Netflowv5Header&);
	void getNextRecord(Netflowv5Record&);
	void getTiming(long long&, long long&,long long&, long long&,Netflowv5Header&, Netflowv5Record&);
	void record2flow(Netflowv5Record&);
	void insertEofRecord();
	void insertInitRecord();
	// File to read from
	std::vector<char*> inFileList_;

	int availableRecords;
	Netflowv5Header header_;
	Netflowv5Record records_[MAX_RECORDS];

	Buffer buffer;
	CompressedFileInput *input;

}; // End class

} // End namespace flame

#endif /*NETFLOWV5READER_H_*/
