#include "AsyncDeleter.h"

AsyncDeleter * AsyncDeleter::deleterInstance = NULL;

AsyncDeleter::AsyncDeleter()
    : CThread(CThread::eAttributeAffCore1 | CThread::eAttributePinnedAff)
    , exitApplication(false) {
}

AsyncDeleter::~AsyncDeleter() {
    exitApplication = true;
}

void AsyncDeleter::triggerDeleteProcess(void) {
    if(!deleterInstance){
        return;
    }

    //! to trigger the event after GUI process is finished execution
    //! this function is used to swap elements from one to next array
    if(!deleterInstance->deleteElements.empty()) {
        deleterInstance->deleteMutex.lock();
        while(!deleterInstance->deleteElements.empty()) {
            deleterInstance->realDeleteElements.push(deleterInstance->deleteElements.front());
            deleterInstance->deleteElements.pop();
        }
        deleterInstance->deleteMutex.unlock();
        deleterInstance->resumeThread();
    }
}

void AsyncDeleter::executeThread(void) {
    while(!exitApplication || !realDeleteElements.empty()) {
        if(realDeleteElements.empty()) suspendThread();
        //! delete elements that require post process deleting
        //! because otherwise they would block or do invalid access on GUI thread
        while(!realDeleteElements.empty()) {
            deleteMutex.lock();
            AsyncDeleter::Element *element = realDeleteElements.front();
            realDeleteElements.pop();
            deleteMutex.unlock();

            delete element;
        }
    }

}