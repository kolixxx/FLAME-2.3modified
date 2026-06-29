#include "Netflowv9Reader.h"
#include <string>
#include <vector>
#include <iostream>
#include <fstream>
#include <fcntl.h>
#include <ctime>

using namespace flame;

/**
 * Class constructor. Initializes the Netflowv9Reader. Passes _out to the underlying FF.
 * \param _inList	filename(s) of input file(s) (.dat or .bz2)
 * \param _out		filename of output named pipe
 */
Netflowv9Reader::
Netflowv9Reader(char* _out, std::vector<char*> _inList):FlowForwarder(0, _out), inFileList_(_inList), counterT_(0){
	name_ = "NR";
	keySize_ = 8;
	hashedTable_ = new HashedTable(200, "Hashed Table for Templates");
	tmplt = new v9Template();
}

/**
 * Class destructor. Deletes the hash table.
 */
Netflowv9Reader::
~Netflowv9Reader() {
	// Destructor
	delete hashedTable_;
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
void Netflowv9Reader::
getTiming(long long routerCurrent, long long first, long long last, long long sysUptime, long long& flowStart,
			long long& flowEnd, long long& flowDuration){
		routerCurrent = routerCurrent * 1000;
		uint32_t start, end;
		long long start2, end2;

		start = sysUptime - first;
		end = sysUptime - last;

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
 * Reads a Netflow V9 header and stores it in header. At return time, the
 * buffer is at the position after the last header field.
 * \param buffer 						source buffer at position before the Netflow V9 version field
 * \param header 						pre-allocated Netflowv9Header instance
 * \exception InvalidDataException 		If data in buffer is not Netflow V9
 * \exception IllegalArgumentException 	If the length of the source data in buffer is not sufficient
 */
void Netflowv9Reader::
readHeader(Buffer& buffer, Netflowv9Header& header) throw (InvalidDataException, IllegalArgumentException) {

	header.version = read_uint16(buffer.getPointer());
	header.count = read_uint16(buffer.getPointer() + 2);
	header.sysUptime = read_uint32(buffer.getPointer() + 4);
	header.unixSecs = read_uint32(buffer.getPointer() + 8);
	header.packageSequence = read_uint32(buffer.getPointer() + 12);
	header.sourceId = read_uint32(buffer.getPointer() + 16);

	if (header.version != 9) {
		throw InvalidDataException("Error reading Netflow V9 header! Version field is not 9!");
	}
	buffer.incrementPosition(HEADER_LENGTH);
}

/**
 * Sets a certain field of a template.
 * \param tmp 		Netflowv9Template whose field is updated
 * \param type 		field to be updated
 * \param length 	field length
 * \param offset	field offset
 */
void
Netflowv9Reader::
setTemplateField(v9Template *tmp, uint16_t type, uint16_t length, int offset){

	switch(type){
		case 1:	{
			tmp->offset_dOctets = offset;
			tmp->length_dOctets = length;
			//std::cout << "IN_BYTES length: " << length << std::endl;
			fields++;
			break;
		}
		case 2:	{
			tmp->offset_dPkts = offset;
			tmp->length_dPkts = length;
			//std::cout << "IN_PKTS length: " << length << std::endl;
			fields++;
			break;
		}
		case 4:	{
			if (length == 1){
				tmp->offset_prot = offset;
				fields++;
			}
			break;
		}
		case 6:	{
			if (length == 1){
				tmp->offset_tcpflags = offset;
				fields++;
			}
			break;
		}
		case 7:	{
			if (length == 2){
				tmp->offset_port = offset;
				fields++;
			}
			break;
		}
		case 8:	{
			if (length == 4){
				tmp->offset_addr = offset;
				fields++;
			}
			break;
		}
		case 11:{
			if (length == 2){
				tmp->offset_dstPort = offset;
				fields++;
			}
			break;
		}
		case 12:{
			if (length == 4){
				tmp->offset_dstAddr = offset;
				fields++;
			}
			break;
		}
		case 21:{
			if (length == 4){
				tmp->offset_last = offset;
				fields++;
			}
			break;
		}
		case 22:{
			if (length == 4){
				tmp->offset_first = offset;
				fields++;
			}
			break;
		}
	}
}

/**
 * Processes a data template flowset. Expects buffer pointer at the start of the buffer.
 */
void
Netflowv9Reader::
processDataTemplateFs(){
	//std::cout << " -> Data Template Flowset" << std::endl;
	input->read(buffer, (size_t) 2);
	length = read_uint16(buffer.getPointer()+2);
	// read rest of the flowset into buffer
	input->read(buffer, (size_t) length-4);
	buffer.incrementPosition(4);

	// process all template records
	uint16_t templateId, fieldCount, fieldType, fieldLength;
	while (buffer.getAvailable() > 0){
		// get template records
		templateId = read_uint16(buffer.getPointer());
		fieldCount = read_uint16(buffer.getPointer()+2);
		buffer.incrementPosition(4);
		int recordLength = 0;
		v9Template *tmp = new v9Template();
		fields = 0;
		for (int i=0;i<fieldCount;i++){
			fieldType = read_uint16(buffer.getPointer());
			fieldLength = read_uint16(buffer.getPointer()+2);
			setTemplateField(tmp, fieldType, fieldLength, recordLength);
			recordLength += fieldLength;
			buffer.incrementPosition(4);
		}
		if (fields < 10){
			continue;
		}

		tmp->sourceId = header_.sourceId;
		tmp->templateId = templateId;

		int found;
		found = hashedTable_->search((char *)&(tmp->sourceId), keySize_);
		if (!found){
			tmp->totalLength = recordLength;
			tmp->type = 0;
			hashedTable_->insert(tmp, (char *)&(tmp->sourceId), keySize_);
		} else {
			v9Template* entry = (v9Template*)hashedTable_->getLastElement();
			tmp->totalLength = recordLength;
			tmp->type = 0;
			entry = tmp;
			delete tmp;
			tmp = NULL;
		}
		counterT_++;
	}
	dataTemplateFsCount++;
	return;
}

/**
 * Processes a data template flowset. Expects buffer pointer at the start of the buffer.
 */
void
Netflowv9Reader::
processOptionsTemplateFs(){
	//std::cout << " -> Options Template Flowset" << std::endl;
	input->read(buffer, (size_t) 2);
	length = read_uint16(buffer.getPointer()+2);
	input->read(buffer, (size_t) length-4);
	buffer.incrementPosition(4);
	int templateId = read_uint16(buffer.getPointer());
	v9Template *tmp = new v9Template();
	tmp->sourceId = header_.sourceId;
	tmp->templateId = templateId;
	int found;
	found = hashedTable_->search((char *)&(tmp->sourceId), keySize_);
	if (!found){
		tmp->totalLength = 0;
		tmp->type = 1;
		hashedTable_->insert(tmp, (char *)&(tmp->sourceId), keySize_);
	} else {
		v9Template* entry = (v9Template*)hashedTable_->getLastElement();
		entry->totalLength = 0;
		entry->type = 1;
		delete tmp;
		tmp = NULL;
	}
	optionsTemplateFsCount++;
	return;
}

/**
 * Processes a data flowset. Expects buffer pointer at the start of the buffer.
 */
void
Netflowv9Reader::
processDataFs(){
	//std::cout << " -> Data Flowset" << std::endl;
	input->read(buffer, (size_t) 2);
	length = read_uint16(buffer.getPointer()+2);
	input->read(buffer, (size_t) length-4);
	tmplt->sourceId = header_.sourceId;
	tmplt->templateId = next;
	int found;
	found = hashedTable_->search((char *)&(tmplt->sourceId), keySize_);
	if (found){
		v9Template* entry = (v9Template*)hashedTable_->getLastElement();
		buffer.incrementPosition(4);
		if (entry->type == 0){ // process data records
			long long start,end,dur;
			while (buffer.getAvailable() > 0){
				flow_.addr = read_uint32(buffer.getPointer()+entry->offset_addr);
				flow_.dstAddr = read_uint32(buffer.getPointer()+entry->offset_dstAddr);
				flow_.port = read_uint16(buffer.getPointer()+entry->offset_port);
				flow_.dstPort = read_uint16(buffer.getPointer()+entry->offset_dstPort);
				flow_.prot = read_uint8(buffer.getPointer()+entry->offset_prot);
				start = read_uint32(buffer.getPointer()+entry->offset_first);
				end = read_uint32(buffer.getPointer()+entry->offset_last);
				getTiming((long long)header_.unixSecs,(long long)start,(long long)end,(long long)header_.sysUptime,(long long&)flow_.first,(long long&)flow_.last,(long long&)dur);
				flow_.tcpFlags = read_uint8(buffer.getPointer()+entry->offset_tcpflags);
				if (entry->length_dOctets == 4){flow_.dOctets = (uint64_t)read_uint32(buffer.getPointer()+entry->offset_dOctets);}
				else if (entry->length_dOctets <= 8){flow_.dOctets = read_uint64(buffer.getPointer()+entry->offset_dOctets,entry->length_dOctets);}
				else { throw InvalidDataException("Length of IN_BYTES field not between 4 and 8.");}
				if (entry->length_dPkts == 4){flow_.dPkts = (uint64_t)read_uint32(buffer.getPointer()+entry->offset_dPkts);}
				else if (entry->length_dPkts <= 8){flow_.dPkts = read_uint64(buffer.getPointer()+entry->offset_dPkts, entry->length_dPkts);}
				else { throw InvalidDataException("Length of IN_PKTS field not between 4 and 8.");}
				flow_.special = 0;
				flow_.length = 0;
				counter_++;
				writeFlowRecord();
				buffer.incrementPosition(entry->totalLength);
			}
		}
		else if (entry->type == 1){ // skip options record
			counterO_++;
		}
	} else {
		//std::cout << "No matching template found. Ignoring data flow set." << std::endl;
		noTmpltCount++;
	}
	dataFsCount++;
}

/**
 * Inserts a record that signals the end of a file.
 */
void
Netflowv9Reader::insertEofRecord(){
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
	writeFlowRecord();
	std::cout << name_ << ": " << "End of file record inserted... " << std::endl;
}

/**
 * Inserts a record that signals that init data follows.
 */
void
Netflowv9Reader::insertInitRecord(){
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
 * Stops when stop_ is true.
 */
void Netflowv9Reader::run(){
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
		input = new CompressedFileInput(fileName);
		long read;
		dataFsCount = 0;
		dataTemplateFsCount = 0;
		optionsTemplateFsCount = 0;
		noTmpltCount = 0;

		while (!stop_){
			try {
				buffer.setPosition(0);
				buffer.setLimit(0);
				read = input->read(buffer, (size_t) 2);
				if ((size_t)read < (size_t) 2) {
					throw EndOfStreamException("End of Stream!");
				}
				next = read_uint16(buffer.getPointer());

				if (next == 9){
					input->read(buffer, (size_t) HEADER_LENGTH-2);
					readHeader(buffer, header_);
					if (v9Count == 0){insertInitRecord();}
					v9Count++;
				} else if (next == 1){
					processOptionsTemplateFs();
				} else if (next == 0){
					processDataTemplateFs();
				} else if (next > 255){
					processDataFs();
				} else if (next == 5){
					input->read(buffer, (size_t) 22);
					uint16_t count = read_uint16(buffer.getPointer()+2);
					for (int i=0;i<count;i++){input->read(buffer, (size_t) 48);}
					v5Count++;
				}
				else {
					throw InvalidDataException("Unexpected Flowset ID");
					stop_ = true;
				}
			} catch (EndOfStreamException) {
				std::cout << name_ << ": " << "End of file was reached, stopping NR..." << std::endl;
				stop_ = true;
			}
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
	std::cout << name_ << ": " << "Number of export packets processed (v9/v5): " << v9Count << "/" << v5Count << std::endl;
	std::cout << name_ << ": " << "Number of flow sets processed (data/dataTemplate/optionsTemplate): " << dataFsCount << "/" << dataTemplateFsCount << "/" << optionsTemplateFsCount << std::endl;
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
 * Main function. Creates the NF and handles filenames passed by the console.
 *
 * Use:		./NetflowReader inFile(s) outPipe
 */
int main(int argc, char *argv[]) {
	Netflowv9Reader* reader;
	std::vector<char*> fileList;
	for (int i = 1; i < argc-1; i++){
		fileList.push_back(argv[i]);
	}
	reader = new Netflowv9Reader(argv[argc-1], fileList);
	reader->run();
	delete reader;
	return 0;
}
