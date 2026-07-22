#ifndef __FS_UTILS_H_
#define __FS_UTILS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <gctypes.h>
#include "tcpgecko/libs/common/fs_defs.h"

int MountFS(void *pClient, void *pCmd, char **mount_path);
int UmountFS(void *pClient, void *pCmd, const char *mountPath);

int LoadFileToMem(const char *filepath, unsigned char **inbuffer, unsigned int *size);

//! todo: C++ class
int CreateSubfolder(const char * fullpath);
int CheckFile(const char * filepath);

#ifdef __cplusplus
}
#endif

#endif // __FS_UTILS_H_
