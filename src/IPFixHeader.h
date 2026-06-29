/**
 * \class flame::IPFixHeader
 * \brief 	Structure to store a IPFixHeader.
 *
 * Structure to store a IPFixHeader. All values are stored in host byte order.
 * Use the header version field to determine which fields can be used.
 *
 * \author Evelyn Leuenberger
 *
 *  Distributed under the Gnu Public License version 2 or the modified
 *  BSD license (see file COPYING)
 */
#ifndef IPFixHEADER_H_
#define IPFixHEADER_H_

#include <stdint.h>

namespace flame {

struct IPFixHeader {
	/// Header Version Field, must be 10
	uint16_t version;
	/// Number of octets in the message
	uint16_t length;
	/// Export time in seconds since 1 January 1970 at 0000 UTC
	uint32_t exportTime;
	/// Number of records in data set
	uint32_t sequenceNumber;
	/// Device identification
	uint32_t observationDomainID;
};

}

#endif /*IPFixHEADER_H_*/
