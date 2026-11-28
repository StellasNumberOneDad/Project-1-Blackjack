/*
 * File:   Player.cpp
 * Purpose: Participant, Dealer and Player base-class implementation.
 */
#include "Player.h"

#include <algorithm>
#include <stdexcept>

using namespace std;

// ------------------------------------------------------------------ Participant
Participant::Participant(const string& name) : name_(name) {}
Participant::~Participant() {}
const string& Participant::name() const { return name_; }

// ----------------------------------------------------------------------- Dealer
Dealer::Dealer() : Participant("Dealer") {}
string Dealer::kind() const { return "Dealer"; }
Hand&       Dealer::hand()       { return hand_; }
const Hand& Dealer::hand() const { return hand_; }
const Card& Dealer::upCard() const { return hand_.firstCard(); }
bool Dealer::shouldHit() const { return hand_.total() < 17; }

// ----------------------------------------------------------------------- Player
Player::Player(const string& name, int chips)
    : Participant(name), chips_(chips), startChips_(chips),
      peakChips_(chips), insurance_(0) {}

int  Player::chips() const          { return chips_; }
int  Player::startingChips() const  { return startChips_; }
int  Player::peakChips() const      { return peakChips_; }
bool Player::canAfford(int amount) const { return amount <= chips_; }

void Player::placeBet(int amount) {
    if (amount < 0 || amount > chips_) throw logic_error("illegal bet amount");
    chips_ -= amount;
}

void Player::pay(int amount) {
    chips_ += amount;
    peakChips_ = max(peakChips_, chips_);
}

list<Hand>&       Player::hands()       { return hands_; }
const list<Hand>& Player::hands() const { return hands_; }

int  Player::insurance() const      { return insurance_; }
void Player::setInsurance(int amt)  { insurance_ = amt; }

void Player::recordResult(const string& outcome, char wlp) {
    ++outcomes_[outcome];      // map::operator[] inserts 0 on first use
    results_.push_back(wlp);
}

const map<string, int>& Player::outcomes() const { return outcomes_; }

int Player::handsPlayed() const { return static_cast<int>(results_.size()); }

double Player::winRate() const {
    if (results_.empty()) return 0.0;
    long wins = count(results_.begin(), results_.end(), 'W');  // non-mutating: count
    return 100.0 * wins / results_.size();
}

bool Player::onStreak(char wlp, int length) const {
    if (length <= 0 || static_cast<int>(results_.size()) < length) return false;
    list<char> pattern(static_cast<size_t>(length), wlp);
    // Searching the reversed history: a match at rbegin() means the streak is current.
    return search(results_.rbegin(), results_.rend(),
                  pattern.begin(), pattern.end()) == results_.rbegin(); // non-mutating: search
}