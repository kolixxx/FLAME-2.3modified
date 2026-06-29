#include "MemAllocException.h"
#include "Buffer.h"
#include <stdlib.h>
#include <string.h>

using namespace flame;

/**
 *  Class constructor. Initialize the buffer with the default capacity and set position and
 *  limit to 0.
 *	\exception MemAllocException If buffer cannot be allocated.
 */
Buffer::Buffer() throw(MemAllocException){
	this->capacity = DEFAULT_CAPACITY;
	this->position = 0;
	this->limit = 0;
	this->data = (char *) calloc(1, this->capacity);
	if(this->data == NULL){
		throw MemAllocException("Failed to allocate buffer memory");
	}
}


/**
 *  Class constructor. Creates a buffer instance from a given character array.
 *  \param buffer 	pointer to an existing character array
 *  \param len 		length of the character array
 */
Buffer::Buffer(char * buffer, long len) {
	this->capacity = len;
	this->position = 0;
	this->limit = len;
	this->data = (char *) malloc(this->capacity);
	memcpy(this->data, buffer, len);
}

/**
 *  Class constructor. Initalize the buffer with this capacity.
 *  \param capacity 				the buffer capacity
 *	\exception MemAllocException 	If buffer cannot be allocated
 */
Buffer::Buffer(long capacity) throw(MemAllocException){
	this->capacity = capacity;
	this->position = 0;
	this->limit = 0;
	this->data = (char *) calloc(1, this->capacity);
	if(this->data == NULL){
		throw MemAllocException("Failed to allocate buffer memory");
	}
}

/**
 *  Class destructor. Free used memory.
 */
Buffer::~Buffer(){
	if(this->data != 0){
		free(this->data);
	}
}

