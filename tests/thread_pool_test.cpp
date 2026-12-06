#include "../src/net/thread_pool.h" // Thread_pool
#include "../src/types/error.h"     // Error_code
#include "expect_error.h"           // EXPECT_ERROR

#include <gtest/gtest.h> // TEST, EXPECT_EQ, ASSERT_EQ

#include <atomic>    // std::atomic
#include <cstddef>   // std::size_t, std::ptrdiff_t
#include <latch>     // std::latch
#include <stdexcept> // std::runtime_error
#include <vector>

// Every test reads its results AFTER the pool's scope ends. The destructor joins every worker,
// and join() guarantees everything the worker wrote is visible to the joining thread.
// These tests rely on the destructor finishing queued jobs before it returns.

TEST(ThreadPool, RunsSubmittedJobOnce)
{
    std::atomic<int> count{0};
    {
        Thread_pool pool{1};
        pool.submit([&count]
                    { ++count; });
    }
    EXPECT_EQ(count, 1);
}

TEST(ThreadPool, EachJobRunsOnceManyWorkers)
{
    // Job i only ever touches run_count[i]. Different elements are different memory locations,
    // so no two threads write the same int and a plain (non-atomic) vector is race-free.
    // Sized before the pool starts: a resize while workers run would move the elements.
    constexpr std::size_t job_count{100};
    std::vector<int> run_count(job_count, 0);
    {
        Thread_pool pool{4};
        for (std::size_t i{0}; i < job_count; ++i)
        {
            pool.submit([&run_count, i]
                        { ++run_count[i]; });
        }
    }

    for (std::size_t i{0}; i < job_count; ++i)
    {
        EXPECT_EQ(run_count[i], 1) << "job " << i;
    }
}

TEST(ThreadPool, ManyJobsAllRun)
{
    constexpr int job_count{1000};
    std::atomic<int> count{0};
    {
        Thread_pool pool{4};
        for (int i{0}; i < job_count; ++i)
        {
            pool.submit([&count]
                        { ++count; });
        }
    }
    EXPECT_EQ(count, job_count);
}

TEST(ThreadPool, OneWorkerRunsJobsInOrder)
{
    constexpr int job_count{100};
    std::vector<int> order{}; // only the single worker writes it, so no lock is needed
    {
        Thread_pool pool{1};
        for (int i{0}; i < job_count; ++i)
        {
            pool.submit([&order, i]
                        { order.push_back(i); });
        }
    }

    ASSERT_EQ(order.size(), static_cast<std::size_t>(job_count));
    for (int i{0}; i < job_count; ++i)
    {
        EXPECT_EQ(order[static_cast<std::size_t>(i)], i);
    }
}

TEST(ThreadPool, DestroyWithNoJobsReturns)
{
    // Hangs (rather than fails) if the destructor never wakes the sleeping workers.
    Thread_pool pool{4};
}

TEST(ThreadPool, WorkersRunJobsAtTheSameTime)
{
    // Each job waits until all 4 jobs have started. With fewer than 4 jobs running at
    // once, nobody gets past arrive_and_wait, so this hangs (rather than fails).
    constexpr std::ptrdiff_t worker_count{4};
    std::latch all_started{worker_count};
    std::atomic<int> finished{0};
    {
        Thread_pool pool{static_cast<std::size_t>(worker_count)};
        for (std::ptrdiff_t i{0}; i < worker_count; ++i)
        {
            pool.submit([&all_started, &finished]
                        {
                            all_started.arrive_and_wait();
                            ++finished; });
        }
    }
    EXPECT_EQ(finished, worker_count);
}

// An exception escaping a thread's function calls std::terminate. The pool catches it instead,
// so the worker survives and goes on to the next job (the error is printed to std::cerr).
TEST(ThreadPool, JobThatThrowsDoesNotStopWorker)
{
    std::atomic<int> count{0};
    {
        Thread_pool pool{1}; // one worker, so the second job only runs if that worker survived the first
        pool.submit([]
                    { throw std::runtime_error{"job failed on purpose"}; });
        pool.submit([&count]
                    { ++count; });
    }
    EXPECT_EQ(count, 1);
}

// SOMEDAY: no test for a job that submits another job. It works while the pool is running, but once the
//       destructor sets m_stop, submit() silently drops it (see the note in submit). Decide the intended
//       behaviour, then test it.

TEST(ThreadPool, ZeroWorkersThrows)
{
    EXPECT_ERROR(Thread_pool{0}, Error_code::thread_pool_zero_workers);
}
