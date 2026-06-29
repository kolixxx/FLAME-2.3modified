#include "Netflowv5Writer.h"
#include <string>
#include <vector>
#include <iostream>
#include <sstream>
#include <fstream>
#include <fcntl.h>
#include <arpa/inet.h>
#include <ctime>


using namespace flame;

/**
 * Class constructor. Initializes the NetflowWriter. Passes _in to the underlying FF.
 * \param _in	filename of input named pipe
 * \param _out	prefix for the filename of output file(s)
 */
Netflowv5Writer::
Netflowv5Writer(char* _in, char* _out):FlowForwarder(_in, 0), outFile_(_out) {
	name_ = "NW";
}

/**
 * Stores the bypassed header in v5 format in the buffer.
 * \param buffer 						destination buffer
 * \param header 						NetflowHeader instance
 * \exception MemAllocException 		If buffer memory could not be allocated
 * \exception IllegalArgumentException 	If buffer could not be resized
 */
void Netflowv5Writer::writeHeader(Buffer& buffer, Netflowv5Header& header) throw (IllegalArgumentException,
		MemAllocException) {

	// Size of the netflow v5 header
	buffer.resizeIfTooSmall(HEADER_LENGTH);
	*((uint16_t*)buffer.getWritePointer()) = htons(0x0005);
	buffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)buffer.getWritePointer()) = htons(header.count);
	buffer.incrementLimit(sizeof(uint16_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(header.sysUptime);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(header.unixSecs);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(header.unixNSecs);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(header.flowSequence);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint8_t*)buffer.getWritePointer()) = header.engineType;
	buffer.incrementLimit(1);
	*((uint8_t*)buffer.getWritePointer()) = header.engineId;
	buffer.incrementLimit(1);
	// Padding
	*((uint16_t*)buffer.getWritePointer()) = 0;
	buffer.incrementLimit(2);

}

/**
 * Stores the bypassed record in v5 format in the buffer.
 * \param buffer 						destination buffer
 * \param record 						NetflowRecord instance
 * \exception MemAllocException 		If buffer memory could not be allocated
 * \exception IllegalArgumentException 	If buffer could not be resized
 */
void Netflowv5Writer::writeRecord(Buffer& buffer,
		Netflowv5Record& record) throw(IllegalArgumentException,
		MemAllocException) {

	// Size of netflow v5 record
	buffer.resizeIfTooSmall(RECORD_LENGTH);

	// process V5 Fields

	*((uint32_t*)buffer.getWritePointer()) = htonl(record.addr);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(record.dstAddr);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(record.nextHop);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint16_t*)buffer.getWritePointer()) = htons(record.input);
	buffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)buffer.getWritePointer()) = htons(record.output);
	buffer.incrementLimit(sizeof(uint16_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(record.dPkts);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(record.dOctets);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(record.first);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(record.last);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint16_t*)buffer.getWritePointer()) = htons(record.port);
	buffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)buffer.getWritePointer()) = htons(record.dstPort);
	buffer.incrementLimit(sizeof(uint16_t));
	// Unused Padding space of 1 byte
	*((uint8_t*)buffer.getWritePointer()) = 0;
	buffer.incrementLimit(1);
	*((uint8_t*)buffer.getWritePointer()) = record.tcpFlags;
	buffer.incrementLimit(1);
	*((uint8_t*)buffer.getWritePointer()) = record.prot;
	buffer.incrementLimit(1);
	*((uint8_t*)buffer.getWritePointer()) = record.tos;
	buffer.incrementLimit(1);
	*((uint16_t*)buffer.getWritePointer()) = htons(record.as);
	buffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)buffer.getWritePointer()) = htons(record.dstAs);
	buffer.incrementLimit(sizeof(uint16_t));
	*((uint8_t*)buffer.getWritePointer()) = record.mask;
	buffer.incrementLimit(1);
	*((uint8_t*)buffer.getWritePointer()) = record.dstMask;
	buffer.incrementLimit(1);
	// Padding to get to 48 bytes
	*((uint16_t*)buffer.getWritePointer()) = 0;
	buffer.incrementLimit(2);
}

/**
 * Writes header to outfile.
 * \param header	Netflowv5Header instance to be written out
 */
void
Netflowv5Writer::
putNextHeader(Netflowv5Header &header){

	// set buffer read position to zero
	buffer.setPosition(0);
	// set buffer write position to zero
	buffer.setLimit(0);
	// increment buffer write position by HEADER_LENGTH
	writeHeader(buffer, header);
	// increment buffer read position by HEADER_LENGTH
	output->write(buffer, (size_t) HEADER_LENGTH);
}

/**
 * Writes record to outfile.
 * \param record 	Netflowv5Record to be written out
 */
void
Netflowv5Writer::
putNextRecord(Netflowv5Record &record){
	// set buffer read position to zero
	buffer.setPosition(0);
	// set buffer write position to zero
	buffer.setLimit(0);
	// increment buffer write position by RECORD_LENGTH
	writeRecord(buffer, record);
	// increment buffer read position by read
	output->write(buffer, (size_t) RECORD_LENGTH);
}

/**
 * Converts between internal flow format and Netflowv5 format.
 * \param record	Netflowv5Record to be converted
 */
inline void
Netflowv5Writer::
flow2record(Netflowv5Record &record) {

	record.addr = flow_.addr;
	record.dstAddr = flow_.dstAddr;
	record.nextHop = 0;
	record.input = 0;
	record.output = 0;
	record.dPkts = flow_.dPkts;
	record.dOctets = flow_.dOctets;
	// sysuptime at start of flow in ms
	record.first = flow_.first - bootTime;
	// sysuptime at end of flow in ms
	record.last = flow_.last - bootTime;
	record.port = flow_.port;
	record.dstPort = flow_.dstPort;
	record.prot = flow_.prot;
	record.pad1 = 0;
	record.tcpFlags = flow_.tcpFlags;
	record.tos = 0;
	record.as = 0;
	record.dstAs = 0;
	record.mask = 0;
	record.dstMask = 0;
}

/**
 * Writes export packet (header+records) to outfile.
 */
void
Netflowv5Writer::
writePacket(){

	if (availableRecords > 0){
		int last = availableRecords -1;
		// set header time to time of last record in packet
		header_.unixSecs = ((long long)records_[last].last + bootTime)/1000;
		header_.unixNSecs = (((long long)records_[last].last + bootTime) % 1000) * 1000000;
		// set sysUptime with reference to bootTime
		header_.sysUptime = records_[last].last;
		header_.count = availableRecords;
		putNextHeader(header_);
		for (int i=0; i<availableRecords;i++){
			putNextRecord(records_[i]);
		}
		// increase flow sequence
		header_.flowSequence += availableRecords;
	}
}

/**
 * Read init record from inpipe.
 */
void
Netflowv5Writer::
readInitRecord(){
	// use default settings if no init record
	readFlowRecord();
	if (flow_.special == 0){
		std::cout << name_ << ": using default header settings" << std::endl;
		header_.version = 5;
		header_.flowSequence = 0;
		header_.engineId = 0;
		header_.engineType = 0;
		bootTime = flow_.last - 60*60*1000; // 60 minutes before end of first flow
		return;
	}
	// Read the first header from inpipe
	if (read(inPipe_, &header_, HEADER_LENGTH) <= 0) {
		std::cout << name_ << ": " << "error reading bulk data" << std::endl;
		stop_ = true;
		return;
	}
	std::cout << name_ << ": " << "Init record read... " << std::endl;
	bootTime = (long long)header_.unixSecs * 1000 - (long long)header_.sysUptime;
	// Read next record to process
	readFlowRecord();
}

/**
 * Handles the main loop which passes data from the inPipe_ to the outPipe_.
 * Stops when stop_ is true
 */
void
Netflowv5Writer::
run(){
	std::cout << name_ << ": " << "Starting the main processing loop" << std::endl;
	stop_ = false;

	if (inPipeName_) {
		inPipe_ = open(inPipeName_, O_RDONLY);
		std::cout << name_ << ": " << "inPipe opened" << std::endl;
	}
	if (outPipeName_) {
		outPipe_ = open(outPipeName_, O_WRONLY);
		std::cout << name_ << ": " << "outPipe opened" << std::endl;
	}

	// For the timing
	std::time(&start_time);

	// open the first outfile
	int fileNr = 1;
	std::string fileName = (std::string)outFile_;
	std::stringstream out;
	out << fileNr++;
	fileName += out.str();
	fileName += ".dat.bz2";
	std::cout << name_ << ": " << fileName << std::endl;
	output = new CompressedFileOutput(fileName);

	// First step
	readInitRecord();
	availableRecords = 0;

	// Enter mainloop for processing records
	while (!stop_) {
		if (flow_.special == 1){
			std::cout << name_ << ": " << "End of file record detected..." << std::endl;
			std::string fileName = (std::string)outFile_;
			std::stringstream out;
			out << fileNr++;
			fileName += out.str();
			fileName += ".dat.bz2";
			std::cout << name_ << ": " << fileName << std::endl;
			writePacket();
			delete output;
			output = new CompressedFileOutput(fileName);
			availableRecords = 0;
			readInitRecord();
			continue;
		}
		process();
		flow2record(records_[availableRecords]);
		//print(flow_);
		availableRecords++;
		counter_++;
		// check if packet has to be written
		if (availableRecords == MAX_RECORDS){
			writePacket();
			availableRecords = 0;
		}

#ifdef DEBUG_FF
		std::cout << name_ << ": " << "Counter: " << counter_ << std::endl;
#endif

		readFlowRecord();
	}
	// write remaining records to file
	writePacket();
	delete output;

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
 * Main function. Creates the NW and handles filenames passed by the console.
 *
 * Use:		./NetflowWriter inPipe outFilePrefix
 */
int main(int argc, char *argv[]) {
	Netflowv5Writer* writer;
	writer = new Netflowv5Writer(argv[1], argv[2]);
	writer->run();
	delete writer;
	return 0;
}
