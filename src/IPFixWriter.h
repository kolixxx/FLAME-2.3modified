/**
 * \class flame::IPFixWriter
 * \brief 	Converts flow records from the internal format and writes them to a file in
 * 			IPFix format.
 *
 * IPFixWriter implements a FF and takes as input a named pipe.
 * It outputs the records to an uncompressed flow trace file.
 *
 * Takes:
 * -# Input named pipe
 * -# Output file prefix
 *
 * \author		Evelyn Leuenberger
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */
#ifndef IPFIXWRITER_H_
#define IPFIXWRITER_H_

#include "FlowForwarder.h"
#include "Buffer.h"
#include "IPFixHeader.h"
#include "IPFixRecord.h"
#include "CompressedFileOutput.h"
#include "InvalidDataException.h"
#include "EndOfStreamException.h"
#include <vector>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <sys/wait.h>
#include <signal.h>

namespace flame{

typedef struct STDTemplate{
	static const uint16_t type 			= 2;
	static const uint16_t length	 	= 48;
	static const uint16_t templateID 	= 2222;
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
	static const uint16_t field6Length 	= 8;
	static const uint16_t field7Type 	= 1; //dOctets
	static const uint16_t field7Length 	= 8;
	static const uint16_t field8Type 	= 152; //first
	static const uint16_t field8Length 	= 8;
	static const uint16_t field9Type 	= 153;//last
	static const uint16_t field9Length 	= 8;
	static const uint16_t field10Type 	= 6; //tcpflags
	static const uint16_t field10Length = 1;
};


const int MAX_RECORDS = 5;

class IPFixWriter: public FlowForwarder {

public:
	// Constructor _in: name of the input pipe, _out: name of the output file
	IPFixWriter(char* _in, char* _out);
	// Constructor _in: name of the input pipe, _out: socket address to write the IPFix records to
	IPFixWriter(char* _in, struct sockaddr_in _out);
	// Constructor, _in: socket address to read the flow records from, _out: name of the output file
	IPFixWriter(struct sockaddr_in _in, char* _out);
	// Constructor _in: socket address to read the flow records from, _out: socket address to write the IPFix records to
	IPFixWriter(struct sockaddr_in _in, struct sockaddr_in _out);

	// Fixed IPFix header and set header length in bytes
	static const int HEADER_LENGTH = 16;
	static const int SET_HEADER_LENGTH = 4;
	// Fixed IPFIX record length in bytes
	static const int RECORD_LENGTH = 46;

	// the port the messages will be sent to
	static const int RECEIVE_PORT = 6666;
	// number of possible pending connections
	static const int BACKLOG = 1;

	void run();

private:
	void flow2record(IPFixRecord&);
	void writeHeader(Buffer&, IPFixHeader&) throw (IllegalArgumentException,MemAllocException);
	void writeRecord(Buffer&,IPFixRecord&) throw(IllegalArgumentException,MemAllocException);
	void putNextHeader(IPFixHeader&);
	void putNextFlowSet(IPFixRecord*);
	void readInitRecord();
	void writePacket();
	void writeStandardTemplate();

	// File to write to
	char* outFile_;
	CompressedFileOutput *output;
	Buffer buffer;

	IPFixHeader header_;
	IPFixRecord records_[MAX_RECORDS];

	long long dataFsCount;
	long long availableRecords;

	STDTemplate stdTemplate;
	Buffer stdTmpltBuffer;

	// Indicates whether we want to read from a socket or not
	bool pipeForwarding;
	// Indicates whether we want to forward the pipe to another machine or not
	bool socketOutput;

	// socket to receive from
	int receiveSocket;
	// socket to send from
	int sendSocket;
	// sender addr
	struct sockaddr_in sendAddr;
	// receiver addr
	struct sockaddr_in receiveAddr;

	unsigned int addrLen;

	// read the flow from a socket instead of a pipe
	void receiveFlowRecord();
	// send IPFix records from a socket instead of a file
	void sendData(size_t length);

}; // End class

} // End namespace flame

#endif /*IPFIXWRITER_H_*/
