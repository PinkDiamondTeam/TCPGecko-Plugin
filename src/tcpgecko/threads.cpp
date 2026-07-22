#include "threads.h"
#include "linked_list.h"
#include <coreinit/thread.h>
#include "utils/logger.h"

struct node *getAllThreads() {
	struct node *threads = NULL;
	int currentThreadAddress = (int)OSGetCurrentThread();
	DEBUG_FUNCTION_LINE("Thread address: %08x", currentThreadAddress);
	int iterationThreadAddress = currentThreadAddress;
	int temporaryThreadAddress;

	// Follow "previous thread" pointers back to the beginning
	while ((temporaryThreadAddress = *(int *) (iterationThreadAddress + PREVIOUS_THREAD)) != 0) {
		DEBUG_FUNCTION_LINE("Temporary thread address going backwards: %08x", temporaryThreadAddress);
		iterationThreadAddress = temporaryThreadAddress;
	}

	// Now iterate over all threads
	while ((temporaryThreadAddress = *(int *) (iterationThreadAddress + NEXT_THREAD)) != 0) {
		// Grab the thread's address
		DEBUG_FUNCTION_LINE("Temporary thread address going forward: %08x", temporaryThreadAddress);
		threads = insert(threads, (void *) iterationThreadAddress);
		DEBUG_FUNCTION_LINE("Inserted: %08x", iterationThreadAddress);
		iterationThreadAddress = temporaryThreadAddress;
	}

	// The previous while would skip the last thread so add it as well
	threads = insert(threads, (void *) iterationThreadAddress);
	DEBUG_FUNCTION_LINE("Inserted: %08x", iterationThreadAddress);

	reverse(&threads);

	return threads;
}