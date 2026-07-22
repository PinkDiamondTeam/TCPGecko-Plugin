#pragma once

namespace stdwiiu{

class mutex{
    void *m_mutex = nullptr;
public:
    mutex();
    ~mutex();
    void lock();
    void unlock();
};

class mutex_locker{
    mutex m_mutex;
public:
    mutex_locker();
    ~mutex_locker();
};

}