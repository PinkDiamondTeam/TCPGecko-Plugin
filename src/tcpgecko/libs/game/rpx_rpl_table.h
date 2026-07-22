#ifndef __RPX_ARRAY_H_
#define __RPX_ARRAY_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <gctypes.h>
#include "tcpgecko/libs/common/common.h"
#include "memory_area_table.h"

/* Struct used to organize rpx/rpl data in memory */
typedef struct _s_rpx_rpl
{
    struct _s_rpx_rpl* next;
    s_mem_area*        area;
    unsigned int       offset;
    unsigned int       size;
    unsigned char      is_rpx;
    char               name[0];
} s_rpx_rpl;

void rpxRplTableInit(void);
s_rpx_rpl* rpxRplTableAddEntry(const char *name, int offset, int size, int is_rpx, int entry_index, s_mem_area* area);
s_rpx_rpl* rpxRplTableGet(void);
int rpxRplTableGetCount(void);

s_mem_area *rpxRplTableGetNextFreeMemArea(unsigned int * mem_area_addr_start, unsigned int * mem_area_addr_end, unsigned int * mem_area_offset);
int rpxRplCopyDataToMem(s_rpx_rpl *rpx_rpl_struct, unsigned int fileOffset, const unsigned char *data, unsigned int dataSize);
int rpxRplCopyDataFromMem(s_rpx_rpl *rpx_rpl_struct, unsigned int fileOffset, unsigned char *data, unsigned int dataSize);

#ifdef __cplusplus
}
#endif


#endif
