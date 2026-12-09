#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <signal.h>
#include "calcw.h"
#define PORT 8080
int main(int argc, char *argv[])
{
    int upper_bound = 100;
    int lower_bound = 0;
    int guess = -1;
    int weight = 0;
    int target = -1;
    for (int i = 0; i < 10; i++)
    {
        target = rand() % (upper_bound - lower_bound + 1) + lower_bound;
    }
    if (target == -1)
    {
        perror("fail target");
        exit(1);
    }

    int server_socket;
    if ((server_socket = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        perror("socket failed");
        exit(1);
    }
    printf("socket created in fd=%d\n", server_socket);
    struct sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY; // προσβαση απο παντου
    server.sin_port = htons(PORT);

    // allow restarting the server right away (port may still be in TIME_WAIT), the oper system keeps the port in use for a minute
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if (bind(server_socket, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        perror("bind failed");
        exit(1);
    }
    printf("bind ok!\n");

    if (listen(server_socket, 5) < 0)
    {
        perror("listen failed");
        exit(1);
    }
    printf("listen ok!\n");

    int client_socket;
    struct sockaddr_in client;
    socklen_t client_size = sizeof(client);
    int client_port;
    char *client_ip;
    char read_buffer[1000] = {0};
    int read_bytes;
    char hello_msg[512] = {"Hello! guess a number "};
    pid_t pid;
    while (1)
    {
        printf("waiting for players\n");
        printf("target = %d \n", target);
        if ((client_socket = accept(server_socket, (struct sockaddr *)&client, &client_size)) < 0)
        {
            perror("accept failed");
            exit(1);
        }
        client_ip = inet_ntoa(client.sin_addr);
        client_port = ntohs(client.sin_port);
        printf("new client %s:%d connected\n", client_ip, client_port);
        pid = fork();
        int trys = 0;
        if (pid < 0)
        {
            perror("fork failed");
            close(client_socket);
            continue;
        }
        if (pid == 0)
        {
            if (write(client_socket, hello_msg, strlen(hello_msg)) < 0)
            {
                perror("write failed");
                close(client_socket);
                exit(1);
            }
            // child serves this client only
            close(server_socket);
            while (1)
            {
                read_bytes = read(client_socket, read_buffer, sizeof(read_buffer) / 4);
                if (read_bytes <= 0)
                {
                    printf("client %s:%d disconnected\n", client_ip, client_port);
                    break;
                }
                read_buffer[read_bytes] = '\0';

                // casting
                char *end;
                long parsed = strtol(read_buffer, &end, 10);
                while (*end == ' ' || *end == '\n' || *end == '\r')
                    end++;
                if (end == read_buffer || *end != '\0')
                {
                    char *err = "Error: please enter a number, no letters\n";
                    write(client_socket, err, strlen(err));
                    continue;
                }
                if (parsed < 0 || parsed > 100)
                {
                    char *err = "Error: number must be between 0 and 100\n";
                    write(client_socket, err, strlen(err));
                    continue;
                }

                guess = (int)parsed;
                if (guess == -1)
                {
                    perror("Error casting");
                    break;
                }
                printf("player %s:%d guessed %d\n", client_ip, client_port, guess);

                int new_w = calc_w(target, guess);
                weight += new_w;
                if (new_w == 0)
                {
                    char *win = "Congratulations you won!"; // maybe add a count so that you can compete with friends
                    write(client_socket, win, strlen(win));
                    break;
                }
                trys += 1;
                if (trys == 10)
                {
                    char *lost = "No more trys, you lost :(";
                    write(client_socket, lost, strlen(lost));
                    break;
                }
            }
            // loop ended (client disconnected): child is done
            close(client_socket);
            exit(0);
        }
        // parent drops its copy of the client socket and accepts the next one
        close(client_socket);
    }
    close(server_socket);

    return 0;
}