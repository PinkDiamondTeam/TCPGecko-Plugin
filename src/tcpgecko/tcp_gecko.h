#pragma once

#define DATA_BUFFER_SIZE 0x5000

#include <utils/CThread.h>

int startTCPGeckoThread(CThread *cThread, void *arg);

void stopTCPGeckoThread();

bool isTCPGeckoConnecting();

const char *getConnectionIp();