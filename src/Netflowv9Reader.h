/**
 * \class flame::Netflowv9Reader
 * \brief 	Reads flow record in Netflowv9 format and converts them to the internal format.
 *
 * Netflowv9Reader implements a FF and takes as input a flow records file.
 * It outputs the records to a named pipe. Different files are separated by a
 * special EOF record.
 *
 * Takes:
 * -# Input files
 * -# Output named pipe
 *
 * \author		Daniela Brauckhoff
 * \date		13.10.2008
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */
#ifndef NETFLOWV9READER_H_
#define NETFLOWV9READER_H_

#include "FlowForwarder.h"
#include "Buffer.h"
#include "CompressedFileInput.h"
#include "Netflowv9Header.h"
#include "InvalidDataException.h"
#include "EndOfStreamException.h"
#include "byteorder.h"
#include "HashedTable.h"
#include <vector>

namespace flame{

struct v9Template {
	uint32_t sourceId;
	uint32_t templateId;
	uint8_t type; // 0 = data template, 1 = options template
	uint32_t totalLength;
	// these fields are only set for data templates
	uint16_t offset_addr;
	uint16_t offset_dstAddr;
	uint16_t offset_port;
	uint16_t offset_dstPort;
	uint16_t offset_prot;
	uint16_t offset_first;
	uint16_t offset_last;
	uint16_t offset_tcpflags;
	uint16_t offset_dOctets;
	uint16_t offset_dPkts;
	uint16_t length_dOctets;
	uint16_t length_dPkts;
};

class Netflowv9Reader: public FlowForwarder {

public:
	// Constructor _in: name of the input file, _out: name of the output pipe
	//Netflowv5Reader(char* _in, char* _out);
	Netflowv9Reader(char* _out, std::vector<char*> _inFile);
	~Netflowv9Reader();

	/// Fixed Netflow V9 header length in bytes
	static const int HEADER_LENGTH = 20;

	void run();

private:
	void readHeader(Buffer&, Netflowv9Header&) throw (InvalidDataException, IllegalArgumentException);
	void processDataTemplateFs();
	void processOptionsTemplateFs();
	void processDataFs();
	void setTemplateField(v9Template*, uint16_t, uint16_t, int);
	void getTiming(long long, long long, long long, long long, long long&,long long&, long long&);
	void insertEofRecord();
	void insertInitRecord();

	// File to read from
	//char* inFile_;
	std::vector<char*> inFileList_;

	Netflowv9Header header_;
	// can be either 9 (header), 0 (options template flowset), 1 (data template flowset), >255 (data flowset)
	uint16_t next;
	uint16_t length;

	HashedTable* hashedTable_;
	int keySize_;
	v9Template* tmplt;

	long long dataFsCount;
	long long dataTemplateFsCount;
	long long optionsTemplateFsCount;
	long long v9Count;
	long long v5Count;
	long long counterT_;
	long long counterO_;
	long long noTmpltCount;
	int fields;

	Buffer buffer;
	CompressedFileInput *input;

}; // End class

} // End namespace flame

#endif /*NETFLOWV9READER_H_*/
