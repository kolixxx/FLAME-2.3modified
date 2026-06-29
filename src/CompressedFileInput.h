/**
 * \class flame::CompressedFileInput
 * \brief 	Reads files in bz2 or gzip format.
 *
 * A small class containing tools for dealing with files
 * that are compressed with different compressors or not compressed
 * at all. The idea is to recognize the compression automatically
 * and transparently.
 *
 * Supported:
 * Reading:
 *  - type recognition from file name extension
 *  - standard input (filename: '-' )
 *  - no compression
 *  - bzip2
 *  - gzip
 *
 * \author		Loris Siegenthaler
 * \date		16.10.2007
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */
#ifndef COMPRESSEDFILEINPUT_H_
#define COMPRESSEDFILEINPUT_H_
#include <iostream>
#include <stdio.h>
#include <unistd.h>

#ifndef DONT_HAVE_BZ2
#include <bzlib.h>
#endif

#ifndef DONT_HAVE_GZ
#include <zlib.h>
#endif

#include "Buffer.h"
#include "FileException.h"
#include <exception>
#include <stdexcept>

namespace flame {
class CompressedFileInput {

public:

	CompressedFileInput(std::string& filename) throw (FileException);
	~CompressedFileInput();
	long read(Buffer& buffer, size_t max) throw (FileException, IllegalArgumentException, MemAllocException);
	bool isEof();

private:
	enum {uncompressed = 0, bzip2 = 1, gzip = 2} compressionType;

	FILE* file;
	BZFILE* bzfile;
	gzFile gzfile;
	FILE* ufile;
	int bzerror;
	int gzerror;
	int ferror;
	unsigned long bytesRead;
	bool eof;

};
}

#endif /*COMPRESSEDFILEINPUT_H_*/
