#include "thread.h"

#include <malloc.h>

#include <coreinit/thread.h>

namespace stdwiiu{

int thread::threadMain(int argc, const char**arg){
    if(arg) return ((thread*)arg)->m_thread_main();
    else return -1;
}

thread::thread(std::function<int()> thread_main, Attributes attributes, int priority, int stackSize){
    create(thread_main, attributes, priority, stackSize);
}

thread::~thread(){
    shutdown();
}

int thread::join(){
    int ret_val = 0;
    OSJoinThread((OSThread*)m_osThread, &ret_val);
    return ret_val;
}

void thread::suspend(){
    if(isSuspended()) return;
    if((OSThread*)m_osThread) OSSuspendThread((OSThread*)m_osThread);
}

void thread::resume(){
    if(!isSuspended()) return;
    if((OSThread*)m_osThread) OSResumeThread((OSThread*)m_osThread);
}

void thread::setPriority(int prio){
    if((OSThread*)m_osThread) OSSetThreadPriority((OSThread*)m_osThread, prio);
}

bool thread::isSuspended(){
    if((OSThread*)m_osThread) return OSIsThreadSuspended((OSThread*)m_osThread);
    else return false;
}

bool thread::isTerminated(){
    if((OSThread*)m_osThread) return OSIsThreadTerminated((OSThread*)m_osThread);
    else return false;
}

bool thread::isTerminatedFlag(){
    if(isTerminated() && !m_isTerminatedFlag){
        m_isTerminatedFlag = true;
        return true;
    }
    else return false;
}

bool thread::isRunning(){
    return !isSuspended() && !isTerminated();
}

void thread::create(std::function<int()> thread_main, Attributes attributes, int priority, int stackSize){
    void *osThread = memalign(8, 0x1000);
    char *threadStack = (char*) memalign(0x20, stackSize);
    if(osThread && threadStack){
        this->m_thread_main = thread_main;
        OSCreateThread((OSThread*)osThread, &threadMain, 1, (char*)this, (void*)(threadStack+stackSize), stackSize, priority, (int)attributes);
        this->m_osThread = osThread;
        this->m_threadStack = threadStack;
        this->m_attr = attributes;
        resume();
    }
}

void thread::shutdown(){
    if((OSThread*)m_osThread && !(m_attr & Attributes::Detach) && !isTerminated()) {
        while(isSuspended()) resume();
        OSJoinThread((OSThread*)m_osThread, NULL);
    }
    if(m_threadStack) {
        free(m_threadStack);
    }
    if((OSThread*)m_osThread) {
        free((OSThread*)m_osThread);
    }
    m_osThread = NULL;
    m_threadStack = NULL;
}

namespace this_thread{

void sleep_until(sleep_time type, int time){
    if(type == sleep_time::Nanosecs ) OSSleepTicks(OSSecondsToTicks(time / 1000000000));
    if(type == sleep_time::Microsecs) OSSleepTicks(OSSecondsToTicks(time / 1000000));
    if(type == sleep_time::Millisecs) OSSleepTicks(OSSecondsToTicks(time / 1000));
    if(type == sleep_time::Seconds  ) OSSleepTicks(OSSecondsToTicks(time));
    if(type == sleep_time::Minutes  ) OSSleepTicks(OSSecondsToTicks(time * 60));
    if(type == sleep_time::Hours    ) OSSleepTicks(OSSecondsToTicks(time * 60 * 60));
    if(type == sleep_time::Days     ) OSSleepTicks(OSSecondsToTicks(time * 60 * 60 * 24));
    if(type == sleep_time::Weeks    ) OSSleepTicks(OSSecondsToTicks(time * 60 * 60 * 24 * 7));
    if(type == sleep_time::Months   ) OSSleepTicks(OSSecondsToTicks(time * 60 * 60 * 24 * 30));
    if(type == sleep_time::Years    ) OSSleepTicks(OSSecondsToTicks(time * 60 * 60 * 24 * 365));
}

}

}