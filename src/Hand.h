/*
 * File:   Hand.h
 * Purpose: One Blackjack hand: the cards held plus the wager riding on them.
 *
 *   std::list<Card> cards_ - cards are only ever appended or spliced out
 *                            (when splitting), which a list does in O(1)
 *                            without invalidating other iterators.
 */
#ifndef HAND_H
#define HAND_H

#include <list>
#include <string>

#include "Card.h"

class Hand {
public:
    explicit Hand(int bet = 0);

    void add(const Card& c);
    void clear();

    int  total() const;        // best total, counting one Ace as 11 if it fits
    int  hardTotal() const;    // every Ace counted as 1
    bool isSoft() const;       // an Ace is currently counted as 11
    bool isBlackjack() const;  // natural 21 on two cards (not after a split)
    bool isBust() const;
    bool isPair() const;       // two cards of equal Blackjack value
    bool canSplit() const;
    bool isFinished() const;   // stood, surrendered or bust

    Hand split();              // moves the 2nd card into a new hand (list::splice)

    void stand();
    void doubleDown();         // doubles the bet; caller deals exactly one card
    void surrender();

    int  bet() const;
    bool isDoubled() const;
    bool isSurrendered() const;
    bool isFromSplit() const;
    bool isSplitAces() const;

    std::size_t size() const;
    const Card& firstCard() const;
    const std::list<Card>& cards() const;

    // e.g. "[AS] [7D]  (soft 18)"  or with the hole card hidden "[AS] [??]"
    std::string toString(bool hideHoleCard = false) const;

private:
    std::list<Card> cards_;
    int  bet_;
    bool stood_;
    bool doubled_;
    bool surrendered_;
    bool fromSplit_;
    bool splitAces_;
};

#endif /* HAND_H */