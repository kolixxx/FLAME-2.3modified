/**
 * \class flame::FileException
 * \brief 	Thrown when a file IO error occured.
 *
 * \author		Loris Siegenthaler
 * \date		23.10.2007
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */
#ifndef FILEEXCEPTION_H_
#define FILEEXCEPTION_H_

#include "NetflowException.h"

namespace flame {
class FileException : public NetflowException {

public:
	FileException(std::string message) : NetflowException(message) {}
	~FileException() throw() {}
};
}

#endif /*FILEEXCEPTION_H_*/

