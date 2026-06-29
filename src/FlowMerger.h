/**
 * \class flame::FlowMerger
 * \brief 	Merges multiple flow record streams into a new one.
 *
 * FlowMerger is a class to merge multiple flow record streams into a new one.
 * Merging is done according to the end timestamps in the flow records of the input streams.
 * IMPORTANT: Only special records and bulk data recieved on the first input pipe are forwarded.
 * Special records and bulk data from other pipes are dropped.
 *
 * Takes:
 * -# Output named pipe
 * -# Input named pipes
 *
 * \author		Dominik Uebersax
 * \date		17.04.2008
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */
#ifndef FLOWMERGER_H_
#define FLOWMERGER_H_

#include "FlowForwarder.h"
#include <queue>
#include <vector>
#include <stdint.h>
#include <string>

using namespace std;

namespace flame{

struct PipeObject {
	int pipe;
	bool stop;
};

struct QueueObject {
	FlowRecord flow;
	int id;
};

struct QueueObjectCompare
{
	bool operator() ( const QueueObject* first, const QueueObject* second ) const
	{
		if (first->flow.last > second->flow.last) {
			return true;
		} else {
			return false;
		}
	}
};

class FlowMerger: public FlowForwarder {

public:
	// Constructor: _out: name of the output pipe
	FlowMerger(char* _out, vector<string> _in);

	// Redefines the run function to call the correct reader/writer
	void run();

private:
	// implements an additional read function to read from the 2nd pipe
	void readFlowRecord2(int i);

	// Implements bulk data dropping
	void dropBulkData2(int i);

	// Implement bulk data forwarding
	void forwardBulkData2(int i);

	// priority queue for flow records
	priority_queue<QueueObject*, vector<QueueObject*>, QueueObjectCompare > prioQueue_;

	// Vector holding all inPipes
	vector<PipeObject*> pipeStore_;

}; // End class

} // End namespace flame

#endif /*FLOWMERGER_H_*/
