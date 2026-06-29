/**
 * \class flame::FlowModifier
 * \brief 	Modifies flow records with certain properties from a named pipe and writes the
 * 			remaining records to a new pipe.
 *
 * FlowModifier implements a FF and takes as input a named pipe and a python configuration file.
 * It outputs the modified records to a named pipe.
 *
 * Takes:
 * -# Input named pipe
 * -# Python configuration file
 * -# Output named pipe
 *
 * \author		Daniela Brauckhoff
 * \date		28.01.2010
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */
#ifndef FLOWMODIFIER_H_
#define FLOWMODIFIER_H_

#include "FlowForwarder.h"
#include <boost/python.hpp>
#include <string>
#include <stdint.h>

using namespace boost::python;

namespace flame{
class FlowModifier: public FlowForwarder {

public:
	FlowModifier(char* _in, char* _out);

	// Redefined FF functions
	void writeFlowRecord();
	void afterRun();

	// function to modify a flow (c++ part)
	void modify(short out, uint32_t _addr, uint32_t _dstAddr, uint16_t _port, uint16_t _dstPort, uint64_t _dPkts, uint64_t _dOctets,
			uint64_t _first, uint64_t _last, uint8_t _tcpFlags, uint8_t _prot);

	// function to modify a flow (python part)
	virtual void pymodify();

	// Functions to access current record
	uint32_t get_addr();
	uint32_t get_dstAddr();
	uint64_t get_dPkts();
	uint64_t get_dOctets();
	uint16_t get_port();
	uint16_t get_dstPort();
	uint8_t  get_tcpFlags();
	uint8_t  get_prot();

	// Helper function for current record time (calculated using header)
	uint64_t get_start();
	uint64_t get_end();

	// Helper functions to access IPs from records
	uint8_t get_addr1();
	uint8_t get_addr2();
	uint8_t get_addr3();
	uint8_t get_addr4();

	uint8_t get_dstAddr1();
	uint8_t get_dstAddr2();
	uint8_t get_dstAddr3();
	uint8_t get_dstAddr4();

	// Convert string of the form x.x.x.x to an int
	uint32_t ipToInt(std::string _ip);

private:

	short out_;

}; // End class
} // End namespace flame

#endif /*FLOWMODIFIER_H_*/
