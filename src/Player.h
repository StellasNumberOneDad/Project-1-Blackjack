/*
 * File:   Player.h
 * Purpose: Class hierarchy for everyone seated at the table.
 *
 *                Participant (abstract)
 *                 /            \
 *             Dealer          Player (abstract)
 *                              /        \
 *                     HumanPlayer      BotPlayer
 *
 *   Player keeps:
 *     std::list<Hand>            hands_    - grows when a hand is split
 *     std::map<std::string,int>  outcomes_ - "Win" -> 4, "Bust" -> 2, ...
 *     std::list<char>            results_  - W/L/P history for streak search
 */
#ifndef PLAYER_H
#define PLAYER_H

#include <list>
#include <map>
#include <set>
#include <string>

#include "Hand.h"
#include "Strategy.h"

// What a player is allowed to see when making a decision.
struct TableView {
    Card dealerUp;
    int  runningCount;
    double trueCount;
    int  minBet;
    int  maxBet;
    const BasicStrategy* strategy;
};

// ------------------------------------------------------------------ Participant
class Participant {
public:
    explicit Participant(const std::string& name);
    virtual ~Participant();
    const std::string& name() const;
    virtual std::string kind() const = 0;
protected:
    std::string name_;
};

// ----------------------------------------------------------------------- Dealer
class Dealer : public Participant {
public:
    Dealer();
    std::string kind() const override;
    Hand&       hand();
    const Hand& hand() const;
    const Card& upCard() const;
    bool        shouldHit() const;   // hits 16 or less, stands on all 17s
private:
    Hand hand_;
};

// ----------------------------------------------------------------------- Player
class Player : public Participant {
public:
    Player(const std::string& name, int chips);

    // Decisions - supplied by the console (human) or an algorithm (bot).
    virtual int    chooseBet(const TableView& v) = 0;
    virtual Action chooseAction(const Hand& h, const TableView& v,
                                const std::set<Action>& legal) = 0;
    virtual bool   chooseInsurance(const Hand& h, const TableView& v) = 0;
    virtual bool   isHuman() const = 0;

    // Bankroll
    int  chips() const;
    int  startingChips() const;
    int  peakChips() const;
    bool canAfford(int amount) const;
    void placeBet(int amount);      // chips leave the stack
    void pay(int amount);           // chips return to the stack

    // Hands
    std::list<Hand>&       hands();
    const std::list<Hand>& hands() const;
    int  insurance() const;
    void setInsurance(int amount);

    // Statistics
    void recordResult(const std::string& outcome, char wlp);
    const std::map<std::string, int>& outcomes() const;
    int    handsPlayed() const;
    double winRate() const;
    bool   onStreak(char wlp, int length) const;   // std::search on reverse iterators

private:
    int chips_;
    int startChips_;
    int peakChips_;
    int insurance_;
    std::list<Hand> hands_;
    std::map<std::string, int> outcomes_;
    std::list<char> results_;
};

#endif /* PLAYER_H */