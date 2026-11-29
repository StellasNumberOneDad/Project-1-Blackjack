/*
 * File:   HighScores.h
 * Purpose: Persistent all-time leaderboard.
 *
 *   std::priority_queue<ScoreEntry, std::deque<ScoreEntry>> - the largest
 *   chip count is always on top. A deque is set as the underlying container
 *   because the default one is not allowed; loading uses istream_iterator.
 */
#ifndef HIGHSCORES_H
#define HIGHSCORES_H

#include <deque>
#include <iostream>
#include <queue>
#include <string>

struct ScoreEntry {
    std::string name;
    int chips;
    int rounds;
    bool operator<(const ScoreEntry& o) const;   // max-heap on chips
};

std::istream& operator>>(std::istream& is, ScoreEntry& e);
std::ostream& operator<<(std::ostream& os, const ScoreEntry& e);

class HighScores {
public:
    explicit HighScores(const std::string& file);
    void load();
    void save() const;
    void add(const ScoreEntry& e);
    void print(std::ostream& os, std::size_t top = 10) const;
    std::size_t size() const;
private:
    std::string file_;
    std::priority_queue<ScoreEntry, std::deque<ScoreEntry>> heap_;
};

#endif /* HIGHSCORES_H */
