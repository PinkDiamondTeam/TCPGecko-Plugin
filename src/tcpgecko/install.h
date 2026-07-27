#ifndef _INSTALL_H_
#define _INSTALL_H_

#include "tcpgecko/libs/common/types.h"

#ifdef __cplusplus
extern "C" {
#endif

int install_tcpgecko();
int uninstall_tcpgecko();
void setCodeHandlerEnabled(bool enabled);

extern bool isCodeHandlerInstalled;
extern bool areSDCheatsEnabled;

#ifdef __cplusplus
}
#endif

#endif