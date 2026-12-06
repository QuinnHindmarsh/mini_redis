#pragma once
#include <condition_variable> // std::condition_variable
#include <cstddef>            // std::size_t
#include <functional>         // std::move_only_function
#include <mutex>              // std::mutex
#include <queue>              // std::queue. SOMEDAY: replace with my own RB
#include <thread>             // std::thread
#include <vector>

class Thread_pool
{
public:
    explicit Thread_pool(std::size_t thread_count);
    ~Thread_pool();

    Thread_pool(const Thread_pool &other) = delete;
    Thread_pool &operator=(const Thread_pool &other) = delete;

    Thread_pool(Thread_pool &&other) = delete;
    Thread_pool &operator=(Thread_pool &&other) = delete;

    // Jobs are std::move_only_function rather than std::function. std::function is copyable, so it
    // requires whatever it holds to be copyable too. A job that captures a move-only Fd (a client
    // socket) can't be copied, so it wouldn't compile. A job only ever runs once on one worker, so it
    // never needs copying. Bonus: a job dropped without running (submit after stop) still destroys
    // its Fd, which closes the socket.
    void submit(std::move_only_function<void()> job);

private:
    void worker_loop();

    // Wakes every worker, lets them finish the queued jobs, then joins them.
    // Only joins the threads in m_workers, so it is also safe when the constructor failed partway.
    void stop_and_join();

    std::vector<std::thread> m_workers;
    std::queue<std::move_only_function<void()>> m_jobs; // guarded by m_mutex
    std::mutex m_mutex;
    std::condition_variable m_cv;
    bool m_stop{false}; // guarded by m_mutex
};
