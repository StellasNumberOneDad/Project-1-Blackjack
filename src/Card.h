/*
 * File:   Card.h
 * Purpose: A single playing card (rank + suit) with Blackjack helpers.
 *          Cards are value objects: cheap to copy, comparable, printable.
 */
#ifndef CARD_H
#define CARD_H

#include <iostream>
#include <string>

enum class Suit { Clubs = 0, Diamonds, Hearts, Spades };

enum class Rank {
    Two = 2, Three, Four, Five, Six, Seven, Eight, Nine, Ten,
    Jack, Queen, King, Ace
};

class Card {
public:
    Card();
    Card(Rank r, Suit s);

    Rank rank() const;
    Suit suit() const;

    int  value() const;       // Blackjack value; Ace counted as 11 here
    int  hiLo() const;        // Hi-Lo card counting tag: +1, 0 or -1
    bool isAce() const;
    bool isTenValue() const;  // 10, J, Q, K

    std::string rankName() const;   // "A", "K", "10", ...
    std::string suitLetter() const; // "C", "D", "H", "S"
    std::string toString() const;   // "AS", "10H", ...

    // Strict weak ordering (rank, then suit) so cards work with
    // std::sort, std::merge, std::binary_search and std::set.
    bool operator<(const Card& other) const;
    bool operator==(const Card& other) const;

    // Parses text such as "as", "10h", "TD", "qc".  Returns false on bad input.
    static bool fromString(const std::string& text, Card& out);

private:
    Rank r_;
    Suit s_;
};

std::ostream& operator<<(std::ostream& os, const Card& c);

#endif /* CARD_H */