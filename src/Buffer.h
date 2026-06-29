/**
 * \class flame::Buffer
 * \brief 	The buffer class provides transparent memory allocation and supports resizing.
 *
 * The buffer class provides transparent memory allocation and supports resizing.
 * You should allocate Buffer objects on the stack, to make sure the memory
 * it allocates on the heap is free'ed after use.
 *
 * All methods do only throw IllegalArgumentExceptions if the BUFFER_DEBUG compiler
 * flag is enabled!
 *
 * \section internals Internals
 * A buffer consists of a character array on the heap with a length of getCapacity(),
 * a read position to point to the beginning of previously written data and
 * a write position to point to the end of the written data.
 *
 * Both position indexes are relative to the beginning of the char array.
 * That means that after object creation, the read and write positions
 * are 0.
 *
 *
 * \section write Write
 * -# Let the buffer adjust his capacity by calling resizeIfTooSmall().
 * -# Obtain a character pointer to the current write position using getWritePointer().
 * -# Write your bytes to the buffer
 * -# Increment the limit by the number of bytes written (incrementLimit())
 *
 * \section read Read
 * -# Get the number of bytes available by calling getAvailable()
 * -# Get the read pointer with getPointer()
 * -# Read your bytes
 * -# Increment the position by the number of bytes read (incrementPosition())
 *
 * \author Loris Siegenthaler
 * \date 16.10.2007
 *
 *  Distributed under the Gnu Public License version 2 or the modified
 *  BSD license (see file COPYING)
 */
#ifndef BUFFER_H_
#define BUFFER_H_

// Switch for checking pre-conditions:
//#define BUFFER_DEBUG

#include <stdlib.h>
#include "MemAllocException.h"
#include "IllegalArgumentException.h"

namespace flame {

class Buffer {

public:
	Buffer() throw(MemAllocException);
	Buffer(long capacity) throw(MemAllocException);
	Buffer(char * buffer, long len);
	~Buffer();

	/**
	 * Returns the capacity of the buffer.
	 *\return long 	buffer capacity
	 */
	long getCapacity() const {
		return this->capacity;
	}

	/**
	 * Returns the current read position.
	 * \return long current read position
	 */
	long getPosition() const {
		return this->position;
	}

	/**
	 *	Sets the current read position.
	 *	\param position 					the new read position
	 *	\exception IllegalArgumentException If illegal new read position.
	 */
	void setPosition(long position) throw (IllegalArgumentException) {
#ifdef BUFFER_DEBUG
		if (position > this->capacity || position < 0) {
			throw IllegalArgumentException("New position after capacity or minus!");
		}
#endif
		this->position = position;
	}

	/**
	 * Adds increment to the position.
	 * \param increment 					increment to be added to the current read position
	 *\exception IllegalArgumentException 	If Illegal new read position
	 */
	void incrementPosition(long increment) throw(IllegalArgumentException) {
#ifdef BUFFER_DEBUG
		if (position + increment > this->capacity) {
			throw IllegalArgumentException("New position after capacity!");
		}
#endif
		this->position += increment;
	}

	/**
	 * Subtracts decrement from the position.
	 * \param decrement 					decrement to be substracted from the current read possition
	 * \exception IllegalArgumentException If illegal new read position
	 */
	void decrementPosition(long decrement) throw(IllegalArgumentException) {
#ifdef BUFFER_DEBUG
		if (position - decrement < 0) {
			throw IllegalArgumentException("New position less than 0!");
		}
#endif
		this->position -= decrement;
	}

	/**
	 * Adds increment to the limit.
	 * \param increment 					increment to the current limit
	 * \exception IllegalArgumentException 	If new limit higher than capacity
	 */
	void incrementLimit(long increment) throw(IllegalArgumentException) {
#ifdef BUFFER_DEBUG
		if (limit + increment > this->capacity) {
			throw IllegalArgumentException("New limit after capacity!");
		}
#endif
		this->limit += increment;
	}

	/**
	 * Subtracts decrement from the limit.
	 * \param decrement 					decrement to the current limit
	 *\exception IllegalArgumentException 	If new limit smaller than 0
	 */
	void decrementLimit(long decrement) throw(IllegalArgumentException) {
#ifdef BUFFER_DEBUG
		if (limit - decrement < 0) {
			throw IllegalArgumentException("New limit less than 0!");
		}
#endif
		this->limit -= decrement;
	}

	/**
	 * Sets the lowest index of invalid data.
	 * \param limit 						new limit.
	 * \exception IllegalArgumentException 	If new limit after capacity or smaller than 0
	 */
	void setLimit(long limit) throw(IllegalArgumentException) {
#ifdef BUFFER_DEBUG
		if (limit > this->capacity || limit < 0) {
			throw IllegalArgumentException("New limit after capacity!");
		}
#endif
		this->limit = limit;
	}

	/**
	 * Returns the lowest index of invalid data which means that valid data is from position
	 * to limit - 1.
	 * \return long 	lowest invalid index
	 */
	long getLimit() const {
		return this->limit;
	}

	/**
	 * Returns a character pointer to the current read position.
	 * \return char * 	current read position
	 */
	char * getPointer() const {
		return this->data + this->position;
	}

	/**
	 * Returns a character pointer to the current write position.
	 * \return char * 	current write position
	 */
	char * getWritePointer() const {
		return this->data + this->limit;
	}

	/**
	 * Returns the number of bytes that can be read starting from getPointer().
	 * \return long 	number of bytes to read
	 */
	long getAvailable() const {
		return this->limit - this->position;
	}

	/**
	 * Returns the maximum number of bytes that can be written.
	 * \return long 	number of bytes that can be written
	 */
	long getWriteable() const {
		return this->capacity - this->limit;
	}

	/**
	 * Adjusts the buffer capacity if bytesToWrite > getWriteable().
	 * \param bytesToWrite 					number of bytes.
	 * \exception MemAllocException 		If memory could not be allocated.
	 * \exception IllegalArgumentException 	If bytesToWrite is less than 0.
	 */
	void resizeIfTooSmall(long bytesToWrite) throw(MemAllocException, IllegalArgumentException) {
#ifdef BUFFER_DEBUG
		if(bytesToWrite < 0) {
			throw IllegalArgumentException("bytesToWrite is < 0!");
		}
#endif
		if (bytesToWrite > getWriteable()) {
			resize(getCapacity() + (bytesToWrite - getWriteable()));
		}
	}

	/**
	 * Changes the buffer size to newSize.
	 * \param newSize 						new size of the buffer
	 * \exception MemAllocException 		If memory could not be allocated
	 * \exception IllegalArgumentException 	If newSize is below 0
	 */
	void resize(long newSize) throw(MemAllocException, IllegalArgumentException) {
#ifdef BUFFER_DEBUG
		if(newSize < 0) {
			throw IllegalArgumentException("newSize below 0!");
		}
#endif
		this->data = (char *) realloc(this->data, newSize);
		if(this->data == NULL && newSize != 0) {
			throw MemAllocException("Failed to resize buffer memory");
		}
		this->capacity = newSize;
	}

private:
const static long DEFAULT_CAPACITY = 1024;

long capacity;
long position;
long limit;
char * data;

};

}

#endif /*BUFFER_H_*/
