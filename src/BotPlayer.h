/*
 * File:   BotPlayer.h
 * Purpose: Computer-controlled player with one of four personalities.
 *
 *   Basic    - plays perfect basic strategy, flat bets 2 units
 *   Counter  - basic strategy, bets more when the Hi-Lo true count is high
 *   Cautious - never risks busting: stands on any 12+, flat minimum bet
 *   Mimic    - copies the dealer: hits below 17, bets 10% of the stack
 */
#ifndef BOTPLAYER_H
#define BOTPLAYER_H

#include "Player.h"

enum class Personality { Basic, Counter, Cautious, Mimic };

class BotPlayer : public Player {
public:
    BotPlayer(const std::string& name, int chips, Personality p);

    std::string kind() const override;
    bool   isHuman() const override;
    int    chooseBet(const TableView& v) override;
    Action chooseAction(const Hand& h, const TableView& v,
                        const std::set<Action>& legal) override;
    bool   chooseInsurance(const Hand& h, const TableView& v) override;

    Personality personality() const;
    static std::string personalityName(Personality p);

private:
    Personality style_;
};

#endif /* BOTPLAYER_H */