/**
 * \class flame::HashedTable
 * \brief 	Hash table.
 *
 * Translated to C++:
 * -Loris Siegenthaler (l.siegenthaler@gmx.net)
 *
 * Hash table with void * as elements and char * with explicit length as keys.
 *\section general General
 * Hash table with void * as elements and char * with explicit length
 * as keys, which allows keys to be an arbitrarily length sequence of
 * bytes. For string keys, use 'strlen()' for the lenght argument.
 * Keys are copied on insertion.
 * NOTE: See warning at description of 'insert' below for a bad
 * problem with sizeof() used when specifying key sizes.
 *
 * \section specific Specific
 * As hash function we use hashlittle()/hashlittle2() from lookup3.cpp
 * by Bob Jenkins, May 2006, Public Domain. This is a very good and
 * fast hash function. See http://burtleburtle.net/bob/ for more info.
 *
 * This implementation can be compiled for 32-bit or 64-bit systems that
 * follow the ILP32 or LP64 programming model without modification.
 * This is based on the fact that the type long is 64 bit in LP64 and
 * but 32 bit in ILP32. With this, if compiled for 64-bit, the hash is
 * a 64-bit value, otherwise it is a 32-bit value.
 * The implementation is a pointer-table
 * and chained buckets. This gives the following space-overhead:
 *
 * Once per hash table:
 * In 64 bit code:  136 bytes
 * In 32 bit code:   88 bytes
 *
 * For each element:
 * In 64 bit code: 32 Bytes (due to 64-bit alignment)
 * In 32 bit code: 16 Bytes
 *
 * !!!From this considerations you can deduce that if you expect less than
 *    100 million elements in the table, it makes sense to compile
 *    it for 32 bit!
 *    Example:    2GB physical memory, memory limit per process 2GB
 *                in 32 Bit systems, no extra element space, 4 Byte key
 *    32bit:      You can store approx. 100 million elements
 *                (follows from: 100*10^6 * 16+4 Bytes ~ 1.9GB)
 *    64bit:      You can store approx. 50 million elements only!
 *                (follows from: 55*10^6 * 32+4 Bytes ~ 1.9GB)
 *
 * Different from many other implementations the table will
 * shrink when it gets sufficiently empty, see the constant
 * definitions.
 *
 * \section complexity Complexity
 \verbatim
  Complexity of operations   n: number of elements

   Operation					Complexity

   Constructor						1
   Deconstructor					n

   setAux                           1
   getAux                           1

   insert      					    n (worst) 1 (amortized)
   delete          				    n (worst) 1 (amortized)

   search                    	    1

   first                            1
   next                             1
   last                             1

   count(ht);                       1

   Search results and current iteration element:
   getLastElement                   1
   getLastKey                       1

   name                             1
   out                              n
   getMemoryFootprint               1

 \endverbatim
 *
 * \author 	Arno Wagner
 * \author	Bernhard Tellenbach (bernhard.tellenbach@airmail.ch) [Some changes and modifications]
 *
 *
 * Distributed under the Gnu Public License version 2 or the modified
 * BSD license (see file COPYING
 */
#ifndef HASHEDTABLE_H_
#define HASHEDTABLE_H_

#include "MemAllocException.h"
#include "InvalidDataException.h"

/// Set this compiler flag to enable pre- and postcondition checks
//#define HASHED_TABLE_DEBUG

namespace flame {

class HashedTable {
public:

	HashedTable(long capacity, char *name) throw(MemAllocException);
	~HashedTable();

	void setAux(void *aux);
	void * getAux();
	char * getTableName();

	long count() throw(InvalidDataException);

	void insert(void *e, char *k, long len) throw(MemAllocException, InvalidDataException);
	void remove(char *k, long len) throw(MemAllocException, InvalidDataException);
	void removeIfTrue(int ( *test_and_free )( void *element )) throw(MemAllocException);
	void removeIfTrueExtended(int ( *test_and_free )( void *element, void* myObject ), void* myObject) throw(MemAllocException);

	int search(char *k, long len);
	void * getLastElement();
	char * getLastKey();
	long getLastLen();

	void first();
	void next() throw(InvalidDataException);
	int last();

	long hashCode(char *k, long len);
	void rehash(long new_size) throw(MemAllocException);

	char * out();

	size_t getMemoryFootprint();

	void getCollisionStatistics(double *avg_p, long *max_p, long *min_p);

	char * astrcat(char *a, char *b);
	char * key_to_str(char *k, long len);

	void registerDeallocateElementFunction(void(*deallocateElementFunction)(void*));

private:

	/* menory management and thresholds for table shrink and grow */
	static const long HASHED_TABLE_CAPACITY_DEFAULT = 64;
	static const long HASHED_TABLE_CAPACITY_MIN = 64;
	static constexpr double HASHED_TABLE_LOAD_MAX = 0.9;
	static constexpr double HASHED_TABLE_ENLARGE_FACTOR = 1.5;
	static constexpr double HASHED_TABLE_LOAD_MIN = 0.125;
	static constexpr double HASHED_TABLE_SHRINK_FACTOR = 4.0;

#ifdef HASHED_TABLE_DEBUG
	long explicit_count();
#endif
	void (*deallocateElementFunction)(void*);

	char * tableName;
	void * aux;
	long elementCount;
	void * lastElement;
	char * lastKey;
	long lastLen;
	struct HashedTableBucket * * tbl;
	long capacity; //  < * size of storage >
	/* traversal */
	struct HashedTableBucket * traversal_position;
	long traversalIndex;
	long traversalCount;
	int traversal_modified;

	/* table management */
	size_t allocatedBytes;

};

/// Internal data structure
struct HashedTableBucket {
	void * element;
	char * key;
	long len;
	struct HashedTableBucket * next;
	HashedTableBucket(): element(NULL), key(NULL), len(0), next(NULL){};

};

}

#endif /*HASHEDTABLE_H_*/

