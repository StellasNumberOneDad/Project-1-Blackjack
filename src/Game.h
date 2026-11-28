/*
 * File:   Game.h
 * Purpose: The Blackjack table - owns the shoe, the dealer and the seats and
 *          runs the round loop.
 *
 *   std::list<std::unique_ptr<Player>>       seats_       - seating order
 *   std::list<std::unique_ptr<Player>>       departed_    - broke players
 *   std::queue<Player*>                      turnQueue_   - who acts next
 *   std::stack<RoundRecord>                  history_     - most recent round on top
 *   std::forward_list<std::string>           events_      - notable events, newest first
 *   std::set<std::string>                    namesInUse_  - unique names (upper-cased)
 *   std::unordered_map<std::string,Player*>  byName_      - O(1) lookup by name
 *   std::map<std::string,int>                roundStart_  - chips at start of round
 *   std::multiset<int>                       dealerTotals_- distribution of dealer results
 */
#ifndef GAME_H
#define GAME_H

#include <forward_list>
#include <list>
#include <map>
#include <memory>
#include <queue>
#include <random>
#include <set>
#include <stack>
#include <string>
#include <unordered_map>

#include "BotPlayer.h"
#include "HighScores.h"
#include "HumanPlayer.h"
#include "Shoe.h"
#include "Strategy.h"

struct GameConfig {
    int  decks         = 2;
    int  startingChips = 500;
    int  minBet        = 10;
    int  maxBet        = 500;
    int  maxRounds     = 0;      // 0 = unlimited
    bool manualShuffle = false;  // hand-coded Fisher-Yates instead of std::shuffle
};

struct RoundRecord {
    int number;
    std::string dealerHand;
    std::list<std::string> lines;
};

class Game {
public:
    Game(const GameConfig& cfg, std::mt19937& rng, HighScores& scores);

    void setup();                                     // interactive seating
    void addHuman(const std::string& name);
    void addBot(const std::string& name, Personality p);
    void run();                                       // play until game over

private:
    // One round, in order
    void playRound();
    void takeBets();
    void dealInitialCards();
    void offerInsurance();
    void playAllPlayers();
    void playPlayer(Player& p);
    void playDealer();
    void settle(bool dealerBlackjack, RoundRecord& rec);
    void cleanupRound();

    // Helpers
    std::set<Action> legalActions(const Player& p, const Hand& h) const;
    TableView view() const;
    bool anyLiveHands() const;
    void removeBrokePlayers();
    bool anyHumansLeft() const;
    bool betweenRounds();
    void logEvent(const std::string& text);

    // Displays
    void showTable(bool hideHole) const;
    void showStandings() const;
    void showHistory(int howMany) const;
    void showPlayerStats(const Player& p) const;
    void showShoeInfo() const;
    void lookupPlayer() const;
    void findCard() const;
    void finalReport();

    GameConfig      cfg_;
    std::mt19937&   rng_;
    HighScores&     scores_;
    BasicStrategy   strategy_;
    Shoe            shoe_;
    Dealer          dealer_;
    int             round_;

    std::list<std::unique_ptr<Player>>        seats_;
    std::list<std::unique_ptr<Player>>        departed_;
    std::queue<Player*>                       turnQueue_;
    std::stack<RoundRecord>                   history_;
    std::forward_list<std::string>            events_;
    std::set<std::string>                     namesInUse_;
    std::unordered_map<std::string, Player*>  byName_;
    std::map<std::string, int>                roundStart_;
    std::multiset<int>                        dealerTotals_;
};

#endif /* GAME_H */