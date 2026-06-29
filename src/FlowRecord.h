/**
 * \class flame::FlowRecord
 * \brief 	Structure to store an flow records in an internal format.
 *
 * Structure to store an flow records in an internal format.
 * All values are stored in host byte order. Padding fields are ignored.
 *
 * \author		Daniela Brauckhoff
 * \date		26.09.2008
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */
#ifndef FLOWRECORD_H_
#define FLOWRECORD_H_

#include <stdint.h>

namespace flame {

struct FlowRecord {
	/// Source IPV4 address
	uint32_t addr;
	/// Destination IPV4 address
	uint32_t dstAddr;
	/// Layer4 source port
	uint16_t port;
	/// Layer4 destination port
	uint16_t dstPort;
	/// IP protocol number
	uint8_t prot;
	/// Number of pakets in this flow
	uint64_t dPkts;
	/// Number of bytes in this flow
	uint64_t dOctets;
	/// Ms since 1970 at start of this flow
	uint64_t first;
	/// Ms since 1970 at end of this flow
	uint64_t last;
	/// TCP flags
	uint8_t tcpFlags;
	// Marks if record has some special function
	uint8_t special;
	// Defines length (in bytes) of bulk data that follows special record
	uint16_t length;
};
}

#endif /*FLOWRECORD_H_*/
