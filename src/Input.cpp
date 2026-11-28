/*
 * File:   Input.cpp
 * Purpose: Implementation of validated console input.
 */
#include "Input.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <iterator>
#include <list>
#include <sstream>

using namespace std;

namespace {
    bool g_echo = false;
}

namespace Input {

void setEcho(bool on) { g_echo = on; }

string toUpper(string s) {
    transform(s.begin(), s.end(), s.begin(),                  // mutating: transform
              [](unsigned char c) { return static_cast<char>(toupper(c)); });
    return s;
}

string trim(const string& s) {
    size_t b = s.find_first_not_of(" \t");
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(" \t");
    return s.substr(b, e - b + 1);
}

string readLine(const string& prompt) {
    cout << prompt << flush;
    string line;
    if (!getline(cin, line)) throw EndOfInput();
    // Windows line endings: erase-remove idiom strips any '\r'.
    line.erase(remove(line.begin(), line.end(), '\r'), line.end()); // mutating: remove
    if (g_echo) cout << line << '\n';
    return trim(line);
}

int getInt(const string& prompt, int lo, int hi) {
    while (true) {
        string text = readLine(prompt);
        istringstream ss(text);
        int value;
        char extra;
        if (ss >> value && !(ss >> extra)) {
            if (value >= lo && value <= hi) return value;
            cout << "  ! Out of range - enter a number from " << lo << " to " << hi << ".\n";
        } else {
            cout << "  ! \"" << text << "\" is not a whole number. Try again.\n";
        }
    }
}

char getChoice(const string& prompt, const set<char>& valid) {
    while (true) {
        string text = toUpper(readLine(prompt));
        if (text.size() == 1 && valid.count(text[0])) return text[0];
        cout << "  ! Invalid choice. Valid keys: ";
        copy(valid.begin(), valid.end(), ostream_iterator<char>(cout, " ")); // mutating: copy
        cout << '\n';
    }
}

bool getYesNo(const string& prompt) {
    static const set<char> yn = {'Y', 'N'};
    return getChoice(prompt, yn) == 'Y';
}

string getName(const string& prompt, const set<string>& takenUpper) {
    static const list<string> reserved = {"DEALER", "HOUSE", "BANK"};
    while (true) {
        string name = readLine(prompt);
        // Drop any character that is not a letter, digit or space.
        name.erase(remove_if(name.begin(), name.end(), [](unsigned char c) {
                       return !(isalnum(c) || c == ' ');
                   }),
                   name.end());
        name = trim(name);
        if (name.empty() || name.size() > 12) {
            cout << "  ! Names must be 1-12 letters/digits.\n";
        } else if (takenUpper.count(toUpper(name)) ||
                   find(reserved.begin(), reserved.end(), toUpper(name)) != reserved.end()) {  // non-mutating: find
            cout << "  ! That name is already taken at this table.\n";
        } else {
            return name;
        }
    }
}

} // namespace Input