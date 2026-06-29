/**
 * \class flame::Netflowv9Header
 * \brief 	Structure to store a Netflowv9Header.
 *
 * Structure to store a Netflowv9Header. All values are stored in host byte order.
 * Use the header version field to determine which fields can be used.
 *
 * \author Daniela Brauckhoff
 * \date 13.10.2008
 *
 *  Distributed under the Gnu Public License version 2 or the modified
 *  BSD license (see file COPYING)
 */
#ifndef NETFLOWV9HEADER_H_
#define NETFLOWV9HEADER_H_

#include <stdint.h>

namespace flame {

struct Netflowv9Header {
	/// Header Version Field, must be 9
	uint16_t version;
	/// Number of FlowSet records (both template and data) in this packet
	uint16_t count;
	/// The time since the device was started, in milliseconds
	uint32_t sysUptime;
	/// The current time of the device, in seconds since 1970
	uint32_t unixSecs;
	/// Sequence number of this paket
	uint32_t packageSequence;
	/// Device identification
	uint32_t sourceId;
};

}

#endif /*NETFLOWV9HEADER_H_*/
