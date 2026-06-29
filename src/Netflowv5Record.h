/**
 * \class flame::Netflowv5Record
 * \brief 	Structure to store a Netflowv5 flow record.
 *
 * Structure to store a NetflowV5 flow record.
 * All values are stored in host byte order. Padding fields are ignored.
 *
 *  \author David Benninger
 *  \date 23.10.2007
 *
 *  Distributed under the Gnu Public License version 2 or the modified
 *  BSD license (see file COPYING)
 */
#ifndef NETFLOWV5RECORD_H_
#define NETFLOWV5RECORD_H_

#include <stdint.h>

namespace flame {
struct Netflowv5Record {
	/// Source IPV4 address
	uint32_t addr;
	/// Destination IPV4 address
	uint32_t dstAddr;
	/// Nexthop IPV4 address
	uint32_t nextHop;
	/// SNMP input device index
	uint16_t input;
	/// SNMP output device index
	uint16_t output;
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
	/// Unused padding
	uint8_t pad1;
	/// TCP flags
	uint8_t tcpFlags;
	/// IP protocol number
	uint8_t prot;
	/// Type of service
	uint8_t tos;
	/// Source BGP autonomous system number
	uint16_t as;
	/// Destination BGP autonomous system number
	uint16_t dstAs;
	/// Source IPV4 mask (subnet mask in slash notation)
	uint8_t mask;
	/// Destination IPV4 mask (subnet mask in slash notation)
	uint8_t dstMask;
	/// Unused padding
	uint16_t pad2;

};
}

#endif /*NETFLOWV5RECORD_H_*/
