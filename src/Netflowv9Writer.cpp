#include "Netflowv9Writer.h"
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
Netflowv9Writer::
Netflowv9Writer(char* _in, char* _out):FlowForwarder(_in, 0), outFile_(_out) {
	name_ = "NW";
}

/**
 * Writes standard template to buffer
 */
void
Netflowv9Writer::
writeStandardTemplate(){
	stdTmpltBuffer.setPosition(0);
	stdTmpltBuffer.setLimit(0);
	buffer.resizeIfTooSmall(stdTemplate.length);
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.flowsetId);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.length);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.templateId);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.fieldCount);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field1Type);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field1Length);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field2Type);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field2Length);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field3Type);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field3Length);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field4Type);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field4Length);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field5Type);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field5Length);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field6Type);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field6Length);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field7Type);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field7Length);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field8Type);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field8Length);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field9Type);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field9Length);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field10Type);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.field10Length);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
}

/**
 * Stores the bypassed header in v9 format in the buffer.
 * \param buffer 						destination buffer
 * \param header 						NetflowHeader instance
 * \param numberOfDataRecords 			the number of flow records within this header
 * \exception MemAllocException 		If buffer memory could not be allocated
 * \exception IllegalArgumentException 	If buffer could not be resized
 */
void Netflowv9Writer::writeHeader(Buffer& buffer, Netflowv9Header& header) throw (IllegalArgumentException,
		MemAllocException) {

	// Size of the netflow v9 header
	buffer.resizeIfTooSmall(HEADER_LENGTH);
	*((uint16_t*)buffer.getWritePointer()) = htons(0x0009);
	buffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)buffer.getWritePointer()) = htons(header.count);
	buffer.incrementLimit(sizeof(uint16_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(header.sysUptime);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(header.unixSecs);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(header.packageSequence);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(header.sourceId);
	buffer.incrementLimit(sizeof(uint32_t));
}

/**
 * Stores the bypassed record in v9 format in the buffer.
 * \param buffer 						destination buffer
 * \param record 						NetflowRecord instance
 * \param header 						the Netflow header associated with this record
 * \exception MemAllocException 		If buffer memory could not be allocated
 * \exception IllegalArgumentException 	If buffer could not be resized
 */
void Netflowv9Writer::writeRecord(Buffer& buffer,
		Netflowv9Record& record) throw(IllegalArgumentException,
		MemAllocException) {

	// Size of netflow v9 record
	buffer.resizeIfTooSmall(RECORD_LENGTH);
	*((uint32_t*)buffer.getWritePointer()) = htonl(record.addr);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(record.dstAddr);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint16_t*)buffer.getWritePointer()) = htons(record.port);
	buffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)buffer.getWritePointer()) = htons(record.dstPort);
	buffer.incrementLimit(sizeof(uint16_t));
	*((uint8_t*)buffer.getWritePointer()) = record.prot;
	buffer.incrementLimit(1);
	*((uint32_t*)buffer.getWritePointer()) = htonl(record.dPkts);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(record.dOctets);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(record.first);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(record.last);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint8_t*)buffer.getWritePointer()) = record.tcpFlags;
	buffer.incrementLimit(1);
}


/**
 * Writes header to outfile.
 */
void
Netflowv9Writer::
putNextHeader(Netflowv9Header &header){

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
 * Writes data flowset to outfile.
 */
void
Netflowv9Writer::
putNextFlowSet(Netflowv9Record* records_){
	// set buffer read position to zero
	buffer.setPosition(0);
	// set buffer write position to zero
	buffer.setLimit(0);
	// Size of the netflow v9 header
	buffer.resizeIfTooSmall(FLOWSET_LENGTH);
	*((uint16_t*)buffer.getWritePointer()) = htons(stdTemplate.templateId);
	buffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)buffer.getWritePointer()) = htons(RECORD_LENGTH * availableRecords + 4);
	buffer.incrementLimit(sizeof(uint16_t));
	for (int i=0; i<availableRecords;i++){
		writeRecord(buffer, records_[i]);
	}
	output->write(buffer, (size_t) RECORD_LENGTH * availableRecords + 4);
}

/**
 * Writes export packet (header+flowset) to outfile.
 */
void
Netflowv9Writer::
writePacket(){

	if (availableRecords > 0){
		int last = availableRecords -1;
		// set header time to time of last record in packet
		header_.unixSecs = ((long long)records_[last].last + bootTime)/1000;
		// set sysUptime with reference to bootTime
		header_.sysUptime = records_[last].last;
		header_.count = availableRecords;
		if (dataFsCount == 0){header_.count++;}
		putNextHeader(header_);
		if (dataFsCount == 0){
			// write standard template in first packet of each file
			output->write(stdTmpltBuffer, (size_t) stdTemplate.length);
		}
		// insert data flowset
		putNextFlowSet(records_);
		// increase package sequence
		header_.packageSequence++;
		dataFsCount++;
	}
}

/**
 * Reads init record from inpipe.
 */
void
Netflowv9Writer::
readInitRecord(){
	// use default settings if no init record
	readFlowRecord();
	if (flow_.special == 0){
		std::cout << name_ << ": using default header settings" << std::endl;
		header_.version = 9;
		header_.packageSequence = 0;
		header_.sourceId = 0;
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
 * Converts between internal flow format and Netflowv5 format.
 */
inline void
Netflowv9Writer::
flow2record(Netflowv9Record &record) {

	record.addr = flow_.addr;
	record.dstAddr = flow_.dstAddr;
	record.dPkts = flow_.dPkts;
	record.dOctets = flow_.dOctets;
	// sysuptime at start of flow in ms
	record.first = flow_.first - bootTime;
	// sysuptime at end of flow in ms
	record.last = flow_.last - bootTime;
	record.port = flow_.port;
	record.dstPort = flow_.dstPort;
	record.prot = flow_.prot;
	record.tcpFlags = flow_.tcpFlags;
}

/**
 * Handles the main loop which passes data from the inPipe_ to the outPipe_.
 * Stops when stop_ is true.
 */
void
Netflowv9Writer::
run(){
	std::cout << name_ << ": " << "Starting the main processing loop" << std::endl;
	stop_ = false;
	std::time_t start_time, end_time;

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

	// write Standard Template into buffer
	writeStandardTemplate();

	// First step
	readInitRecord();
	dataFsCount = 0;
	availableRecords = 0;

	while (!stop_){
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
			dataFsCount = 0;
			availableRecords = 0;
			readInitRecord();
			continue;
		}
		process();
		flow2record(records_[availableRecords]);
		counter_++;
		availableRecords++;
		// check if packet has to be written
		if (availableRecords == MAX_RECORDS){
			writePacket();
			availableRecords = 0;
		}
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
	Netflowv9Writer* writer;
	writer = new Netflowv9Writer(argv[1], argv[2]);
	writer->run();
	delete writer;
	return 0;
}
