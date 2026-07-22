#include "mutex.h"

#include <malloc.h>

#include <coreinit/mutex.h>

namespace stdwiiu{

mutex::mutex(){
    m_mutex = malloc(44);
    if(!m_mutex)
        return;

    OSInitMutex((OSMutex*)m_mutex);
}

mutex::~mutex(){
    if(m_mutex)
        free(m_mutex);
}

void mutex::lock(){
    if(m_mutex)
        OSLockMutex((OSMutex*)m_mutex);
}

void mutex::unlock(){
    if(m_mutex)
        OSUnlockMutex((OSMutex*)m_mutex);
}

mutex_locker::mutex_locker(){
    m_mutex.lock();
}

mutex_locker::~mutex_locker(){
    m_mutex.unlock();
}

}