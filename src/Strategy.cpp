/*
 * File:   Strategy.cpp
 * Purpose: Basic strategy tables and the decision lookup.
 */
#include "Strategy.h"

#include <algorithm>
#include <iomanip>

using namespace std;

namespace {
    // Dealer up-card values in table column order (Ace = 11).
    const int UP[10] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
}

string actionName(Action a) {
    switch (a) {
        case Action::Hit:       return "Hit";
        case Action::Stand:     return "Stand";
        case Action::Double:    return "Double";
        case Action::Split:     return "Split";
        case Action::Surrender: return "Surrender";
    }
    return "?";
}

char actionKey(Action a) {
    switch (a) {
        case Action::Hit:       return 'H';
        case Action::Stand:     return 'S';
        case Action::Double:    return 'D';
        case Action::Split:     return 'P';
        case Action::Surrender: return 'R';
    }
    return '?';
}

void BasicStrategy::addRow(Table& t, int playerValue, const string& codes) {
    for (int i = 0; i < 10; ++i)
        t[make_pair(playerValue, UP[i])] = codes[static_cast<size_t>(i)];
}

BasicStrategy::BasicStrategy() {
    //                    dealer: 2 3 4 5 6 7 8 9 T A
    for (int t = 4; t <= 8; ++t) addRow(hard_, t, "HHHHHHHHHH");
    addRow(hard_,  9, "HDDDDHHHHH");
    addRow(hard_, 10, "DDDDDDDDHH");
    addRow(hard_, 11, "DDDDDDDDDH");
    addRow(hard_, 12, "HHSSSHHHHH");
    addRow(hard_, 13, "SSSSSHHHHH");
    addRow(hard_, 14, "SSSSSHHHHH");
    addRow(hard_, 15, "SSSSSHHHRH");
    addRow(hard_, 16, "SSSSSHHRRR");
    for (int t = 17; t <= 21; ++t) addRow(hard_, t, "SSSSSSSSSS");

    addRow(soft_, 12, "HHHHHHHHHH");
    addRow(soft_, 13, "HHHDDHHHHH");
    addRow(soft_, 14, "HHHDDHHHHH");
    addRow(soft_, 15, "HHDDDHHHHH");
    addRow(soft_, 16, "HHDDDHHHHH");
    addRow(soft_, 17, "HDDDDHHHHH");
    addRow(soft_, 18, "SddddSSHHH");
    for (int t = 19; t <= 21; ++t) addRow(soft_, t, "SSSSSSSSSS");

    addRow(pairs_,  2, "PPPPPPHHHH");
    addRow(pairs_,  3, "PPPPPPHHHH");
    addRow(pairs_,  4, "HHHPPHHHHH");
    addRow(pairs_,  5, "DDDDDDDDHH");
    addRow(pairs_,  6, "PPPPPHHHHH");
    addRow(pairs_,  7, "PPPPPPHHHH");
    addRow(pairs_,  8, "PPPPPPPPPP");
    addRow(pairs_,  9, "PPPPPSPPSS");
    addRow(pairs_, 10, "SSSSSSSSSS");
    addRow(pairs_, 11, "PPPPPPPPPP");
}

char BasicStrategy::code(const Hand& h, const Card& dealerUp, bool allowPairs) const {
    int up = dealerUp.value();
    Table::const_iterator it;
    if (allowPairs && h.isPair()) {
        it = pairs_.find(make_pair(h.firstCard().value(), up));
        if (it != pairs_.end()) return it->second;
    }
    int t = h.total();
    if (h.isSoft()) {
        it = soft_.find(make_pair(t, up));
        if (it != soft_.end()) return it->second;
    }
    t = max(4, min(21, t));
    it = hard_.find(make_pair(t, up));
    return it != hard_.end() ? it->second : 'S';
}

Action BasicStrategy::recommend(const Hand& h, const Card& dealerUp,
                                const set<Action>& legal) const {
    char c = code(h, dealerUp, legal.count(Action::Split) > 0);
    switch (c) {
        case 'P': return Action::Split;
        case 'D': return legal.count(Action::Double)    ? Action::Double    : Action::Hit;
        case 'd': return legal.count(Action::Double)    ? Action::Double    : Action::Stand;
        case 'R': return legal.count(Action::Surrender) ? Action::Surrender : Action::Hit;
        case 'H': return Action::Hit;
        default:  return Action::Stand;
    }
}

string BasicStrategy::describe(char code) {
    switch (code) {
        case 'H': return "Hit";
        case 'S': return "Stand";
        case 'D': return "Double (hit if you can't)";
        case 'd': return "Double (stand if you can't)";
        case 'P': return "Split";
        case 'R': return "Surrender (hit if you can't)";
    }
    return "Stand";
}

void BasicStrategy::printTable(ostream& os, const Table& t, const string& title,
                               int lo, int hi, const string& prefix) {
    os << "\n  " << title << "\n        2 3 4 5 6 7 8 9 T A\n";
    for (int v = lo; v <= hi; ++v) {
        os << "  " << setw(4) << left << (prefix + to_string(v)) << right << "  ";
        for (int i = 0; i < 10; ++i) {
            Table::const_iterator it = t.find(make_pair(v, UP[i]));
            os << (it == t.end() ? '.' : it->second) << ' ';
        }
        os << '\n';
    }
}

void BasicStrategy::printChart(ostream& os) const {
    os << "\n===== BASIC STRATEGY CHART (dealer stands on soft 17) =====\n"
       << "  H=Hit S=Stand D=Double/else hit d=Double/else stand P=Split R=Surrender\n";
    printTable(os, hard_,  "HARD TOTALS (rows) vs dealer up-card (columns)", 8, 17, "");
    printTable(os, soft_,  "SOFT TOTALS (A + x)", 13, 20, "s");
    printTable(os, pairs_, "PAIRS (value of one card, 11 = Aces)", 2, 11, "p");
}