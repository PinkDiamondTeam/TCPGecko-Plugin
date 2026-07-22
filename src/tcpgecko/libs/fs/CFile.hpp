#ifndef CFILE_HPP_
#define CFILE_HPP_

#include <stdio.h>
#include <string>
#include <string.h>
#include <fcntl.h>
#include <gctypes.h>
#include "tcpgecko/libs/common/fs_defs.h"

class CFile {
public:
	enum eOpenTypes {
		ReadOnly,
		WriteOnly,
		ReadWrite,
		Append
	};

	CFile();

	CFile(const std::string &filepath, eOpenTypes mode);

	CFile(const unsigned char *memory, int memsize);

	virtual ~CFile();

	int open(const std::string &filepath, eOpenTypes mode);

	int open(const unsigned char *memory, int memsize);

	bool isOpen() const {
		if (iFd >= 0)
			return true;

		if (mem_file)
			return true;

		return false;
	}

	void close();

	int read(unsigned char *ptr, size_t size);

	int write(const unsigned char *ptr, size_t size);

	int fwrite(const char *format, ...);

	int seek(long int offset, int origin);

	unsigned long long int tell() {return pos;};

	unsigned long long int size() {return filesize;};

	void rewind() {this->seek(0, SEEK_SET);};

protected:
	int iFd;
	const unsigned char *mem_file;
	unsigned long long int filesize;
	unsigned long long int pos;
};

#endif