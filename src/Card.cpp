/*
 * File:   Card.cpp
 * Purpose: Implementation of the Card value class.
 */
#include "Card.h"

#include <algorithm>
#include <cctype>

using namespace std;

Card::Card() : r_(Rank::Two), s_(Suit::Clubs) {}

Card::Card(Rank r, Suit s) : r_(r), s_(s) {}

Rank Card::rank() const { return r_; }
Suit Card::suit() const { return s_; }

int Card::value() const {
    if (r_ == Rank::Ace) return 11;
    int r = static_cast<int>(r_);
    return (r >= 10) ? 10 : r;
}

int Card::hiLo() const {
    int v = value();
    if (v >= 2 && v <= 6) return +1;   // low cards leaving the shoe help the player
    if (v >= 10) return -1;            // tens and aces leaving hurt the player
    return 0;                          // 7, 8, 9 are neutral
}

bool Card::isAce() const { return r_ == Rank::Ace; }
bool Card::isTenValue() const { return value() == 10; }

string Card::rankName() const {
    switch (r_) {
        case Rank::Ace:   return "A";
        case Rank::King:  return "K";
        case Rank::Queen: return "Q";
        case Rank::Jack:  return "J";
        default:          return to_string(static_cast<int>(r_));
    }
}

string Card::suitLetter() const {
    static const char letters[] = "CDHS";
    return string(1, letters[static_cast<int>(s_)]);
}

string Card::toString() const { return rankName() + suitLetter(); }

bool Card::operator<(const Card& other) const {
    if (r_ != other.r_) return r_ < other.r_;
    return s_ < other.s_;
}

bool Card::operator==(const Card& other) const {
    return r_ == other.r_ && s_ == other.s_;
}

bool Card::fromString(const string& text, Card& out) {
    // Keep only non-space characters, upper-cased.
    string t;
    for (char ch : text)
        if (!isspace(static_cast<unsigned char>(ch)))
            t += static_cast<char>(toupper(static_cast<unsigned char>(ch)));
    if (t.size() < 2 || t.size() > 3) return false;

    Suit s;
    switch (t.back()) {
        case 'C': s = Suit::Clubs;    break;
        case 'D': s = Suit::Diamonds; break;
        case 'H': s = Suit::Hearts;   break;
        case 'S': s = Suit::Spades;   break;
        default:  return false;
    }

    string rs = t.substr(0, t.size() - 1);
    Rank r;
    if      (rs == "A")               r = Rank::Ace;
    else if (rs == "K")               r = Rank::King;
    else if (rs == "Q")               r = Rank::Queen;
    else if (rs == "J")               r = Rank::Jack;
    else if (rs == "T" || rs == "10") r = Rank::Ten;
    else if (rs.size() == 1 && rs[0] >= '2' && rs[0] <= '9')
        r = static_cast<Rank>(rs[0] - '0');
    else return false;

    out = Card(r, s);
    return true;
}

ostream& operator<<(ostream& os, const Card& c) {
    return os << '[' << c.toString() << ']';
}