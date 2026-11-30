#pragma once
#include <condition_variable> // std::condition_variable
#include <cstddef>            // size_t
#include <functional>         // std::function
#include <mutex>              // std::mutex
#include <queue>              // std::queue. TODO: replace with my own RB
#include <thread>             // std::thread
#include <vector>

class Thread_pool
{
public:
    // TODO: stubbing out temporarially to get compiling
    explicit Thread_pool(size_t [[maybe_unused]] thread_count = 12) {};
    ~Thread_pool() = delete;

    Thread_pool(Thread_pool const &other) = delete;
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
