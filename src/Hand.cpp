/*
 * File:   Hand.cpp
 * Purpose: Implementation of a Blackjack hand.
 */
#include "Hand.h"

#include <algorithm>
#include <iterator>
#include <numeric>
#include <sstream>
#include <stdexcept>

using namespace std;

Hand::Hand(int bet)
    : bet_(bet), stood_(false), doubled_(false), surrendered_(false),
      fromSplit_(false), splitAces_(false) {}

void Hand::add(const Card& c) { cards_.push_back(c); }

void Hand::clear() {
    cards_.clear();
    bet_ = 0;
    stood_ = doubled_ = surrendered_ = fromSplit_ = splitAces_ = false;
}

int Hand::hardTotal() const {
    return accumulate(cards_.begin(), cards_.end(), 0,
                      [](int sum, const Card& c) {
                          return sum + (c.isAce() ? 1 : c.value());
                      });
}

int Hand::total() const {
    int t = hardTotal();
    // Only one Ace can ever be promoted to 11 without busting.
    bool hasAce = find_if(cards_.begin(), cards_.end(),
                          [](const Card& c) { return c.isAce(); }) != cards_.end();
    if (hasAce && t + 10 <= 21) t += 10;
    return t;
}

bool Hand::isSoft() const {
    long aces = count_if(cards_.begin(), cards_.end(),
                         [](const Card& c) { return c.isAce(); });
    return aces > 0 && hardTotal() + 10 <= 21;
}

bool Hand::isBlackjack() const {
    return cards_.size() == 2 && total() == 21 && !fromSplit_;
}

bool Hand::isBust() const { return total() > 21; }

bool Hand::isPair() const {
    return cards_.size() == 2 && cards_.front().value() == cards_.back().value();
}

bool Hand::canSplit() const { return isPair() && !splitAces_; }

bool Hand::isFinished() const { return stood_ || surrendered_ || isBust(); }

Hand Hand::split() {
    if (!isPair()) throw logic_error("split() called on a non-pair");
    Hand other(bet_);
    bool aces = cards_.front().isAce();
    // O(1): relink the last node into the new hand's list.
    other.cards_.splice(other.cards_.begin(), cards_, prev(cards_.end()));
    fromSplit_ = other.fromSplit_ = true;
    splitAces_ = other.splitAces_ = aces;
    return other;
}

void Hand::stand()      { stood_ = true; }
void Hand::doubleDown() { bet_ *= 2; doubled_ = true; }
void Hand::surrender()  { surrendered_ = true; }

int  Hand::bet() const           { return bet_; }
bool Hand::isDoubled() const     { return doubled_; }
bool Hand::isSurrendered() const { return surrendered_; }
bool Hand::isFromSplit() const   { return fromSplit_; }
bool Hand::isSplitAces() const   { return splitAces_; }

size_t Hand::size() const { return cards_.size(); }

const Card& Hand::firstCard() const {
    if (cards_.empty()) throw logic_error("firstCard() on empty hand");
    return cards_.front();
}

const list<Card>& Hand::cards() const { return cards_; }

string Hand::toString(bool hideHoleCard) const {
    ostringstream os;
    if (cards_.empty()) return "(empty)";
    if (hideHoleCard) {
        os << cards_.front() << " [??]";
        return os.str();
    }
    // Output iterator: stream every card separated by a space.
    copy(cards_.begin(), cards_.end(), ostream_iterator<Card>(os, " "));
    os << " (" << (isSoft() ? "soft " : "") << total() << ')';
    if (isBlackjack()) os << " BLACKJACK";
    else if (isBust()) os << " BUST";
    return os.str();
}