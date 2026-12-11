#include <stdio.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/wait.h>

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

    // child: keyboard -> server, parent: server -> screen
    fflush(stdout); // so the child does not print buffered text a second time
    pid_t pid = fork();
    if (pid < 0)
    {
        perror("fork failed");
        close(socket_fd);
        return -1;
    }

    if (pid == 0)
    {
        while (fgets(buffer, sizeof(buffer), stdin) != NULL)
        {
            if (write(socket_fd, buffer, strlen(buffer)) < 0)
            {
                perror("write failed");
                break;
            }
        }
        // Ctrl+D tell the server we are done sending, it then closes and the parent exits
        shutdown(socket_fd, SHUT_WR);
        close(socket_fd);
        exit(0);
    }

    // read() returns 0 when the server closes the connection
    while ((read_bytes = read(socket_fd, read_buffer, sizeof(read_buffer) - 1)) > 0)
    {
        read_buffer[read_bytes] = '\0';
        printf("%s\n> ", read_buffer);
        fflush(stdout);
    }
    printf("\nserver closed the connection\n");

    // the child may still be waiting for the keyboard, stop it and wait for it
    kill(pid, SIGTERM);
    waitpid(pid, NULL, 0);

    close(socket_fd);
    return 0;
}
