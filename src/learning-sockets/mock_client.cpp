#include <arpa/inet.h>  // inet_pton, htons
#include <netinet/in.h> // sockaddr_in
#include <sys/socket.h> // socket, connect, send, recv, sockaddr, AF_INET, SOCK_STREAM, MSG_NOSIGNAL
#include <sys/types.h>  // ssize_t

#include <array>
#include <cstddef>  // std::size_t
#include <cstdio>   // perror
#include <iostream> // std::cout
#include <string_view>

int main()
{
    int sender_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sender_fd == -1)
    {
        perror("socket");
        return -1;
    }
    sockaddr_in client_address{};
    client_address.sin_family = AF_INET;
    client_address.sin_port = htons(6379);
    if (inet_pton(AF_INET, "127.0.0.1", &client_address.sin_addr) == -1)
    {
        perror("inet pton");
        return -1;
    }

    if (connect(sender_fd, reinterpret_cast<sockaddr *>(&client_address), sizeof(client_address)) == -1)
    {
        perror("connect");
        return -1;
    }

    std::string_view msg = "PING\n";

    if (send(sender_fd, msg.data(), msg.size(), MSG_NOSIGNAL) == -1)
    {
        perror("send");
        return -1;
    }

    std::array<char, 1024> buffer{};
    ssize_t bytes_read = recv(sender_fd, buffer.data(), buffer.size(), 0);
    if (bytes_read == 0)
    {
        std::cout << "No response" << '\n';
    }
    else if (bytes_read == -1)
    {
        perror("recv");
    }
    else
    {
        std::string_view server_message{buffer.data(), static_cast<std::size_t>(bytes_read)};
        std::cout << server_message << '\n';
    }
}
