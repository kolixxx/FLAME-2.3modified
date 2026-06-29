#include "FlowModifier.h"
#include <string>
#include <vector>
#include <iostream>
#include <fstream>
#include <boost/python.hpp>

using namespace flame;
using namespace boost::python;

/**
 * Class constructor. Initializes the FlowModifier. Passes _in and _out to the underlying FF.
 * \param _in 		filename of input named pipe
 * \param _out 		filename of output named pipe
 * \param _script 	filename of the python script
 */
FlowModifier::
FlowModifier(char* _in, char* _out):FlowForwarder(_in, _out) {
	name_ = "NM";
}

/**
 * Returns the src IP address of the current flow.
 * \return uint32_t source IP address
 */
uint32_t
FlowModifier::
get_addr() {
	return flow_.addr;
}

/**
 * Returns the dst IP address of the current flow.
 * \return uint32_t 	destination IP address
 */
uint32_t
FlowModifier::
get_dstAddr() {
	return flow_.dstAddr;
}

/**
 * Returns the number of packets of the current flow.
 * \return uint64_t 	number of packets
 */
uint64_t
FlowModifier::
get_dPkts() {
	return flow_.dPkts;
}

/**
 * Returns the number of bytes of the current flow.
 * \return uint64_t 	number of bytes
 */
uint64_t
FlowModifier::
get_dOctets() {
	return flow_.dOctets;
}

/**
 * Returns the start time of the current flow.
 * \return uint64_t 	start time
 */
uint64_t
FlowModifier::
get_start() {
	return flow_.first;
}

/**
 * Returns the end time of the current flow.
 * \return uint64_t 	end time
 */
uint64_t
FlowModifier::
get_end() {
	return flow_.last;
}

/**
 * Returns the source port number of the current flow.
 * \return uint16_t 	source port
 */
uint16_t
FlowModifier::
get_port() {
	return flow_.port;
}

/**
 * Returns the destination port number of the current flow.
 * \return uint16_t 	destination port
 */
uint16_t
FlowModifier::
get_dstPort() {
	return flow_.dstPort;
}

/**
 * Returns the TCP flags of the current flow.
 * \return uint8_t 	TCP flags
 */
uint8_t
FlowModifier::
get_tcpFlags() {
	return flow_.tcpFlags;
}

/**
 * Returns the protocol of the current flow.
 * \return uint8_t 	protocol
 */
uint8_t
FlowModifier::
get_prot() {
	return flow_.prot;
}

/**
 * Returns first byte of the source IP of the current flow.
 * \return uint8_t 	first byte of the source IP address
 */
uint8_t
FlowModifier::
get_addr1() {
	return (uint8_t)((flow_.addr >> 24) & 0x000000FF);
}

/**
 * Returns second byte of the source IP of the current flow.
 * \return uint8_t 	second byte of the source IP address
 */
uint8_t
FlowModifier::
get_addr2() {
	return (uint8_t)((flow_.addr >> 16) & 0x000000FF);
}

/**
 * Returns third byte of the source IP of the current flow.
 * \return uint8_t 	third byte of the source IP address
 */
uint8_t
FlowModifier::
get_addr3() {
	return (uint8_t)((flow_.addr >> 8) & 0x000000FF);
}

/**
 * Returns last byte of the source IP of the current flow.
 * \return uint8_t 	last byte of the source IP address
 */
uint8_t
FlowModifier::
get_addr4() {
	return (uint8_t)(flow_.addr & 0x000000FF);
}

/**
 * Returns first byte of the destination IP of the current flow.
 * \return uint8_t 	first byte of the destination IP address
 */
uint8_t
FlowModifier::
get_dstAddr1() {
	return (uint8_t)((flow_.dstAddr >> 24) & 0x000000FF);
}

/**
 * Returns second byte of the destination IP of the current flow.
 * \return uint8_t 	second byte of the destination IP address
 */
uint8_t
FlowModifier::
get_dstAddr2() {
	return (uint8_t)((flow_.dstAddr >> 16) & 0x000000FF);
}

/**
 * Returns third byte of the destination IP of the current flow.
 * \return uint8_t 	third byte of the destination IP address
 */
uint8_t
FlowModifier::
get_dstAddr3() {
	return (uint8_t)((flow_.dstAddr >> 8) & 0x000000FF);
}

/**
 * Returns last byte of the destination IP of the current flow.
 * \return uint8_t 	last byte of the destination IP address
 */
uint8_t
FlowModifier::
get_dstAddr4() {
	return (uint8_t)(flow_.dstAddr & 0x000000FF);
}

/**
 * Converts an IP address to an Integer.
 * \param _ip 	the IP address to convert
 * \return uint32_t 	integer IP address
 */
uint32_t
FlowModifier::
ipToInt(std::string _ip) {
	return 0;
}

/**
 * Run after the main loop in run and output some statistics and finalize python.
 */
inline void
FlowModifier::
afterRun() {

	std::cout
	<< name_ << ": " << "Number of records processed: " << counter_ << std::endl
	<< name_ << ": *********************************************************************************" << std::endl;
}

/**
 * Writes the flow record currently in the buffer to the outPipe_.
 * Sets stop_ to true if an error occurs.
 */
inline void
FlowModifier::
writeFlowRecord() {

	// do not process special flows
	if (flow_.special == 0){
		// Call the python script
		pymodify();
		// Check if the current record is to be deleted
		if (out_ == 0) {return;}
	}
	// Write flow
	if (write(outPipe_, &flow_, recordSize_) < 0) {
		std::cout << name_ << ": " << "error writing record" << std::endl;
		stop_ = true;
		return;
	}
}

/**
 * pymodify()
 * -----
 * Brief: 	pymodify has to be implemented and overwritten in python.
 * 			The function can call modfify() to modify flow attributes.
 *
 */

void
FlowModifier::
pymodify() {
	//empty
}

/**
 * Modifies a flow according to the parameters passed from the python code
 */
inline void
FlowModifier::
modify(short out, uint32_t _addr, uint32_t _dstAddr,
		uint16_t _port, uint16_t _dstPort,
		uint64_t _dPkts, uint64_t _dOctets,
		uint64_t _first, uint64_t _last,
		uint8_t _tcpFlags, uint8_t _prot) {
	out_=out;
	if (out_ > 0){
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
}



/**
 * Used to allow c++ functions to be redefined by python function and still be called from c++.
 */
struct FlowModifierWrap : FlowModifier
{
	FlowModifierWrap(PyObject* self_, char* in_, char* out_)
        : FlowModifier(in_, out_), self(self_) {}
    void pymodify() { call_method<void>(self, "pymodify"); }
    PyObject* self;
};


/**
 * Creates the ND and handles filenames passed by the console also does all the python extending.
 *
 * Use:	./FlowModifier inPipe outPipe script.py
 *
 * Sample Python Script:
 * ----------------------------------
 *	def pymodify( ref ):
 *	    if ref.get_addr1() == 129:
 *	        ref.modify(ref.addr,...)
 *	        return
 *	    elif ref.get_addr1() == 131:
 *	        ref.modify(ref.addr,...)
 *	        return
 * ----------------------------------
 * \return int value
 */
int main(int argc, char *argv[]) {
	if (argc < 4) {
		std::cout << "Incorrect arguments... Usage: " << argv[0] << " inPipe outPipe script.py" << std::endl;
		return 1;
	}

	static char pyProgramName[] = "FlowModifier";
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
    main_namespace["FlowModifier"] = class_<FlowModifier, FlowModifierWrap, boost::noncopyable>("FlowModifier", init<char*, char*>())
								.def("get_addr", &FlowModifier::get_addr)
								.def("get_dstAddr", &FlowModifier::get_dstAddr)
    							.def("get_dPkts", &FlowModifier::get_dPkts)
    							.def("get_dOctets", &FlowModifier::get_dOctets)
								.def("get_port", &FlowModifier::get_port)
								.def("get_dstPort", &FlowModifier::get_dstPort)
								.def("get_tcpFlags", &FlowModifier::get_tcpFlags)
								.def("get_prot", &FlowModifier::get_prot)
								.def("get_start", &FlowModifier::get_start)
								.def("get_end", &FlowModifier::get_end)

								.def("get_addr1", &FlowModifier::get_addr1)
								.def("get_addr2", &FlowModifier::get_addr2)
								.def("get_addr3", &FlowModifier::get_addr3)
								.def("get_addr4", &FlowModifier::get_addr4)

								.def("get_dstAddr1", &FlowModifier::get_dstAddr1)
								.def("get_dstAddr2", &FlowModifier::get_dstAddr2)
								.def("get_dstAddr3", &FlowModifier::get_dstAddr3)
								.def("get_dstAddr4", &FlowModifier::get_dstAddr4)

								.def("ipToInt", &FlowModifier::ipToInt)

    							.def("run", &FlowModifier::run)
    							.def("pymodify", &FlowModifierWrap::pymodify)
    							.def("modify", &FlowModifier::modify)
    							;


	// Read the script to the Buffer
    std::string line;
    std::string scriptBuffer;
    std::ifstream textstream (argv[3]);
    while (std::getline(textstream, line)) {
    	scriptBuffer += line;
    	scriptBuffer += '\n';
    }
    textstream.close();

	try {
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

    	// Create NewModifier Object as defined above
    	object NewModifier = main_namespace["Modifier"];
    	object py_modifier = NewModifier((std::string)argv[1], (std::string)argv[2]);

    	// Cast the Object to an instance of FlowModifier
    	FlowModifier& py = extract<FlowModifier&>(py_modifier) BOOST_EXTRACT_WORKAROUND;

    	// Run the FlowModifier
    	py.run();

	} catch( error_already_set ) {
		PyErr_Print();
	}

}
