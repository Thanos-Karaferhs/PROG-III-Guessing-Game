#ifndef ML_H
#define ML_H

int log_weight(int weight, char *client_ip);
void player_inputs(const char *client_ip, double x[3]);
void load_weights(double w[3]);
double predict(const double w[3], const double x[3]);
int log_game(const char *client_ip, int guesses, int won);
int recommend_offer(const char *client_ip);
int apply_offer(int score, int choice, int won);
#endif