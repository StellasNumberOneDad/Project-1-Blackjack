/*
 * File:   HighScores.cpp
 * Purpose: Load, update, save and print the all-time leaderboard.
 */
#include "HighScores.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iterator>

using namespace std;

bool ScoreEntry::operator<(const ScoreEntry& o) const {
    if (chips != o.chips) return chips < o.chips;
    return rounds > o.rounds;   // same chips: fewer rounds ranks higher
}

// File format, one entry per line:  Name_With_Underscores chips rounds
istream& operator>>(istream& is, ScoreEntry& e) {
    if (is >> e.name >> e.chips >> e.rounds)
        replace(e.name.begin(), e.name.end(), '_', ' ');      // mutating: replace
    return is;
}

ostream& operator<<(ostream& os, const ScoreEntry& e) {
    string safe = e.name;
    replace(safe.begin(), safe.end(), ' ', '_');
    return os << safe << ' ' << e.chips << ' ' << e.rounds;
}

HighScores::HighScores(const string& file) : file_(file) {}

void HighScores::load() {
    ifstream in(file_);
    if (!in) return;                         // first run: no file yet
    istream_iterator<ScoreEntry> it(in), end;
    for (; it != end; ++it) heap_.push(*it);
}

void HighScores::save() const {
    ofstream out(file_);
    if (!out) {
        cerr << "  (Could not write " << file_ << ")\n";
        return;
    }
    priority_queue<ScoreEntry, deque<ScoreEntry>> copy(heap_);
    for (int i = 0; i < 10 && !copy.empty(); ++i) {
        out << copy.top() << '\n';
        copy.pop();
    }
}

void HighScores::add(const ScoreEntry& e) { heap_.push(e); }

size_t HighScores::size() const { return heap_.size(); }

void HighScores::print(ostream& os, size_t top) const {
    os << "\n===== ALL-TIME HIGH SCORES =====\n";
    if (heap_.empty()) {
        os << "  No scores yet - be the first!\n";
        return;
    }
    os << "  Rank  Name          Chips   Rounds\n";
    priority_queue<ScoreEntry, deque<ScoreEntry>> copy(heap_);
    for (size_t rank = 1; rank <= top && !copy.empty(); ++rank) {
        const ScoreEntry& e = copy.top();
        os << "  " << setw(4) << rank << "  " << left << setw(12) << e.name << right
           << setw(7) << e.chips << setw(9) << e.rounds << '\n';
        copy.pop();
    }
}
