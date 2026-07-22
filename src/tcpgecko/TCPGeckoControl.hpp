#pragma once

enum ETCPGeckoThreadPriority
{
    TCPGECKO_THREAD_PRIORITY_LOW = 0,
    TCPGECKO_THREAD_PRIORITY_NORMAL = 16,
    TCPGECKO_THREAD_PRIORITY_HIGH = 22,
    TCPGECKO_THREAD_PRIORITY_REAL_TIME = 31,
};

extern bool isApplySDCheatsAndCheatCodesCombination;
extern bool isTCPGeckoMutexCodeHandlerEnable;
extern int TCPGeckoThreadPriority;
