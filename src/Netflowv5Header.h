/**
 * \class flame::Netflowv5Header
 * \brief 	Structure to store a Netflowv5Header.
 *
 * Structure to store a Netflowv5Header. All values are stored in host byte order.
 * Use the header version field to determine which fields can be used.
 *
 * \author		David Benninger
 * \date		23.10.2007
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */
#ifndef NETFLOWV5HEADER_H_
#define NETFLOWV5HEADER_H_

#include <stdint.h>

namespace flame {

struct Netflowv5Header {
	/// Header Version Field, must be 5
	uint16_t version;
	/// Number of flows following this header
	uint16_t count;
	/// The time since the device was started, in milliseconds
	uint32_t sysUptime;
	/// The current time of the device, in seconds since 1970
	uint32_t unixSecs;
	/// The current time of the device, in nanoseconds since 1970
	uint32_t unixNSecs;
	/// Sequence counter value of total flows seen
	uint32_t flowSequence;
	/// Type of device
	uint8_t engineType;
	/// Slot number of the flow-switching engine
	uint8_t engineId;
};

}

#endif /*NETFLOWV5HEADER_H_*/
