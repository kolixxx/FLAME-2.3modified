/**
 * \class flame::EndOfStreamException
 * \brief 	Thrown when end of stream has been reached.
 *
 * \author		Loris Siegenthaler
 * \date		23.10.2007
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */
#ifndef ENDOFSTREAMEXCEPTION_H_
#define ENDOFSTREAMEXCEPTION_H_

#include "NetflowException.h"

namespace flame {
class EndOfStreamException : public NetflowException{

public:
	EndOfStreamException(std::string message) : NetflowException(message) {}
	~EndOfStreamException() throw() {}
};
}

#endif /*ENDOFSTREAMEXCEPTION_H_*/
