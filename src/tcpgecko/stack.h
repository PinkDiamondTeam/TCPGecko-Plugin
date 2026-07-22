#ifndef TCPGECKO_STACK_H
#define TCPGECKO_STACK_H

#include "linked_list.h"
#include "cafe.h"

bool isValidStackPointer(unsigned int stackPointer) {
	return stackPointer >= 0x10000000 && stackPointer < 0x20000000;
}

struct node *getStackTrace(OSContext *context) {
	struct node *stackTrace = NULL;
	unsigned int stackPointer = context->gpr[1];

	while (isValidStackPointer(stackPointer)) {
		stackPointer = *(unsigned int *) stackPointer;
		if (!isValidStackPointer(stackPointer)) {
			break;
		}

		int data = *(unsigned int * )(stackPointer + 4);
		stackTrace = insert(stackTrace, (void *) data);
	}

	return stackTrace;
}

#endif
