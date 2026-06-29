#include "CompressedFileOutput.h"
#include "Buffer.h"
#include "FileException.h"
#include <string>
#include <vector>
#include <stdio.h>
#include <iostream>
#include <zlib.h>
#include <bzlib.h>

using namespace flame;

/**
 * Class constructor. Creates a new CompressedFileOutput instance.
 * \param fileName 			target file name
 * \exception FileException If an IO error occured
 */
CompressedFileOutput::CompressedFileOutput(std::string fileName) throw (FileException){

	file = NULL;
	bzfile = NULL;
	gzfile = NULL;
	bzerror = 0;
	gzerror = 0;
	ferror = 0;

	//std::cout << bzfile << " " << gzfile << " " << file << std::endl;
	if (fileName.find(".bz2")!= std::string::npos) {
		compressionType = bzip2;
	} else if (fileName.find(".gz")!= std::string::npos) {
		compressionType = gzip;
	} else {
		compressionType = uncompressed;
	}
	//std::cout << bzfile << " " << gzfile << " " << file << std::endl;
	if (compressionType == bzip2) { // bzip2 compressed
		file = fopen(fileName.c_str(), "w");
		if (file == NULL) {
			throw FileException("Could not open bz2 compressed file for writing.");
		}

		bzfile = BZ2_bzWriteOpen(&bzerror, file, 5, 0, 30);
		if (bzfile == NULL) {
			throw FileException("Could not read the bz2 compressed file.");
		}
		if (bzerror != BZ_OK) {
			BZ2_bzWriteClose(&bzerror, bzfile, 0, NULL, NULL);
		}
		bzerror = BZ_OK;
	} else if (compressionType == gzip) { // gzip compressed
		gzfile = gzopen(fileName.c_str(), "w");
		if (gzfile == NULL) {
			throw FileException("Could not open gzip compressed file.");
		}

	} else { // uncompressed
		file = fopen(fileName.c_str(), "w");
		if (file == NULL) {
			throw FileException("Could not open file. Check filename & path");
		}
	}
}

/**
 * Class Destructor. Closes open file handles.
 */
CompressedFileOutput::~CompressedFileOutput() throw() {

	if (bzfile != 0) {
		BZ2_bzWriteClose(&bzerror, bzfile, 0, NULL, NULL);
	}
	if (gzfile != 0) {
		gzclose(gzfile);
	}

	if (file != 0) {
		fclose(file);
	}

	file = 0;
	bzfile = 0;
	bzerror = 0;

}

/**
 * Writes bytes bytes from buffer to the file.
 * \param buffer						buffer to read data from
 * \param bytes							number of bytes to read
 * \exception FileException 			If an IO error occured
 * \exception IllegalArgumentException	If the buffer could not be resized
 * \exception MemAllocException 		If buffer memory could not be allocated
 */
void CompressedFileOutput::write(Buffer &buffer, size_t bytes) throw (FileException, IllegalArgumentException,
		MemAllocException) {

	if (buffer.getAvailable() >= (long)bytes) {
		if (compressionType == bzip2) {
			BZ2_bzWrite(&bzerror, bzfile, buffer.getPointer(), bytes);

			if (bzerror != BZ_OK) {
				throw FileException("Could not write to the bz2 compressed file.");
				BZ2_bzWriteClose(&bzerror, bzfile, 0, NULL, NULL);
			}

		} else if (compressionType == gzip) {
			gzerror = gzwrite(gzfile, buffer.getPointer(), bytes);

			if (gzerror < 0) {
				throw FileException("Could not write to the gzip compressed file.");
				gzclose(gzfile);
			}
		} else {
			size_t written = fwrite(buffer.getPointer(),bytes, 1, file);
			if (written != 1) {
				throw FileException("Could not write data to the uncompressed file!");
			}
		}
	}
}

