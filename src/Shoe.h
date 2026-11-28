/*
 * File:   Shoe.h
 * Purpose: A multi-deck dealing shoe.
 *
 *   std::deque<Card>  cards_    - undealt cards; random-access iterators let
 *                                 std::shuffle / std::rotate work in O(n) and
 *                                 pop_front deals in O(1).
 *   std::stack<Card>  discard_  - the discard tray (LIFO, only the top matters
 *                                 until the next reshuffle).
 */
#ifndef SHOE_H
#define SHOE_H

#include <deque>
#include <iostream>
#include <list>
#include <random>
#include <stack>

#include "Card.h"

class Shoe {
public:
    Shoe(int decks, double penetration, std::mt19937& rng);

    void shuffle(bool manual = false);    // std::shuffle or hand-coded Fisher-Yates
    void cut(std::size_t position);       // std::rotate around the cut card
    Card deal();                          // O(1) from the front of the deque
    void discard(const std::list<Card>& cards);
    void reshuffle(bool manual = false);  // discard tray back into the shoe

    bool        needsReshuffle() const;   // cut card reached?
    std::size_t remaining() const;
    std::size_t discarded() const;
    std::size_t totalCards() const;
    int         decks() const;

    int    runningCount() const;          // Hi-Lo running count
    double trueCount() const;             // running count / decks remaining

    bool contains(const Card& c) const;   // sort a copy + std::binary_search
    int  remainingOfRank(Rank r) const;
    bool verifyIntegrity(const std::list<Card>& inPlay) const;  // merge + equal
    void printComposition(std::ostream& os) const;

private:
    void build();
    static std::deque<Card> freshSortedShoe(int decks);

    int            decks_;
    double         penetration_;
    std::size_t    total_;
    std::mt19937&  rng_;
    std::deque<Card> cards_;
    std::stack<Card> discard_;
    int            runCount_;
    int            remainingByRank_[15];   // index 2..14 = Two..Ace
};

#endif /* SHOE_H */