/*
 * File:   main.cpp
 * Author: Jonathan Sotelo
 * Course: CSC/CIS 17C - Project 1
 * Purpose: Blackjack - entry point, command-line options and main menu.
 *
 * Usage:  blackjack [--seed N] [--decks N] [--chips N] [--rounds N]
 *                   [--manual-shuffle] [--echo] [--scores FILE]
 *
 *   --seed N          repeatable shuffles (used for the documented test runs)
 *   --echo            echo input; use when stdin is redirected from a file
 */
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <random>
#include <string>

#include "Game.h"
#include "HighScores.h"
#include "Input.h"
#include "Strategy.h"

using namespace std;

static void printBanner() {
    cout << "\n"
         << "  ____  _            _    _            _    \n"
         << " | __ )| | __ _  ___| | _(_) __ _  ___| | __\n"
         << " |  _ \\| |/ _` |/ __| |/ / |/ _` |/ __| |/ /\n"
         << " | |_) | | (_| | (__|   <| | (_| | (__|   < \n"
         << " |____/|_|\\__,_|\\___|_|\\_\\/ |\\__,_|\\___|_|\\_\\\n"
         << "                        |__/   CSC/CIS 17C Project 1\n";
}

static void printRules(const GameConfig& cfg) {
    cout << "\n===== RULES =====\n"
         << "  Goal: finish closer to 21 than the dealer without going over.\n"
         << "  Card values: 2-10 face value, J/Q/K = 10, Ace = 1 or 11.\n"
         << "  Shoe: " << cfg.decks << " deck(s), reshuffled when 75% has been dealt.\n"
         << "  Bets: $" << cfg.minBet << " to $" << cfg.maxBet
         << "; everyone starts with $" << cfg.startingChips << ".\n"
         << "  Blackjack (Ace + ten-value on the first two cards) pays 3:2.\n"
         << "  Dealer stands on ALL 17s and peeks for Blackjack with an Ace or ten up.\n"
         << "  Insurance: when the dealer shows an Ace you may bet half your wager;\n"
         << "             it pays 2:1 if the dealer has Blackjack.\n"
         << "  Hit (H): take a card.   Stand (S): keep your total.\n"
         << "  Double (D): on any first two cards, double the bet and take ONE card.\n"
         << "  Split (P): a pair becomes two hands (up to 4); split Aces get one card each.\n"
         << "             A 21 after a split counts as 21, not Blackjack.\n"
         << "  Surrender (R): give up your first two cards and get half the bet back.\n"
         << "  Ties (pushes) return your bet.  Press ? during your turn for a hint.\n"
         << "  The game ends when you quit or no human can cover the minimum bet.\n";
}

static int argInt(int argc, char* argv[], int& i, int fallback) {
    if (i + 1 >= argc) return fallback;
    return atoi(argv[++i]);
}

int main(int argc, char* argv[]) {
    GameConfig cfg;
    unsigned seed = static_cast<unsigned>(time(nullptr));
    string scoreFile = "highscores.txt";

    for (int i = 1; i < argc; ++i) {
        string a = argv[i];
        if      (a == "--seed")           seed = static_cast<unsigned>(argInt(argc, argv, i, 0));
        else if (a == "--decks")          cfg.decks = argInt(argc, argv, i, cfg.decks);
        else if (a == "--chips")          cfg.startingChips = argInt(argc, argv, i, cfg.startingChips);
        else if (a == "--rounds")         cfg.maxRounds = argInt(argc, argv, i, 0);
        else if (a == "--manual-shuffle") cfg.manualShuffle = true;
        else if (a == "--echo")           Input::setEcho(true);
        else if (a == "--scores" && i + 1 < argc) scoreFile = argv[++i];
        else cerr << "Ignoring unknown option: " << a << '\n';
    }
    if (cfg.decks < 1 || cfg.decks > 8) cfg.decks = 2;
    if (cfg.startingChips < cfg.minBet) cfg.startingChips = 500;

    mt19937 rng(seed);
    HighScores scores(scoreFile);
    scores.load();

    printBanner();
    try {
        int choice;
        do {
            cout << "\n===== MAIN MENU =====\n"
                 << "  1. Play Blackjack\n"
                 << "  2. Rules\n"
                 << "  3. Basic strategy chart\n"
                 << "  4. High scores\n"
                 << "  5. Quit\n";
            choice = Input::getInt("Choice: ", 1, 5);
            switch (choice) {
                case 1: {
                    Game game(cfg, rng, scores);
                    game.setup();
                    game.run();
                    break;
                }
                case 2: printRules(cfg); break;
                case 3: BasicStrategy().printChart(cout); break;
                case 4: scores.print(cout); break;
                case 5: cout << "\nThanks for playing!\n"; break;
            }
        } while (choice != 5);
    } catch (const Input::EndOfInput&) {
        cout << "\n[End of input - exiting]\n";
    }
    return 0;
}