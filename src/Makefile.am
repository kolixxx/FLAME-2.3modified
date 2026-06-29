bin_PROGRAMS = \
Netflowv5Reader \
Netflowv5Writer \
Netflowv9Reader \
Netflowv9Writer \
IPFixReader \
IPFixWriter \
FlowModifier \
FlowGenerator \
FlowMerger 

Netflowv5Reader_SOURCES = Netflowv5Reader.cpp Netflowv5Reader.h FlowForwarder.cpp FlowForwarder.h Buffer.cpp Buffer.h CompressedFileInput.h \
CompressedFileInput.cpp byteorder.h EndOfStreamException.h FileException.h FlowRecord.h IllegalArgumentException.h InvalidDataException.h \
MemAllocException.h NetflowException.h Netflowv5Header.h Netflowv5Record.h

Netflowv5Writer_SOURCES = Netflowv5Writer.cpp Netflowv5Writer.h FlowForwarder.cpp FlowForwarder.h Buffer.cpp Buffer.h CompressedFileOutput.h \
CompressedFileOutput.cpp byteorder.h EndOfStreamException.h FileException.h FlowRecord.h IllegalArgumentException.h InvalidDataException.h \
MemAllocException.h NetflowException.h Netflowv5Header.h Netflowv5Record.h

Netflowv9Reader_SOURCES = Netflowv9Reader.cpp Netflowv9Reader.h FlowForwarder.cpp FlowForwarder.h Buffer.cpp Buffer.h CompressedFileInput.h \
CompressedFileInput.cpp HashedTable.h HashedTable.cpp lookup3.cpp lookup3.h byteorder.h EndOfStreamException.h FileException.h FlowRecord.h \
IllegalArgumentException.h InvalidDataException.h MemAllocException.h NetflowException.h Netflowv9Header.h

Netflowv9Writer_SOURCES = Netflowv9Writer.cpp Netflowv9Writer.h FlowForwarder.cpp FlowForwarder.h Buffer.cpp Buffer.h CompressedFileOutput.h \
CompressedFileOutput.cpp EndOfStreamException.h FileException.h FlowRecord.h IllegalArgumentException.h InvalidDataException.h MemAllocException.h \
NetflowException.h Netflowv9Header.h Netflowv9Record.h

IPFixReader_SOURCES = IPFixReader.cpp IPFixReader.h FlowForwarder.cpp FlowForwarder.h Buffer.cpp Buffer.h CompressedFileInput.h \
CompressedFileInput.cpp HashedTable.h HashedTable.cpp lookup3.cpp lookup3.h byteorder.h EndOfStreamException.h FileException.h FlowRecord.h \
IllegalArgumentException.h InvalidDataException.h MemAllocException.h NetflowException.h IPFixHeader.h

IPFixWriter_SOURCES = IPFixWriter.cpp IPFixWriter.h FlowForwarder.cpp FlowForwarder.h Buffer.cpp Buffer.h CompressedFileOutput.h \
CompressedFileOutput.cpp EndOfStreamException.h FileException.h FlowRecord.h IllegalArgumentException.h InvalidDataException.h MemAllocException.h \
NetflowException.h IPFixHeader.h IPFixRecord.h

FlowModifier_SOURCES = FlowModifier.cpp FlowModifier.h FlowForwarder.cpp FlowForwarder.h FlowRecord.h

FlowMerger_SOURCES = FlowMerger.cpp FlowMerger.h FlowForwarder.cpp FlowForwarder.h FlowRecord.h

FlowGenerator_SOURCES = FlowGenerator.cpp FlowGenerator.h FlowForwarder.cpp FlowForwarder.h FlowRecord.h

LIBS = -lz -lbz2 -lpython$(PYTHON_VERSION) -l$(BOOST_PYTHON)

AM_CPPFLAGS = -I$(oldincludedir)/python$(PYTHON_VERSION)
