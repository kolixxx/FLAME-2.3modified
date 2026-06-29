/**
 * \class flame::FlowForwarder
 * \brief 	Interface to forward flows between classes using named pipes.
 *
 * FlowForwarder implements an interface to forward flows between classes using named pipes.
 *
 * \author		Dominik Uebersax
 * \date		15.04.2008
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */
#ifndef FLOWFORWARDER_H_
#define FLOWFORWARDER_H_

#include "FlowRecord.h"

namespace flame{

class FlowForwarder {

// Public members
public:
	// Constructor _in: name of the input pipe, _out: name of the output pipe
	FlowForwarder(char* _in, char* _out);
	virtual ~FlowForwarder();

	// Start the processing loop of the flows
	void virtual run();

	// Things done after the loop
	void virtual afterRun();

	// Stop processing
	void virtual stop();

	// Helper function to print some record infos
	void print(FlowRecord &rec);

	// Forwards bulk data from inpipe to outpipe
	void virtual forwardBulkData();

protected:
	// Functions to read or write the next flow packet from the pipes
	void virtual readFlowRecord();
	void virtual writeFlowRecord();

	// Function where the processing of the current packet is done
	void virtual process();

	FlowRecord flow_;
	int recordSize_;

	// Control variables
	int counter_;
	bool stop_;

	// Pipes
	char* inPipeName_;
	char* outPipeName_;

	int inPipe_;
	int outPipe_;

	// Name of the class implementing the FF
	char* name_;

}; // End class

} // End namespace flame

#endif /*FLOWFORWARDER_H_*/
