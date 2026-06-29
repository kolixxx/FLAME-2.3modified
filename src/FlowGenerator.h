/*
 * Brief: 		The FlowGenerator generates flows. The flow properties are requested from a python implementation,
 * 				and are sent to the outPipe_ by the C++ class. Flows must be received with increasing timestamps.
 *
 * Takes:		output named pipe
 *
 *
 * Author: 		Daniela Brauckhoff
 *
 * Date: 		24.10.2008
 *
 *
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */

#ifndef FLOWGENERATOR_H_
#define FLOWGENERATOR_H_

#include <stdint.h>
#include <queue>
#include "FlowRecord.h"
#include "FlowForwarder.h"
#include <boost/python.hpp>

using namespace std;

namespace flame {


class FlowGenerator: public FlowForwarder{
public:

	FlowGenerator(char* _out);
	void run();
	void afterRun();

	void getFlow(uint32_t _addr, uint32_t _dstAddr, uint16_t _port, uint16_t _dstPort, uint64_t _dPkts, uint64_t _dOctets,
			uint64_t _first, uint64_t _last, uint8_t _tcpFlags, uint8_t _prot);
	void stop();
	// Get methods (have to be implemented in python)
	virtual void pygetFlow();

};
} // End namespace flame

#endif /*FLOWGENERATOR_H_*/
