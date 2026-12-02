#include <arpa/inet.h>  // htons, htonl
#include <netinet/in.h> // sockaddr_in, INADDR_ANY
#include <sys/socket.h> // socket, setsockopt, bind, listen, accept, send, recv, sockaddr, AF_INET, SOCK_STREAM, SOL_SOCKET, SO_REUSEADDR, SOMAXCONN, MSG_NOSIGNAL
#include <sys/types.h>  // ssize_t
#include <unistd.h>     // close

#include <array>
#include <cstddef>  // std::size_t
#include <cstdio>   // perror
#include <iostream> // std::cout
#include <string_view>

int main()
{
    int listen_fd{socket(AF_INET, SOCK_STREAM, 0)};

    if (listen_fd == -1)
    {
        perror("socket");
        return -1;
    }

    std::cout << listen_fd << '\n';

    sockaddr_in server_address{};

    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(6379);
    server_address.sin_addr.s_addr = htonl(INADDR_ANY);

    int one = 1;

    if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one)) == -1)
    {
        perror("setsockopt");
        return -1;
    }

    if (bind(listen_fd, reinterpret_cast<sockaddr *>(&server_address), sizeof(server_address)) == -1)
    {
        perror("bind");
        return -1;
    }

    if (listen(listen_fd, SOMAXCONN) == -1)
    {
        perror("listen");
        return -1;
    }

    int client_fd = accept(listen_fd, nullptr, nullptr);
    if (client_fd == -1)
    {
        perror("accept");
        return -1;
    }

    std::cout << "client connected, client fd = " << client_fd << '\n';

    std::array<char, 1024> buffer{};

    constexpr std::string_view reply{"+PONG\n"};
    while (true)
    {
        ssize_t bytes_read = recv(client_fd, buffer.data(), buffer.size(), 0);
        if (bytes_read == 0)
        {
            std::cout << "client disconnected" << '\n';
            break;
        }
        else if (bytes_read == -1)
        {
            perror("recv");
            break;
        }

        std::string_view client_message{buffer.data(), static_cast<std::size_t>(bytes_read)};
        if (client_message != "PING\n")
        {
            continue;
        }

        if (send(client_fd, reply.data(), reply.size(), MSG_NOSIGNAL) == -1)
        {
            perror("send");
            break;
        }
    }

    close(client_fd);
    close(listen_fd);

    return 0;
}
