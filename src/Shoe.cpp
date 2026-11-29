/*
 * File:   Shoe.cpp
 * Purpose: Implementation of the multi-deck Shoe.
 */
#include "Shoe.h"

#include <algorithm>
#include <iomanip>
#include <iterator>
#include <stdexcept>

using namespace std;

Shoe::Shoe(int decks, double penetration, mt19937& rng)
    : decks_(decks < 1 ? 1 : (decks > 8 ? 8 : decks)),
      penetration_(penetration),
      total_(0),
      rng_(rng),
      runCount_(0) {
    build();
}

// Builds decks_ * 52 cards in order and resets all counters.
void Shoe::build() {
    cards_ = freshSortedShoe(decks_);
    while (!discard_.empty()) discard_.pop();
    total_ = cards_.size();
    runCount_ = 0;

    fill(remainingByRank_, remainingByRank_ + 15, 0);          // mutating: fill
    for_each(cards_.begin(), cards_.end(), [this](const Card& c) {
        ++remainingByRank_[static_cast<int>(c.rank())];
    });
}

deque<Card> Shoe::freshSortedShoe(int decks) {
    deque<Card> d;
    for (int k = 0; k < decks; ++k)
        for (int s = 0; s < 4; ++s)
            for (int r = 2; r <= 14; ++r)
                d.push_back(Card(static_cast<Rank>(r), static_cast<Suit>(s)));
    sort(d.begin(), d.end());                                 // organization: sort
    return d;
}

void Shoe::shuffle(bool manual) {
    if (!manual) {
        std::shuffle(cards_.begin(), cards_.end(), rng_);     // mutating: shuffle
    } else {
        // Hand-written Fisher-Yates: random-access iterator + std::swap.
        for (size_t i = cards_.size(); i > 1; --i) {
            uniform_int_distribution<size_t> pick(0, i - 1);
            swap(cards_[i - 1], cards_[pick(rng_)]);          // mutating: swap
        }
    }
    // A player "cuts" the shoe somewhere in the middle.
    if (cards_.size() > 20) {
        uniform_int_distribution<size_t> where(10, cards_.size() - 10);
        cut(where(rng_));
    }
}

void Shoe::cut(size_t position) {
    if (position > 0 && position < cards_.size())
        rotate(cards_.begin(), cards_.begin() + position, cards_.end());
}

Card Shoe::deal() {
    if (cards_.empty()) {
        // Emergency: shoe ran dry mid-round. Recycle the discard tray only.
        if (discard_.empty()) throw runtime_error("Shoe is completely empty");
        cout << "  (Shoe empty - recycling the discard tray)\n";
        while (!discard_.empty()) {
            Card back = discard_.top();
            discard_.pop();
            cards_.push_back(back);
            ++remainingByRank_[static_cast<int>(back.rank())];   // unseen again
            runCount_ -= back.hiLo();
        }
        std::shuffle(cards_.begin(), cards_.end(), rng_);
    }
    Card c = cards_.front();
    cards_.pop_front();
    runCount_ += c.hiLo();
    --remainingByRank_[static_cast<int>(c.rank())];
    return c;
}

void Shoe::discard(const list<Card>& cards) {
    for (list<Card>::const_iterator it = cards.begin(); it != cards.end(); ++it)
        discard_.push(*it);
}

void Shoe::reshuffle(bool manual) {
    while (!discard_.empty()) {
        cards_.push_back(discard_.top());
        discard_.pop();
    }
    runCount_ = 0;
    fill(remainingByRank_, remainingByRank_ + 15, 0);
    for (deque<Card>::const_iterator it = cards_.cbegin(); it != cards_.cend(); ++it)
        ++remainingByRank_[static_cast<int>(it->rank())];
    shuffle(manual);
}

bool Shoe::needsReshuffle() const {
    size_t used = total_ - cards_.size();
    return used >= static_cast<size_t>(penetration_ * total_);
}

size_t Shoe::remaining()  const { return cards_.size(); }
size_t Shoe::discarded()  const { return discard_.size(); }
size_t Shoe::totalCards() const { return total_; }
int    Shoe::decks()      const { return decks_; }
int    Shoe::runningCount() const { return runCount_; }

double Shoe::trueCount() const {
    double decksLeft = cards_.size() / 52.0;
    if (decksLeft < 0.5) decksLeft = 0.5;
    return runCount_ / decksLeft;
}

int Shoe::remainingOfRank(Rank r) const {
    return remainingByRank_[static_cast<int>(r)];
}

bool Shoe::contains(const Card& c) const {
    deque<Card> sorted(cards_.begin(), cards_.end());
    sort(sorted.begin(), sorted.end());
    return binary_search(sorted.begin(), sorted.end(), c);    // organization: binary_search
}

// Every card must be in exactly one place: the shoe, the discard tray, or
// on the table.  Sort each group, merge them, and compare with a fresh shoe.
bool Shoe::verifyIntegrity(const list<Card>& inPlay) const {
    deque<Card> undealt(cards_.begin(), cards_.end());
    sort(undealt.begin(), undealt.end());

    stack<Card> tray(discard_);
    deque<Card> used;
    while (!tray.empty()) { used.push_back(tray.top()); tray.pop(); }
    sort(used.begin(), used.end());

    list<Card> table(inPlay);
    table.sort();                                             // list::sort (bidirectional)

    deque<Card> partial, all;
    merge(undealt.begin(), undealt.end(), used.begin(), used.end(),
          back_inserter(partial));                            // organization: merge
    merge(partial.begin(), partial.end(), table.begin(), table.end(),
          back_inserter(all));

    deque<Card> reference = freshSortedShoe(decks_);
    return all.size() == reference.size() &&
           equal(all.begin(), all.end(), reference.begin()); // non-mutating: equal
}

void Shoe::printComposition(ostream& os) const {
    os << "  Shoe: " << decks_ << " deck(s), " << cards_.size() << " of " << total_
       << " cards left, " << discard_.size() << " in discard tray\n  Remaining by rank: ";
    static const Rank order[] = {Rank::Ace, Rank::Two, Rank::Three, Rank::Four,
                                 Rank::Five, Rank::Six, Rank::Seven, Rank::Eight,
                                 Rank::Nine, Rank::Ten, Rank::Jack, Rank::Queen, Rank::King};
    int tens = 0;
    for (Rank r : order) {
        Card probe(r, Suit::Spades);
        os << probe.rankName() << ':' << remainingOfRank(r) << ' ';
        if (probe.isTenValue()) tens += remainingOfRank(r);
    }
    os << "\n  Ten-value density: " << fixed << setprecision(1)
       << (cards_.empty() ? 0.0 : 100.0 * tens / cards_.size()) << "%   "
       << "Hi-Lo running count: " << showpos << runCount_ << noshowpos
       << "   true count: " << showpos << setprecision(1) << trueCount()
       << noshowpos << '\n';
}
