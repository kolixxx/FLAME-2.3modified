/**
 * \class flame::NetflowException
 * \brief 	Base exception class for all exceptions in this library.
 *
 * \author		Loris Siegenthaler
 * \date		23.10.2007
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */
#ifndef NETFLOWEXCEPTION_H_
#define NETFLOWEXCEPTION_H_

#include <string>
#include <exception>
#include <iostream>

namespace flame {
class NetflowException : public std::exception {
public:
	NetflowException(std::string text) : message(text) {}
	virtual ~NetflowException() throw() {}
	virtual void report() const {
		std::cerr << this->message << std::endl;
	}
	virtual const char * what () const throw () {
		return this->message.c_str();
	}
protected:
	std::string message;
};
}

#endif /*NETFLOWEXCEPTION_H_*/
