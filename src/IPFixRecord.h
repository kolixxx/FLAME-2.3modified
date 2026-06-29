/**
 * \class flame::IPFixRecord
 * \brief 	Structure to store an IPFix flow record.
 *
 * Structure to store an IPFix flow record.
 * All values are stored in host byte order.
 * Padding fields are ignored.
 *
 * \author		Evelyn Leuenberger
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */
#ifndef IPFIXRECORD_H_
#define IPFIXRECORD_H_

#include <stdint.h>

namespace flame {
struct IPFixRecord {
	/// Source IPV4 address
	uint32_t addr;
	/// Destination IPV4 address
	uint32_t dstAddr;
	/// Number of pakets in this flow
	uint64_t dPkts;
	/// Number of bytes in this flow
	uint64_t dOctets;
	/// Sysuptime value at start of this flow
	uint64_t start;
	/// Sysuptime value at end of this flow
	uint64_t end;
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

#endif /*IPFIXRECORD_H_*/
