#include <stdio.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>
#include <poll.h>

#define PORT 8080

int main(int argc, char const *argv[])
{
    int socket_fd;
    struct sockaddr_in server_addr;
    char buffer[1024];
    char read_buffer[1024];
    int read_bytes;
    if (argc < 2)
    {
        printf("usage: %s <server_ip>\n", argv[0]);
        return -1;
    }

    if ((socket_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) // IPv4, tcp
    {
        printf("\n Socket creation error \n");
        return -1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);

    if (inet_aton(argv[1], &server_addr.sin_addr) == 0) // turn ip to binary
    {

        printf("\nInvalid address/Address not supported \n");
        return -1;
    }

    if (connect(socket_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        printf("\nConnection Failed \n");
        return -1;
    }

    printf("connected to %s:%d, type messages (Ctrl+D to quit)\n", argv[1], PORT);

    // watch both the server socket and the keyboard so we notice when the server closes the connection (read returns 0)
    struct pollfd fds[2];
    fds[0].fd = socket_fd; // server socket
    fds[0].events = POLLIN;
    fds[1].fd = STDIN_FILENO; // keyboard socket
    fds[1].events = POLLIN;

    while (1)
    {
        if (poll(fds, 2, -1) < 0) // sleeps until the socket or the keyboard has something. -1 means no timeout. It returns -1 on error
        {
            perror("poll failed");
            break;
        }

        if (fds[0].revents & (POLLIN | POLLHUP))
        {
            read_bytes = read(socket_fd, read_buffer, sizeof(read_buffer) - 1);
            if (read_bytes <= 0)
            {
                printf("\nserver closed the connection\n");
                break;
            }
            read_buffer[read_bytes] = '\0';
            printf("%s\n> ", read_buffer);
            fflush(stdout);
        }

        if (fds[1].revents & POLLIN)
        {
            if (fgets(buffer, sizeof(buffer), stdin) == NULL)
                break;
            if (write(socket_fd, buffer, strlen(buffer)) < 0)
            {
                perror("write failed");
                break;
            }
        }
    }

    close(socket_fd);
    return 0;
}