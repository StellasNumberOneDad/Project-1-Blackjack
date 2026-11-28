/*
 * File:   Input.h
 * Purpose: Validated console input.  Every prompt loops until the user types
 *          something legal, so bad input can never crash or corrupt the game.
 */
#ifndef INPUT_H
#define INPUT_H

#include <set>
#include <stdexcept>
#include <string>

namespace Input {

    // Thrown when standard input closes (e.g. end of a redirected test file).
    class EndOfInput : public std::runtime_error {
    public:
        EndOfInput() : std::runtime_error("end of input") {}
    };

    void setEcho(bool on);   // echo what was read (useful when input is a file)

    std::string toUpper(std::string s);
    std::string trim(const std::string& s);

    std::string readLine(const std::string& prompt);
    int  getInt(const std::string& prompt, int lo, int hi);
    char getChoice(const std::string& prompt, const std::set<char>& valid);
    bool getYesNo(const std::string& prompt);
    std::string getName(const std::string& prompt, const std::set<std::string>& takenUpper);
}

#endif /* INPUT_H */