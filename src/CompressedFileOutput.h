/**
 * \class flame::CompressedFileOutput
 * \brief 	Generates files in bz2 or gzip format.
 *
 * \author		Daniela Brauckhoff
 * \date		27.09.2008
 *
 *  Distributed under the Gnu Public License version 2 and the modified
 *  BSD license (see file COPYING)
 */
#ifndef COMPRESSEDFILEOUTPUT_H_
#define COMPRESSEDFILEOUTPUT_H_

#include <string>
#include <vector>

#ifndef DONT_HAVE_BZ2
#include <bzlib.h>
#endif

#ifndef DONT_HAVE_GZ
#include <zlib.h>
#endif

#include "Buffer.h"
#include "FileException.h"
#include "IllegalArgumentException.h"
#include "MemAllocException.h"

namespace flame {
class CompressedFileOutput{

public:
	CompressedFileOutput(std::string fileName) throw (FileException);
	~CompressedFileOutput() throw();

	void write(Buffer& buffer, size_t max) throw (FileException, IllegalArgumentException, MemAllocException);

private:
	enum {uncompressed = 0, bzip2 = 1, gzip = 2} compressionType;

	std::string fileName;
	FILE * file;
	BZFILE* bzfile;
	gzFile gzfile;

	int bzerror;
	int gzerror;
	int ferror;

};
}

#endif /*COMPRESSEDFILEOUTPUT_H_*/
