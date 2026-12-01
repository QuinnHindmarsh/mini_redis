#include "handle_client.h"
#include "../store/store.h" // Store

#include <sys/socket.h> // recv, send, MSG_NOSIGNAL
#include <sys/types.h>  // ssize_t
#include <unistd.h>     // close

#include <array>
#include <cstddef>  // std::size_t
#include <cstdio>   // perror
#include <iostream> // std::cout (debugging)
#include <string>
#include <string_view>

// main event loop, one for each client. controls the flow of the program
// SOON: client_fd is closed by hand at the end. Once the parser (which throws) runs in this loop, an exception leaks the fd. Consider a small RAII fd wrapper (also removes the manual close in throw_error/~Server).
void Server::handle_client(int client_fd)
{
    // TODO: TCP is a byte stream. One recv can hold half a command or several commands. Append to a per-connection std::string and process one line per '\n'.
    // TODO: send can send fewer bytes than asked. Loop until all of the reply is sent (a send_all helper).
    std::array<char, 1024> buffer{};
    constexpr std::string_view reply{"NOT IMPLEMENTED\n"};
    std::string current_message{};
    while (true)
    {
        ssize_t bytes_recived = recv(client_fd, buffer.data(), buffer.size(), 0);
        if (bytes_recived == 0)
        {
            std::cout << "client disconnected" << '\n';
            break;
        }
        else if (bytes_recived == -1)
        {
            perror("recv");
            break;
        }

        std::string_view client_message{buffer.data(), static_cast<std::size_t>(bytes_recived)};
        std::cout << client_message << '\n';

        for (char c : client_message)
        {
            if (c == '\n')
            {
                // do something
                current_message = {};
            }
            else
            {
                current_message.push_back(c);
            }
        }

        if (send(client_fd, reply.data(), reply.size(), MSG_NOSIGNAL) == -1)
        {
            perror("send");

            break;
        }
    }

    close(client_fd);
}
