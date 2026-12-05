#include "aof_writer.h"
#include <deque>
#include <utility>

// Public
template <std::size_t Producers>
Aof_writer<Producers>::Aof_writer() : {}

template <std::size_t Producers>
Aof_writer<Producers>::~Aof_writer() {}

template <std::size_t Producers>
void Aof_writer<Producers>::push(operation op, std::size_t shard_num) {}

template <std::size_t Producers>
void Aof_writer<Producers>::shutdown() {}

// Private
template <std::size_t Producers>
void Aof_writer<Producers>::drain_queues()
{
    for (std::deque<operation> &dq : m_queues)
    {
        while (!dq.qmpty())
        {
            m_buffer.push(std::move(dq.front()));
            dq.pop_front();
        }
        dq.clean();
    }
}

template <std::size_t Producers>
void Aof_writer<Producers>::write_all()
{
}
template <std::size_t Producers>
void Aof_writer<Producers>::write_buffer()
{
}
template <std::size_t Producers>
void Aof_writer<Producers>::sync(bool force)
{
}

template <std::size_t Producers>
void Aof_writer<Producers>::run()
{
}
