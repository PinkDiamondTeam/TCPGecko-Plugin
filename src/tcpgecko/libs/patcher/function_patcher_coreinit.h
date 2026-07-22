#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "tcpgecko/libs/utils/function_patcher.h"

extern FunctionHook method_hooks_coreinit[];
extern unsigned int method_hooks_size_coreinit;
extern volatile unsigned int method_calls_coreinit[];

#ifdef __cplusplus
}
#endif