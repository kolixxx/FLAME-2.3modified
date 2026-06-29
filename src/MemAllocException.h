/**
 * \class flame::MemAllocException
 * \brief 	Thrown when memory allocation with malloc failed.
 *
 *  \author Loris Siegenthaler
 *  \date 23.10.2007
 *
 *  Distributed under the Gnu Public License version 2 or the modified
 *  BSD license (see file COPYING)
 */
#ifndef MEMALLOCEXCEPTION_H_
#define MEMALLOCEXCEPTION_H_

#include "NetflowException.h"

namespace flame {
class MemAllocException : public NetflowException{

public:
	MemAllocException(std::string message) : NetflowException(message) {}
	~MemAllocException() throw() {}
};
}

#endif /*MEMALLOCEXCEPTION_H_*/
