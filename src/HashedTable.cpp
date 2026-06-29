#include "lookup3.h"
#include "HashedTable.h"
#include "MemAllocException.h"
#include "InvalidDataException.h"
#include <iostream>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <limits.h>
#include <time.h>
#include <sys/time.h>

using namespace flame;

/**
 * Class constructor. Returns a fully initialised hash-table instance.
 * If a capacity is passed the constructor will pre-allocates space for a specific number
 * of elements and can be used if it is already known that a
 * specific, large number of elements will be added and will avoid
 * re-hashing until the given capacity is filled.  Note that a
 * single call to 'delete' will shrink the table if it is larger
 * than the shrink-threshold.
 * Time/Space complexity of the first function os O(1), of the
 * second function O(n).
 * \param capacity 				the capacity of the hash table
 * \param name 					the name of this hash table
 * \exception MemAllocException If memory could not be allocated
 */
HashedTable::HashedTable(long capacity = HASHED_TABLE_CAPACITY_DEFAULT, char *name = "") throw(MemAllocException)
{
	/* Creates table with default capacity */
	this->elementCount = 0;
	this->lastElement = NULL;
	this->lastKey = NULL;
	this->lastLen = 0;
	this->deallocateElementFunction = 0;
	this->capacity = capacity;
	this->tableName = name;
	this->allocatedBytes = sizeof(this);
	this->traversal_modified = 0;

	/* creates table with specified capacity c >= 0 */
	if ( (sizeof(long) == 4 && sizeof(void *) == 4 ) || (sizeof(long) == 8
			&& sizeof(void *) == 8 )) {
		//  * no problem, you have ILP32 or LP64
	} else {
		throw MemAllocException("HashedTable: sizeof(pointer)!=sizeof(long)\n \
				You are (probably) not working on a ILP32 or LP64 system.\n \
				Aborting.");
	}

	if (capacity < HASHED_TABLE_CAPACITY_MIN) {
		this->capacity = HASHED_TABLE_CAPACITY_MIN;
	}
	this->tbl = new HashedTableBucket*[this->capacity];
	if (this->tbl == NULL) {
		throw MemAllocException("Failed to allocate memory for HashedTable buckets");
	}
	for(long i = 0; i<this->capacity;i++)
		this->tbl[i]=NULL;
}
/**
 * Method to register a callback which is call in deconstructor to free the memory used
 * by the stored elements.
 * \param deallocateElementFunction 	function to deallocate.
 */
void HashedTable::registerDeallocateElementFunction(void(*deallocateElementFunction)(void*)){
	this->deallocateElementFunction = deallocateElementFunction;
}

/**
 * Class destructor. Frees all memory allocated by keys and the table itself.
 * It also calls the function registered
 * on all elements. If no deallocateElement function is registered, elements will be left
 * alone. Destruction needs to iterate over all elements and has therefore
 * time complexity O(n).
 */
HashedTable::~HashedTable()
{
	struct  HashedTableBucket   * b;
	long                           i;

	/* free all buckets, keys and optionally elements */
	i = 0;
	for( i = 0; i < this->capacity; i++ )
	{
    /* find a table entry that is valid
		and remove all elements          */
		while( this->tbl[ i ] != NULL )
		{
			b = this->tbl[ i ];
			this->tbl[ i ] = b->next;
			//* free key
			delete [] b->key;
			if( this->deallocateElementFunction != NULL )
			{
				//* freeElement
				this->deallocateElementFunction(b->element);
			}
			// * free bucket
			delete b ;
		}
	}
	delete [] this->tbl;
}

/**
 * Sets the auxiliary pointer. It can, e.g. be used to point to an additional descriptor block. This pointer is a pure storage facility, the collection does not even look at it internally.
 * \param aux 	for example a struct width additional information attached
 */
void HashedTable::setAux(void *aux) {
	this->aux = aux;
}

/**
 * \brief Returns the auxiliary pointer.
 * \return void * 	auxiliary pointer
 */
void * HashedTable::getAux() {
	return (this->aux );
}

/**
 * Returns the number of keys in the table. Space complexity is always constant,
 * time complexity is always linear in the number of elements in the table.
 * \exception InvalidDataException If a postcondition violation occurs
 * \return long 	number of keys
 */
long HashedTable::count() throw (InvalidDataException){

#ifdef HASHED_TABLE_DEBUG
	if( this->elementCount != this->explicit_count() )
		throw InvalidDataException("HashedTable: postcondition violation in count()");
#endif
	return (this->elementCount );
}

/**
 * Returns the last element in the table.
 * \return void * 	last hash table element
 */
void * HashedTable::getLastElement() {
	return (this->lastElement );
}

/**
 * Returns the last key in the table.
 * \return char * 	last key in the table
 */
char * HashedTable::getLastKey() {
	return (this->lastKey );
}

/**
 * The length of the last key.
 * \return long value
 */
long HashedTable::getLastLen() {
	return (this->lastLen );
}

/**
 * Insert an Element, Key pair.
 * In order to add a key/element-pair, call 'insert' with a
 * pointer to the element as second argument (may be NULL or any
 * arbitrary value that fits into a void *), third argument key
 * as char * and 4th argument lenght of the key. The key will be
 * copied on insertion and cannot be changed later.  This is
 * needed to ensure table consistency. Keys do not need to have
 * a trailing \\0 or indeed be strings. They are regarded as byte
 * sequence of the given length by the table code. Elements may
 * be changed while they are in the table, since the table code
 * does not look at the element value (exception: destruction),
 * however element-pointers (the value of the 'vp'-argument) are
 * static. To change them, insert again with the same key and
 * different 'vp'-value. It is legal to misuse the 'vp' argument
 * to e.gh. store integer values with the same footprint.
 * If the key argument of a call to 'insert', is already in the table,
 * the old key and element pointers are overwritten. Note that it
 * is perfectly legal to overwrite existing keys in this way.
 * In order to use a non-'char*' value as key, use the following
 * syntax (example for a 'double'-key and no element):
 *
 *             double d;
 *             ...
 *             ht.insert(NULL, (char *)&d, sizeof(d));
 *
 * Space complexity of insertion is amortized O(1). If you
 * hit a re-hash (automatic table enlargement) threshold, the base
 * table will be enlarged, resulting in a temporary allocation
 * of 2*n*sizeof(void *) (2 = default enlarge factor) memory,
 * followed by freeing the old base table, i.e. n*sizeof(void *)
 * memory. Time complexity is amortized O(1), but can be O(n) when
 * a re-hash is needed for this particular insertion.
 * Predefined threshold for table enlargement is a load-factor of
 * 1 and an increase factor of 2. These numbers static can be
 * adjusted below. Adjustment at run-time is not possible.
 *
 * WARNING: Some compilers (e.g. gcc) pad structs,
 * and possibly fields in structs e.g. to the next multiple of 4.
 * If that happens a key comprised of a struct will contain
 * extra, unused bytes within its memory area! If they are
 * reliably set to zero (calloc, static data) it will work
 * nonetheless. However when the key is located in function-
 * local data on the stack, these bytes can change arbitrarily,
 * leading to keys that seemingly do not match themselves.
 * Arrays/strings with fixed lenght may also be affected.
 *
 * Solution: Never, ever put keys that are structs in function-local
 * non-static variables.
 *
 * \param e 						pointer to the element to be inserted
 * \param k 						key for the element to insert
 * \param len 						length of the key
 * \exception InvalidDataException 	If a postcondition violation occurs
 * \exception MemAllocException 	If memory could not be allocated
 */
void HashedTable::insert(void *e, char *k, long len) throw(MemAllocException, InvalidDataException){
	struct HashedTableBucket * new2, *pos;
	long i;

#ifdef HASHED_TABLE_DEBUG
	long oldcount = this->count();
	long newcount = this->search(k, len )? this->count():this->count()+1;
#endif

	/* increase size if load-factor exceeded */
	if (this->elementCount > (this->capacity * HASHED_TABLE_LOAD_MAX )) {
		try{
			long new_capacity = (long) ( (double) this->capacity * HASHED_TABLE_ENLARGE_FACTOR);
			if( new_capacity <= this->capacity){
				throw InvalidDataException("HashedTable: precondition violation in insert(): enlarge with new_capacity <= this->capacity!");
			}
			rehash( new_capacity );
		}catch(MemAllocException const& e){
			throw e;
		}

	}

	/* i is array position */
	i = ldiv( this->hashCode(k, len ), this->capacity ).rem;

	/* search key in linked list at position i */
	pos = this->tbl[ i ];
	while (pos != NULL && (pos->len != len || memcmp(pos->key, k, len) != 0 )) {
		pos = pos->next;
	}
	if (pos == NULL || pos->len != len || memcmp(pos->key, k, len) != 0) {
		/* was not present: insert as new first element */
		new2 = new HashedTableBucket;
		if (new2 == NULL) {
			throw MemAllocException("Failed to allocate memory for HashedTable insert, struct allocation");
		}
		this->allocatedBytes += sizeof(struct HashedTableBucket);

		new2->len = len;
		new2->key = new char [len];
		if (new2->key == NULL) {
			throw MemAllocException("Failed to allocate memory for HashedTable insert, key copying");
		}
		this->allocatedBytes += len;

		memcpy(new2->key, k, len);
		new2->element = e;
		new2->next = this->tbl[ i ];
		this->tbl[ i ] = new2;
		this->elementCount++;
	} else {
		/* present. overwrite. Don't forget to free the old key!
		 * The bucket can be reused. Key memory can be reused
		 * if the size is unchanged. (Probably too restrictive.)
		 */
		if (len != pos->len) {
			this->allocatedBytes -= pos->len;
			delete [] pos->key;
			pos->len = len;
			pos->key = new char [len];
			if (pos->key == NULL) {
				throw MemAllocException("Failed to allocate memory for HashedTable insert, key copying");
			}
			this->allocatedBytes += len;
		}
		memcpy(pos->key, k, len);
		pos->element = e;
	}

#ifdef HASHED_TABLE_DEBUG
	this->traversal_modified = 1;
	{
		if( this->count() != newcount )
		{
			throw InvalidDataException("HashedTable: postcondition violation in insert() oldcount != newcount");
		}
		if( !this->search(k, len ) )
		{
			throw InvalidDataException("HashedTable: postcondition violation in insert() key was not inserted");
		}
	}
#endif

}

/**
 * Deletes a key from the hashtable. The key need not be contained.
 *
 * Deletion of an element frees the storage for the key and the
 * bucket. The key-argument is used analog to insertion. Elements
 * are not freed, the table just forgets the pointer value given
 * on insertion.
 *
 * Space complexity is O(1), except when shrinking the base table.
 * Then it is n*sizeof(void *) temporary allocation for the
 * default parameters.
 * Time complexity is amortized O(1).  If the number of elements
 * hits a shrink-threshold, the base-table is shrunk by a default
 * factor of .125 and rehashing takes place, which has a time
 * complexity of O(n).
 *
 * NOTE: Read warning at description of 'insert'!
 *
 * \param k 						key of the element to delete.
 * \param len	 					length of the key.
 * \exception InvalidDataException 	If a postcondition violation occurs
 * \exception MemAllocException 	If memory could not be allocated
 */
void HashedTable::remove(char *k, long len) throw(MemAllocException, InvalidDataException){

	struct HashedTableBucket * b, *ba;
	long i;

#ifdef HASHED_TABLE_DEBUG
	long oldcount = this->count();
	long newcount = this->search(k, len )?this->count()-1:this->count();
#endif

	i = ldiv( this->hashCode(k, len ), this->capacity ).rem;
	b = this->tbl[ i ];

	if (b != NULL) {
		/* search key in linked list
		 *   need only delete it if present
		 */
		if (b->len == len && memcmp(b->key, k, len) == 0) {
			/* Match in first position. Special case. */
			this->elementCount--;
			this->tbl[ i ] = b->next;
			delete [] b->key;
			this->allocatedBytes -= len;
			delete b;
			this->allocatedBytes -= sizeof(struct HashedTableBucket);
		} else {
			/* search key  */
			ba = b;
			b = b->next;
			while (b != NULL && (b->len != len || memcmp(b->key, k, len) != 0 )) {
				ba = b;
				b = b->next;
			}
			if (b != NULL) {
				/* Found it. Remove now. General case.       */
				this->elementCount--;
				ba->next = b->next;
				delete [] b->key;
				this->allocatedBytes -= len;
				delete b;
				this->allocatedBytes -= sizeof(struct HashedTableBucket);
			}
		}

		/* Lets see wether our table is mostky empty space. Shrink if so.  */
		if( this->elementCount / (double)this->capacity < HASHED_TABLE_LOAD_MIN && this->elementCount > HASHED_TABLE_CAPACITY_MIN )
		{
			try{
				if( this->capacity / HASHED_TABLE_SHRINK_FACTOR > HASHED_TABLE_CAPACITY_MIN ){
								long new_capacity = (long)((double)this->capacity / HASHED_TABLE_SHRINK_FACTOR);
								if( new_capacity >= this->capacity){
									throw InvalidDataException("HashedTable: precondition violation in insert(): shrink with new_capacity >= this->capacity!");
								}
								rehash( new_capacity );
							}
							else{
								rehash(HASHED_TABLE_CAPACITY_MIN );
							}
			}catch(MemAllocException const& e){
				throw e;
			}


		}
	}

#ifdef HASHED_TABLE_DEBUG
	this->traversal_modified = 1;
	{
		if( this->count() != newcount )
		{
			throw InvalidDataException("HashedTable: postcondition violation in remove() oldcount != newcount");
		}
		if( this->search(k, len ) )
		{
			throw InvalidDataException("HashedTable: postcondition violation in remove() key was not deleted");
		}
	}
#endif
}

/**
 * Deletes all entries from the hash table where test_and_free returns 1.
 * test_and_free should free the memory space allocated for these elements.
 *
 * Deletion of all elements for which the function passed in the
 * second argument returns true. The passed function is called for
 * each element in the hash table. The type of the function has to be:
 *
 * int (*funct_name)(void * ptr);
 *
 * The callback function gets a pointer to the current element and has
 * to return 1 if it has to be deleted and 0 if not! Additonally, if the
 * function returns 1 (removing the element), it has
 * to free any memory that has ev. been allocated for the current element
 *
 * Time complexity is O(n).
 *
 * \param test_and_free 		callback function
 * \exception MemAllocException If memory could not be allocated.
 */
void HashedTable::removeIfTrue(int ( *test_and_free )( void *element )) throw(MemAllocException){

	struct HashedTableBucket * b, *ba;
	long i;
	i = 0;

	while (i != this->capacity) {
		if (this->tbl[ i ] != NULL) {
			b = this->tbl[ i ];
			while (this->tbl[ i ] != NULL && test_and_free(b->element) ) {

				/* Special case, delete first element(s) in the chain */
				this->elementCount--;
				this->tbl[ i ] = b->next;
				delete [] b->key;
				this->allocatedBytes -= b->len;
				delete b;
				this->allocatedBytes -= sizeof(struct HashedTableBucket);
				b = this->tbl[ i ];

			}
			if (this->tbl[ i ] != NULL && ( this->tbl[ i ] )->next != NULL) {
				ba = this->tbl[ i ];
				b = ba->next;
				while (b != NULL) {
					if (test_and_free(b->element) ) {
						/* If test_and_free returns 1, remove it.         */
						this->elementCount--;
						ba->next = b->next;
						delete [] b->key;
						this->allocatedBytes -= b->len;
						delete b;
						this->allocatedBytes
								-= sizeof(struct HashedTableBucket);
						b = ba->next;
					} else {
						/* don't delete it, just advance */
						ba = b;
						b = b->next;
					}
				}
			}
		}
		i++;
	}

	/* Now do a rehash if necessary */
	if( this->elementCount / (double)this->capacity < HASHED_TABLE_LOAD_MIN && this->elementCount > HASHED_TABLE_CAPACITY_MIN )
	{
		try{
			if( (double)this->capacity / HASHED_TABLE_SHRINK_FACTOR > HASHED_TABLE_CAPACITY_MIN ){
							long new_capacity = (long)((double)this->capacity / HASHED_TABLE_SHRINK_FACTOR);
							if( new_capacity >= this->capacity){
								throw InvalidDataException("HashedTable: precondition violation in insert(): shrink with new_capacity >= this->capacity!");
							}
							rehash( new_capacity );
						}
						else{
							rehash(HASHED_TABLE_CAPACITY_MIN );
						}
		}catch(MemAllocException const& e){
			throw e;
		}
	}
}

/**
 * Deletes all entries from the hash table where test_and_free returns 1.
 * test_and_free should free the memory space allocated for these elements.
 *
 * Deletion of all elements for which the function passed in the
 * second argument returns true. The passed function is called for
 * each element in the hash table. The type of the function has to be:
 *
 * int (*funct_name)(void * element, void* myObject);
 *
 * The callback function gets a pointer to the current element and
 * a pointer to an object that the user supplied to the removeIfTrueExtended function.
 * The callback function has to return 1 if the element has to be deleted and 0 if not!
 * Additonally, if the function returns 1 (removing the element), it has
 * to free any memory that has ev. been allocated for the current element
 *
 * Time complexity is O(n).
 *
 * \param test_and_free 		callback function
 * \param myObject 				pointer to an arbitrary 'object' that is passed to the
 * 								callback function
 * \exception MemAllocException If memory could not be allocated
 */
void HashedTable::removeIfTrueExtended(int ( *test_and_free )( void *element, void* myObject ), void* myObject) throw(MemAllocException){

	struct HashedTableBucket * b, *ba;
	long i;
	i = 0;

	while (i != this->capacity) {
		if (this->tbl[ i ] != NULL) {
			b = this->tbl[ i ];
			while (this->tbl[ i ] != NULL && test_and_free(b->element, myObject) ) {

				/* Special case, delete first element(s) in the chain */
				this->elementCount--;
				this->tbl[ i ] = b->next;
				delete [] b->key;
				this->allocatedBytes -= b->len;
				delete b;
				this->allocatedBytes -= sizeof(struct HashedTableBucket);
				b = this->tbl[ i ];

			}
			if (this->tbl[ i ] != NULL && ( this->tbl[ i ] )->next != NULL) {
				ba = this->tbl[ i ];
				b = ba->next;
				while (b != NULL) {
					if (test_and_free(b->element, myObject) ) {
						/* If test_and_free returns 1, remove it.         */
						this->elementCount--;
						ba->next = b->next;
						delete [] b->key;
						this->allocatedBytes -= b->len;
						delete b;
						this->allocatedBytes
								-= sizeof(struct HashedTableBucket);
						b = ba->next;
					} else {
						/* don't delete it, just advance */
						ba = b;
						b = b->next;
					}
				}
			}
		}
		i++;
	}

	/* Now do a rehash if necessary */
	if( this->elementCount / (double)this->capacity < HASHED_TABLE_LOAD_MIN && this->elementCount > HASHED_TABLE_CAPACITY_MIN )
	{
		try{
			if( (double)this->capacity / HASHED_TABLE_SHRINK_FACTOR > HASHED_TABLE_CAPACITY_MIN ){
							long new_capacity = (long)((double)this->capacity / HASHED_TABLE_SHRINK_FACTOR);
							if( new_capacity >= this->capacity){
								throw InvalidDataException("HashedTable: precondition violation in insert(): shrink with new_capacity >= this->capacity!");
							}
							rehash( new_capacity );
						}
						else{
							rehash(HASHED_TABLE_CAPACITY_MIN );
						}
		}catch(MemAllocException const& e){
			throw e;
		}
	}
}


/**
 * Checks whether a key is contained in the table. Sets last_key, last_len and
 * last_element if found.
 *
 * The search function takes the key to be searched for in the
 * same form as element insertion. The result will be true
 * (i.e. != 0) if the key is found and false (i.e. == 0)
 * otherwise. If a key is found, the key and the element
 * pointer are assignet to 'last_key' and 'last_element'.
 * Time and space complexity of search are constant, assuming
 * the hash-function works well.
 *
 * \param k 	key of the element to search
 * \param len 	lenght of the key
 * \return int	<code>true</code> if the key is in the table;
 *        		<code>false</code> otherwise.
 *
 */
int HashedTable::search(char *k, long len) {

	struct HashedTableBucket * b;
	b = this->tbl[ ldiv( this->hashCode(k, len ), this->capacity ).rem ];

	while (b != NULL && (b->len != len || memcmp(b->key, k, len) != 0 ))
		b = b->next;

	if (b != NULL) {
		this->lastElement = b->element;
		this->lastKey = b->key;
		this->lastLen = b->len;
		return 1;
	} else {
		return 0;
	}
}

/**
 * Initializes the iterator. No element is set! NOTE: DO NOT modify the hash if you want
 * to continue a begun traversal!
 *
 * Allow iteration over all elements
 * in the table. The key/element pointer of the current position
 * are in 'last_key' and 'last_element'. Element order is arbitrary.
 * Usage is like follows:
 *
 * 	ht.first()
 *    while (! ht.last()) {
 *	        ht.next();
 *             <<  work with last_key/len/element here >>
 *          }
 *
 *  If the table is changed during an iteration, results will
 *  be arbitrary and can include memory protection violation and
 *  memory corruption. If debugging is turned on, this problem
 *  will be detected.
 *  Time/space complexity of iteration is constant for each step,
 *  regardless of whether the hash-function is working well, since
 *  traversal is done directly on the underlying data-structure.
 *
 *  NOTE: Read warning at description of 'insert'!
 */
void HashedTable::first() {

	long i;
	i = 0;

	while (i != this->capacity && this->tbl[ i ] == NULL)
		i++;
	if (i == this->capacity)
		this->traversal_position = NULL;
	else
		this->traversal_position = this->tbl[ i ];
	this->traversalIndex = i;
	this->traversalCount = 0;
	this->lastElement = NULL;
	this->lastKey = NULL;
	this->lastLen = 0;

#ifdef HASHED_TABLE_DEBUG
	this->traversal_modified = 0;
#endif

}

/**
 * NOTE: See first() for usage instructions.
 * \exception InvalidDataException 	If a precondition violation occurs
 */
void HashedTable::next() throw(InvalidDataException){
	long i;

#ifdef HASHED_TABLE_DEBUG
	{
		char * s = "Precondition violation in next. \n   ";
		if( this->traversal_modified )
		{
			throw InvalidDataException("HashedTable: precondition violation in next(). Hash table was modified during traversal.");
		}
		if( this->last() )
		{
			throw InvalidDataException("HashedTable: precondition violation in next(). last() is true, there are no more elments.");
		}
		if( this->traversal_position == NULL )
		{
			throw InvalidDataException("HashedTable: precondition violation in next(). Internal error: this->traversal_position == NULL.");
		}
	}
#endif

	if ( !this->last() ) {
		this->lastKey = this->traversal_position->key;
		this->lastElement = this->traversal_position->element;
		this->lastLen = this->traversal_position->len;

		/* advance pointer only to next element */
		if (this->traversal_position->next != NULL)
			this->traversal_position = this->traversal_position->next;
		else {
			i = this->traversalIndex + 1;
			while (i < this->capacity && this->tbl[ i ] == NULL)
				i++;
			if (i == this->capacity) {
				this->traversal_position = NULL;
			} else {
				this->traversal_position = this->tbl[ i ];
			}
			this->traversalIndex = i;
		}
		this->traversalCount++;
	} else {
		this->lastElement = NULL;
		this->lastKey = NULL;
		this->lastLen = 0;
	}
}

/**
 * NOTE: See first() for usage instructions.
 * \return int 	<code>true</code> if the element is the last in the table;
 *        		<code>false</code> otherwise.
 */
int HashedTable::last() {
	return (this->traversalCount >= this->elementCount );
}

/**
 * Returns the total number of bytes used by the table. Takes constant space and effort.
 * return size_t 	number of allocated bytes
 */
size_t HashedTable::getMemoryFootprint() {
	return this->allocatedBytes;
}

/**
 * Returns the name passed with the constructor or a pointer to "" if no name or
 * null was passed.
 * \return char *	table name
 */
char * HashedTable::getTableName() {
	return (this->tableName );
}

/**
 * Debugging aid that tries to generate a printable representation of the whole table in
 * a newly allocated string.
 *
 * Use with care. This will likely not fit your needs as it is.
 * For detailed description look at the source code.
 *
 * \return char *	printable table representation
 */
char * HashedTable::out() {
	struct HashedTableBucket * b;
	long i;
	char * s, *t;

	asprintf( &s, "HASHED_TABLE at");
	asprintf( &t, " %p\ncount: %ld\nsize: %ld\n", this, this->elementCount,
			this->capacity);
	s = astrcat(s, t);

	i = 0;
	while (i != this->capacity) {
		if (this->tbl[ i ] != NULL) {
			asprintf( &t, "   %ld :[", i);
			s = astrcat(s, t);

			b = this->tbl[ i ];
			while (b != NULL) {
				if (this->traversal_position != NULL && b
						== this->traversal_position) {
					asprintf( &t, " ** ");
					s = astrcat(s, t);
				}
				asprintf( &t, "%p,<len: %ld><%s>", b->element, b->len,
						key_to_str(b->key, b->len) );
				s = astrcat(s, t);
				if (b->next != NULL) {
					asprintf( &t, "|");
					s = astrcat(s, t);
				}
				b = b->next;
			}
			asprintf( &t, "]\n");
			s = astrcat(s, t);
		}
		i++;
	}
	return s;
}



/**
 * \brief Internal use only. Computes the hash value of a character array.
 *
 * Computes a string hash of k with the hash function(s) from
 * Lookup3.cpp by Bob Jenkins. These funcions can be found in the
 * files Lookup3.c and lookup3.h.
 * The return value is guaranteed to be >= 0.
 * Will work on any sequence of len bytes. If sizeof(long) is 8 Bytes,
 * it returns a 64 bit hash, otherwise a 32 bit hash
 *
 * \param k The character array of which the hash is computed.
 * \param len The number of bytes.
 * \return long value
 */
long HashedTable::hashCode(char *k, long len) {

	long result = 0;
	uint32_t h1 = 0;
//	uint32_t h2 = 0;

// 	if (sizeof(long) == 8) {
// 		hashlittle2(k, ( size_t )len, &h1, &h2);
// 		result = h1 + ( ( uint64_t )h2<<32 );
// 	} else if (sizeof(long) == 4) {
		h1 = hashlittle(k, ( size_t )len, h1);
		result = h1;
// 	}

	if (result < 0)
		result = -1 * (result + 1 );

	return result;
}


/**
 * Internal use only. Concatenates two character arrays.
 *
 * This is a private helper function.
 * WARNING: the arguments will be freed with free!
 * do _not_ use if that is a problem!
 * This function is pretty inefficient.
 *
 * \param a The first character array.
 * \param b The second character array.
 * \return char *
 */
char * HashedTable::astrcat(char *a, char *b) {

	char * s;

	s = ( char * )malloc( 1 + strlen(a) + strlen(b) );
	sprintf(s, "%s%s", a, b);
	free(a);
	free(b);
	return s;
}

/**
 * Internal use only. Tries to find a printable representation of the key.
 *
 * Tries (!) to come up with a printable representation of the key.
 * At the moment takes up to the first 8 characters and converts
 * them to a string, if all are printable.
 * Otherwise it will give the first 8 bytes as hexcodes.
 *
 * \param k The key to convert.
 * \param len The length of the key.
 * \return char *
 */
char * HashedTable::key_to_str(char *k, long len) {

	long l, ll, i;
	long all_printable;
	char * s;
	char c;
	const char * hex = "0123456789abcdef";

	l = 8;
	if (len < l)
		l = len;

	/* test if all printable. Do not test a trailing zero byte. */
	ll = l;
	if (k[ l - 1 ] == 0)
		ll--;
	all_printable = 1;
	for (i = 0; i < ll; i++)
		if ( !isprint( k[ i ] )) {
			all_printable = 0;
			break;
		}

	/* generate output */
	if (all_printable) {
		s = ( char * )calloc(l + 1, 1);
		strncpy(s, k, l);
		s[ l ] = 0;
	} else {
		s = ( char * )calloc( 2 * l + 1, 1);
		for (i = 0; i < l; i++) {
			c = k[ i ];
			s[ 2 * i ] = hex[ c>>4 ];
			s[ 2 * i + 1 ] = hex[ c & 15 ];
		}
		s[ 2 * l ] = 0;
	}
	return s;
}

/**
 * Internal use only.
 *
 * Has no visible effect, but modifies the capacity
 * Note that extreme values will be corrected on the
 * next call to insert or delete.
 * Space complecity is   size*sizeof(void *)  additional space.
 * No keys, elements or buckest are copied.
 * Time complexity is roughly count.
 *
 * \param new_size The new capacity.
 * \exception MemAllocException Throws an MemAllocException if the memory for HashedTable buckets cannot be allocated.
 */
void HashedTable::rehash(long new_size) throw(MemAllocException){


	struct HashedTableBucket * * old_tbl;
	long i, j, old_size;
	struct HashedTableBucket * b, *bs;

#ifdef HASHED_TABLE_DEBUG
	struct timeval timeval_start;
	struct timeval timeval_end;
	double last_time = 0;
	gettimeofday(&timeval_start, NULL);
	fprintf( stderr, "rehashing: %ld -> %ld, Elements: %ld\n", this->capacity, new_size, this->count());
#endif

	if (new_size < HASHED_TABLE_CAPACITY_MIN)
		new_size = HASHED_TABLE_CAPACITY_MIN;

	i = 0;
	old_size = this->capacity;
	this->capacity = new_size;
	old_tbl = this->tbl;
	this->tbl = NULL;
	//allocate space and initialize pointer array
	this->tbl = new HashedTableBucket*[(this->capacity )];
	if (this->tbl == NULL) {
		throw MemAllocException("Failed to allocate memory for HashedTable buckets");
	}

	for (i = 0;i<(this->capacity );i++){
			this->tbl[i] = NULL;
	}
	i = 0;


#ifdef HASHED_TABLE_DEBUG
		struct timeval timeval_med2;
		gettimeofday(&timeval_med2, NULL);
		double diff_med2 = ((double) timeval_med2.tv_sec + ((double)timeval_med2.tv_usec / 1000000)) - ((double) timeval_start.tv_sec + ((double)timeval_start.tv_usec / 1000000));
		fprintf( stderr, "rehashing(allocating %lld bytes): %f sec\n", (long long)this->capacity * sizeof(struct HashedTableBucket *) , diff_med2);
#endif

	this->allocatedBytes += this->capacity * sizeof(struct HashedTableBucket *);

	/* all set, lets move the buckets over */
	while (i < old_size) {
		b = old_tbl[ i ];
		while (b != NULL) {
			bs = b->next;
			j = ldiv( this->hashCode(b->key, b->len ), this->capacity ).rem;
			b->next = this->tbl[ j ];
			this->tbl[ j ] = b;
			b = bs;
		}
		i++;
#ifdef HASHED_TABLE_DEBUG
	if(i % 50000 == 0){
		if(last_time == 0){
			last_time = ((double) timeval_start.tv_sec + ((double)timeval_start.tv_usec / 1000000));
		}
		struct timeval timeval_med;
		gettimeofday(&timeval_med, NULL);
		double diff_med = ((double) timeval_med.tv_sec + ((double)timeval_med.tv_usec / 1000000)) - last_time;
		fprintf( stderr, "rehashing(%ld): %f sec\n", i, diff_med);
		last_time = last_time + diff_med;
	}
#endif
	}

	/* some cleanup */
	delete [] old_tbl;
	this->allocatedBytes -= old_size * sizeof(struct HashedTableBucket *);

#ifdef HASHED_TABLE_DEBUG
	gettimeofday(&timeval_end, NULL);
	double diff = ((double) timeval_end.tv_sec + ((double)timeval_end.tv_usec / 1000000)) - ((double) timeval_start.tv_sec + ((double)timeval_start.tv_usec / 1000000));
	fprintf(stderr, "Rehash finished in %f seconds. Element Count: %ld \n",diff,  this->count());
#endif


}

#ifdef HASHED_TABLE_DEBUG
long HashedTable::explicit_count()
{
	/* As the name says, counts all elements in the table. */
	struct HashedTableBucket * b;
	long i;
	long j;

	i = 0;
	j = 0;
	while( i != this->capacity )
	{
		if( this->tbl[ i ] != NULL )
		{
			b = this->tbl[ i ];
			while( b != NULL )
			{
				j++;
				b = b->next;
			}
		}
		i++;
	}
	return j;
}
#endif

/**
 * Internal use only. Returns some information about collisions in the hash table.
 *
 * It stores the average, maximum and minimum chain length
 * at the locations provided in the function arguments.
 * For the average chain length, only occupied positions
 * are taken into consideration. Therefore, a hash table
 * with a hash function that produces the same
 * hash for each key would have an average chain length of:
 *
 *   number of inserted elements
 * -----------------------------=avg chain length
 *   number of occupied indices
 *
 *     Hash-table 'positions'             Each indices holds a
 *     Search time: O(1)                  linked list of elements
 *                                        with keys with the same hash
 *                                        Search time: O(N)
 *
 *   indices[hash(key11)=...=hash(key1?)]  NULL || e11 ->...->e1?
 *   ...
 *   indices[hash(keyM1)=...=hash(keyM?)]  NULL || eM ->...->eM?
 *
 * \param avg_p 	average chain length
 * \param max_p 	maximum chain length
 * \param min_p 	minimum chain length
 */
void HashedTable::getCollisionStatistics(double *avg_p, long *max_p, long *min_p) {

	struct HashedTableBucket * b;
	long i;
	long j;
	long k;
	long l;
	long max;
	long min;
	double avg;

	i = 0;
	j = 0;
	l = 0;
	max = 0;
	min = LONG_MAX;
	avg = 0.0;

	while (i != this->capacity) {
		if (this->tbl[ i ] != NULL) {
			b = this->tbl[ i ];
			k = 0;
			j++;
			while (b != NULL) {
				k++;
				l++;
				b = b->next;
			}
			if (k > max)
				max = k;
			if (k < min)
				min = k;
		}
		i++;
	}
	avg = ( double )l / j;
	*avg_p = avg;
	*max_p = max;
	*min_p = min;
}

