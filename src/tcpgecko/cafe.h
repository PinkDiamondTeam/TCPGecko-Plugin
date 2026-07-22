#ifndef TCPGECKO_STACK_H
#define TCPGECKO_STACK_H

typedef struct OSThread;

typedef struct OSThreadLink {
	OSThread *next;
	OSThread *prev;
} OSThreadLink;

typedef struct OSThreadQueue {
	OSThread *head;
	OSThread *tail;
	void *parentStruct;
	unsigned int reserved;
} OSThreadQueue;

typedef struct OSMessage {
	unsigned int message;
	unsigned int data0;
	unsigned int data1;
	unsigned int data2;
} OSMessage;

typedef struct OSMessageQueue {
	unsigned int tag;
	char *name;
	unsigned int reserved;

	OSThreadQueue sendQueue;
	OSThreadQueue recvQueue;
	OSMessage *messages;
	int msgCount;
	int firstIndex;
	int usedCount;
} OSMessageQueue;

typedef struct OSContext {
	char tag[8];

	unsigned int gpr[32];

	unsigned int cr;
	unsigned int lr;
	unsigned int ctr;
	unsigned int xer;

	unsigned int srr0;
	unsigned int srr1;

	unsigned int ex0;
	unsigned int ex1;

	unsigned int exception_type;
	unsigned int reserved;

	double fpscr;
	double fpr[32];

	unsigned short spinLockCount;
	unsigned short state;

	unsigned int gqr[8];
	unsigned int pir;
	double psf[32];

	unsigned long long int coretime[3];
	unsigned long long int starttime;

	unsigned int error;
	unsigned int attributes;

	unsigned int pmc1;
	unsigned int pmc2;
	unsigned int pmc3;
	unsigned int pmc4;
	unsigned int mmcr0;
	unsigned int mmcr1;
} OSContext;

typedef int (*ThreadFunc)(int argc, void *argv);

typedef struct OSThread {
	OSContext context;

	unsigned int txtTag;
	unsigned char state;
	unsigned char attr;

	short threadId;
	int suspend;
	int priority;

	char _[0x394 - 0x330];

	void *stackBase;
	void *stackEnd;

	ThreadFunc entryPoint;

	char _3A0[0x6A0 - 0x3A0];
} OSThread;

#endif