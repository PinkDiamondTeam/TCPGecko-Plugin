#ifndef _CMUTEX_H_
#define _CMUTEX_H_

#include <malloc.h>
#include <coreinit/mutex.h>

class CMutex {
public:
    CMutex() {
        pMutex = malloc(44);
        if(!pMutex)
            return;

        OSInitMutex((OSMutex*)pMutex);
    }
    virtual ~CMutex() {
        if((OSMutex*)pMutex)
            free((OSMutex*)pMutex);
    }

    void lock(void) {
        if((OSMutex*)pMutex)
            OSLockMutex((OSMutex*)pMutex);
    }
    void unlock(void) {
        if((OSMutex*)pMutex)
            OSUnlockMutex((OSMutex*)pMutex);
    }
    bool tryLock(void) {
        if(!pMutex)
            return false;

        return (OSTryLockMutex((OSMutex*)pMutex) != 0);
    }
private:
    void *pMutex;
};

class CMutexLock {
public:
    CMutexLock() {
        mutex.lock();
    }
    virtual ~CMutexLock() {
        mutex.unlock();
    }
private:
    CMutex mutex;
};

#endif // _CMUTEX_H_