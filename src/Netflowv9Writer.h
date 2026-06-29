/**
 * \class flame::Netflowv9Writer
 * \brief 	Converts flow records from the internal format and writes them to a file in
 * 			Netflowv9 format.
 *
 * Netflowv9Writer implements a FF and takes as input a named pipe.
 * It outputs the records to an uncompressed flow trace file.
 *
 * Takes:
 * -# Input named pipe
 * -# Output file prefix
 *
 * \author		Daniela Brauckhoff
 * \date		15.10.2008
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */
#ifndef NETFLOWV9WRITER_H_
#define NETFLOWV9WRITER_H_

#include "FlowForwarder.h"
#include "Buffer.h"
#include "Netflowv9Header.h"
#include "Netflowv9Record.h"
#include "CompressedFileOutput.h"
#include "InvalidDataException.h"
#include "EndOfStreamException.h"
#include <vector>

namespace flame{

typedef struct STDTemplate{
	static const uint16_t flowsetId 	= 0;
	static const uint16_t length	 	= 48;
	static const uint16_t templateId 	= 2222;
	static const uint16_t fieldCount 	= 10;
	static const uint16_t field1Type 	= 8; //srcaddr
	static const uint16_t field1Length 	= 4;
	static const uint16_t field2Type	= 12;//dstaddr
	static const uint16_t field2Length 	= 4;
	static const uint16_t field3Type 	= 7; //srcport
	static const uint16_t field3Length 	= 2;
	static const uint16_t field4Type 	= 11;//dstport
	static const uint16_t field4Length 	= 2;
	static const uint16_t field5Type 	= 4; //prot
	static const uint16_t field5Length 	= 1;
	static const uint16_t field6Type    = 2; //dPkts
	static const uint16_t field6Length 	= 4;
	static const uint16_t field7Type 	= 1; //dOctets
	static const uint16_t field7Length 	= 4;
	static const uint16_t field8Type 	= 22;//first
	static const uint16_t field8Length 	= 4;
	static const uint16_t field9Type 	= 21;//last
	static const uint16_t field9Length 	= 4;
	static const uint16_t field10Type 	= 6; //tcpflags
	static const uint16_t field10Length = 1;
};

const int MAX_RECORDS = 30;

class Netflowv9Writer: public FlowForwarder {

public:
	// Constructor _in: name of the input pipe, _out: name of the output file
	Netflowv9Writer(char* _in, char* _out);

	// Fixed Netflow V9 header length in bytes
	static const int HEADER_LENGTH = 20;
	// Fixed Netflowv9 record length in bytes
	static const int RECORD_LENGTH = 30;
	// Maximum length of a flowset in bytes
	static const int FLOWSET_LENGTH = RECORD_LENGTH * MAX_RECORDS + 4;

	void run();

private:
	void flow2record(Netflowv9Record&);
	void writeHeader(Buffer&, Netflowv9Header&) throw (IllegalArgumentException,MemAllocException);
	void writeRecord(Buffer&,Netflowv9Record&) throw(IllegalArgumentException,MemAllocException);
	void putNextHeader(Netflowv9Header&);
	void putNextFlowSet(Netflowv9Record*);
	void readInitRecord();
	void writePacket();
	void writeStandardTemplate();

	// File to write to
	char* outFile_;
	CompressedFileOutput *output;
	Buffer buffer;

	Netflowv9Header header_;
	Netflowv9Record records_[MAX_RECORDS];
	// time in ms since 1970 when export device booted
	long long bootTime;

	long long dataFsCount;
	long long availableRecords;

	STDTemplate stdTemplate;
	Buffer stdTmpltBuffer;

}; // End class

} // End namespace flame

#endif /*NETFLOWV9WRITER_H_*/
