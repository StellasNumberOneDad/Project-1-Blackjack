/*
 * File:   Strategy.h
 * Purpose: Multi-deck "basic strategy" (dealer stands on soft 17, double
 *          after split allowed, late surrender).  Three lookup tables are
 *          stored in std::map keyed by (player value, dealer up-card value).
 *
 *   Codes:  H = hit            S = stand
 *           D = double, otherwise hit
 *           d = double, otherwise stand
 *           P = split
 *           R = surrender, otherwise hit
 */
#ifndef STRATEGY_H
#define STRATEGY_H

#include <iostream>
#include <map>
#include <set>
#include <string>
#include <utility>

#include "Card.h"
#include "Hand.h"

enum class Action { Hit, Stand, Double, Split, Surrender };

std::string actionName(Action a);   // "Hit", "Stand", ...
char        actionKey(Action a);    // 'H', 'S', 'D', 'P', 'R'

class BasicStrategy {
public:
    BasicStrategy();

    char   code(const Hand& h, const Card& dealerUp, bool allowPairs = true) const;
    Action recommend(const Hand& h, const Card& dealerUp,
                     const std::set<Action>& legal) const;
    static std::string describe(char code);
    void   printChart(std::ostream& os) const;

private:
    typedef std::map<std::pair<int, int>, char> Table;
    static void addRow(Table& t, int playerValue, const std::string& codes);
    static void printTable(std::ostream& os, const Table& t, const std::string& title,
                           int lo, int hi, const std::string& prefix);

    Table hard_;
    Table soft_;
    Table pairs_;
};

#endif /* STRATEGY_H */