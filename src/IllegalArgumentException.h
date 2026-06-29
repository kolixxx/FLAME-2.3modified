/**
 * \class flame::IllegalArgumentException
 * \brief 	Thrown when a argument violates a precondition.
 *
 * \author Loris Siegenthaler
 * \date 23.10.2007
 *
 *  Distributed under the Gnu Public License version 2 or the modified
 *  BSD license (see file COPYING)
 */
#ifndef ILLEGALARGUMENTEXCEPTION_H_
#define ILLEGALARGUMENTEXCEPTION_H_

#include "NetflowException.h"

namespace flame {
class IllegalArgumentException : public NetflowException{

public:
	IllegalArgumentException() : NetflowException("UnknownIllegalArgumentException") {
	}

	IllegalArgumentException(std::string message) : NetflowException(message) {
	}

	~IllegalArgumentException() throw() {}
};
}

#endif /*ILLEGALARGUMENTEXCEPTION_H_*/
