# Mind-Reader

A multiplayer number-guessing game written in C with TCP sockets. A server picks a random number between 0 and 100, and clients connect over the network to guess it. The server acts as a "dealer": it learns how each player performs and uses a tiny neural network (a single neuron) to decide which bet to offer them mid-game.

Built for the **PROG III** class. The starting assignment was: *make a server that picks a random number and let a client try to guess it.* This project extends that idea.

## IMPORTANT

The server records the IP address of every player in `games.csv` and `logs.csv` (see [Files created while running](#files-created-while-running)). **I am not in charge of any logs of IP addresses.** This is a class project: it does not collect, send or publish those logs anywhere, and whoever runs the server is the one who holds and is responsible for that data.

## Features

- **Multiple players at once**: the server calls `fork()` for every connection, so a new client can join while others are playing.
- **Input validation**: letters and numbers outside 0-100 are rejected with an error message.
- **Hints and limited tries**: after each guess the server replies `Guess Higher` or `Guess Lower`. Players get 10 tries.
- **Player tracking by IP**: finished games are logged (guesses used, won or lost) per IP address.
- **A dealer that learns**: a single neuron (logistic regression) predicts a player's chance of winning from their win rate and average number of guesses. Halfway through a game the dealer offers a bet:
  - **Double or nothing**: a win doubles the score, a loss sets it to 0.
  - **x1.5**: a win multiplies the score by 1.5, a loss keeps it.

  The dealer offers the bet that is *worse* for the player: double or nothing, or x1.5, when it thinks they are likely to lose, so that it keeps the player stuck on the game.

## Build

Requires `gcc` on Linux (or WSL).

```bash
gcc server.c ml.c -o server -lm
gcc client.c -o client
```

## Run

Start the server in one terminal:

```bash
./server
```

Then start one or more clients, each in its own terminal, passing the server's IP:

```bash
./client <ip>
```

Type a number and press Enter to guess. Press `Ctrl+D` to quit. The server listens on port `8080` (change `PORT` in both `server.c` and `client.c` to use another one).

## How it works

```
client (parent)  <----  results ----  server (one child per player)
client (child)   ----- your guesses ------> server
```

- **`server.c`**: accepts connections, forks a child per client, validates input, scores each guess and runs the game.
- **`client.c`**: the parent process prints what the server sends, the child process reads the keyboard and sends your guesses. When the server closes the connection, the parent stops the child and exits.
- **`ml.c` / `ml.h`**: the learning part.
  - `log_game()` trains the neuron on a finished game and appends it to `games.csv`.
  - `recommend_offer()` predicts the player's win chance and picks the bet.
  - `apply_offer()` calculates the new score after a bet.

### The neuron

For each player the server computes three inputs:

| Input | Meaning |
|-------|---------|
| `x[0]` | bias, always 1 (the baseline for new players) |
| `x[1]` | win rate |
| `x[2]` | average number of guesses (scaled to 0-1) |

The prediction is `sigmoid(w0*x0 + w1*x1 + w2*x2)`. After every finished game the weights are nudged toward the real result (`w += rate * error * x`) and saved to `model.txt`, so what it learned survives a server restart.

## Files created while running

| File | Contents |
|------|----------|
| `games.csv` | one line per finished game: `ip,guesses,won` |
| `model.txt` | the neuron's three learned weights |
| `logs.csv` | `ip,weight` for every guess |

## Status and known limitations

- The score system is still a placeholder (it starts at 100 per game).
- The secret number is chosen once when the server starts and is shared by all players until it restarts.
- Games that a player abandons are not logged, so the neuron does not learn from them.

## License

See [LICENSE](LICENSE).
