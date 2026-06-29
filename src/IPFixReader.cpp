#include "IPFixReader.h"
#include <string>
#include <vector>
#include <iostream>
#include <fstream>
#include <fcntl.h>
#include <ctime>

using namespace flame;

/**
 * Class constructor. Initializes the IPFixReader. Passes _out to the underlying FF.
 * \param _inList Filename(s) of input file(s) (.dat or .bz2).
 * \param _out Name of output named pipe.
 * \param _openIMP Specifies whether the reader is connected to the OpenIMP tool.
 */
IPFixReader::
IPFixReader(std::vector<char*> _inList, char* _out, bool _openIMP):FlowForwarder(0, _out), inFileList_(_inList), counterT_(0){
	name_ = "IR";
	keySize_ = 2;
	hashedTable_ = new HashedTable(200, "Hashed Table for Templates");
	recordsHashedTable_ = new HashedTable(200, "Hashed Table for Records");
	tmplt = new IPFixTemplate();
	socketInput = false;
	pipeForwarding = false;
	openIMP = _openIMP;
}

/**
 * Class constructor. Initializes the IPFixReader.
 * \param _inList Filename(s) of input file(s) (.dat or .bz2).
 * \param _out Output socket address.
 * \param _openIMP Specifies whether the reader is connected to the OpenIMP tool.
 */
IPFixReader::
IPFixReader(std::vector<char*> _inList, struct sockaddr_in _out, bool _openIMP):FlowForwarder(0, 0), inFileList_(_inList), counterT_(0){
	name_ = "IR";
	keySize_ = 2;
	hashedTable_ = new HashedTable(200, "Hashed Table for Templates");
	recordsHashedTable_ = new HashedTable(200, "Hashed Table for Records");
	tmplt = new IPFixTemplate();
 	sendAddr = _out;
 	socketInput = false;
	pipeForwarding = true;
	openIMP = _openIMP;
}

/**
 * Class constructor. Initializes the IPFixReader. Passes _out to the underlying FF.
 * \param _in Input socket address.
 * \param _out Name of output named pipe.
 * \param _openIMP Specifies whether the reader is connected to the OpenIMP tool.
 */
IPFixReader::
IPFixReader(struct sockaddr_in _in, char* _out, bool _openIMP):FlowForwarder(0, _out), counterT_(0){
	name_ = "IR";
	keySize_ = 2;
	hashedTable_ = new HashedTable(200, "Hashed Table for Templates");
	recordsHashedTable_ = new HashedTable(200, "Hashed Table for Records");
	tmplt = new IPFixTemplate();
	receiveAddr = _in;
	socketInput = true;
	pipeForwarding = false;
	openIMP = _openIMP;
}

/**
* Class constructor. Initializes the IPFixReader.
* \param _in Input socket address.
* \param _out Output socket address.
* \param _openIMP Specifies whether the reader is connected to the OpenIMP tool.
*/
IPFixReader::
IPFixReader(struct sockaddr_in _in, struct sockaddr_in _out, bool _openIMP):FlowForwarder(0, 0), counterT_(0){
	name_ = "IR";
	keySize_ = 2;
	hashedTable_ = new HashedTable(200, "Hashed Table for Templates");
	recordsHashedTable_ = new HashedTable(200, "Hashed Table for Records");
	tmplt = new IPFixTemplate();
	receiveAddr = _in;
 	sendAddr = _out;
	socketInput = true;
	pipeForwarding = true;
	openIMP = _openIMP;
}

/**
* Class destructor. Deletes the hash table.
*/
IPFixReader::
~IPFixReader() {
	// Destructor
	delete hashedTable_;
}


/**
 * Reads a IPFix header and stores it in header.
 * \param buffer 						source buffer at position before the IPFix version field
 * \param header 						pre-allocated IPFix header instance
 * \exception InvalidDataException 		If data in buffer is not IPFix
 * \exception IllegalArgumentException 	If length of the source data in buffer is not sufficient
 */
void IPFixReader::
readHeader(Buffer& buffer, IPFixHeader& header) throw (InvalidDataException, IllegalArgumentException) {

	header.length = read_uint16(buffer.getPointer() + 0);
	header.exportTime = read_uint32(buffer.getPointer() + 2);
	header.sequenceNumber = read_uint32(buffer.getPointer() + 6);
	header.observationDomainID = read_uint32(buffer.getPointer() + 10);

	if (header.version != 10) {
		throw InvalidDataException("Error reading IPFix header! Version field is not 10!");
	}
	buffer.incrementPosition(HEADER_LENGTH-2);
}

/**
 * Reads a IPFix SetHeader and stores it in setHeader.
 * \param buffer 						source buffer at position before the IPFix setID field
 * \param header 						pre-allocated IPFix setHeader instance
 * \exception InvalidDataException 		If data in buffer is not IPFix
 * \exception IllegalArgumentException	If length of the source data in buffer is not sufficient
 */
void IPFixReader::
readSetHeader(Buffer& buffer, IPFixSetHeader& setHeader) throw (InvalidDataException, IllegalArgumentException) {

	setHeader.setID = read_uint16(buffer.getPointer());
	setHeader.length = read_uint16(buffer.getPointer() + 2);
	// std::cout << "set header id: " << setHeader.setID << " length: " << setHeader.length << std::endl;
	if ((setHeader.setID != 2) and (setHeader.setID != 3) and (setHeader.setID < 256)) {
		throw InvalidDataException("Error reading IPFix set header! set ID field is not 2,3 or greater 256!");
	}
	buffer.incrementPosition(SET_HEADER_LENGTH);
}


/**
 * Processes a data template flowset.
 */
void
IPFixReader::
processTemplateSet(){
	// std::cout << " -> Template Set" << std::endl;

	tmplt = new IPFixTemplate();
	tmplt->type = 2;
	// read rest of the template into buffer
	if (socketInput) {
		receiveData((size_t) setHeader_.length - SET_HEADER_LENGTH);
	} else {
		input->read(buffer, (size_t) setHeader_.length - SET_HEADER_LENGTH);
	}
	tmplt->templateID = read_uint16(buffer.getPointer());
	tmplt->fieldCount = read_uint16(buffer.getPointer()+2);
	// no scope fields for template sets
	tmplt->scopeFieldCount = 0;
	buffer.incrementPosition(4);
	std::cout << "data template with id: " << tmplt->templateID << " processed (field count: " << tmplt->fieldCount << ")"<< std::endl;

	int offset = 0;
	// create the array with the types and offsets
	tmplt->fieldTypes = new uint16_t[tmplt->fieldCount];
	tmplt->fieldOffsets = new uint16_t[tmplt->fieldCount];
	tmplt->fieldSize = new uint16_t[tmplt->fieldCount];
	for (int i = 0; i < tmplt->fieldCount; i++){
		while (read_uint16(buffer.getPointer()) == 0) {
			buffer.incrementPosition(4);
		}
		tmplt->fieldTypes[i] = read_uint16(buffer.getPointer());
		//std::cout << "field type: " << tmplt->fieldTypes[i] << std::endl;
		tmplt->fieldOffsets[i] = offset;
		//std::cout << "offset: " << tmplt->fieldOffsets[i] << std::endl;
		tmplt->fieldSize[i] = read_uint16(buffer.getPointer()+2);
		//std::cout << "size: " << tmplt->fieldSize[i] << std::endl;
		offset = offset + tmplt->fieldSize[i];
		buffer.incrementPosition(4);
	}
	tmplt->length = offset;
	tmplt->observationDomainID = header_.observationDomainID;

	int found;
	found = hashedTable_->search((char *)&(tmplt->templateID), keySize_);
	if (found){
		// if the template already exists, it is removed and then replaced by the newer one
		hashedTable_->remove((char *)&(tmplt->templateID), keySize_);
	}
	hashedTable_->insert(tmplt, (char *)&(tmplt->templateID), keySize_);
	counterT_++;
	tmplt = NULL;

	return;
}

/**
 * \brief Processes a data template flowset.
 */
void
IPFixReader::
processOptionsTemplateSet(){
	// std::cout << " -> Options Template Flowset" << std::endl;

	tmplt = new IPFixTemplate();
	tmplt->type = 3;
	// read rest of the template into buffer
	if (socketInput) {
		receiveData((size_t) setHeader_.length - SET_HEADER_LENGTH);
	} else {
		input->read(buffer, (size_t) setHeader_.length - SET_HEADER_LENGTH);
	}
	tmplt->templateID = read_uint16(buffer.getPointer());
	// std::cout << "template ID: " << tmplt->templateID << std::endl;
	tmplt->fieldCount = read_uint16(buffer.getPointer()+2);
	// no scope fields for template sets
	tmplt->scopeFieldCount = read_uint16(buffer.getPointer()+4);
	buffer.incrementPosition(6);

	tmplt->length = 0;
	tmplt->observationDomainID = header_.observationDomainID;

	int found;
	found = hashedTable_->search((char *)&(tmplt->templateID), keySize_);
	if (found){
		// if the template already exists, it is removed and then replaced by the newer one
		hashedTable_->remove((char *)&(tmplt->templateID), keySize_);
	}
	hashedTable_->insert(tmplt, (char *)&(tmplt->templateID), keySize_);
	counterT_++;
	tmplt = NULL;

	return;
}

/**
 * Processes a data flowset.
 */
void
IPFixReader::
processDataSet(){
	// The indexes of the information to store in a FlowRecord,
	//  order: addr, dstAddr, port, dstPort, prot, first, lastl, tcpflags, dPkts, dOctets
	int informationIndices[]={8,12,7,11,4,154,155,6,1,2};

	tmplt = new IPFixTemplate();
	tmplt->observationDomainID = header_.observationDomainID;
	tmplt->templateID = setHeader_.setID;
	// read all data to the buffer
	if (socketInput) {
		receiveData((size_t) setHeader_.length - SET_HEADER_LENGTH);
	} else {
		input->read(buffer, (size_t) setHeader_.length - SET_HEADER_LENGTH);
	}

	int found;
	found = hashedTable_->search((char *)&(tmplt->templateID), keySize_);
	if (found){
		IPFixTemplate* entry = (IPFixTemplate*)hashedTable_->getLastElement();
		if (entry->type == 2) {
			// find the right offsets
			int offsets[10];
			int sizes[10];
			for (int i = 0; i < 10; i++) {
				offsets[i] = 0;
				sizes[i] = 0;
			}
			for (int j = 0; j < 10; j++) {
				for (int i = 0; i < entry->fieldCount; i++) {
					if (entry->fieldTypes[i] == informationIndices[j]) {
						offsets[j] = entry->fieldOffsets[i];
						sizes[j] = entry->fieldSize[i];
					}
				}
			}
			// find flowEndMicroseconds field and the flowID
			int flowEndSize = 0;
			int flowEndOffset = 0;
			int flowIDSize = 0;
			int flowIDOffset = 0;
			for (int i = 0; i < entry->fieldCount; i++) {
				if (entry->fieldTypes[i] == 155) {
					flowEndSize  = entry->fieldSize[i];
					flowEndOffset = entry->fieldOffsets[i];
				}
				if (entry->fieldTypes[i] == 148) {
					flowIDSize = entry->fieldSize[i];
					flowIDOffset = entry->fieldOffsets[i];
				}
			}
			if (openIMP) {
				// process data records
				long long start,end,dur;
				while (buffer.getAvailable() > 0){
					// Read flowID and flowEnd if possible
					uint32_t flowID = 0;
					uint64_t flowEnd = 0;
					//std::cout << "flowIDSize:" << flowIDSize << " flowEndSize:" << flowEndSize << std::endl;
					if (flowIDSize > 0) {
						flowID = read_uint32(buffer.getPointer()+flowIDOffset);
					}
					if (flowEndSize > 0) {
						flowEnd = read_uint64(buffer.getPointer()+flowEndOffset, flowEndSize);
					}
					//std::cout << flowID << " " << flowEnd << " " << sizes[9] << std::endl;
					if ((sizes[9] == 0) && (flowID > 0)) {
						// information set received
						if (flowEnd > 0) {
							// End of flow: The flow with this ID needs to be written out
							int found;
							found = recordsHashedTable_->search((char *)&flowID, 4);
							if (found) {
								FlowRecord* record = (FlowRecord*)recordsHashedTable_->getLastElement();
								flow_ = *record;
								flow_.last = flowEnd/1000;
								counter_++;
								if (pipeForwarding) {
									sendFlowRecord();
								} else {
									writeFlowRecord();
								}
								std::cout << "flowID: " << flowID << " writing flow, removing from hashtable (bytes: "<< flow_.dOctets << ")" << std::endl;
								//print(flow_);
								//sleep(1);
								recordsHashedTable_->remove((char *)&flowID, 4);
							} else {
								std::cout << "Record to write out not found... " << std::endl;
							}
						} else {
							// Start of flow: Insert in hash table
							FlowRecord* record;
							record = new FlowRecord();
							record->addr = read_uint32(buffer.getPointer()+offsets[0]);
							record->dstAddr = read_uint32(buffer.getPointer()+offsets[1]);
							record->port = read_uint16(buffer.getPointer()+offsets[2]);
							record->dstPort = read_uint16(buffer.getPointer()+offsets[3]);
							record->prot = read_uint8(buffer.getPointer()+offsets[4]);
							if (sizes[5] > 0) {
								record->first = read_uint64(buffer.getPointer()+offsets[5], sizes[5])/1000;
							} else {
								record->first = 0;
							}
							if (sizes[7] > 0) {
								record->tcpFlags = read_uint8(buffer.getPointer()+offsets[7]);
							} else {
								record->tcpFlags = 0;
							}
							record->dOctets = 0;
							record->dPkts = 0;
							record->special = 0;
							record->length = 0;
							flow_ = *record;
							if (recordsHashedTable_->search((char *)&flowID, 4) == 0) {
								recordsHashedTable_->insert(record, (char *)&flowID, 4);
								std::cout << "flowID: " << flowID << " inserting flow in hashtable" << std::endl;
							} else {
								std::cout << "flowID: " << flowID << " flow ID already present" << std::endl;
							}
							//print(flow_);
						}
					} else if (flowID > 0) {
						// data set
						int found;
						found = recordsHashedTable_->search((char *)&flowID, 4);
						if (found != 0) {
							FlowRecord* record = (FlowRecord*)recordsHashedTable_->getLastElement();
							if (sizes[8] == 4) {
								record->dOctets = record->dOctets + (uint64_t)read_uint32(buffer.getPointer()+offsets[8]);
							} else if (sizes[8] <= 8){
								record->dOctets = record->dOctets + read_uint64(buffer.getPointer()+offsets[8], sizes[8]);
							} else {
								throw InvalidDataException("Length of IN_BYTES field not between 4 and 8.");
							}
							if (sizes[9] == 4) {
								record->dPkts = record->dPkts + (uint64_t)read_uint32(buffer.getPointer()+offsets[9]);
							} else if (sizes[9] <= 8){
								record->dPkts = record->dPkts + read_uint64(buffer.getPointer()+offsets[9], sizes[9]);
							} else {
								throw InvalidDataException("Length of IN_PKTS field not between 4 and 8.");
							}
							// Remove the old record and insert the updated one
							recordsHashedTable_->remove((char *)&flowID, 4);
							recordsHashedTable_->insert(record, (char *)&flowID, 4);
							std::cout << "flowID: " << flowID << " updating flow in hashtable (packets: " << record->dPkts << " bytes: " << record->dOctets << ")" << std::endl;
						} else {
							std::cout << "flowID: " << flowID << " no record in hashtable, skipping data..." << std::endl;
						}
					}
					buffer.incrementPosition(entry->length);
				}
			} else {
				// process data records
				long long start,end,dur;
				while (buffer.getAvailable() > 0){
					flow_.addr = read_uint32(buffer.getPointer()+offsets[0]);
					flow_.dstAddr = read_uint32(buffer.getPointer()+offsets[1]);
					flow_.port = read_uint16(buffer.getPointer()+offsets[2]);
					flow_.dstPort = read_uint16(buffer.getPointer()+offsets[3]);
					flow_.prot = read_uint8(buffer.getPointer()+offsets[4]);
					flow_.first = read_uint64(buffer.getPointer()+offsets[5], sizes[5]);
					flow_.last = read_uint64(buffer.getPointer()+offsets[6], sizes[6]);
					flow_.tcpFlags = read_uint8(buffer.getPointer()+offsets[7]);
					if (sizes[8] == 4){flow_.dOctets = (uint64_t)read_uint32(buffer.getPointer()+offsets[8]);}
					else if (sizes[8] <= 8){flow_.dOctets = read_uint64(buffer.getPointer()+offsets[8], sizes[8]);}
					else { throw InvalidDataException("Length of IN_BYTES field not between 4 and 8.");}
					if (sizes[9] == 4){flow_.dPkts = (uint64_t)read_uint32(buffer.getPointer()+offsets[9]);}
					else if (sizes[9] <= 8){flow_.dPkts = read_uint64(buffer.getPointer()+offsets[9], sizes[9]);}
					else { throw InvalidDataException("Length of IN_PKTS field not between 4 and 8.");}
					flow_.special = 0;
					flow_.length = 0;
					counter_++;
					if (pipeForwarding) {
						sendFlowRecord();
					} else {
						writeFlowRecord();
					}
					buffer.incrementPosition(entry->length);
					//print(flow_);
					// sleep(1);
				}
			}

		}
		else if (entry->type == 3){ // skip options record
			counterO_++;
		}
	} else {
		std::cout << "No matching template found. Ignoring data flow set." << std::endl;
		noTmpltCount++;
	}
	dataSetCount++;
}

/**
 * Inserts a record that signals the end of a file.
 */
void
IPFixReader::insertEofRecord(){
	flow_.addr = 0;
	flow_.dstAddr = 0;
	flow_.dPkts = 0;
	flow_.dOctets = 0;
	flow_.first = 0;
	flow_.last = 0;
	flow_.port = 0;
	flow_.dstPort = 0;
	flow_.prot = 0;
	flow_.tcpFlags = 0;
	flow_.special = 1;
	flow_.length = 0;
	if (pipeForwarding) {
		sendFlowRecord();
	} else {
		writeFlowRecord();
	}
	std::cout << name_ << ": " << "End of file record inserted... " << std::endl;
}

/**
 * Inserts a record that signals that init data follows.
 */
void
IPFixReader::insertInitRecord(){
	flow_.addr = 0;
	flow_.dstAddr = 0;
	flow_.dPkts = 0;
	flow_.dOctets = 0;
	flow_.first = 0;
	flow_.last = 0;
	flow_.port = 0;
	flow_.tcpFlags = 0;
	flow_.dstPort = 0;
	flow_.prot = 0;
	flow_.special = 1;
	flow_.length = HEADER_LENGTH;
	if (pipeForwarding) {
		sendFlowRecord();
		// Send the bulk data
		if (send(sendSocket, &header_, HEADER_LENGTH, 0) < 0) {
			std::cout << name_ << ": " << "error writing bulk data" << std::endl;
			stop_ = true;
			return;
		}
	} else {
		writeFlowRecord();
		// Write the bulk data
		if (write(outPipe_, &header_, HEADER_LENGTH) <= 0) {
			std::cout << name_ << ": " << "error writing bulk data" << std::endl;
			stop_ = true;
			return;
		}
	}
	std::cout << name_ << ": " << "Init record inserted... " << std::endl;
}


/**
 * Receives a certain number of bytes from the TCP connection.
 * \param length 	number of bytes to be read into the buffer
 */
inline void
IPFixReader::
receiveData(size_t length) {

	// Resize the buffer
	buffer.resizeIfTooSmall(length);
	// Receive data
	int ret = recv(receiveSocket, buffer.getWritePointer(), length, 0);
	if (ret < 0) {
		std::cout << name_ << ": " << "error receiving flow" << std::endl;
		stop_ = true;
		return;
	} else if (ret == 0) {
		// connection has been closed from sender side
		std::cout << name_ << ": " << "closed connection detected when trying to receive " << length << " bytes." << std::endl;
		stop_ = true;
		return;
	}
	//std::cout << ret << std::endl;
	buffer.setLimit(buffer.getLimit()+ret);
}


/**
 * Sends the flow record currently in the buffer to to the receiverAddr on port RECEIVER_PORT.
 * Sets stop_ to true if an error occurs.
 */

inline void
IPFixReader::
sendFlowRecord() {

	// Send the flow record
	int sent_size = send(sendSocket, &flow_, recordSize_, 0);
	if (sent_size < 0 || sent_size != recordSize_) {
		std::cout << name_ << ": " << "error sending record" << std::endl;
		stop_ = true;
		return;
	}
}


/**
 * Handles the main loop which passes data from the inPipe_ to the outPipe_.
 * Stops when stop_ is true.
 */
void IPFixReader::run(){
	if (socketInput) {
		if (pipeForwarding) {
			std::cout << name_ << ": " << "Starting the main processing loop; socket input, socket output" << std::endl;
		} else {
			std::cout << name_ << ": " << "Starting the main processing loop; socket input, pipe output" << std::endl;
		}
	} else {
		if (pipeForwarding) {
			std::cout << name_ << ": " << "Starting the main processing loop; file input, socket output" << std::endl;
		} else {
			std::cout << name_ << ": " << "Starting the main processing loop; file input, pipe output" << std::endl;
		}
	}

	if (inPipeName_) {
			inPipe_ = open(inPipeName_, O_RDONLY);
			std::cout << name_ << ": " << "inPipe opened" << std::endl;
	}
	if (outPipeName_) {
		outPipe_ = open(outPipeName_, O_WRONLY);
		std::cout << name_ << ": " << "outPipe opened" << std::endl;
	}
	if (socketInput) {
		// Create a socket which waits for a connection request
		receiveSocket = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
		int ret = bind(receiveSocket, (struct sockaddr *) &receiveAddr, sizeof(struct sockaddr));
		if (ret < 0) {
			std::cout << name_ << ": " << "could not bind socket to port" << std::endl;
		}
		// Listen for an incoming connection
		listen(receiveSocket, BACKLOG);
		// accept it
		addrLen = sizeof(struct sockaddr_in);
		receiveSocket = accept(receiveSocket, (struct sockaddr *)&receiveAddr, &addrLen);
		std::cout << name_ << ": " << "in socket opened" << std::endl;
	}
	if (pipeForwarding) {
		// Create a socket to send messages to
		sendSocket = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
		if (sendSocket < 0) {
			std::cout << name_ << ": " << "could not create server socket" << std::endl;
		}
		// Connect to this socket
		addrLen = sizeof(struct sockaddr_in);
		int ret = connect(sendSocket, (struct sockaddr *)&sendAddr, addrLen);
		if (ret < 0) {
			std::cout << name_ << ": " << "could not connect to out socket" << std::endl;
		} else {
			std::cout << name_ << ": " << "out socket opened..." << std::endl;
		}
	}

	// For the timing
	std::time_t start_time, end_time;
	std::time(&start_time);

	std::string fileName;

	int fileNumber = 0;
	if (!socketInput) {
		fileNumber = (int)inFileList_.size();
	}
	while ((fileNumber > 0) || receiveSocket) {

		if (!socketInput) {
			fileName = (std::string)inFileList_.at(fileNumber-1);
			std::cout << fileName << std::endl;

			stop_ = false;
			input = new CompressedFileInput(fileName);
		}

		long read;
		dataSetCount = 0;
		templateSetCount = 0;
		optionsTemplateSetCount = 0;
		noTmpltCount = 0;

		while (!stop_){
			try {
				buffer.setPosition(0);
				buffer.setLimit(0);
				// Read the first field of the header
				if (socketInput) {
					receiveData((size_t) 2);
				} else {
					input->read(buffer, (size_t) 2);
				}
				//if ((size_t)read < (size_t) 2) {
				//	std::cout << (size_t) read;
				//	throw EndOfStreamException("End of Stream!");
				//}
				header_.version = read_uint16(buffer.getPointer());
				//std::cout << "header version: " << header_.version << std::endl;
				buffer.incrementPosition(2);
				if (header_.version == 10){
					// Read the rest of the header
					if (socketInput) {
						receiveData((size_t) HEADER_LENGTH-2);
					} else {
						input->read(buffer, (size_t) HEADER_LENGTH-2);
					}
					readHeader(buffer, header_);
					remainingLength = header_.length - HEADER_LENGTH;
					while (remainingLength > SET_HEADER_LENGTH) {
						// Get the set definition
						if (socketInput) {
							receiveData((size_t) SET_HEADER_LENGTH);
						} else {
							input->read(buffer, (size_t) SET_HEADER_LENGTH);
						}
						readSetHeader(buffer, setHeader_);
						//std::cout << "set header ID: " << setHeader_.setID << std::endl;
						if (setHeader_.setID == 2){
							processTemplateSet();
							if (remainingLength == header_.length - HEADER_LENGTH) {
								templateSetCount++;
							}
						} else if (setHeader_.setID == 3){
							processOptionsTemplateSet();
							if (remainingLength == header_.length - HEADER_LENGTH) {
								optionsTemplateSetCount++;
							}
						} else if (setHeader_.setID > 255){
							//std::cout << "Data Set" << std::endl;
							processDataSet();
							if (remainingLength == header_.length - HEADER_LENGTH) {
								dataSetCount++;
							}
						}
						remainingLength = remainingLength - setHeader_.length;
					}
					if (remainingLength > 0) {
						// remove padding if necessary
						if (socketInput) {
							receiveData((size_t) remainingLength);
						} else {
							input->read(buffer, (size_t) remainingLength);
						}
					}
					if (ipfixCount == 0){
						insertInitRecord();
					}
					ipfixCount++;
				} else if (header_.version == 5){
					if (socketInput) {
						receiveData((size_t) 22);
					} else {
						input->read(buffer, (size_t) 22);
					}
					uint16_t count = read_uint16(buffer.getPointer()+2);
					for (int i=0;i<count;i++) {
						if (socketInput) {
							receiveData((size_t) 48);
						} else {
							input->read(buffer, (size_t) 48);
						}
					}
					v5Count++;
				} else if (header_.version == 9){
					// Read the rest of the header of the v9 header
					if (socketInput) {
						receiveData((size_t) 18);
					} else {
						input->read(buffer, (size_t) 18);
					}
					v9Count++;
				} else if ((header_.version == 0) or (header_.version == 1) or (header_.version > 255)) {
					if (socketInput) {
						receiveData((size_t) 2);
					} else {
						input->read(buffer, (size_t) 2);
					}
					length = read_uint16(buffer.getPointer()+2);
					if (socketInput) {
						receiveData((size_t) length-4);
					} else {
						input->read(buffer, (size_t) length-4);
					}
				}
			} catch (EndOfStreamException) {
				std::cout << name_ << ": " << "End of file was reached, stopping IR..." << std::endl;
				stop_ = true;
			}
		}
		delete input;

		if (!socketInput) {
			if (fileNumber > 0){
				insertEofRecord();
			}
			fileNumber--;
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
	if (pipeForwarding) {
		int ret = close(sendSocket);
		std::cout << name_ << ": " << "socket closed: " << ret << std::endl;
	}
	if (socketInput) {
		int ret = close(receiveSocket);
		std::cout << name_ << ": " << "socket closed: " << ret << std::endl;
	}

	// At the end output statistics
	std::cout << name_ << ": ***************************** Statistics ****************************************" << std::endl;
	std::cout << name_ << ": " << "Number of export packets processed (v9/v5/ipfix): " << v9Count << "/" << v5Count << "/" << ipfixCount << std::endl;
	std::cout << name_ << ": " << "Number of flow sets processed (data/dataTemplate/optionsTemplate): " << dataSetCount << "/" << templateSetCount << "/" << optionsTemplateSetCount << std::endl;
	std::cout << name_ << ": " << "Number of flow sets without template: " << noTmpltCount << std::endl;
	std::cout << name_ << ": " << "Number of records processed (data/template/options): " << counter_ << "/"<< counterT_ << "/" << counterO_ << std::endl;
	std::time(&end_time);
	std::time_t time = end_time - start_time;
	std::cout << name_ << ": " << "Time elapsed in seconds: " << time << std::endl;
	double avg = (double)counter_/time;
	std::cout << name_ << ": " << "Processed flow records per second: " << avg << std::endl;
	std::cout << name_ << ": *********************************************************************************" << std::endl;
	afterRun();
}



/**
 * Creates the right IR and handles the parameters passed by the console.
 *
 * Use:		./IPFixReader -openIMP {{in-Files}*|-in_socket port} {out-Pipe|-out_socket IP-address port}
 */

int main(int argc, char *argv[]) {

	if (!strcmp(argv[1], "-h")) {

		// Print help
		std::cout << "\nUsage: " << std::endl;
		std::cout << "\t - Write FlowRecords: IPFixReader -openIMP {{in-Files}*|-in_socket port} {out-Pipe|-out_socket IP-address port}\n" << std::endl;

	} else {

		// Create either a Reader to a pipe ore a Reader to a socket
		IPFixReader* reader;
		bool pipeForwarding = false;
		bool inSocket = false;
		struct sockaddr_in inAddr;
		struct sockaddr_in outAddr;
		std::vector<char*> fileList;

		bool openIMP = false;
		// Check if openIMP data needs to be processed
		if (!strcmp(argv[1], "-openIMP")) {
			openIMP = true;
		}
		// Check if the IPFixRecords need to be read from a socket
		if (openIMP) {
			if (!strcmp(argv[2], "-in_socket")) {
				inSocket = true;
				// Prepare the receiving address
				int inPort = atoi(argv[3]);
				inAddr.sin_family = AF_INET;
				inAddr.sin_addr.s_addr = inet_addr("0.0.0.0");
				inAddr.sin_port = htons(inPort);
			}
		} else {
			if (!strcmp(argv[1], "-in_socket")) {
				inSocket = true;
				// Prepare the receiving address
				int inPort = atoi(argv[2]);
				inAddr.sin_family = AF_INET;
				inAddr.sin_addr.s_addr = inet_addr("0.0.0.0");
				inAddr.sin_port = htons(inPort);
			}
		}
		// Check if the FlowRecords need to be outputted to a socket
		if (!strcmp(argv[argc-3], "-out_socket")) {
			pipeForwarding = true;
			// Prepare the receiver address
			int outPort = atoi(argv[argc-1]);
			outAddr.sin_family = AF_INET;
			outAddr.sin_addr.s_addr = inet_addr(argv[argc-2]);
			outAddr.sin_port = htons(outPort);
		}
		if (pipeForwarding) {
			if (inSocket) {
				// start the reader using two socket addresses
				reader = new IPFixReader(inAddr, outAddr, openIMP);
			} else {
				if (openIMP) {
					for (int i = 2; i < argc-3; i++){
						fileList.push_back(argv[i]);
					}
				} else {
					for (int i = 1; i < argc-3; i++){
						fileList.push_back(argv[i]);
					}
				}
				// start the reader using a file list and an addresses
				reader = new IPFixReader(fileList, outAddr, openIMP);
			}
		} else {
			if (inSocket) {
				// start the reader using an address and a pipe
				reader = new IPFixReader(inAddr, argv[argc-1], openIMP);
			} else {
				if (openIMP) {
					for (int i = 2; i < argc-1; i++){
						fileList.push_back(argv[i]);
					}
				} else {
					for (int i = 1; i < argc-1; i++){
						fileList.push_back(argv[i]);
					}
				}
				// start the reader using a file list and a pipe
				reader = new IPFixReader(fileList, argv[argc-1], openIMP);
			}
		}
		reader->run();
		delete reader;

	}
	return 0;
}

