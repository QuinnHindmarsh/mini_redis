#pragma once
#include <condition_variable> // std::condition_variable
#include <cstddef>            // std::size_t
#include <functional>         // std::function
#include <mutex>              // std::mutex
#include <queue>              // std::queue. SOMEDAY: replace with my own RB
#include <thread>             // std::thread
#include <vector>

class Thread_pool
{
public:
    // soon: stubbing out temporarily to get compiling
    explicit Thread_pool(std::size_t thread_count [[maybe_unused]] = 12) {}
    ~Thread_pool() {}

    Thread_pool(const Thread_pool &other) = delete;
    Thread_pool &operator=(const Thread_pool &other) = delete;

    Thread_pool(Thread_pool &&other) = delete;
    Thread_pool &operator=(Thread_pool &&other) = delete;

    void submit(std::function<void()> job);

private:
    void worker_loop();

    std::vector<std::thread> m_workers;
    std::queue<std::function<void()>> m_jobs;
    std::mutex m_mutex;
    std::condition_variable m_cv;
    bool m_stop{false};
};
