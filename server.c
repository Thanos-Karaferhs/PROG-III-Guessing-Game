#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include "ml.h"

#define offerdouble 2
#define PORT 8080
#define OFFER_AT 5 // the dealer makes his offer after this many wrong guesses

int higher_lower(int target, int guess);
int calc(int target, int guess);

int main(int argc, char *argv[])
{

    int guess = -1;
    int weight = 0;
    int target;
    srand((unsigned)time(NULL));
    target = rand() % 101;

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
    char hello_msg[512] = {"Hello! guess a number.Your starting score is 100"};
    char msg[128];
    pid_t pid;
    signal(SIGCHLD, SIG_IGN); // finished children are cleaned up automatically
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
        int new_w = -1;
        int bet = 0;
        int score = 100;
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
                if (new_w == 0)
                {
                    char *win = "Congratulations you won!";
                    write(client_socket, win, strlen(win));
                    log_game(client_ip, trys, 1); // learn from this win
                    printf("client %s won on the %d try", client_ip, trys);
                    break;
                }
                // dealer: once, halfway through the game, offer the bet the neuron thinks is worse for this player
                if (trys == OFFER_AT)
                {
                    int choice = recommend_offer(client_ip);
                    char *offer = choice == offerdouble ? "\nDealer: double or nothing on this game? (y/n)" : "\nDealer: x1.5 on this game, you keep your score if you lose? (y/n)";
                    write(client_socket, offer, strlen(offer));

                    read_bytes = read(client_socket, read_buffer, sizeof(read_buffer) - 1);
                    if (read_bytes <= 0)
                    {
                        printf("client %s:%d disconnected\n", client_ip, client_port);
                        break;
                    }
                    read_buffer[read_bytes] = '\0';
                    if (read_buffer[0] == 'y' || read_buffer[0] == 'Y')
                    {
                        bet = choice;
                        char *ok = "Dealer: deal! Keep guessing";
                        write(client_socket, ok, strlen(ok));
                    }
                    else
                    {
                        char *no = "Dealer: no deal,no fun. Keep guessing";
                        write(client_socket, no, strlen(no));
                    }
                }
                trys += 1;
                if (trys == 10)
                {
                    char *lost = "\nNo more trys, you lost :(";
                    write(client_socket, lost, strlen(lost));
                    log_game(client_ip, trys, 0); // learn from this loss
                    break;
                }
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
                // the guess right after the deal decides the bet
                if (bet && trys == OFFER_AT + 1)
                {
                    if (guess == target)
                    {
                        score = apply_offer(score, bet, 1);
                        snprintf(msg, sizeof(msg), "You won the bet! Score: %d", score);
                        printf("clien %s won on the 5th try with the bet %d", client_ip, bet); // 1 halph 2 double
                        write(client_socket, msg, strlen(msg));
                        log_game(client_ip, trys, 1);
                        break;
                    }
                    if (bet == offerdouble) // double or nothing lost: score 0, game over
                    {
                        score = apply_offer(score, bet, 0);
                        snprintf(msg, sizeof(msg), "You lost the bet, double or nothing. Score: %d", score);
                        write(client_socket, msg, strlen(msg));
                        log_game(client_ip, trys, 0);
                        break;
                    }
                }
                new_w = calc(target, guess);
                score -= 10;
                if (new_w != 0)
                {
                    snprintf(msg, sizeof(msg), "%s, Current Score: %d", higher_lower(target, guess) ? "Guess Higher" : "Guess Lower", score);
                    write(client_socket, msg, strlen(msg));
                }
            }
            close(client_socket);
            exit(EXIT_SUCCESS);
        }
        // parent drops its copy of the client socket and accepts the next one
        close(client_socket);
    }
    close(server_socket);

    return 0;
}

int higher_lower(int target, int guess)
{
    if (target > guess)
        return 1;
    else
        return 0;
}

int calc(int target, int guess)
{
    int diff = abs(target - guess);
    if (diff > 51)
        if (target > guess)
            return 3;
        else
            return -3;
    else if (diff > 25)
        if (target > guess)
            return 2;
        else
            return -2;
    else if (diff > 0)
        if (target > guess)
            return 1;
        else
            return -1;
    else
        return 0; // found
}