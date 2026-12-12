#include <stdio.h>
#include <string.h>
#include <math.h>
#include "ml.h"
#define offer_half 1
#define offerdouble 2
#define learn 0.1
// FOMAT: games.cs -> ip,guesses,won(1=won,0=lose). model.txt =weight
// inputs x[0] bias, x[1] win rate, x[2] average guesses
void player_inputs(const char *client_ip, double x[3])
{
    char line[128], ip[64];
    int guesses, won;
    int games = 0, wins = 0, total_guesses = 0;

    FILE *f = fopen("games.csv", "r"); // ip,guess,won
    if (f != NULL)
    {
        while (fgets(line, sizeof(line), f) != NULL) // one file at a time
        {
            if (sscanf(line, "%63[^,],%d,%d", ip, &guesses, &won) == 3 && strcmp(ip, client_ip) == 0) //%63[^,] skips the commas
            {
                games++;
                wins += won;
                total_guesses += guesses;
            }
        }
        fclose(f);
    }
    // a new player gets neutral values
    x[0] = 1.0;                                                // baseline for new users
    x[1] = games ? (double)wins / games : 0.5;                 // winrate
    x[2] = games ? (double)total_guesses / games / 10.0 : 0.5; // avg guess
}

void load_weights(double w[3])
{
    w[0] = w[1] = w[2] = 0.0;
    FILE *f = fopen("model.txt", "r"); // loads wieghts
    if (f == NULL)
        return;
    if (fscanf(f, "%lf %lf %lf", &w[0], &w[1], &w[2]) != 3)
        w[0] = w[1] = w[2] = 0.0;
    fclose(f);
}

double predict(const double w[3], const double x[3])
{
    double sum = w[0] * x[0] + w[1] * x[1] + w[2] * x[2];
    return 1.0 / (1.0 + exp(-sum)); // If sum is large and positive = result is close to 1 (confident win) If sum is large and negative = result is close to 0(confident loss)If sum is 0 = result is 0.5(no idea)
}

int log_game(const char *client_ip, int guesses, int won)
{
    double x[3], w[3]; // w[1] how much to trust their win history w[2] how much to trust their guess avrg
    player_inputs(client_ip, x);
    load_weights(w);

    double error = won - predict(w, x); // if we predict 30% and they win error = 1 -30% =70% so ouur prediction is too low
    for (int i = 0; i < 3; i++)
        w[i] += learn * error * x[i];

    FILE *model = fopen("model.txt", "w");
    if (model == NULL)
    {
        perror("cannot save "
               "model.txt");
        return -1;
    }
    fprintf(model, "%f %f %f\n", w[0], w[1], w[2]);
    fclose(model);

    FILE *games = fopen("games.csv", "a");
    if (games == NULL)
    {
        perror("cannot open "
               "games.csv");
        return -1;
    }
    fprintf(games, "%s,%d,%d\n", client_ip, guesses, won);
    fclose(games);
    return 0;
}

int recommend_offer(const char *client_ip)
{
    double x[3], w[3];
    player_inputs(client_ip, x);
    load_weights(w);
    return predict(w, x) < 2.0 / 3.0 ? offerdouble : offer_half;
}

// new score after the bonus games.csv, choice is what the player picked
int apply_offer(int score, int choice, int won)
{
    if (choice == offerdouble)
        return won ? score * 2 : 0;
    return won ? score * 3 / 2 : score;
}
