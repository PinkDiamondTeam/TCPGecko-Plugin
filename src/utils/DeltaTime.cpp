#include "DeltaTime.h"

#include <coreinit/time.h>

uint64_t DeltaTime_PresentTime = 0;

float operator""_DeltaTime(unsigned long long v)
{
    if(!DeltaTime_PresentTime) DeltaTime_PresentTime = OSTicksToMilliseconds(OSGetSystemTime());
    return ((OSTicksToMilliseconds(OSGetSystemTime()) - DeltaTime_PresentTime) / 16.0f) * float(v);
}

void DeltaTimeInit()
{
    DeltaTime_PresentTime = 0;
}

void DeltaTimeUpdate()
{
    DeltaTime_PresentTime = OSTicksToMilliseconds(OSGetSystemTime());
}