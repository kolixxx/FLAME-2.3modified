#include "FlowMerger.h"
#include <string>
#include <vector>
#include <iostream>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <ctime>

using namespace std;
using namespace flame;

/**
 * Class constructor: Initializes the FlowMerger. Passes _out to the underlying FF.
 * \param _out 	filename of output named pipe
 * \param _in	filenames of input named pipes
 */
FlowMerger::
FlowMerger(char* _out, vector<string> _in):FlowForwarder(0, _out) {
	name_ = "FM";
	// Check if there is at least 1 inPipe
	if (_in.size() < 1) {
		cout << name_ << ": Error there is no inPipe defined" << endl;
	}
	for (unsigned int i = 0; i < _in.size(); i++) {
		PipeObject * pObj;
		pObj = new PipeObject;
		pObj->pipe = open(_in[i].data(), O_RDONLY);
		pObj->stop = false;
		pipeStore_.push_back(pObj);
	}
}

/**
 * Reads the next flow record from the inPipe and stores it in the internal buffer.
 * \param i 	index of the input pipe
 */
inline void
FlowMerger::
readFlowRecord2(int i) {
	// Read the record
	int inPipe = pipeStore_[i]->pipe;
	int rd;
	if ((rd = read(inPipe, &flow_, recordSize_)) <= 0) {
		if (rd == 0){
			std::cout << name_ << ": " << "End of stream was reached" << std::endl;
		} else {
			std::cout << name_ << ": " << "error reading record from stream" << std::endl;
		}
		pipeStore_[i]->stop = true;
		return;
	}
}

/**
 * Reads bulk data from inPipe and drops it.
 * \param i 	index of the input pipe
 */
void
FlowMerger::
dropBulkData2(int i) {
	int inPipe = pipeStore_[i]->pipe;
	void * bulk = malloc(flow_.length);
	// Read bulk data from inpipe
	if (read(inPipe, bulk, flow_.length) <= 0) {
		std::cout << name_ << ": " << "error reading bulk data from stream" << std::endl;
		return;
	}
	free(bulk);
}

/**
 * Reads bulk data from inPipe and writes it to outPipe.
 * \param i 	index of the input pipe
 */
void
FlowMerger::
forwardBulkData2(int i) {
	int inPipe = pipeStore_[i]->pipe;
	void * bulk = malloc(flow_.length);
	// Read bulk data from inpipe
	if (read(inPipe, bulk, flow_.length) <= 0) {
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
 * Handles the main loop which passes data from the inPipes to the outPipe_.
 * Stops when no more flows to process.
 */
void
FlowMerger::
run() {

	std::cout << name_ << ": " << "Starting the main processing loop" << std::endl;

	if (outPipeName_) {
		outPipe_ = open(outPipeName_, O_WRONLY);
		std::cout << name_ << ": " << "outPipe opened" << std::endl;
	}

	stop_ = false;

	// For the timing
	std::time_t start_time, end_time;
	std::time(&start_time);

	// Get the first records
	for (unsigned int i = 0; i < pipeStore_.size(); i++) {
		readFlowRecord2(i);
		// only forward special records from the first inPipe
		while (flow_.special == 1){
			if (i == 0){
				writeFlowRecord();
				if (flow_.length > 0){forwardBulkData2(i);}
			} else {
				if (flow_.length > 0){dropBulkData2(i);}
			}
			readFlowRecord2(i);
		}
		QueueObject *obj;
		obj = new QueueObject;
		obj->flow = flow_;
		obj->id = i;
		prioQueue_.push(obj);
	}

	while ((!prioQueue_.empty()) && (stop_ == false)){

		QueueObject * obj;
		obj = prioQueue_.top();
		flow_ = obj->flow;
		writeFlowRecord();
		counter_++;
		prioQueue_.pop();

		// Read next flow record from this pipe and insert into queue
		if (pipeStore_[obj->id]->stop == false){
			readFlowRecord2(obj->id);

			while ((flow_.special == 1) && (pipeStore_[obj->id]->stop == false)){
				if (obj->id == 0){
					writeFlowRecord();
					if (flow_.length > 0){forwardBulkData2(obj->id);}
				} else {
					if (flow_.length > 0){dropBulkData2(obj->id);}
				}
				readFlowRecord2(obj->id);
			}
			obj->flow = flow_;
			prioQueue_.push(obj);
		}
	}

	if (outPipeName_) {
		close(outPipe_);
		std::cout << name_ << ": " << "outPipe closed" << std::endl;
	}

	// At the end output statistics
	std::time(&end_time);
	std::time_t time = end_time - start_time;
	double avg = (double)(counter_)/time;

	std::cout
	<< name_ << ": ***************************** Statistics ****************************************" << std::endl
	<< name_ << ": " << "Number of flow records processed: " << counter_ << std::endl
	<< name_ << ": " << "Time elapsed in seconds: " << time << std::endl
	<< name_ << ": " << "Processed flow records per second: " << avg << std::endl
	<< name_ << ": *********************************************************************************" << std::endl;
}

/**
 * Creates the NME and handles filenames passed by the console.
 *
 * Use:		./NetflowMerger outPipe inPipe_1 ... inPipe_n
 */

int main(int argc, char *argv[]) {

	vector<string> pipes;
	// Read all pipe names from command line
	for (int i = 2; i < argc; i++) {
		pipes.push_back(argv[i]);
		//std::cout << argv[i] << std::endl;
	}

	FlowMerger* merger;
	merger = new FlowMerger(argv[1], pipes);
	merger->run();
	delete merger;
	return 0;
}
