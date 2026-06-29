/**
 * \class flame::Netflowv9Record
 * \brief 	Structure to store a Netflowv9 flow record.
 *
 * Structure to store a Netflowv9 flow record. All values are stored in host byte order.
 * Padding fields are ignored.
 *
 * \author		David Benninger
 * \date		23.10.2007
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */

#ifndef NETFLOWV9RECORD_H_
#define NETFLOWV9RECORD_H_

#include <stdint.h>

namespace flame {
struct Netflowv9Record {
	/// Source IPV4 address
	uint32_t addr;
	/// Destination IPV4 address
	uint32_t dstAddr;
	/// Number of pakets in this flow
	uint32_t dPkts;
	/// Number of bytes in this flow
	uint32_t dOctets;
	/// Sysuptime value at start of this flow
	uint32_t first;
	/// Sysuptime value at end of this flow
	uint32_t last;
	/// Layer4 source port
	uint16_t port;
	/// Layer4 destination port
	uint16_t dstPort;
	/// TCP flags
	uint8_t tcpFlags;
	/// IP protocol number
	uint8_t prot;
};
}

#endif /*NETFLOWV9RECORD_H_*/
