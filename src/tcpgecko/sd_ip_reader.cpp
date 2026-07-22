#include "sd_ip_reader.h"

char ipFromSd[16];
bool hasReadIP = false;

void initializeUDPLog() {
	if (!hasReadIP) {
		DEBUG_FUNCTION_LINE("Reading ip from sd card");
		hasReadIP = true;

		std::string ipFilePath = std::string(SD_PATH) + WIIU_PATH + "/" + IP_TXT;

		CFile file(ipFilePath, CFile::ReadOnly);
		if (!file.isOpen()) {
			DEBUG_FUNCTION_LINE("File %s not found, using hard-coded", ipFilePath.c_str());
			return;
		}

		std::string strBuffer;
		strBuffer.resize(file.size());
		file.read((unsigned char *) &strBuffer[0], strBuffer.size());

		if (strBuffer.length() >= sizeof(ipFromSd)) {
			DEBUG_FUNCTION_LINE("Loading ip from sd failed. String was too long: %s", strBuffer.c_str());
			return;
		}

		memcpy(ipFromSd, strBuffer.c_str(), strBuffer.length());
		ipFromSd[strBuffer.length()] = 0;

		DEBUG_FUNCTION_LINE("Successfully read ip from sd! ip is: %s", ipFromSd);
	}
}