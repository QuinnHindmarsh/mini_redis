#include "thread_pool.h"
#include "../types/error.h" // Error, Error_code

#include <condition_variable> // std::condition_variable::notify_one, notify_all, wait
#include <cstddef>            // std::size_t
#include <functional>         // std::move_only_function
#include <mutex>              // std::mutex, std::lock_guard, std::unique_lock
#include <queue>              // std::queue::push, front, pop. SOMEDAY: replace with my own RB
#include <thread>             // std::thread, std::thread::join
#include <utility>            // std::move
#include <vector>

/* SOMEDAY: (after main handles errors)

problem:
1	Threads 1-4 start and go to sleep in wait
2	Building thread 5 throws std::system_error
3	The exception leaves the constructor, so ~Thread_pool() is skipped
4	Members are destroyed: m_cv and m_mutex go first, while 4 threads are still sleeping on them
5	m_workers is destroyed, and ~thread on joinable thread 1 calls std::terminate

pseudocode:
private: stop_and_join()
    lock; m_stop = true; unlock
    notify_all
    join every thread in m_workers

constructor:
    reserve
    try
        loop: emplace_back threads
    catch (...)                // any exception at all
        stop_and_join()        // only joins the threads that did start
        throw;                 // a bare throw; rethrows the SAME exception unchanged

destructor:
    stop_and_join()
*/

// public
Thread_pool::Thread_pool(std::size_t thread_count) // thread_count defaults to 12 as seen in .h
{
    if (thread_count == 0)
    {
        throw Error{Error_code::thread_pool_zero_workers};
    }

    m_workers.reserve(thread_count);

    for (std::size_t i{0}; i < thread_count; ++i)
    {
        m_workers.emplace_back(&Thread_pool::worker_loop, this);
    }
}

Thread_pool::~Thread_pool()
{
    { // lock scope
        std::lock_guard lock{m_mutex};
        m_stop = true;
    }

    m_cv.notify_all();

    for (std::thread &t : m_workers)
    {
        t.join();
    }
}

void Thread_pool::submit(std::move_only_function<void()> job)
{
    { // lock scope
        std::lock_guard lock{m_mutex};

        if (m_stop)
            return; // maybe correct to raise. Will readdress it later

        m_jobs.push(std::move(job));
    }
    m_cv.notify_one(); // Wakes a worker if at least one is sleeping.
}

// private

void Thread_pool::worker_loop()
{
    while (true)
    {
        std::move_only_function<void()> job{};
        { // lock scope

            // allows the lock to be released during m_cv.wait().
            // Always reacquires before it continues
            std::unique_lock lock{m_mutex};

            m_cv.wait(lock, [this]
                      { return m_stop || !m_jobs.empty(); });

            if (m_stop && m_jobs.empty())
                break;

            job = std::move(m_jobs.front());
            m_jobs.pop();
        }

        if (job)
        {
            // SOON: catch errors.
            job();
        }
    }
}
