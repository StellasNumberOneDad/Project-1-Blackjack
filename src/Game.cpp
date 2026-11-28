/*
 * File:   Game.cpp
 * Purpose: Round flow, settlement, reports and between-round menu.
 */
#include "Game.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <numeric>
#include <sstream>

#include "Input.h"

using namespace std;

namespace {
    const string LINE(62, '=');
    const string THIN(62, '-');

    string money(int amount) {
        return (amount < 0 ? "-$" : "+$") + to_string(amount < 0 ? -amount : amount);
    }
}

Game::Game(const GameConfig& cfg, mt19937& rng, HighScores& scores)
    : cfg_(cfg), rng_(rng), scores_(scores),
      shoe_(cfg.decks, 0.75, rng), round_(0) {
    shoe_.shuffle(cfg_.manualShuffle);
}

// ============================================================== Table set-up
void Game::setup() {
    cout << '\n' << LINE << "\n  TABLE SETUP   (" << cfg_.decks << "-deck shoe, $"
         << cfg_.startingChips << " each, bets $" << cfg_.minBet << "-$" << cfg_.maxBet
         << ")\n" << LINE << '\n';

    int humans = Input::getInt("Number of human players (1-4): ", 1, 4);
    for (int i = 1; i <= humans; ++i)
        addHuman(Input::getName("  Name for player " + to_string(i) + ": ", namesInUse_));

    int maxBots = 5 - humans;
    int bots = Input::getInt("Number of computer players (0-" + to_string(maxBots) + "): ",
                             0, maxBots);

    static const list<string> pool = {"Ava", "Ben", "Cleo", "Dex", "Eli", "Fay", "Gus"};
    static const Personality styles[] = {Personality::Basic, Personality::Counter,
                                         Personality::Cautious, Personality::Mimic};
    for (int i = 0; i < bots; ++i) {
        list<string>::const_iterator free = find_if(pool.begin(), pool.end(),
            [this](const string& n) { return namesInUse_.count(Input::toUpper(n)) == 0; });
        if (free == pool.end()) break;
        addBot(*free, styles[i % 4]);
    }

    cout << "\nSeated at the table:\n";
    int seat = 1;
    for_each(seats_.begin(), seats_.end(), [&seat](const unique_ptr<Player>& p) {
        cout << "  Seat " << seat++ << ": " << left << setw(12) << p->name()
             << right << " (" << p->kind() << ")\n";
    });
}

void Game::addHuman(const string& name) {
    seats_.push_back(unique_ptr<Player>(new HumanPlayer(name, cfg_.startingChips)));
    namesInUse_.insert(Input::toUpper(name));
    byName_[Input::toUpper(name)] = seats_.back().get();
}

void Game::addBot(const string& name, Personality p) {
    seats_.push_back(unique_ptr<Player>(new BotPlayer(name, cfg_.startingChips, p)));
    namesInUse_.insert(Input::toUpper(name));
    byName_[Input::toUpper(name)] = seats_.back().get();
}

// ================================================================ Main loop
void Game::run() {
    if (seats_.empty()) return;
    while (true) {
        playRound();
        removeBrokePlayers();
        if (!anyHumansLeft()) {
            cout << "\n*** Every human player is out of chips. GAME OVER. ***\n";
            break;
        }
        if (cfg_.maxRounds > 0 && round_ >= cfg_.maxRounds) {
            cout << "\n*** Round limit (" << cfg_.maxRounds << ") reached. GAME OVER. ***\n";
            break;
        }
        if (!betweenRounds()) break;
    }
    finalReport();
}

void Game::playRound() {
    ++round_;
    if (shoe_.needsReshuffle()) {
        cout << "\n*** Cut card reached - shuffling the shoe ***\n";
        shoe_.reshuffle(cfg_.manualShuffle);
        logEvent("Round " + to_string(round_) + ": shoe reshuffled");
    }
    cout << '\n' << LINE << "\n  ROUND " << round_ << "      (" << shoe_.remaining()
         << " cards left in shoe)\n" << LINE << '\n';

    roundStart_.clear();
    for (const unique_ptr<Player>& p : seats_) roundStart_[p->name()] = p->chips();

    RoundRecord rec;
    rec.number = round_;

    takeBets();
    dealInitialCards();
    showTable(true);

    const Card& up = dealer_.upCard();
    bool dealerBJ = false;
    if (up.isAce()) offerInsurance();
    if (up.isAce() || up.isTenValue()) {
        dealerBJ = dealer_.hand().isBlackjack();
        cout << "\n  Dealer peeks at the hole card... "
             << (dealerBJ ? "BLACKJACK!" : "no Blackjack.") << '\n';
    }

    if (!dealerBJ) {
        playAllPlayers();
        if (anyLiveHands()) {
            playDealer();
        } else {
            cout << "\n  No live hands - dealer reveals " << dealer_.hand().toString() << '\n';
        }
    } else {
        cout << "  Dealer's hand: " << dealer_.hand().toString() << '\n';
        logEvent("Round " + to_string(round_) + ": dealer Blackjack");
    }

    rec.dealerHand = dealer_.hand().toString();
    dealerTotals_.insert(dealer_.hand().total());
    settle(dealerBJ, rec);
    cleanupRound();
    history_.push(rec);
}

// ================================================================ Round steps
void Game::takeBets() {
    cout << "\n-- Place your bets --\n";
    TableView v = view();
    for (const unique_ptr<Player>& p : seats_) {
        int bet = p->chooseBet(v);
        p->placeBet(bet);
        p->hands().clear();
        p->hands().push_back(Hand(bet));
        p->setInsurance(0);
        if (!p->isHuman())
            cout << "  " << p->name() << " (" << p->kind() << ") bets $" << bet << '\n';
    }
}

void Game::dealInitialCards() {
    dealer_.hand().clear();
    for (int pass = 0; pass < 2; ++pass) {
        for (const unique_ptr<Player>& p : seats_)
            p->hands().front().add(shoe_.deal());
        dealer_.hand().add(shoe_.deal());
    }
}

void Game::offerInsurance() {
    cout << "\n-- Insurance --\n";
    TableView v = view();
    for (const unique_ptr<Player>& p : seats_) {
        Hand& h = p->hands().front();
        int cost = h.bet() / 2;
        if (cost <= 0 || !p->canAfford(cost)) continue;
        if (p->chooseInsurance(h, v)) {
            p->placeBet(cost);
            p->setInsurance(cost);
            cout << "  " << p->name() << " takes insurance for $" << cost << '\n';
        } else if (!p->isHuman()) {
            cout << "  " << p->name() << " declines insurance\n";
        }
    }
}

void Game::playAllPlayers() {
    for (const unique_ptr<Player>& p : seats_) turnQueue_.push(p.get());
    while (!turnQueue_.empty()) {
        Player* p = turnQueue_.front();
        turnQueue_.pop();
        playPlayer(*p);
    }
}

void Game::playPlayer(Player& p) {
    cout << '\n' << THIN << "\n  " << p.name() << "'s turn (" << p.kind() << ")   dealer shows "
         << dealer_.upCard() << '\n';
    int index = 0;
    // list iterators stay valid when a split inserts a new hand after 'it'.
    for (list<Hand>::iterator it = p.hands().begin(); it != p.hands().end(); ++it) {
        Hand& h = *it;
        ++index;
        if (h.size() == 1) h.add(shoe_.deal());        // second card for a split hand
        // Label is recomputed because a split can change the number of hands.
        auto label = [&p, index]() {
            return p.hands().size() > 1 ? "  Hand " + to_string(index) + ": " : string("  Hand: ");
        };

        if (h.isBlackjack()) {
            cout << label() << h.toString() << "  - pays 3:2!\n";
            logEvent("Round " + to_string(round_) + ": " + p.name() + " Blackjack");
            h.stand();
            continue;
        }
        while (!h.isFinished()) {
            cout << label() << h.toString() << "   bet $" << h.bet() << '\n';
            if (h.total() == 21) { cout << "  21 - standing automatically.\n"; h.stand(); break; }
            if (h.isSplitAces()) { cout << "  Split Aces receive one card only.\n"; h.stand(); break; }

            set<Action> legal = legalActions(p, h);
            Action a = p.chooseAction(h, view(), legal);
            if (!p.isHuman()) cout << "  " << p.name() << " chooses to " << actionName(a) << ".\n";

            switch (a) {
                case Action::Hit: {
                    Card c = shoe_.deal();
                    h.add(c);
                    cout << "  Draws " << c << " -> " << h.total()
                         << (h.isBust() ? "  BUST!" : "") << '\n';
                    break;
                }
                case Action::Stand:
                    h.stand();
                    break;
                case Action::Double: {
                    p.placeBet(h.bet());
                    h.doubleDown();
                    Card c = shoe_.deal();
                    h.add(c);
                    h.stand();
                    cout << "  Doubles to $" << h.bet() << ", draws " << c << " -> "
                         << h.total() << (h.isBust() ? "  BUST!" : "") << '\n';
                    break;
                }
                case Action::Split: {
                    p.placeBet(h.bet());
                    Hand second = h.split();
                    p.hands().insert(next(it), second);
                    h.add(shoe_.deal());
                    cout << "  Splits! Now playing " << p.hands().size() << " hands.\n";
                    break;
                }
                case Action::Surrender:
                    h.surrender();
                    cout << "  Surrenders - half the bet ($" << h.bet() / 2 << ") is returned.\n";
                    break;
            }
        }
        if (h.isBust()) cout << label() << h.toString() << '\n';
    }
}

void Game::playDealer() {
    Hand& d = dealer_.hand();
    cout << '\n' << THIN << "\n  Dealer reveals: " << d.toString() << '\n';
    while (dealer_.shouldHit()) {
        Card c = shoe_.deal();
        d.add(c);
        cout << "  Dealer draws " << c << " -> " << d.total() << '\n';
    }
    if (d.isBust()) {
        cout << "  Dealer BUSTS with " << d.total() << "!\n";
        logEvent("Round " + to_string(round_) + ": dealer busted with " + to_string(d.total()));
    } else {
        cout << "  Dealer stands on " << d.total() << ".\n";
    }
}

void Game::settle(bool dealerBJ, RoundRecord& rec) {
    const Hand& d = dealer_.hand();
    int dTotal = d.total();
    bool dBust = d.isBust();

    cout << '\n' << LINE << "\n  RESULTS - dealer: " << d.toString() << '\n' << LINE << '\n';
    for (const unique_ptr<Player>& up : seats_) {
        Player& p = *up;
        if (p.insurance() > 0) {
            if (dealerBJ) {
                p.pay(3 * p.insurance());
                cout << "  " << p.name() << "'s insurance pays $" << 2 * p.insurance() << '\n';
            } else {
                cout << "  " << p.name() << " loses $" << p.insurance() << " insurance\n";
            }
        }
        int index = 0;
        for (list<Hand>::const_iterator it = p.hands().cbegin(); it != p.hands().cend(); ++it) {
            const Hand& h = *it;
            ++index;
            string outcome;
            char code;
            int payout = 0;
            if (h.isSurrendered())                 { payout = h.bet() / 2; outcome = "Surrender"; code = 'L'; }
            else if (h.isBust())                   { outcome = "Bust"; code = 'L'; }
            else if (h.isBlackjack() && !dealerBJ) { payout = h.bet() + h.bet() * 3 / 2; outcome = "Blackjack"; code = 'W'; }
            else if (dealerBJ)                     { if (h.isBlackjack()) { payout = h.bet(); outcome = "Push"; code = 'P'; }
                                                     else { outcome = "Loss"; code = 'L'; } }
            else if (dBust || h.total() > dTotal)  { payout = 2 * h.bet(); outcome = "Win"; code = 'W'; }
            else if (h.total() == dTotal)          { payout = h.bet(); outcome = "Push"; code = 'P'; }
            else                                   { outcome = "Loss"; code = 'L'; }

            p.pay(payout);
            p.recordResult(outcome, code);

            ostringstream line;
            line << left << setw(10) << p.name()
                 << (p.hands().size() > 1 ? "#" + to_string(index) : "  ") << "  "
                 << setw(34) << h.toString() << ' ' << setw(9) << outcome << right
                 << setw(6) << money(payout - h.bet());
            cout << "  " << line.str() << '\n';
            rec.lines.push_back(line.str());
        }
        int net = p.chips() - roundStart_[p.name()];
        cout << "  " << setw(28) << "" << p.name() << " now has $" << p.chips()
             << "  (round " << money(net) << ")\n";
        if (p.onStreak('W', 3) && !p.onStreak('W', 4)) {   // announce once per streak
            cout << "  >> " << p.name() << " is on a HOT STREAK - 3+ wins in a row!\n";
            logEvent("Round " + to_string(round_) + ": " + p.name() + " hot streak");
        }
    }
}

void Game::cleanupRound() {
    list<Card> table;
    for (const unique_ptr<Player>& p : seats_) {
        for (const Hand& h : p->hands())
            table.insert(table.end(), h.cards().begin(), h.cards().end());
        p->hands().clear();
        p->setInsurance(0);
    }
    table.insert(table.end(), dealer_.hand().cards().begin(), dealer_.hand().cards().end());

    if (!shoe_.verifyIntegrity(table))
        cerr << "  WARNING: card integrity check failed!\n";
    shoe_.discard(table);
    dealer_.hand().clear();
}

// ==================================================================== Helpers
set<Action> Game::legalActions(const Player& p, const Hand& h) const {
    set<Action> legal = {Action::Hit, Action::Stand};
    bool twoCards = h.size() == 2;
    if (twoCards && p.canAfford(h.bet()))
        legal.insert(Action::Double);
    if (h.canSplit() && p.canAfford(h.bet()) && p.hands().size() < 4)
        legal.insert(Action::Split);
    if (twoCards && !h.isFromSplit() && p.hands().size() == 1)
        legal.insert(Action::Surrender);
    return legal;
}

TableView Game::view() const {
    TableView v;
    v.dealerUp     = dealer_.hand().size() > 0 ? dealer_.upCard() : Card();
    v.runningCount = shoe_.runningCount();
    v.trueCount    = shoe_.trueCount();
    v.minBet       = cfg_.minBet;
    v.maxBet       = cfg_.maxBet;
    v.strategy     = &strategy_;
    return v;
}

bool Game::anyLiveHands() const {
    for (const unique_ptr<Player>& p : seats_) {
        long live = count_if(p->hands().begin(), p->hands().end(), [](const Hand& h) {
            return !h.isBust() && !h.isSurrendered() && !h.isBlackjack();
        });
        if (live > 0) return true;
    }
    return false;
}

void Game::removeBrokePlayers() {