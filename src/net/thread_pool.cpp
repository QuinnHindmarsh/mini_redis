#include "thread_pool.h"
#include "../types/error.h" // Error, Error_code

#include <condition_variable> // std::condition_variable::notify_one, notify_all, wait
#include <cstddef>            // std::size_t
#include <exception>          // std::exception
#include <functional>         // std::move_only_function
#include <iostream>           // std::cerr
#include <mutex>              // std::mutex, std::lock_guard, std::unique_lock
#include <queue>              // std::queue::push, front, pop. SOMEDAY: replace with my own RB
#include <thread>             // std::thread, std::thread::join
#include <utility>            // std::move
#include <vector>

// public
Thread_pool::Thread_pool(std::size_t thread_count)
{
    if (thread_count == 0)
    {
        throw Error{Error_code::thread_pool_zero_workers};
    }

    m_workers.reserve(thread_count);

    // Starting a thread can throw std::system_error (e.g. the OS is out of threads). If thread 5 fails, threads 1-4
    // are already running and sleeping on m_cv. The destructor never runs for a constructor that threw, so without
    // this catch the members are destroyed under those threads, and ~thread on a joinable thread calls std::terminate.
    try
    {
        for (std::size_t i{0}; i < thread_count; ++i)
        {
            m_workers.emplace_back(&Thread_pool::worker_loop, this);
        }
    }
    catch (...) // any exception at all
    {
        stop_and_join(); // joins only the threads that did start
        throw;           // a bare throw rethrows the same exception, unchanged
    }
}

Thread_pool::~Thread_pool()
{
    stop_and_join();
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
            // An exception escaping a thread's function calls std::terminate, killing the whole server.
            // Catch it here so one failed job only costs that job; the worker moves on to the next one.
            try
            {
                job();
            }
            catch (const std::exception &e)
            {
                std::cerr << "thread pool: a job threw: " << e.what() << '\n';
            }
            catch (...)
            {
                std::cerr << "thread pool: a job threw a non-standard exception" << '\n';
            }
        }
    }
}

void Thread_pool::stop_and_join()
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
