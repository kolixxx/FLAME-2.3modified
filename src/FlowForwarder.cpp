#include "FlowForwarder.h"
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <iostream>
#include <ctime>

using namespace flame;

/**
 * Class constructor. Initializes the FlowForwarder
 * \param _in 	filename of input named pipe
 * \param _out 	filename of output named pipe
 */
FlowForwarder::
FlowForwarder(char* _in, char* _out) {

	name_ = "FF";

	inPipeName_ = _in;
	outPipeName_ = _out;

	counter_ = 0;

	// Initialize record size --> avoid future calls to sizeof()
	recordSize_ = sizeof(flow_);

	//std::cout <<"Size: " <<recordSize_ << std::endl;
}

/**
 * Class destructor. Function called when killing the FlowForwarder.
 */
FlowForwarder::
~FlowForwarder() {
	// destructor
}

/**
 * Prints out a record's information. Only some infos are printed... mostly used for debugging.
 * \param flow 	record to print
 */
void
FlowForwarder::
print(FlowRecord &flow)
{
	uint32_t tmp1 = flow.addr & 0x000000FF;
	uint32_t tmp2 = (flow.addr >> 8) & 0x000000FF;
	uint32_t tmp3 = (flow.addr >> 16) & 0x000000FF;
	uint32_t tmp4 = (flow.addr >> 24) & 0x000000FF;
	printf("%d.%d.%d.%d\t", tmp4, tmp3, tmp2, tmp1);

	tmp1 = flow.dstAddr & 0x000000FF;
	tmp2 = (flow.dstAddr >> 8) & 0x000000FF;
	tmp3 = (flow.dstAddr >> 16) & 0x000000FF;
	tmp4 = (flow.dstAddr >> 24) & 0x000000FF;
	printf("%d.%d.%d.%d\t", tmp4, tmp3, tmp2, tmp1);

	printf("#P: %lld\t#B: %lld\n", flow.dPkts, flow.dOctets);

	printf("Times: %lld %lld %lld\n", (long long)flow.first, (long long)flow.last, (long long)(flow.last-flow.first));
	printf("Special: %d %d\n", (int)flow.special, (int)flow.length);
}

/**
 * Forwards bulk data from the input pipe to the output pipe.
 */
inline void
FlowForwarder::
forwardBulkData() {

	void * bulk = malloc(flow_.length);
	// Read bulk data from inpipe
	if (read(inPipe_, bulk, flow_.length) <= 0) {
		std::cout << name_ << ": " << "error reading bulk data" << std::endl;
		stop_ = true;
		return;
	}
	// Write bulk data to outpipe
	if (write(outPipe_, bulk, flow_.length) <= 0) {
		std::cout << name_ << ": " << "error writing bulk data" << std::endl;
		stop_ = true;
		return;
	}
	free(bulk);
}

/**
 * Reads the next header & records from the inPipe_ and stores it in the internal buffer.
 */
inline void
FlowForwarder::
readFlowRecord() {

	// Read flow record
	if (read(inPipe_, &flow_, recordSize_) <= 0) {
			std::cout << name_ << ": " << "error reading record" << std::endl;
			stop_ = true;
			return;
	}
}

/**
 * Writes the flow record currently in the buffer to the outPipe_.
 * Sets stop_ to true if an error occurs.
 */
inline void
FlowForwarder::
writeFlowRecord() {

	// Write the flow record
	if (write(outPipe_, &flow_, recordSize_) <= 0) {
			std::cout << name_ << ": " << "error writing record" << std::endl;
			stop_ = true;
			return;
	}
}

/**
 * Handles the main loop which passes data from the inPipe_ to the outPipe_.
 * Stops when stop_ is true.
 */
void
FlowForwarder::
run() {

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
	std::time_t start_time, end_time;
	std::time(&start_time);

	// First step
	readFlowRecord();

	// Enter mainloop for processing records
	while (!stop_) {
		if (flow_.special == 1){
			writeFlowRecord();
			if (flow_.length > 0){forwardBulkData();}
		}
		else {
			process();
			writeFlowRecord();
			counter_++;

#ifdef DEBUG_FF
		std::cout << name_ << ": " << "Counter: " << counter_ << std::endl;
#endif
		}
		readFlowRecord();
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
 * When stop() is called the mainloop in run() stops.
 */
inline void
FlowForwarder::
stop() {
	stop_ = true;
}

/**
 * Should be redefined by the child class. process() is called in the mainloop between
 * the in- and output. Records are modified in this function.
 */
inline void
FlowForwarder::
process() {
	// Nothin done by default
	// print(flow_);
}

/**
 * Should be redefined by the child class. afterRun() can be redefined to give some outputs
 * after run().
 */
inline void
FlowForwarder::
afterRun() {
	// empty by default;
}
