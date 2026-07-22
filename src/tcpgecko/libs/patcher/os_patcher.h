
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define EXPORT_DECL(res, func, ...)     res (* func)(__VA_ARGS__) __attribute__((section(".data"))) = 0;

//EXPORT_DECL(void, addr_PrepareTitle_hook, void);

//void InitOSPatcher();

#ifdef __cplusplus
}
#endif