#pragma once
#include <cstddef>    //size_t
#include <functional> // std::function
#include <vector>
#include <queue> // TODO: replace with my own RB
#include <thread>
#include <condition_variable>
#include <mutex>
class Thread_pool
{
public:
    explicit Thread_pool(size_t thread_count = 12);
    ~Thread_pool();

    Thread_pool(Thread_pool &other);
    Thread_pool &operator=(const Thread_pool &other);

    Thread_pool(Thread_pool &&other);
    Thread_pool &operator=(Thread_pool &&other);

    void submit(std::function<void()> job);

private:
    void worker_loop();

    std::vector<std::thread> m_workers;
    std::queue<std::function<void()>> m_jobs;
    std::mutex m_mutex;
    std::condition_variable m_cv;
    bool m_stop{false};
};
