#pragma once

#include <functional>

namespace stdwiiu{

class thread{
public:
    enum Attributes{
        None              = 0x07,
        AffCore0          = 0x01,
        AffCore1          = 0x02,
        AffCore2          = 0x04,
        Detach            = 0x08,
        PinnedAff         = 0x10
    };
private:
    std::function<int()> m_thread_main;
    void *m_osThread = nullptr;
    char *m_threadStack = nullptr;
    Attributes m_attr = Attributes::None;
    bool m_isTerminatedFlag = false;

    static int threadMain(int argc, const char**arg);
public:
    thread() = default;
    thread(std::function<int()> thread_main, Attributes attributes = Attributes::AffCore2, int priority = 16, int stackSize = 0x8000);
    ~thread();
    int join();
    void suspend();
    void resume();
    void setPriority(int prio = 16);
    bool isSuspended();
    bool isTerminated();
    bool isTerminatedFlag();
    bool isRunning();
    void create(std::function<int()> thread_main, Attributes attributes = Attributes::AffCore2, int priority = 16, int stackSize = 0x8000);
    void shutdown();
};

enum class sleep_time{
    Nanosecs,
    Microsecs,
    Millisecs,
    Seconds,
    Minutes,
    Hours,
    Days,
    Weeks,
    Months,
    Years,
};

namespace this_thread{

void sleep_until(sleep_time type, int time);

}

}