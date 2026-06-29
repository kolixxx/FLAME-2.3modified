#include "Buffer.h"
#include "CompressedFileInput.h"
#include "FileException.h"
#include "IllegalArgumentException.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <bzlib.h>
#include <zlib.h>
#include <exception>
#include <stdexcept>

using namespace flame;

/**
 *  Class constructor. Takes a filename from a file. Recognize the compression according
 *  to the filename extension. Open it, an prepare it for read.
 *	\param fileName 			filename of input file.
 *	\exception FileException 	If file could not be opened.
 */
CompressedFileInput::CompressedFileInput(std::string& fileName)
		throw (FileException) {

	this->file = NULL;
	this->bzfile = NULL;
	this->gzfile = NULL;
	this->bzerror = 0;
	this->gzerror = 0;
	this->ferror = 0;
	this->bytesRead = 0;
	this->bzerror = BZ_OK;
	this->eof = false;

	if (fileName.find(".bz2")!= std::string::npos) {
		this->compressionType = bzip2;
	} else if (fileName.find(".gz")!= std::string::npos) {
		this->compressionType = gzip;
	} else {
		this->compressionType = uncompressed;
	}

	if (this->compressionType == bzip2) { // bzip2 compressed
		this->file = fopen(fileName.c_str(), "r");
		if (this->file == NULL) {
			throw FileException("Could not open bz2 compressed file.");
		}

		this->bzfile = BZ2_bzReadOpen( &this->bzerror, this->file, 0, 0, NULL,
				0);
		if (this->bzfile == NULL) {
			throw FileException("Could not read the bz2 compressed file. Check if the file meets the bz2 compression requirements.");
		}
		if (this->bzerror != BZ_OK) {
			BZ2_bzReadClose( &this->bzerror, this->bzfile);
		}
		this->bzerror = BZ_OK;
	} else if (this->compressionType == gzip) { // gzip compressed
		this->gzfile = gzopen(fileName.c_str(), "r");
		if (this->gzfile == NULL) {
			throw FileException("Could not open gzip compressed file.");
		}

	} else { // uncompressed
		this->file = fopen(fileName.c_str(), "r");
		if (this->file == NULL) {
			throw FileException("Could not open file. Check filename & path");
		}
	}

}

/**
 *  Class destructor. Close all open file handles.
 *	\return void
 */
CompressedFileInput::~CompressedFileInput() {
	if (this->bzfile != 0) {
		BZ2_bzReadClose( &this->bzerror, this->bzfile);
	}
	if (this->gzfile != 0) {
		gzclose(this->gzfile);
	}
	if (this->file != 0) {
		fclose(this->file);
	}

	this->file = 0;
	this->bzfile = 0;
	this->bzerror = 0;
	this->bytesRead = 0;
}

/**
 *  Reads the data from the (un)compressed file and stores it in the bypassed buffer.
 *  Return value is the number of bytes read. If the "return value" is < "parameter bytes"
 *  EOF is reached.
 *	\param buffer 						a buffer which holds the results
 * 	\param bytes 						the number of bytes that should be read from the file
 *	\return long						number of bytes read
 *	\exception FileException 			If the file could not be decompressed
 *  \exception IllegalArgumentException If bytes is less than 0.
 *  \exception MemAllocException 		If memory allocation failed.
 */
long CompressedFileInput::read(Buffer& buffer, size_t bytes)
		throw (FileException, IllegalArgumentException, MemAllocException) {
	this->bytesRead = 0;

	buffer.resizeIfTooSmall(bytes);

	if (this->compressionType == bzip2) {
		//bzip2 compressed data
		if (this->eof != true) {
			this->bytesRead = BZ2_bzRead( &this->bzerror, this->bzfile,
					buffer.getWritePointer(), bytes);
		}
		if (this->bzerror == BZ_STREAM_END) {
			this->eof = true;
		}
		if ( (this->bzerror != BZ_OK) && (this->bzerror != BZ_STREAM_END)) {
			throw FileException("Could not read the bz2 compressed file. Check if the file meets the bz2 compression requirements.");
			BZ2_bzReadClose( &this->bzerror, this->bzfile);

		} else {
			if (this->bytesRead != 0) {
				buffer.setLimit(buffer.getLimit()+this->bytesRead);
			}

		}

	} else if (this->compressionType == gzip) {
		//gzip compressed data
		this->gzerror = gzread(this->gzfile, buffer.getWritePointer(), bytes);
		if (this->gzerror < 0) {
			throw FileException("Could not read the gzip compressed file. Check if the file meets the gzip compression requirements.");
			gzclose(this->gzfile);

		} else {
			this->bytesRead = this->gzerror;

			if (this->bytesRead != bytes) {
				this->eof = true;
			}
			if (this->bytesRead != 0) {
				buffer.setLimit(buffer.getLimit()+this->bytesRead);
			}
		}

	} else {
		//uncompressed data
		this->ferror = fread(buffer.getWritePointer(), 1, bytes, this->file);
		if (this->ferror< 0) {
			throw FileException("Could not read the uncompressed file.");
			fclose(this->ufile);
		} else {
			this->bytesRead = this->ferror;

			if (this->bytesRead != bytes) {
				this->eof = true;
			}
			if (this->bytesRead != 0) {
				buffer.setLimit(buffer.getLimit()+this->bytesRead);
			}
		}
	}
	return this->bytesRead;
}

/**
 * Returns whether end of file is reached or not.
 * \return bool 	<code>true</code> if the end of file is reached;
 *              	<code>false</code> otherwise.
 *
 */
bool CompressedFileInput::isEof() {
	return this->eof;
}

