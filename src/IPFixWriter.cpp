#include "IPFixWriter.h"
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
 * Class constructor: Initializes the IPFixWriter. Passes _in to the underlying FF.
 * \param _in	filename of input named pipe
 * \param _out 	outfile prefix
 */
IPFixWriter::
IPFixWriter(char* _in, char* _out):FlowForwarder(_in, 0), outFile_(_out) {
	name_ = "IW";
	socketOutput = false;
	pipeForwarding = false;
}

/**
 * Class constructor: Initializes the IPFixWriter.
 * \param _in 	input socket address.
 * \param _out 	outfile prefix.
 */
IPFixWriter::
IPFixWriter(struct sockaddr_in _in, char* _out):FlowForwarder(0, 0), outFile_(_out) {
	name_ = "IW";
	socketOutput = false;
	pipeForwarding = true;
	receiveAddr = _in;
}

/**
 * Class constructor: Initializes the IPFixWriter. Passes _in to the underlying FF.
 * \param _in 	filename of input named pipe.
 * \param _out 	output socket address.
 */
IPFixWriter::
IPFixWriter(char* _in, struct sockaddr_in _out):FlowForwarder(_in, 0) {
	name_ = "IW";
	socketOutput = true;
	pipeForwarding = false;
	sendAddr = _out;
}

/**
 * Class constructor: Initializes the IPFixWriter.
 * \param _in 	input socket address.
 * \param _out 	output socket address.
 */
IPFixWriter::
IPFixWriter(struct sockaddr_in _in, struct sockaddr_in _out):FlowForwarder(0, 0) {
	name_ = "IW";
	socketOutput = true;
	pipeForwarding = true;
	receiveAddr = _in;
	sendAddr = _out;
}


/**
 * Writes standard template to buffer.
 */
void
IPFixWriter::
writeStandardTemplate(){
	stdTmpltBuffer.setPosition(0);
	stdTmpltBuffer.setLimit(0);

	buffer.resizeIfTooSmall(stdTemplate.length);
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.type);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.length);
	stdTmpltBuffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)stdTmpltBuffer.getWritePointer()) = htons(stdTemplate.templateID);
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
 * Stores the bypassed header in ipfix format in the buffer.
 * \param buffer 						destination buffer
 * \param header 						IPFixHeader instance
 * \exception MemAllocException 		If buffer memory could not be allocated
 * \exception IllegalArgumentException 	If buffer could not be resized
 */
void IPFixWriter::writeHeader(Buffer& buffer, IPFixHeader& header) throw (IllegalArgumentException,
		MemAllocException) {

	// Size of the netflow ipfix header
	buffer.resizeIfTooSmall(HEADER_LENGTH);
	*((uint16_t*)buffer.getWritePointer()) = htons(0x000A);
	buffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)buffer.getWritePointer()) = htons(header.length);
	buffer.incrementLimit(sizeof(uint16_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(header.exportTime);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(header.sequenceNumber);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint32_t*)buffer.getWritePointer()) = htonl(header.observationDomainID);
	buffer.incrementLimit(sizeof(uint32_t));
}

/**
 * Stores the bypassed record in IPFix format in the buffer.
 * \param buffer 						destination buffer
 * \param record 						IPFixRecord instance
 * \exception MemAllocException 		If buffer memory could not be allocated
 * \exception IllegalArgumentException 	If buffer could not be resized
 */
void IPFixWriter::writeRecord(Buffer& buffer,
		IPFixRecord& record) throw(IllegalArgumentException,
		MemAllocException) {

	// Size of ipfix record
	buffer.resizeIfTooSmall(RECORD_LENGTH);
	// *((uint64_t*)buffer.getWritePointer()) = (((uint64_t)htonl(record.addr)) << 32) + htonl((record.addr) >> 32);
	*((uint32_t*)buffer.getWritePointer()) = htonl(record.addr);
	buffer.incrementLimit(sizeof(uint32_t));
	// *((uint64_t*)buffer.getWritePointer()) = (((uint64_t)htonl(record.dstAddr)) << 32) + htonl((record.dstAddr) >> 32);
	*((uint32_t*)buffer.getWritePointer()) = htonl(record.dstAddr);
	buffer.incrementLimit(sizeof(uint32_t));
	*((uint16_t*)buffer.getWritePointer()) = htons(record.port);
	buffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)buffer.getWritePointer()) = htons(record.dstPort);
	buffer.incrementLimit(sizeof(uint16_t));
	*((uint8_t*)buffer.getWritePointer()) = record.prot;
	buffer.incrementLimit(1);
	*((uint64_t*)buffer.getWritePointer()) = (((uint64_t)htonl(record.dPkts)) << 32) + htonl((record.dPkts) >> 32);
	buffer.incrementLimit(sizeof(uint64_t));
	*((uint64_t*)buffer.getWritePointer()) = (((uint64_t)htonl(record.dOctets)) << 32) + htonl((record.dOctets) >> 32);
	buffer.incrementLimit(sizeof(uint64_t));
	*((uint64_t*)buffer.getWritePointer()) = (((uint64_t)htonl(record.start)) << 32) + htonl((record.start) >> 32);
	buffer.incrementLimit(sizeof(uint64_t));
	*((uint64_t*)buffer.getWritePointer()) = (((uint64_t)htonl(record.end)) << 32) + htonl((record.end) >> 32);
	buffer.incrementLimit(sizeof(uint64_t));
	*((uint8_t*)buffer.getWritePointer()) = record.tcpFlags;
	buffer.incrementLimit(1);
}


/**
 * Writes header to outfile.
 */
void
IPFixWriter::
putNextHeader(IPFixHeader &header){

	// set buffer position to zero
	buffer.setPosition(0);
	// set buffer position to zero
	buffer.setLimit(0);
	// increment buffer position by HEADER_LENGTH
	writeHeader(buffer, header);
	// increment buffer position by HEADER_LENGTH
	if (socketOutput) {
		sendData((size_t) HEADER_LENGTH);
	} else {
		output->write(buffer, (size_t) HEADER_LENGTH);
	}
}

/**
 * Writes data flowset to outfile.
 * \param records_ 	an array containing the records to be written out
 */
void
IPFixWriter::
putNextFlowSet(IPFixRecord* records_){
	// set buffer read position to zero
	buffer.setPosition(0);
	// set buffer write position to zero
	buffer.setLimit(0);
	// Size of the ipfix header
	buffer.resizeIfTooSmall(RECORD_LENGTH * availableRecords + SET_HEADER_LENGTH);
	*((uint16_t*)buffer.getWritePointer()) = htons(stdTemplate.templateID);
	buffer.incrementLimit(sizeof(uint16_t));
	*((uint16_t*)buffer.getWritePointer()) = htons(RECORD_LENGTH * availableRecords + SET_HEADER_LENGTH);
	buffer.incrementLimit(sizeof(uint16_t));
	for (int i=0; i<availableRecords;i++){
		writeRecord(buffer, records_[i]);
	}
	if (socketOutput) {
		sendData((size_t) RECORD_LENGTH * availableRecords + 4);
	} else {
		output->write(buffer, (size_t) RECORD_LENGTH * availableRecords + 4);
	}
}

/**
 * Writes export packet (header+flowset) to outfile.
 */
void
IPFixWriter::
writePacket(){

	if (availableRecords > 0){
		int last = availableRecords -1;
		// set header time to time of last record in packet
		header_.exportTime = (long long)records_[last].end/1000;
		if (dataFsCount == 0){
			// template will be sent along with the data
			header_.length = HEADER_LENGTH + stdTemplate.length + availableRecords*RECORD_LENGTH + SET_HEADER_LENGTH;
			putNextHeader(header_);
			// write standard template in first packet of each file
			if (socketOutput) {
				int sent_size = send(sendSocket, stdTmpltBuffer.getPointer(), stdTemplate.length, 0);
				if (sent_size < 0 || sent_size != stdTemplate.length) {
					std::cout << name_ << ": " << "error sending record" << std::endl;
					stop_ = true;
					return;
				}
			} else {
				output->write(stdTmpltBuffer, (size_t) stdTemplate.length);
			}
		} else {
			header_.length = HEADER_LENGTH + availableRecords*RECORD_LENGTH + SET_HEADER_LENGTH;
			putNextHeader(header_);
		}
		// insert data flowset
		putNextFlowSet(records_);
		dataFsCount++;
		//std::cout << dataFsCount << std::endl;
	}
}

/**
 * Reads init record from inpipe.
 */
void
IPFixWriter::
readInitRecord(){
	// use default settings if no init record
	if (pipeForwarding) {
		receiveFlowRecord();
	} else {
		readFlowRecord();
	}
	if (flow_.special == 0){
		std::cout << name_ << ": using default header settings" << std::endl;
		header_.version = 10;
		header_.observationDomainID = 0;
		return;
	}
	// Read the first header from inpipe or from the socket
	if (pipeForwarding) {
		int ret = recv(receiveSocket, &header_, HEADER_LENGTH, 0);
		if (ret < 0) {
			std::cout << name_ << ": " << "error receiving flow" << std::endl;
			stop_ = true;
			return;
		} else if (ret == 0) {
			// connection has been closed from sender side
			std::cout << name_ << ": " << "closed connection detected" << std::endl;
			stop_ = true;
			return;
		}
	} else {
		if (read(inPipe_, &header_, HEADER_LENGTH) <= 0) {
			std::cout << name_ << ": " << "error reading bulk data" << std::endl;
			stop_ = true;
			return;
		}
	}
	std::cout << name_ << ": " << "Init record read... " << std::endl;
	// Read next record to process
	if (pipeForwarding) {
		receiveFlowRecord();
	} else {
		readFlowRecord();
	}
}


/**
 * Receives the next header & records from the socket and stores it in the internal buffer.
 */
inline void
IPFixWriter::
receiveFlowRecord() {

	// Receive flow record
	int ret = recv(receiveSocket, &flow_, recordSize_, 0);
	if (ret < 0) {
		std::cout << name_ << ": " << "error receiving flow" << std::endl;
		stop_ = true;
	} else if (ret == 0) {
		// connection has been closed from sender side
		std::cout << name_ << ": " << "closed connection detected" << std::endl;
		stop_ = true;
	}
}


/**
 * \brief Sends a certain number of bytes from the TCP connection.
 * \param length Number of bytes to be sent out.
 * \return void
 */
inline void
IPFixWriter::
sendData(size_t length) {

	// Send the flow record
	int sent_size = send(sendSocket, buffer.getPointer(), length, 0);
	if (sent_size < 0 || sent_size != length) {
		std::cout << name_ << ": " << "error sending record" << std::endl;
		stop_ = true;
		return;
	}
}


/**
 * Converts between internal flow format and IPFix format.
 * \param record 	the IPFixRecord whose properties are set according to the FlowRecord
 */
inline void
IPFixWriter::
flow2record(IPFixRecord &record) {

	record.addr = flow_.addr;
	record.dstAddr = flow_.dstAddr;
	record.dPkts = flow_.dPkts;
	record.dOctets = flow_.dOctets;
	record.start = flow_.first;
	record.end = flow_.last;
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
IPFixWriter::
run(){
	if (socketOutput) {
		if (pipeForwarding) {
			std::cout << name_ << ": " << "Starting the main processing loop; socket input, socket output" << std::endl;
		} else {
			std::cout << name_ << ": " << "Starting the main processing loop; pipe input, socket output" << std::endl;
		}
	} else {
		if (pipeForwarding) {
			std::cout << name_ << ": " << "Starting the main processing loop; socket input, file output" << std::endl;
		} else {
			std::cout << name_ << ": " << "Starting the main processing loop; pipe input, file output" << std::endl;
		}
	}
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
	if (socketOutput) {
		// Create a socket to send messages to
		sendSocket = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
		if (sendSocket < 0) {
			std::cout << name_ << ": " << "could not create server socket" << std::endl;
			stop_ = true;
		}
		// Connect to this socket
		addrLen = sizeof(struct sockaddr_in);
		int ret = connect(sendSocket, (struct sockaddr *)&sendAddr, addrLen);
		if (ret < 0) {
			std::cout << name_ << ": " << "could not connect to output socket" << std::endl;
			stop_ = true;
		} else {
			std::cout << name_ << ": " << "output socket opened" << std::endl;
		}
	}
	if (pipeForwarding) {
		// Create a socket which waits for a connection request
		receiveSocket = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
		int ret = bind(receiveSocket, (struct sockaddr *) &receiveAddr, sizeof(struct sockaddr));
		if (ret < 0) {
			std::cout << name_ << ": " << "could not bind in-socket to port" << std::endl;
			stop_ = true;
		}
		// Listen for an incoming connection
		listen(receiveSocket, BACKLOG);
		// accept it
		addrLen = sizeof(struct sockaddr_in);
		receiveSocket = accept(receiveSocket, (struct sockaddr *)&receiveAddr, &addrLen);
		std::cout << name_ << ": " << "in socket opened" << std::endl;
	}

	// For the timing
	std::time(&start_time);

	std::string fileName;
	int fileNr = 1;
	if (!socketOutput) {
		// open the first outfile
		fileName = (std::string)outFile_;
		std::stringstream out;
		out << fileNr++;
		fileName += out.str();
		fileName += ".dat.bz2";
		std::cout << name_ << ": " << fileName << std::endl;
		output = new CompressedFileOutput(fileName);
	}

	// write Standard Template into buffer
	writeStandardTemplate();

	// First step
	readInitRecord();
	dataFsCount = 0;
	availableRecords = 0;
	header_.sequenceNumber = 0;

	while (!stop_){
		if (flow_.special == 1){
			std::cout << name_ << ": " << "End of file record detected..." << std::endl;
			if (!socketOutput) {
				std::string fileName = (std::string)outFile_;
				std::stringstream out;
				out << fileNr++;
				fileName += out.str();
				fileName += ".dat.bz2";
				std::cout << name_ << ": " << fileName << std::endl;
			}
			writePacket();
			if (!socketOutput) {
				delete output;
				output = new CompressedFileOutput(fileName);
				dataFsCount = 0;
				availableRecords = 0;
				readInitRecord();
			}
			continue;
		}
		process();
		flow2record(records_[availableRecords]);
		counter_++;
		std::cout << "flow received..." << std::endl;
		//print(flow_);
		availableRecords++;
		// check if packet has to be written
		if (availableRecords == MAX_RECORDS){
			writePacket();
			std::cout << "writing Netflow v5 UDP packet..." << std::endl;
			header_.sequenceNumber = header_.sequenceNumber + availableRecords;
			availableRecords = 0;
		}
		if (pipeForwarding) {
			receiveFlowRecord();
		} else {
			readFlowRecord();
		}
	}

	// write remaining records to file
	writePacket();
	if (!socketOutput) {
		delete output;
	}

	if (inPipeName_) {
		int ret = close(inPipe_);
		std::cout << name_ << ": " << "inPipe closed: " << ret << std::endl;
	}
	if (outPipeName_) {
		int ret = close(outPipe_);
		std::cout << name_ << ": " << "outPipe closed: " << ret << std::endl;
	}
	if (pipeForwarding) {
		int ret = close(receiveSocket);
		std::cout << name_ << ": " << "receive socket closed: " << ret << std::endl;
	}
	if (socketOutput) {
		int ret = close(sendSocket);
		std::cout << name_ << ": " << "send socket closed: " << ret << std::endl;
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
 * Creates the appropriate IW and handles parameters passed by the console.
 *
 * Use: ./NetflowWriter {in-Pipe|-in_socket port} {out-Filename|-out_socket address port}
 */
int main(int argc, char *argv[]) {

	if (!strcmp(argv[1], "-h")) {

		// Print help
		std::cout << "\nUsage: " << std::endl;
		std::cout << "\t - Read FlowRecords: IPFixWriter {in-Pipe|-in_socket port} {out-Filename|-out_socket address port}\n" << std::endl;

	} else {

		IPFixWriter* writer;
		struct sockaddr_in inAddr;
		struct sockaddr_in outAddr;
		bool pipeForwarding = false;
		bool outSocket = false;

		// Check if the flow records need to be read from a socket
		if (!strcmp(argv[1], "-in_socket")) {
			pipeForwarding = true;
			// Prepare receiving address
			int inPort = atoi(argv[2]);
			inAddr.sin_family = AF_INET;
			inAddr.sin_addr.s_addr = inet_addr("0.0.0.0");
			inAddr.sin_port = htons(inPort);
		}
		// Check if the flow records need to be outputted to a socket
		if (!strcmp(argv[argc-3], "-out_socket")) {
			outSocket = true;
			// Prepare the receiver address
			int outPort = atoi(argv[argc-1]);
			outAddr.sin_family = AF_INET;
			outAddr.sin_addr.s_addr = inet_addr(argv[argc-2]);
			outAddr.sin_port = htons(outPort);
		}

		if (pipeForwarding) {
			if (outSocket) {
				// start the writer using two socket addresses
				writer = new IPFixWriter(inAddr, outAddr);
			} else {
				// start the writer a socket to read the flow records and an outfile name
				writer = new IPFixWriter(inAddr, argv[2]);
			}
		} else {
			if (outSocket) {
				// start the writer using an input pipe and an output socket
				writer = new IPFixWriter(argv[1], outAddr);
			} else {
				// start the writer using an input pipe and an outfile name
				writer = new IPFixWriter(argv[1], argv[2]);
			}
		}
		writer->run();
		delete writer;
		return 0;

	}
}
