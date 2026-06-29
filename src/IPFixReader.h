/**
 * \class flame::IPFixReader
 * \brief 	Reads flow record in IPFix format and converts them to the internal format.
 *
 * IPFixReader implements a FF and takes as input (a) flow records file(s).
 * It outputs the records to a named pipe. Different files are separated by a
 * special EOF record.
 *
 * Takes:
 * -# Input file name(s)
 * -# Output named pipe
 *
 * \author		Evelyn Leuenberger
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */
#ifndef IPFixReader_H_
#define IPFixReader_H_

#include "FlowForwarder.h"
#include "Buffer.h"
#include "CompressedFileInput.h"
#include "IPFixHeader.h"
#include "InvalidDataException.h"
#include "EndOfStreamException.h"
#include "byteorder.h"
#include "HashedTable.h"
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

namespace flame {

struct IPFixTemplate {
	// type 2 = template, 3 = option template
	uint16_t type;
	// device identification
	uint32_t observationDomainID;
	// unique template ID, 0..255 for template sets, option template sets; 256..65535 for data sets.
	uint16_t templateID;
	// number of fields
	uint16_t fieldCount;
	// length
	uint16_t length;
	// only for options template records, number of scope fields, must not be zero.
	uint16_t scopeFieldCount;
	// field types and field offsets for templates
	uint16_t *fieldTypes;
	uint16_t *fieldSize;
	uint16_t *fieldOffsets;
};

struct IPFixSetHeader {
	// setID: identifies the set. 2 = template set, 3 = options template set, > 255 data set
	uint16_t setID;
	// total length of the Set in octets, including the set header, all records and the optional padding.
	uint16_t length;
};

class IPFixReader: public FlowForwarder {

public:
	// Constructor _in: name of the input file, _out: name of the output pipe
	IPFixReader(std::vector<char*> _inFile, char* _out, bool openIMP);
	// Constructor _in: address to read the IPFix records from, _out: name of the output pipe
	IPFixReader(struct sockaddr_in _in, char* _out, bool openIMP);
	// Constructor _in: name of the input file, _out: address to send the records to
	IPFixReader(std::vector<char*> _inFile, struct sockaddr_in _out, bool openIMP);
	// Constructor _in: address to read the IPFix records from, _out: address to send the records to
	IPFixReader(struct sockaddr_in _in, struct sockaddr_in _out, bool openIMP);
	~IPFixReader();

	/// Fixed IPFix header and set header length in bytes
	static const int HEADER_LENGTH = 16;
	static const int SET_HEADER_LENGTH = 4;

	// number of possible pending connections
	static const int BACKLOG = 1;

	void run();

private:
	void readHeader(Buffer&, IPFixHeader&) throw (InvalidDataException, IllegalArgumentException);
	void readSetHeader(Buffer&, IPFixSetHeader&) throw (InvalidDataException, IllegalArgumentException);
	void processTemplateSet();
	void processOptionsTemplateSet();
	void processDataSet();
	void insertEofRecord();
	void insertInitRecord();

	// File to read from
	std::vector<char*> inFileList_;

	// The actual message header and the set header
	IPFixHeader header_;
	IPFixSetHeader setHeader_;
	// can be either 10 (header), 2 (template set), 3 (options template set), >255 (data set)
	uint16_t length;
	uint16_t remainingLength;
	bool openIMP;

	HashedTable* hashedTable_;
	HashedTable* recordsHashedTable_;
	int keySize_;
	IPFixTemplate* tmplt;

	// number of processed sets
	long long dataSetCount;
	long long templateSetCount;
	long long optionsTemplateSetCount;
	// number of export packets for the different formats
	long long ipfixCount;
	long long v9Count;
	long long v5Count;
	// number of processed template records
	long long counterT_;
	long long counterO_;
	// number of processed records without templates
	long long noTmpltCount;
	int fields;

	Buffer buffer;
	CompressedFileInput *input;

	// Indicates whether we want to read from a socket or not
	bool pipeForwarding;
	// Indicates whether we want to forward the pipe to another machine or not
	bool socketInput;

	// length of an address
	unsigned int addrLen;
	// socket to receive from
	int receiveSocket;
	// receiver's addr
	struct sockaddr_in receiveAddr;
	// socket to send from
	int sendSocket;
	// address to send to addr
	struct sockaddr_in sendAddr;

	// receive IPFix records from a socket instead of a file
	void receiveData(size_t length);
	// send the flow to a socket instead of a pipe
	void sendFlowRecord();

}; // End class

} // End namespace flame

#endif /*IPFixReader_H_*/
