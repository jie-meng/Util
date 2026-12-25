#include "thread.hpp"
#ifdef _PLATFORM_WINDOWS_
#include <process.h>
#include <windows.h>
#endif
#ifdef _PLATFORM_UNIX_
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#ifdef _ANDROID_
#include <thread_db.h>
#endif
#endif

namespace util
{

#ifdef _PLATFORM_WINDOWS_
void sleep(size_t s)
{
    ::Sleep(s * 1000);
}

void msleep(size_t ms)
{
    ::Sleep(ms);
}

unsigned long getCurrentThreadId()
{
    return ::GetCurrentThreadId();
}

struct Mutex::MutexData
{
   HANDLE hmutex_;
   //CRITICAL_SECTION cs_;
};

Mutex::Mutex() :
    pdata_(new MutexData())
{
    pdata_->hmutex_ = ::CreateMutex(NULL, FALSE, NULL);
    //::InitializeCriticalSection(&pdata_->cs_);
}
Mutex::~Mutex()
{
    ::CloseHandle(pdata_->hmutex_);
    //::DeleteCriticalSection(&pdata_->cs_);
}

void Mutex::lock()
{
    ::WaitForSingleObject(pdata_->hmutex_, INFINITE);
    //::EnterCriticalSection(&pdata_->cs_);
}

void Mutex::unlock()
{
    ::ReleaseMutex(pdata_->hmutex_);
    //::LeaveCriticalSection(&pdata_->cs_);
}

struct Lock::LockData
{
    HANDLE hlock_;
};

Lock::Lock() :
    pdata_(new LockData())
{
    pdata_->hlock_ = ::CreateEvent(NULL, FALSE, FALSE, NULL);
}

Lock::~Lock()
{
    ::CloseHandle(pdata_->hlock_);
}

void Lock::wait(bool reset)
{
    if(reset)
        ::ResetEvent(pdata_->hlock_);
    ::WaitForSingleObject(pdata_->hlock_, INFINITE);
}

bool Lock::timedWait(size_t ms, bool reset)
{
    if(reset)
        ::ResetEvent(pdata_->hlock_);
    return WAIT_OBJECT_0 == ::WaitForSingleObject(pdata_->hlock_, ms) ? true : false;
}

void Lock::notify()
{
    ::SetEvent(pdata_->hlock_);
}

struct Thread::ThreadData
{
    typedef std::function<void ()> ThreadFunc;
    ThreadData(ThreadFunc tf) :
        tf_(tf),
        hthread_(0),
        id_(0)
    {}
    ThreadFunc tf_;
    HANDLE hthread_;
    unsigned int id_;
};

Thread::Thread(ThreadFunc tf) :
    pdata_(new ThreadData(tf))
{}

Thread::~Thread()
{
    ::CloseHandle(pdata_->hthread_);
}

bool Thread::start(size_t stack_size)
{
    ThreadFunc* pcf = new ThreadFunc(pdata_->tf_);
    pdata_->hthread_ = (HANDLE)::_beginthreadex(0,
                                        stack_size,
                                        (unsigned int (__stdcall*)(void*))Thread::threadFunc,
                                        reinterpret_cast<void*>(pcf),
                                        0,
                                        &pdata_->id_);

    return (pdata_->hthread_) ? true : false;
}

void Thread::join()
{
    //return WAIT_OBJECT_0 == ::WaitForSingleObject(pdata_->hthread_, INFINITE) ? true : false;
    ::WaitForSingleObject(pdata_->hthread_, INFINITE);
}

void Thread::kill()
{
    ::TerminateThread(pdata_->hthread_, 0);
    ::CloseHandle(pdata_->hthread_);
    pdata_->hthread_ = 0;
}

unsigned int Thread::threadFunc(void* param)
{
    if (!param)
        return -1;
    std::unique_ptr<ThreadFunc> ap_tf(reinterpret_cast<ThreadFunc*>(param));
    if(*ap_tf)
        (*ap_tf)();

    return 0;
}

#endif // _PLATFORM_WINDOWS_

#ifdef _PLATFORM_UNIX_

void sleep(size_t s)
{
    ::sleep(s);
}

void msleep(size_t ms)
{
    ::usleep(ms * 1000);
}

unsigned long getCurrentThreadId()
{
    return (unsigned long)pthread_self();
}

struct Mutex::MutexData
{
   pthread_mutex_t mutex_;
};

Mutex::Mutex() :
    pdata_(new MutexData())
{
    //recursive, same as Windows mutex
    pthread_mutexattr_t mattr;
    ::pthread_mutexattr_init(&mattr);
    ::pthread_mutexattr_settype(&mattr, PTHREAD_MUTEX_RECURSIVE);
    ::pthread_mutex_init(&pdata_->mutex_, &mattr);
    ::pthread_mutexattr_destroy(&mattr);
}
Mutex::~Mutex()
{
    ::pthread_mutex_destroy(&pdata_->mutex_);
}

void Mutex::lock()
{
     ::pthread_mutex_lock(&pdata_->mutex_);
}

void Mutex::unlock()
{
     ::pthread_mutex_unlock(&pdata_->mutex_);
}

//Same semantics as Windows auto-reset event: notify() is remembered until one wait consumes it.
//pthread is used instead of std::condition_variable because Thread::kill() may cancel a waiting thread,
//and std::condition_variable::wait can be noexcept, which would terminate the process.
struct Lock::LockData
{
    pthread_mutex_t mutex_;
    pthread_cond_t cond_;
    bool notified_;
};

namespace
{

class PthreadMutexGuard
{
public:
    explicit PthreadMutexGuard(pthread_mutex_t& mutex) : mutex_(mutex) { ::pthread_mutex_lock(&mutex_); }
    ~PthreadMutexGuard() { ::pthread_mutex_unlock(&mutex_); }
private:
    pthread_mutex_t& mutex_;
private:
    DISALLOW_COPY_AND_ASSIGN(PthreadMutexGuard)
};

} // namespace

Lock::Lock() :
    pdata_(new LockData())
{
    ::pthread_mutex_init(&pdata_->mutex_, NULL);
    ::pthread_cond_init(&pdata_->cond_, NULL);
    pdata_->notified_ = false;
}

Lock::~Lock()
{
    ::pthread_cond_destroy(&pdata_->cond_);
    ::pthread_mutex_destroy(&pdata_->mutex_);
}

void Lock::wait(bool reset)
{
    PthreadMutexGuard guard(pdata_->mutex_);
    if (reset)
        pdata_->notified_ = false;
    while (!pdata_->notified_)
        ::pthread_cond_wait(&pdata_->cond_, &pdata_->mutex_);
    pdata_->notified_ = false;
}

bool Lock::timedWait(size_t ms, bool reset)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_REALTIME, &ts) < 0)
        return false;

    ts.tv_sec += ms / 1000;
    ts.tv_nsec += (ms % 1000) * 1000 * 1000;
    if (ts.tv_nsec >= 1000000000L)
    {
        ts.tv_sec += 1;
        ts.tv_nsec -= 1000000000L;
    }

    PthreadMutexGuard guard(pdata_->mutex_);
    if (reset)
        pdata_->notified_ = false;
    int ret(0);
    while (!pdata_->notified_ && 0 == ret)
        ret = ::pthread_cond_timedwait(&pdata_->cond_, &pdata_->mutex_, &ts);

    bool notified = pdata_->notified_;
    pdata_->notified_ = false;
    return notified;
}

void Lock::notify()
{
    PthreadMutexGuard guard(pdata_->mutex_);
    pdata_->notified_ = true;
    ::pthread_cond_signal(&pdata_->cond_);
}

struct Thread::ThreadData
{
    typedef std::function<void ()> ThreadFunc;
    ThreadData(ThreadFunc tf) :
        tf_(tf),
        joinable_(false)
    {}
    ThreadFunc tf_;
    pthread_t a_thread_;
    bool joinable_;
};

Thread::Thread(ThreadFunc tf) :
    pdata_(new ThreadData(tf))
{}

Thread::~Thread()
{
    if (pdata_->joinable_)
        ::pthread_detach(pdata_->a_thread_);
}

bool Thread::start(size_t stack_size)
{
    if (pdata_->joinable_)
    {
        ::pthread_detach(pdata_->a_thread_);
        pdata_->joinable_ = false;
    }

    pthread_attr_t attr;
    if (0 != ::pthread_attr_init(&attr))
        return false;
    //fall back to default stack size if the given one is invalid
    if (stack_size > 0)
        ::pthread_attr_setstacksize(&attr, stack_size);

    ThreadFunc* pcf = new ThreadFunc(pdata_->tf_);
    int res = ::pthread_create(&pdata_->a_thread_, &attr, (void* (*)(void*))Thread::threadFunc, pcf);
    ::pthread_attr_destroy(&attr);

    if (0 != res)
    {
        delete pcf;
        return false;
    }

    pdata_->joinable_ = true;
    return true;
}

void Thread::join()
{
    if (!pdata_->joinable_)
        return;

    ::pthread_join(pdata_->a_thread_, NULL);
    pdata_->joinable_ = false;
}

void Thread::kill()
{
	//not define _ANDROID_ !!!
#ifndef _ANDROID_
    if (pdata_->joinable_)
        pthread_cancel(pdata_->a_thread_);
#endif
}

unsigned int Thread::threadFunc(void* param)
{
    if (!param)
        return -1;
    //not define _ANDROID_ !!!
#ifndef _ANDROID_
    int res = pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, 0);
    if (0 != res)
        return -1;
    res = pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, 0);
    if (0 != res)
        return -1;
#endif
    std::unique_ptr<ThreadFunc> ap_tf(reinterpret_cast<ThreadFunc*>(param));
    if(*ap_tf)
        (*ap_tf)();
    return 0;
}
#endif //_PLATFORM_LINUX_

} // namespace util
