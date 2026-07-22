#ifndef _ASYNC_DELETER_H
#define _ASYNC_DELETER_H

#include <queue>
#include "CThread.h"
#include "CMutex.h"

class AsyncDeleter : public CThread {
public:
    static void destroyInstance() {
        if(deleterInstance != NULL) {
            delete deleterInstance;
            deleterInstance = NULL;
        }
    }

    class Element {
    public:
        Element() {}
        virtual ~Element() {}
    };

    static void pushForDelete(AsyncDeleter::Element *e) {
        if(!deleterInstance) {
            deleterInstance = new AsyncDeleter;
        }
        deleterInstance->deleteElements.push(e);
    }

    static bool deleteListEmpty() {
        if(!deleterInstance) {
            return true;
        }
        return deleterInstance->deleteElements.empty();
    }

    static bool realListEmpty() {
        if(!deleterInstance) {
            return true;
        }
        return deleterInstance->realDeleteElements.empty();
    }

    static void triggerDeleteProcess(void);

private:
    AsyncDeleter();
    virtual ~AsyncDeleter();

    static AsyncDeleter *deleterInstance;

    void executeThread(void);

    bool exitApplication;
    std::queue<AsyncDeleter::Element *> deleteElements;
    std::queue<AsyncDeleter::Element *> realDeleteElements;
    CMutex deleteMutex;
};

#endif // _ASYNC_DELETER_H