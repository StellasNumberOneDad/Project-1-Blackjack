# Project 1 – Blackjack

A multi-player console Blackjack game in C++ (built with `-std=c++11`, also builds as C++17). STL is used but there are no std::vectors (even the priority_queue uses a deque).
Between 1 and 4 human players can play against a dealer and there can be up to 4 computer players (Basic, Counter,
Cautious and Mimic).

* Full report: [`docs/Project1_Report.pdf`](docs/Project1_Report.pdf) ([source](docs/Project1_Report.md))
* 21 source files, 2123 lines of text (1643 lines of code), 11 classes plus 1 exception class, and 11 STL container types.

## Development environment

* Windows 11, Visual Studio Code 1.148, Git Bash (MINGW64)
* g++ 15.2.0 (MSYS2, UCRT64); default standard C++17, project built with `-std=c++11`
* Git and GitHub

## Compiling and executing

```bash
make            # builds dist/blackjack
make run        # build and play
make clean      # remove build/ and dist/
```

Without make (Windows, Git Bash with MSYS2 g++), which is how this project was built.
`dist/` is not stored on GitHub, so create it first:

```bash
mkdir -p dist
g++ -std=c++11 -Wall -static -o dist/blackjack src/*.cpp
./dist/blackjack
```

Command line arguments include `--seed N`, `--decks N` (between 1 and 8), `--chips N`, `--rounds N`, `--manual-shuffle`,
`--echo` and `--scores FILE`.

In VS Code, open this folder (File → Open Folder), open a Git Bash terminal (Terminal → New Terminal) and run the mkdir
and g++ commands above. Within NetBeans, create a New Project of type C/C++ Project with Existing Sources and then choose this
folder (the Makefile is used). In other IDEs, add all the src/ files to a new C++ project.

## Game rules

3:2 payout; dealer does not hit on 17 or above and does 'peek'; 2:1 insurance; doubling allowed on any 2 cards (also
after splitting). Players can split into up to 4 hands (split Aces receive one card). Late player surrender is available.
Chips are whole dollars, so half-dollars on odd bets are rounded down.
When 75% of the 2 deck shoe has been dealt, it is re-shuffled. The ? command provides basic strategy and Hi-Lo counting
information.

## Test executions

```bash
./dist/blackjack --seed 15  --echo --scores /tmp/hs.txt < tests/test1_full_game.in        # full 10-round game
./dist/blackjack --seed 3   --echo --scores /tmp/hs.txt < tests/test2_input_validation.in # bad-input handling
./dist/blackjack --seed 121 --echo --scores /tmp/hs.txt < tests/test3_game_over.in        # human goes broke
```

Delete `/tmp/hs.txt` before each run so every test starts with an empty high-score table.
The results of these are shown in `tests/*.out`.

## Folder layout

```
src/     C++ source (Card, Shoe, Hand, Strategy, Player, HumanPlayer, BotPlayer, HighScores, Game, Input, main)
tests/   scripted inputs (.in) and recorded transcripts (.out)
docs/    report (PDF + Markdown) and images (screen captures, UML, flowcharts)
```
