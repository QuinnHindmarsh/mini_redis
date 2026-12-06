#include "handle_client.h"
#include "../core/config.h"     // Config::MAX_LINE, Config::RECV_BUFFER_SIZE
#include "../protocol/lexer.h"  // Lexer::tokenise
#include "../protocol/parser.h" // Parser::parse
#include "../store/execute.h"   // Executor::execute
#include "../store/store.h"     // Store
#include "../types/command.h"   // Command
#include "../types/error.h"     // Error
#include "../types/fd.h"        // Fd
#include "../types/token.h"     // Token

#include <sys/socket.h> // recv, send, MSG_NOSIGNAL
#include <sys/types.h>  // ssize_t

#include <array>
#include <cerrno>   // errno, EINTR
#include <cstddef>  // std::size_t
#include <cstdio>   // std::perror
#include <iostream> // std::cout (debugging)
#include <string>
#include <string_view>
#include <vector>

namespace
{
    // send() can write fewer bytes than asked (e.g. when the kernel's outgoing buffer is nearly full).
    // Keeps sending until every byte of message is gone. Returns false if the connection failed.
    bool send_all(const Fd &fd, std::string_view message)
    {
        while (!message.empty())
        {
            // MSG_NOSIGNAL: if the client has already closed, return -1 (errno EPIPE) instead of
            // raising SIGPIPE, whose default action kills the whole server.
            ssize_t bytes_sent = send(fd.get(), message.data(), message.size(), MSG_NOSIGNAL);
            if (bytes_sent == -1)
            {
                if (errno == EINTR)
                    continue; // interrupted by a signal before sending anything: retry
                std::perror("send");
                return false;
            }
            // drop the bytes that were sent; the next send starts from the first unsent byte
            message.remove_prefix(static_cast<std::size_t>(bytes_sent));
        }
        return true;
    }
}

// client_fd is borrowed: the caller (Server::run's client job) removes it from the server's client list before closing it.
void Handle_client::handle_client(const Fd &client_fd, Store &store)
{
    std::array<char, Config::RECV_BUFFER_SIZE> buffer{};
    std::string current_message{};

    while (true)
    {
        ssize_t bytes_received = recv(client_fd.get(), buffer.data(), buffer.size(), 0);
        if (bytes_received == 0)
        {
            std::cout << "client disconnected" << '\n';
            break;
        }
        else if (bytes_received == -1)
        {
            if (errno == EINTR)
                continue;
            std::perror("recv");
            break;
        }

        // bytes_received is >= 1 here (0 and -1 were handled above), so the cast to unsigned is safe
        std::string_view received{buffer.data(), static_cast<std::size_t>(bytes_received)};

        for (char c : received)
        {
            if (c == '\n')
            {
                bool message_sent{};
                try
                {
                    std::vector<Token> tokens = Lexer::tokenise(current_message);
                    Command cmd = Parser::parse(tokens);
                    std::string response = Executor::execute(cmd, store);
                    message_sent = send_all(client_fd, response + '\n');
                }
                catch (const Error &e)
                {
                    // e.g. "-ERR LEXER006 Unknown keyword: GETS"
                    message_sent = send_all(client_fd, std::string{"-ERR "} + e.what() + '\n');
                }
                catch (...)
                {
                    // anything that isn't ours (e.g. std::bad_alloc): reply rather than let it kill the server
                    message_sent = send_all(client_fd, "-ERR\n");
                }
                current_message.clear();
                if (!message_sent)
                {
                    std::cout << "client disconnected" << '\n';
                    break;
                }
            }
            else
            {
                current_message.push_back(c);

                if (current_message.size() > Config::MAX_LINE)
                {
                    // SOMEDAY: perror appends strerror(errno), but nothing set errno here, so it prints an unrelated
                    //       message; std::cerr fits. Also decide whether the client gets an -ERR reply before disconnect.
                    std::perror("Line longer than max was sent by client - causing a forceful disconnect");
                    break;
                }
            }
        }
    }
}
