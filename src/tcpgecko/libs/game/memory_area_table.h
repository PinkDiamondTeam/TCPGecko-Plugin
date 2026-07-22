#ifndef _MEMORY_AREA_TABLE_H_
#define _MEMORY_AREA_TABLE_H_

#ifdef __cplusplus
extern "C" {
#endif

/* Struct used to organize empty memory areas */
typedef struct _s_mem_area
{
    unsigned int        address;
    unsigned int        size;
    struct _s_mem_area* next;
} s_mem_area;

void memoryInitAreaTable();
s_mem_area * memoryGetAreaTable(void);


#ifdef __cplusplus
}
#endif

#endif // _MEMORY_AREA_TABLE_H_
