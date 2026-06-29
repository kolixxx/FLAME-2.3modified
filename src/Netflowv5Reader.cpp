#include "Netflowv5Reader.h"
#include <string>
#include <vector>
#include <iostream>
#include <fstream>
#include <fcntl.h>
#include <stdio.h>
#include <ctime>

using namespace flame;

/**
 * Class constructor. Initializes the Netflowv5Reader. Passes _out to the underlying FF.
 * \param _in	filename(s) of input file(s) (.dat or .bz2)
 * \param _out	filename of output named pipe
 */
Netflowv5Reader::
Netflowv5Reader(char* _out, std::vector<char*> _inList):FlowForwarder(0, _out), inFileList_(_inList){
	name_ = "NR";
}

/**
 * Converts Sysuptime for timestamps to ms since 1970.
 * \param routerCurrent	the current router time
 * \param first			relative start timing information
 * \param last			relative end timing information
 * \param sysUptime		system uptime of the router
 * \param flowStart		the resulting flow start
 * \param flowEnd		the resulting flow end
 * \param flowDuration	the resulting flow duration
 */
void Netflowv5Reader::
getTiming(long long& routerCurrent, long long& flowStart,
			long long& flowEnd, long long& flowDuration,
			Netflowv5Header& header, Netflowv5Record& record){
		routerCurrent = (long long)(header.unixSecs) * 1000 + (long long)(header.unixNSecs)/1000000;
		uint32_t start, end;
		long long start2, end2;

		start = header.sysUptime - record.first;
		end = header.sysUptime - record.last;

		start2 = start; /// get more than 32 bit and negative range
		end2 = end;

		if (start2 >= 0x80000000LL) {
			/// do correction
			start2 = start2 - 0x100000000LL;
		}
		if (end2 >= 0x80000000LL) {
			/// do correction
			end2 = end2 - 0x100000000LL;
		}

		flowStart = routerCurrent - start2;
		flowEnd = routerCurrent - end2;
		flowDuration = flowEnd - flowStart;
}

/**
 * Reads a Netflow V5 header and stores it in header. At return time,
 * the buffer is at the position after the last header field.
 * \param buffer 						source buffer at position before the Netflow V5
 * 										version field
 * \param header 						pre-allocated NetflowHeader instance
 * \exception InvalidDataException 		If data in buffer is not Netflow V5
 * \exception IllegalArgumentException 	If the length of the source data in buffer is not sufficient
 */
void Netflowv5Reader::
readHeader(Buffer& buffer, Netflowv5Header& header) throw (InvalidDataException, IllegalArgumentException) {

	header.version = read_uint16(buffer.getPointer());
	header.count = read_uint16(buffer.getPointer() + 2);
	header.sysUptime = read_uint32(buffer.getPointer() + 4);
	header.unixSecs = read_uint32(buffer.getPointer() + 8);
	header.unixNSecs = read_uint32(buffer.getPointer() + 12);
	header.flowSequence = read_uint32(buffer.getPointer() + 16);
	header.engineType = read_uint8(buffer.getPointer() + 20);
	header.engineId = read_uint8(buffer.getPointer() + 21);

	if (header.version != 5) {
		throw InvalidDataException("Error reading Netflow V5 header! Version field is not 5!");
	}
	buffer.incrementPosition(HEADER_LENGTH);
}

/**
 * Reads a Netflow V5 record and stores it in record.
 * \param buffer 						source buffer at position before the first
 * 										Netflow V5 record field
 * \param record 						pre-allocated NetflowRecord instance
 * \exception IllegalArgumentException 	If the length of the source data in buffer is not sufficient
 */
void Netflowv5Reader::
readRecord(Buffer& buffer, Netflowv5Record& record) throw(IllegalArgumentException) {

	record.addr = read_uint32(buffer.getPointer());
	record.dstAddr = read_uint32(buffer.getPointer() + 4);
	record.nextHop = read_uint32(buffer.getPointer() + 8);
	record.input = read_uint16(buffer.getPointer() + 12);
	record.output = read_uint16(buffer.getPointer() + 14);
	record.dPkts = (uint64_t)read_uint32(buffer.getPointer()+16);
	record.dOctets = (uint64_t)read_uint32(buffer.getPointer()+20);
	record.first = read_uint32(buffer.getPointer()+24);
	record.last = read_uint32(buffer.getPointer()+28);
	record.port = read_uint16(buffer.getPointer()+32);
	record.dstPort = read_uint16(buffer.getPointer()+34);

	record.tcpFlags = read_uint8(buffer.getPointer()+37);
	record.prot = read_uint8(buffer.getPointer()+38);
	record.tos = read_uint8(buffer.getPointer()+39);
	record.as = read_uint16(buffer.getPointer()+40);
	record.dstAs = read_uint16(buffer.getPointer()+42);
	record.mask = read_uint8(buffer.getPointer()+44);
	record.dstMask = read_uint8(buffer.getPointer()+45);

	buffer.incrementPosition(RECORD_LENGTH);
}

/**
 * Reads header from infile into buffer.
 * \param header	pre-allocated Netflowv5Header instance
 */
void
Netflowv5Reader::
getNextHeader(Netflowv5Header &header_){
	// set buffer read position to zero
	buffer.setPosition(0);
	// set buffer write position to zero
	buffer.setLimit(0);
	// increment buffer write position by read
	long read = input->read(buffer, (size_t) HEADER_LENGTH);
	if ((size_t)read < (size_t)HEADER_LENGTH) {
		throw EndOfStreamException("End of Stream!");
	}
	// increment buffer read position by HEADER_LENGTH
	readHeader(buffer, header_);
}

/**
 * Reads record from infile into buffer.
 * \param record	pre-allocated Netflowv5Record instance
 */
void
Netflowv5Reader::
getNextRecord(Netflowv5Record &record_){
	// set buffer read position to zero
	buffer.setPosition(0);
	// set buffer write position to zero
	buffer.setLimit(0);
	// increment buffer write position by read
	long read = input->read(buffer, (size_t) RECORD_LENGTH);
	if ((size_t)read < (size_t)RECORD_LENGTH) {
		throw EndOfStreamException("End of Stream!");
	}
	// increment buffer read position by RECORD_LENGTH
	readRecord(buffer, record_);
}

/**
 * Converts between Netflowv5Record and internal flow format.
 * \param record	Netflowv5Record to convert
 */
void
Netflowv5Reader::
record2flow(Netflowv5Record &record){
	long long router, start, end, dur;
	getTiming(router,start,end,dur,header_,record);
	flow_.addr = record.addr;
	flow_.dstAddr = record.dstAddr;
	flow_.dPkts = record.dPkts;
	flow_.dOctets = record.dOctets;
	flow_.first = start;
	flow_.last = end;
	flow_.port = record.port;
	flow_.dstPort = record.dstPort;
	flow_.prot = record.prot;
	flow_.special = 0;
	flow_.length = 0;
}

/**
 * Reads next packet from infile.
 */
void
Netflowv5Reader::
readPacket(){
	try {
		getNextHeader(header_);
		availableRecords = header_.count;
		for (int i=0;i<availableRecords;i++){
			getNextRecord(records_[i]);
		}
	} catch (EndOfStreamException) {
		std::cout << name_ << ": " << "End of file was reached, stopping NR..." << std::endl;
		stop_ = true;
	}
}

/**
 * Inserts a record that signals the end of a file.
 */
void
Netflowv5Reader::insertEofRecord(){
	flow_.addr = 0;
	flow_.dstAddr = 0;
	flow_.dPkts = 0;
	flow_.dOctets = 0;
	flow_.first = 0;
	flow_.last = 0;
	flow_.port = 0;
	flow_.dstPort = 0;
	flow_.prot = 0;
	flow_.special = 1;
	flow_.length = 0;
	writeFlowRecord();
	std::cout << name_ << ": " << "End of file record inserted... " << std::endl;
}

/**
 * Inserts a record that signals that init data follows
 */
void
Netflowv5Reader::insertInitRecord(){
	flow_.addr = 0;
	flow_.dstAddr = 0;
	flow_.dPkts = 0;
	flow_.dOctets = 0;
	flow_.first = 0;
	flow_.last = 0;
	flow_.port = 0;
	flow_.dstPort = 0;
	flow_.prot = 0;
	flow_.special = 1;
	flow_.length = HEADER_LENGTH;
	writeFlowRecord();

	// Write the bulk data
	if (write(outPipe_, &header_, HEADER_LENGTH) <= 0) {
		std::cout << name_ << ": " << "error writing bulk data" << std::endl;
		stop_ = true;
		return;
	}
	std::cout << name_ << ": " << "Init record inserted... " << std::endl;
}

/**
 * Handles the main loop which passes data from the inPipe_ to the outPipe_.
 * Stops when stop_ is true
 */
void Netflowv5Reader::run(){
	std::cout << name_ << ": " << "Starting the main processing loop" << std::endl;

	if (inPipeName_) {
			inPipe_ = open(inPipeName_, O_RDONLY);
			std::cout << name_ << ": " << "inPipe opened" << std::endl;
	}
	if (outPipeName_) {
		outPipe_ = open(outPipeName_, O_WRONLY);
		std::cout << name_ << ": " << "outPipe opened" << std::endl;
	}

	// For the timing
	std::time_t start_time, end_time;
	std::time(&start_time);

	std::string fileName;

	for(int it=0;it<(int)inFileList_.size();it++){
		fileName = (std::string)inFileList_.at(it);
		std::cout << fileName << std::endl;

		stop_ = false;
		availableRecords = 0;
		input = new CompressedFileInput(fileName);

		// First step
		readPacket();
		insertInitRecord();

		// Enter mainloop for processing records
		while (!stop_) {
			for (int i=0;i<availableRecords;i++){
				record2flow(records_[i]);
				process();
				writeFlowRecord();
				counter_++;
			}
#ifdef DEBUG_FF
		std::cout << name_ << ": " << "Counter: " << counter_ << std::endl;
#endif

			readPacket();
		}
		delete input;

		if (it < (int)inFileList_.size()-1){
			insertEofRecord();
		}
	}

	if (inPipeName_) {
		int ret = close(inPipe_);
		std::cout << name_ << ": " << "inPipe closed: " << ret << std::endl;
	}
	if (outPipeName_) {
		int ret = close(outPipe_);
		std::cout << name_ << ": " << "outPipe closed: " << ret << std::endl;
	}

	// At the end output statistics
	std::cout << name_ << ": ***************************** Statistics ****************************************" << std::endl;
	std::cout << name_ << ": " << "Number of flow records processed: " << counter_ << std::endl;
	std::time(&end_time);
	std::time_t time = end_time - start_time;
	std::cout << name_ << ": " << "Time elapsed in seconds: " << time << std::endl;
	double avg = (double)counter_/time;
	std::cout << name_ << ": " << "Processed flow records per second: " << avg << std::endl;
	std::cout << name_ << ": *********************************************************************************" << std::endl;
	afterRun();
}


/**
 * Main function. Creates the NF and handles filenames passed by the console.
 *
 * Use:		./NetflowReader inFile(s) outPipe
 */

int main(int argc, char *argv[]) {
	Netflowv5Reader* reader;
	std::vector<char*> fileList;
	for (int i = 1; i < argc-1; i++){
		fileList.push_back(argv[i]);
	}
	reader = new Netflowv5Reader(argv[argc-1], fileList);
	reader->run();
	delete reader;
	//}
	return 0;
}
