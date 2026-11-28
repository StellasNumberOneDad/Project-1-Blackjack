/*
 * File:   HumanPlayer.cpp
 * Purpose: Console-driven decisions for a human player.
 */
#include "HumanPlayer.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <unordered_map>

#include "Input.h"

using namespace std;

HumanPlayer::HumanPlayer(const string& name, int chips) : Player(name, chips) {}

string HumanPlayer::kind() const { return "Human"; }
bool   HumanPlayer::isHuman() const { return true; }

int HumanPlayer::chooseBet(const TableView& v) {
    int most = min(v.maxBet, chips());
    cout << "  " << name() << ", you have $" << chips() << ".\n";
    return Input::getInt("  Enter your bet ($" + to_string(v.minBet) + "-$" +
                         to_string(most) + "): ", v.minBet, most);
}

Action HumanPlayer::chooseAction(const Hand& h, const TableView& v,
                                 const set<Action>& legal) {
    // Hash map from key press to action (hash container).
    static const unordered_map<char, Action> keyToAction = {
        {'H', Action::Hit},    {'S', Action::Stand}, {'D', Action::Double},
        {'P', Action::Split},  {'R', Action::Surrender}};

    set<char> valid = {'?'};
    string menu = "  ";
    for (set<Action>::const_iterator it = legal.begin(); it != legal.end(); ++it) {
        valid.insert(actionKey(*it));
        menu += "[" + string(1, actionKey(*it)) + "] " + actionName(*it) + "  ";
    }
    menu += "[?] Hint : ";

    while (true) {
        char c = Input::getChoice(menu, valid);
        if (c == '?') {
            showHint(h, v, legal);
            continue;
        }
        return keyToAction.at(c);
    }
}

bool HumanPlayer::chooseInsurance(const Hand& h, const TableView&) {
    cout << "  " << name() << ", your hand: " << h.toString() << '\n';
    return Input::getYesNo("  Dealer shows an Ace. Take insurance for $" +
                           to_string(h.bet() / 2) + "? (Y/N): ");
}

void HumanPlayer::showHint(const Hand& h, const TableView& v,
                           const set<Action>& legal) const {
    if (!v.strategy) return;
    char code = v.strategy->code(h, v.dealerUp, legal.count(Action::Split) > 0);
    Action best = v.strategy->recommend(h, v.dealerUp, legal);
    cout << "  >> Basic strategy for " << h.total() << (h.isSoft() ? " (soft)" : "")
         << " vs dealer " << v.dealerUp.rankName() << ": "
         << BasicStrategy::describe(code) << "  ->  " << actionName(best) << '\n'
         << "  >> Hi-Lo running count " << showpos << v.runningCount
         << ", true count " << fixed << setprecision(1) << v.trueCount
         << noshowpos << '\n';
}