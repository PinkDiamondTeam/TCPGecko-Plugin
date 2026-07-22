#pragma once

#include <coreinit/exception.h>

void DumpContext(OSContext *context, const char *excType);
void InstallExceptionHandlers();