#include <iostream>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <fstream>
#include <sys/stat.h>
#include <boost/python.hpp>
#include "FlowGenerator.h"

using namespace std;
using namespace flame;
using namespace boost::python;

/**
 * Contructor
 * ----------
 * Brief:	Initializes the FlowGenerator.  Passes _out to the
 * 			underlying FF.
 * Takes: 	_name:		Name of the output pipe
 *
 */

FlowGenerator::
FlowGenerator(char* _out):FlowForwarder(0, _out){
	name_ = "FG";
}

/**
 * run()
 * -----
 * Brief: 	Requests flows from the python part.
 *
 */

void
FlowGenerator::
run() {
	if (outPipeName_) {
		outPipe_ = open(outPipeName_, O_WRONLY);
		std::cout << name_ << ": " << "outPipe opened" << std::endl;
	}

	stop_ = false;

	// start loop
	while(stop_ == false) {
		pygetFlow();
		writeFlowRecord();
		counter_++;
	}

	cout << name_ <<": stopped" << endl;

	if (outPipeName_) {
		int ret = close(outPipe_);
		std::cout << name_ << ": " << "outPipe closed: " << ret << std::endl;
	}
	afterRun();
}

/**
 * afterRun()
 * ----------
 * Brief: 	Run after the mainloop in run
 * 			Output some statistics and finalize python
 *
 */

inline void
FlowGenerator::
afterRun() {
	// Output some further statistics
	std::cout
	<< name_ << ": ***************************** Statistics ****************************************" << std::endl
	<< name_ << ": " << "Number of records processed: " << counter_ << std::endl
	<< name_ << ": *********************************************************************************" << std::endl;
}

/**
 * ()
 * -----
 * Brief: 	receives values to generate a flow which will then be pushed onto the request queue
 *
 * Takes:	_srcAddr:	32bit representation of the source IP address (host byte-order)
 * 			_dstAddr:	32bit representation of the destination IP address (host byte-order)
 * 			_prot:		Protocol number: 1 = ICMP, 6 = TCP, 17 = UDP
 * 			_srcPort:	Source port
 * 			_dstPort:	Destination port
 * 			_dPkts:		Number of packets in the flow
 * 			_dOctets:	Number of bytes in the flow
 * 			_first:		Start of flow in milli seconds since 1970 (Unix time * 1000)
 * 			_last:		End of flow milli seconds since 1970 (Unix time * 1000)
 * 			_flags:		TCP flags
 */

void
FlowGenerator::
getFlow(uint32_t _addr, uint32_t _dstAddr,
			uint16_t _port, uint16_t _dstPort,
			uint64_t _dPkts, uint64_t _dOctets,
			uint64_t _first, uint64_t _last,
			uint8_t _tcpFlags, uint8_t _prot) {
	flow_.addr = _addr;
	flow_.dstAddr = _dstAddr;
	flow_.prot = _prot;
	flow_.port = _port;
	flow_.dstPort = _dstPort;
	flow_.dPkts = _dPkts;
	flow_.dOctets = _dOctets;
	flow_.first = _first;
	flow_.last = _last;
	flow_.tcpFlags = _tcpFlags;
	flow_.special = 0;
	flow_.length = 0;
}

/* stop function
 * --------------------
 * Brief:	when stop() is called the mainloop in run() stops
 */

void
FlowGenerator::
stop() {
	stop_ = true;
}

/**
 * pygetFlow()
 * -----
 * Brief: 	Is called within the main loop in run(). It has to be implemented and overwritten in python.
 *
 */

void
FlowGenerator::
pygetFlow() {
	//empty
}


struct FlowGeneratorWrap : FlowGenerator
{
	FlowGeneratorWrap(PyObject* _self, char* _out)
	      : FlowGenerator(_out), self(_self) {}
	void pygetFlow() { call_method<void>(self, "pygetFlow"); }
	PyObject* self;
};

int main(int argc, char* argv[]) {

	if (argc < 3) {
		std::cout << "Usage: " << argv[0] << " outPipe script.py" << std::endl;
		return 1;
	}

	static char pyProgramName[] = "FlowGenerator";
	static char pyHome[] = "/usr";
	Py_SetProgramName(pyProgramName);
	Py_SetPythonHome(pyHome);

	Py_Initialize();
	if (PyRun_SimpleString("import sys") != 0) {
		PyErr_Print();
		return 1;
	}

	PyObject* main_mod = PyImport_ImportModule("__main__");
	PyObject* main_dict = PyModule_GetDict(main_mod);
	PyDict_SetItemString(main_dict, "__builtins__", PyEval_GetBuiltins());
	object main_namespace = object(handle<>(borrowed(main_dict)));

    // Definition of the python wrapper class
    main_namespace["FlowGenerator"] = class_<FlowGenerator, FlowGeneratorWrap, boost::noncopyable>("FlowGenerator", init<char*>())
    							.def("run", &FlowGenerator::run)
    							.def("pygetFlow", &FlowGeneratorWrap::pygetFlow)
    							.def("getFlow", &FlowGenerator::getFlow)
    							.def("stop", &FlowGenerator::stop)
    							;

	// Read script into the Buffer
    std::string line;
    std::string scriptBuffer;
    std::ifstream textstream (argv[2]);
    while (std::getline(textstream, line)) {
    	scriptBuffer += line;
    	scriptBuffer += '\n';
    }
    textstream.close();

	try {
	    // Execute the script (C API — boost::python::exec breaks __builtins__ on some systems)
	    PyObject* py_result = PyRun_String(
	    	scriptBuffer.c_str(),
	    	Py_file_input,
	    	main_dict,
	    	main_dict
	    );
	    if (py_result == NULL) {
	    	PyErr_Print();
	    	return 1;
	    }
	    Py_DECREF(py_result);

    	// Create new FlowGenerator Object as defined above
    	object new_fg = main_namespace["Generator"];
    	object py_fg = new_fg((std::string)argv[1]);

    	// Cast the Object to an instance of FlowGenerator
    	FlowGenerator& py = extract<FlowGenerator&>(py_fg) BOOST_EXTRACT_WORKAROUND;

    	// Run the FlowGenerator
    	py.run();

	} catch( error_already_set ) {
		PyErr_Print();
	}
}
