#include <string.h>
#include <malloc.h>
#include <unistd.h>
#include <vector>
#include <coreinit/title.h>
#include <coreinit/thread.h>
#include <nsysnet/_socket.h>
#include "net.h"

static volatile int iLock = 0;

#define CHECK_ERROR(cond) if (cond) { goto error; }

void cafiine_connect(int *psock, unsigned int server_ip) {
	struct sockaddr_in addr;
	int sock, ret;

	socket_lib_init();

	sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	CHECK_ERROR(sock == -1);

	addr.sin_family = AF_INET;
	addr.sin_port = 7332;
	addr.sin_addr.s_addr = server_ip;

	ret = connect(sock, (const sockaddr*) &addr, sizeof(addr));
	CHECK_ERROR(ret < 0);
	ret = cafiine_handshake(sock);
	CHECK_ERROR(ret < 0);
	CHECK_ERROR(ret == BYTE_NORMAL);

	*psock = sock;
	return;
	error:
	if (sock != -1)
		close(sock);
	*psock = -1;
	return;
}

void cafiine_disconnect(int sock) {
	CHECK_ERROR(sock == -1);
	close(sock);
	error:
	return;
}

int cafiine_handshake(int sock) {
	int ret;

	unsigned char buffer[16] = {};

	unsigned long long int title_id = OSGetTitleID();
	memcpy(buffer, &title_id, sizeof(title_id));

	ret = sendwait(sock, buffer, sizeof(buffer));
	CHECK_ERROR(ret < 0);
	ret = recvbyte(sock);
	CHECK_ERROR(ret < 0);
	return ret;
	error:
	return ret;
}

int getMode(int sock, int *result) {
	while (iLock)
		OSSleepTicks(OSMicrosecondsToTicks(5000));
	iLock = 1;
	int ret = 0;
	CHECK_ERROR(sock == -1);

	// create and send buffer with : [cmd id][fd][size][buffer data ...]
	{
		ret = sendbyte(sock, BYTE_G_MODE);

		// wait reply
		ret = recvbyte(sock);
		CHECK_ERROR(ret < 0);
		if (ret == BYTE_MODE_D) *result = BYTE_MODE_D;
		if (ret == BYTE_MODE_I) *result = BYTE_MODE_I;
		ret = 1;
	}
	error:
	iLock = 0;
	return ret;
}

int cafiine_fsetpos(int sock, int *result, int fd, int set) {
	while (iLock)
		OSSleepTicks(OSMicrosecondsToTicks(5000));
	iLock = 1;

	CHECK_ERROR(sock == -1);

	int ret;
	char buffer[1 + 8];
	buffer[0] = BYTE_SETPOS;
	*(int *) (buffer + 1) = fd;
	*(int *) (buffer + 5) = set;
	ret = sendwait(sock, buffer, 1 + 8);
	CHECK_ERROR(ret < 0);
	ret = recvbyte(sock);
	CHECK_ERROR(ret < 0);
	CHECK_ERROR(ret == BYTE_NORMAL);
	ret = recvwait(sock, result, 4);
	CHECK_ERROR(ret < 0);

	iLock = 0;
	return 0;
	error:
	iLock = 0;
	return -1;
}

int cafiine_send_handle(int sock, const char *path, int handle) {
	while (iLock)
		OSSleepTicks(OSMicrosecondsToTicks(5000));
	iLock = 1;

	CHECK_ERROR(sock == -1);

	// create and send buffer with : [cmd id][handle][path length][path data ...]
	{
		int ret;
		int len_path = 0;
		while (path[len_path++]);
		char buffer[1 + 4 + 4 + len_path];

		buffer[0] = BYTE_HANDLE;
		*(int *) (buffer + 1) = handle;
		*(int *) (buffer + 5) = len_path;
		for (ret = 0; ret < len_path; ret++)
			buffer[9 + ret] = path[ret];

		// send buffer, wait for reply
		ret = sendwait(sock, buffer, 1 + 4 + 4 + len_path);
		CHECK_ERROR(ret < 0);

		// wait reply
		ret = recvbyte(sock);
		CHECK_ERROR(ret < 0);
		CHECK_ERROR(ret == BYTE_SPECIAL);
		if (ret == BYTE_REQUEST) {
			ret = 1;
		} else {
			ret = 2;
		}
		// wait reply
		int special_ret = recvbyte(sock);
		CHECK_ERROR(special_ret < 0);
		CHECK_ERROR(special_ret != BYTE_SPECIAL);
		iLock = 0;
		return ret;
	}

	error:
	iLock = 0;
	return -1;
}

/*int cafiine_fopen(int sock, int *result, const char *path, const char *mode, int *handle) {
	while (iLock)
		OSSleepTicks(OSMicrosecondsToTicks(5000));
	iLock = 1;

	int final_result = -1;
	CHECK_ERROR(sock == -1);

	int ret;
	int len_path = 0;
	len_path++;
	// while (path[len_path++]);
	int len_mode = 0;
	len_mode++;
	// while (mode[len_mode++]);

	//
	{
		char buffer[1 + 8 + len_path + len_mode];
		buffer[0] = BYTE_OPEN;
		*(int *) (buffer + 1) = len_path;
		*(int *) (buffer + 5) = len_mode;
		for (ret = 0; ret < len_path; ret++)
			buffer[9 + ret] = path[ret];
		for (ret = 0; ret < len_mode; ret++)
			buffer[9 + len_path + ret] = mode[ret];

		ret = sendwait(sock, buffer, 1 + 8 + len_path + len_mode);
		CHECK_ERROR(ret < 0);

		ret = recvbyte(sock);
		CHECK_ERROR(ret < 0);
		CHECK_ERROR(ret == BYTE_NORMAL);

		ret = recvwait(sock, result, 4);
		CHECK_ERROR(ret < 0);
		ret = recvwait(sock, handle, 4);
		CHECK_ERROR(ret < 0);
	}
	final_result = 0;


	error:
	iLock = 0;
	return final_result;
}*/

void cafiine_send_file(int sock, char *file, int size, int fd) {
	while (iLock)
		OSSleepTicks(OSMicrosecondsToTicks(5000));
	iLock = 1;

	CHECK_ERROR(sock == -1);

	int ret;

	// create and send buffer with : [cmd id][fd][size][buffer data ...]
	{
		char buffer[1 + 4 + 4 + size];

		buffer[0] = BYTE_DUMP;
		*(int *) (buffer + 1) = fd;
		*(int *) (buffer + 5) = size;
		for (ret = 0; ret < size; ret++)
			buffer[9 + ret] = file[ret];

		// send buffer, wait for reply
		ret = sendwait(sock, buffer, 1 + 4 + 4 + size);
		CHECK_ERROR(ret < 0);
		// wait reply
		ret = recvbyte(sock);
		CHECK_ERROR(ret != BYTE_SPECIAL);
	}

	error:
	iLock = 0;
	return;
}

int cafiine_fread(int sock, int *result, void *ptr, int size, int fd) {
	while (iLock)
		OSSleepTicks(OSMicrosecondsToTicks(5000));
	iLock = 1;

	CHECK_ERROR(sock == -1);

	int ret;
	char buffer[1 + 8];
	buffer[0] = BYTE_READ;
	*(int *) (buffer + 1) = size;
	*(int *) (buffer + 5) = fd;
	ret = sendwait(sock, buffer, 1 + 8);
	CHECK_ERROR(ret < 0);
	ret = recvbyte(sock);
	CHECK_ERROR(ret == BYTE_NORMAL);
	int sz;
	ret = recvwait(sock, &sz, 4);
	CHECK_ERROR(ret < 0);
	ret = recvwaitlen(sock, ptr, sz);
	*result = sz - ret;
	ret = sendbyte(sock, BYTE_OK);
	CHECK_ERROR(ret < 0);

	iLock = 0;
	return 0;
	error:
	iLock = 0;
	return -1;
}

int cafiine_fclose(int sock, int *result, int fd, int dumpclose) {
	while (iLock)
		OSSleepTicks(OSMicrosecondsToTicks(5000));
	iLock = 1;

	CHECK_ERROR(sock == -1);

	int ret;
	char buffer[1 + 4];
	buffer[0] = BYTE_CLOSE;
	if (dumpclose)buffer[0] = BYTE_CLOSE_DUMP;
	*(int *) (buffer + 1) = fd;
	ret = sendwait(sock, buffer, 1 + 4);
	CHECK_ERROR(ret < 0);
	ret = recvbyte(sock);
	CHECK_ERROR(ret == BYTE_NORMAL);
	ret = recvwait(sock, result, 4);
	CHECK_ERROR(ret < 0);

	iLock = 0;
	return 0;
	error:
	iLock = 0;
	return -1;
}

int saviine_start_injection(int sock, long persistentID, int *mask) {
	while (iLock)
		OSSleepTicks(OSMicrosecondsToTicks(5000));
	iLock = 1;

	int result = 0;
	CHECK_ERROR(sock == -1);
	int ret;
	{
		char buffer[1 + 4];

		buffer[0] = BYTE_INJECTSTART;
		*(long *) (buffer + 1) = persistentID;
		ret = sendwait(sock, buffer, 1 + 4);
		CHECK_ERROR(ret < 0);

		ret = recvbyte(sock);
		CHECK_ERROR(ret < 0);
		CHECK_ERROR(ret != BYTE_SPECIAL);

		ret = recvwait(sock, mask, 4);
		CHECK_ERROR(ret < 0);
		CHECK_ERROR((*mask & MASK_NORMAL) != MASK_NORMAL);

		ret = recvbyte(sock);
		CHECK_ERROR(ret < 0);
		CHECK_ERROR(ret != BYTE_SPECIAL);
		result = 1;
	}
	error:
	iLock = 0;
	return result;
}

int saviine_end_injection(int sock) {
	while (iLock)
		OSSleepTicks(OSMicrosecondsToTicks(5000));
	iLock = 1;

	int result = 0;
	CHECK_ERROR(sock == -1);
	int ret;
	{
		ret = sendbyte(sock, BYTE_INJECTEND);
		CHECK_ERROR(ret < 0);

		ret = recvbyte(sock);
		CHECK_ERROR(ret < 0);
		CHECK_ERROR(ret != BYTE_OK);
		result = 1;
	}
	error:
	iLock = 0;
	return result;
}

int saviine_start_dump(int sock, long persistentID, int *mask) {
	while (iLock)
		OSSleepTicks(OSMicrosecondsToTicks(5000));
	iLock = 1;

	int result = 0;
	CHECK_ERROR(sock == -1);
	int ret;
	{
		char buffer[1 + 4];

		buffer[0] = BYTE_DUMPSTART;
		*(long *) (buffer + 1) = persistentID;
		ret = sendwait(sock, buffer, 1 + 4);
		CHECK_ERROR(ret < 0);

		ret = recvbyte(sock);
		CHECK_ERROR(ret < 0);
		CHECK_ERROR(ret != BYTE_SPECIAL);

		ret = recvwait(sock, mask, 4);
		CHECK_ERROR(ret < 0);
		CHECK_ERROR((*mask & MASK_NORMAL) != MASK_NORMAL);

		ret = recvbyte(sock);
		CHECK_ERROR(ret < 0);
		CHECK_ERROR(ret != BYTE_SPECIAL);
		result = 1;
	}
	error:
	iLock = 0;
	return result;
}

int saviine_end_dump(int sock) {
	while (iLock)
		OSSleepTicks(OSMicrosecondsToTicks(5000));
	iLock = 1;

	int result = 0;
	CHECK_ERROR(sock == -1);
	int ret;
	{
		ret = sendbyte(sock, BYTE_DUMPEND);
		CHECK_ERROR(ret < 0);

		ret = recvbyte(sock);
		CHECK_ERROR(ret < 0);
		CHECK_ERROR(ret != BYTE_OK);
		result = 1;
	}
	error:
	iLock = 0;
	return result;
}

int saviine_readdir(int sock, char *path, char *resultname, int *resulttype, int *filesize) {
	while (iLock)
		OSSleepTicks(OSMicrosecondsToTicks(5000));
	iLock = 1;

	int result = 0;
	CHECK_ERROR(sock == -1);
	int ret;
	// create and send buffer with : [cmd id][len_path][path][filesize]
	{
		int size = 0;
		while (path[size++]);
		char buffer[1 + 4 + size];

		buffer[0] = BYTE_READ_DIR;
		*(int *) (buffer + 1) = size;
		for (ret = 0; ret < size; ret++)
			buffer[5 + ret] = path[ret];

		// send buffer, wait for reply
		ret = sendwait(sock, buffer, 1 + 4 + size);
		CHECK_ERROR(ret < 0);

		// wait reply
		ret = recvbyte(sock);
		CHECK_ERROR(ret != BYTE_OK);

		ret = recvbyte(sock);
		CHECK_ERROR(ret != BYTE_FILE && ret != BYTE_FOLDER);
		*resulttype = ret;
		size = 0;
		ret = recvwait(sock, &size, 4);
		CHECK_ERROR(ret < 0);

		ret = recvwait(sock, resultname, size + 1);
		CHECK_ERROR(ret < 0);

		size = 0;
		ret = recvwait(sock, &size, 4);
		CHECK_ERROR(ret < 0);
		*filesize = size;
		ret = recvbyte(sock);
		CHECK_ERROR(ret < 0);
		CHECK_ERROR(ret != BYTE_SPECIAL);
		result = 1;

	}
	error:
	iLock = 0;
	return result;
}

void cafiine_send_ping(int sock, int val1, int val2) {
	while (iLock)
		OSSleepTicks(OSMicrosecondsToTicks(5000));
	iLock = 1;

	int ret;
	char buffer[1 + 4 + 4];
	buffer[0] = BYTE_PING;
	*(int *) (buffer + 1) = val1;
	*(int *) (buffer + 5) = val2;

	ret = sendwait(sock, buffer, 1 + 4 + 4);
	CHECK_ERROR(ret < 0);

	error:
	iLock = 0;
	return;
}

int recvwait(int sock, void *buffer, int len) {
	auto *cursor = static_cast<unsigned char *>(buffer);
	while (len > 0) {
		const int received = recv(sock, cursor, len, 0);
		if (received <= 0) {
			return received < 0 ? received : -1;
		}
		len -= received;
		cursor += received;
	}
	return 0;
}

int recvwaitlen(int sock, void *buffer, int len) {
	auto *cursor = static_cast<unsigned char *>(buffer);
	while (len > 0) {
		const int received = recv(sock, cursor, len, 0);
		if (received <= 0) {
			return len;
		}
		len -= received;
		cursor += received;
	}
	return 0;
}


int recvbyte(int sock) {
	unsigned char buffer[1];
	int ret;

	ret = recvwait(sock, buffer, 1);
	if (ret < 0) return ret;
	return buffer[0];
}

int sendwait(int sock, const void *buffer, int len) {
	const auto *cursor = static_cast<const unsigned char *>(buffer);
	while (len > 0) {
		const int sent = send(sock, cursor, len, 0);
		if (sent <= 0) {
			return sent < 0 ? sent : -1;
		}
		len -= sent;
		cursor += sent;
	}
	return 0;
}

void log_string(int sock, const char *str, char flag_byte) {
	if (sock == -1) {
		return;
	}
	while (iLock)
		OSSleepTicks(OSMicrosecondsToTicks(5000));
	iLock = 1;

	const int stringLength = static_cast<int>(strlen(str)) + 1;
	std::vector<unsigned char> buffer(1 + sizeof(int) + stringLength);
	buffer[0] = static_cast<unsigned char>(flag_byte);
	memcpy(buffer.data() + 1, &stringLength, sizeof(stringLength));
	memcpy(buffer.data() + 1 + sizeof(stringLength), str, stringLength);
	sendwait(sock, buffer.data(), static_cast<int>(buffer.size()));

	iLock = 0;
}

int sendbyte(int sock, unsigned char byte) {
	unsigned char buffer[1];

	buffer[0] = byte;
	return sendwait(sock, buffer, 1);
}
