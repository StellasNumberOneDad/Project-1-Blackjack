/*
 * File:   BotPlayer.cpp
 * Purpose: Decision rules for computer players.
 */
#include "BotPlayer.h"

#include <algorithm>

using namespace std;

BotPlayer::BotPlayer(const string& name, int chips, Personality p)
    : Player(name, chips), style_(p) {}

string BotPlayer::kind() const { return "Bot-" + personalityName(style_); }
bool   BotPlayer::isHuman() const { return false; }
Personality BotPlayer::personality() const { return style_; }

string BotPlayer::personalityName(Personality p) {
    switch (p) {
        case Personality::Basic:    return "Basic";
        case Personality::Counter:  return "Counter";
        case Personality::Cautious: return "Cautious";
        case Personality::Mimic:    return "Mimic";
    }
    return "Bot";
}

int BotPlayer::chooseBet(const TableView& v) {
    int bet = v.minBet;
    switch (style_) {
        case Personality::Basic:
            bet = 2 * v.minBet;
            break;
        case Personality::Counter: {
            // Bet spread: 1 unit at true count <= 1, then +1 unit per true count.
            int units = max(1, static_cast<int>(v.trueCount));
            bet = units * v.minBet;
            break;
        }
        case Personality::Cautious:
            bet = v.minBet;
            break;
        case Personality::Mimic:
            bet = (chips() / 10 / 5) * 5;   // 10% of stack, rounded down to $5
            break;
    }
    int most = min(v.maxBet, chips());
    return max(v.minBet, min(bet, most));
}

Action BotPlayer::chooseAction(const Hand& h, const TableView& v,
                               const set<Action>& legal) {
    switch (style_) {
        case Personality::Cautious:
            return h.total() >= 12 ? Action::Stand : Action::Hit;
        case Personality::Mimic:
            return h.total() < 17 ? Action::Hit : Action::Stand;
        case Personality::Basic:
        case Personality::Counter:
        default:
            if (v.strategy) return v.strategy->recommend(h, v.dealerUp, legal);
            return h.total() < 17 ? Action::Hit : Action::Stand;
    }
}

bool BotPlayer::chooseInsurance(const Hand&, const TableView& v) {
    // Insurance is only +EV when the shoe is rich in tens (true count >= +3).
    return style_ == Personality::Counter && v.trueCount >= 3.0;
}