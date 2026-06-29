/**
 * \class flame::InvalidDataException
 * \brief 	Thrown when the source data does not correspond to the Netflow specification.
 *
 * \author Loris Siegenthaler
 * \date 23.10.2007
 *
 *  Distributed under the Gnu Public License version 2 or the modified
 *  BSD license (see file COPYING)
 */
#ifndef INVALIDDATAEXCEPTION_H_
#define INVALIDDATAEXCEPTION_H_

#include "NetflowException.h"

namespace flame {
class InvalidDataException : public NetflowException{

public:
	InvalidDataException(std::string message) : NetflowException(message) {}
	~InvalidDataException() throw() {}
};
}

#endif /*INVALIDDATAEXCEPTION_H_*/
