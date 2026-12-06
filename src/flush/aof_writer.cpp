#include "aof_writer.h"
#include "../types/error.h" // Error, Error_code
#include "../types/fd.h"    // Fd
#include "../types/value.h" // Value_util::to_request_string

#include <fcntl.h>     // open, O_* flags
#include <sys/types.h> // ssize_t
#include <unistd.h>    // write, fdatasync

#include <array>
#include <cassert> // assert
#include <cerrno>  // errno, EINTR
#include <chrono>  // std::chrono::steady_clock, std::chrono::seconds, std::chrono::milliseconds
#include <cstddef> // std::size_t
#include <cstdio>  // std::perror, std::fprintf, stderr
#include <deque>
#include <filesystem> // std::filesystem::create_directories, std::filesystem::path
#include <mutex>      // std::lock_guard
#include <string>
#include <string_view>
#include <system_error> // std::error_code, std::generic_category
#include <thread>       // std::thread, std::this_thread::sleep_for
#include <utility>      // std::move
#include <vector>

// Public
Aof_writer::Aof_writer(const std::filesystem::path &path)
{
    // ::open's O_CREAT makes the file but not missing folders, so create logs/ first.
    // Returns false (not an error) if it already exists; only ec signals failure.
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
    if (ec)
    {
        std::fprintf(stderr, "create_directories: %s\n", ec.message().c_str());
    }

    // O_WRONLY: open for writing only
    // O_CREAT:  create the file if it doesn't exist (needs the mode argument)
    // O_APPEND: every write goes to the current end of the file
    // 0644:     permissions for a newly created file (owner rw, others r)
    m_fd = Fd{::open(path.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644)};

    if (!m_fd.is_valid())
    {
        std::perror("open");
    }

    m_thread = std::thread{&Aof_writer::run, this};
}

Aof_writer::~Aof_writer()
{
    m_stop = true;
    m_thread.join();
}

void Aof_writer::push(operation op, std::size_t shard_num)
{
    // Called while the caller holds its shard lock, so the lock order is always shard -> queue.
    std::lock_guard lock{m_queue_mutexes[shard_num]};
    m_queues[shard_num].push_back(std::move(op));
}

void Aof_writer::shutdown()
{
    m_stop = true;
}

// Private
void Aof_writer::drain_queues()
{
    for (std::size_t i{0}; i < m_queues.size(); ++i)
    {
        // Held only while moving ops into m_buffer, never across the write() to page cache or sync() to disk.
        std::lock_guard lock{m_queue_mutexes[i]};
        std::deque<operation> &dq{m_queues[i]};
        while (!dq.empty())
        {
            m_buffer.push_back(std::move(dq.front()));
            dq.pop_front();
        }
    }
}

void Aof_writer::write_all(std::string_view data)
{
    // Enforces in dev builds that m_dirty is set to true before calling.
    assert(m_dirty && "Set m_dirty to true before calling .write_all()");

    while (!data.empty())
    {
        ssize_t written = ::write(m_fd.get(), data.data(), data.size());
        if (written == -1)
        {
            if (errno == EINTR)
                continue;
            // Any other error (e.g. disk full, or open() failed so m_fd is -1) is fatal for now.
            throw Error{Error_code::aof_writer_write_failed, std::generic_category().message(errno)};
        }
        data.remove_prefix(static_cast<std::size_t>(written));
    }
}

void Aof_writer::write_buffer()
{
    if (!m_buffer.empty())
    {
        m_dirty = true;
    }

    for (const operation &op : m_buffer)
    {
        m_out = Value_util::to_request_string(op.first) + ' ' + Value_util::to_request_string(op.second) + '\n';
        write_all(m_out);
    }
}

void Aof_writer::sync()
{
    if (m_dirty)
    {
        if (fdatasync(m_fd.get()) == -1)
        {
            throw Error{Error_code::aof_writer_sync_failed, std::generic_category().message(errno)};
        }
        m_dirty = false;
    }
}

void Aof_writer::run()
{
    m_next_fsync = std::chrono::steady_clock::now() + std::chrono::seconds(1);

    while (!m_stop)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        drain_queues();
        write_buffer();
        if (std::chrono::steady_clock::now() > m_next_fsync)
        {
            sync();
            m_next_fsync += std::chrono::seconds(1);
        }
        m_buffer.clear(); // Leaves capacity unchanged
    }

    // records the remaining elements when m_stop is set to true. Imo in this scenario this is cleaner than any predicate I could use.
    drain_queues();
    write_buffer();
    sync();
}
