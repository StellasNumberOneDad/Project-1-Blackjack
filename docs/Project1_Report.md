---
title: "Project 1: Blackjack"
subtitle: "Board/Card Game & Technical Report — CIS-17C: C++ Programming: Data Structures"
author: "Sotelo, Jonathan — Section 48271"
date: "November 28, 2026"
---

# 1. Introduction

## 1.1 Code and rationale

This is a console, multiplayer Blackjack game. It is coded in standard C++ (C++11 code, compiled using `-std=c++11`). My compiler defaults to C++17, but the code still compiles and runs in exactly the same way.

There can be between 1 and 4 human and 0–4 computer players at a table. Each computer has a different personality. These are: perfect basic strategy, card counter, non-bust-er and dealer mimic.

Blackjack was selected as most aspects can easily be represented using STL containers (rather than being add-ons):

* **shoe** – must be shuffled and cards dealt from one end → `std::deque`
* **discard** – only the top card is accessed → `std::stack`
* **hand** – cards can be added and split into two hands → `std::list` and `splice`
* **players** – play in seat order → `std::queue`
* **strategy** – (player total, dealer card) → `std::map`
* **high score** – highest score is always at the top → `std::priority_queue`

As Blackjack has well-documented rules, the program can be verified against any casino rule list.

## 1.2 Project scale

| Metric | Value |
|----|-------|
| Number of source files | 21 (10 header, 11 implementation) |
| Number of lines | 2,123 |
| Number of lines of code (excluding blank and comment-only lines) | 1,643 |
| Classes | 11 (`Card`, `Shoe`, `Hand`, `BasicStrategy`, `Participant`, `Dealer`, `Player`, `HumanPlayer`, `BotPlayer`, `HighScores`, `Game`), plus 1 exception class (`Input::EndOfInput`) |
| Supporting structures / enumerations | 4 structures (`TableView`, `GameConfig`, `RoundRecord`, `ScoreEntry`) and 4 enums (`Suit`, `Rank`, `Action`, `Personality`) |
| STL containers | 11 distinct container types. **`std::vector` is not used anywhere**, including inside the `priority_queue`, which is built on a `deque`. |
| Hours | Approximately 10–11 over 3 days (27th–29th November 2026) |

## 1.3 GitHub location

<https://github.com/StellasNumberOneDad/Project-1-Blackjack>

The project contains source code (`src/`), test scripts and results (`tests/`), documentation (`docs/`, containing this report and images) and a `Makefile`. There is also a `README.md`.

## 1.4 Tools

| Item | Version / Tool |
|----|----------|
| Operating system | Windows 11 |
| Code editor(s) | Notepad (launched from Git Bash using `notepad src/File.cpp`) and Visual Studio Code 1.148 |
| Terminal | Git Bash (MINGW64) from Git for Windows |
| Compiler | g++ 15.2.0 (part of the MSYS2 project, UCRT64). Installed at `C:\msys64\ucrt64\bin` |
| Language standard | Program compiled with `-std=c++11`. Compiler default is C++17 (`__cplusplus` = 201703L). No warnings are issued and behaviour is identical for both versions. |
| Build command | `mkdir -p dist`, then `g++ -std=c++11 -Wall -static -o dist/blackjack src/*.cpp` |
| Version control | Git. Pushes to GitHub using HTTPS. Browser authentication via Git Credential Manager. |
| Repository | <https://github.com/StellasNumberOneDad/Project-1-Blackjack> |

# 2. Executive Summary & Rules

## 2.1 Implemented game rules

| Rule | Implementation |
|--|---------|
| Card value | 2–10: literal. J, Q, K: 10. Ace: 1 or 11 (whichever is most favourable). |
| Shoe | 1–8 decks (default 2). Reshuffled when 75% of cards have been dealt (the "cut card"). |
| Table | 1–4 humans and 0–4 computers (total max 5 players). |
| Bankroll | All players begin with $500 (configurable). Players bet whole dollars between $10 and $500. Chips are whole dollars, so any half-dollar from a 3:2 Blackjack, insurance or surrender on an odd bet is rounded down (for example, Blackjack on $11 pays $16, and surrendering $11 returns $5). |
| Blackjack | Pays **3:2** if a hand comprises an Ace and a ten-value card in the first two cards. |
| Dealer | Hits on 16 or under. **Stands on all 17s** (including soft 17). |
| Dealer peek | If the dealer's up-card is an Ace or ten-value card, the dealer will check for Blackjack before players play. |
| Insurance | If the dealer's up-card is an Ace, players may take insurance (cost: half stake). Pays **2:1** if the dealer has Blackjack. |
| Hit / Stand | Players may hit (add cards) as often as they wish, unless they bust or reach 21. Players may then stand. |
| Double down | Players may double their stake and receive one further card for any initial two-card hand (including post-split). |
| Split | Players may split two cards of identical value. Up to 4 hands may be formed. Each Ace receives just one card. Post-split 21s are not classified as Blackjacks. |
| Surrender | Players may "late surrender" their first two non-split cards and recover half their stake. |
| Push | Players retrieve their stake if there is a draw. |
| Game end | Players are removed from the table if they cannot meet the $10 minimum stake. The game ends if there are no humans left, a human selects Quit or (optionally) the pre-configured number of rounds has been played. |

## 2.2 Additional features

* **Hint (`?`)** displays the current hand's recommended basic-strategy move, along with the Hi-Lo running and true counts.
* **Four computer player personalities:** Basic, Counter (increases stake when the true count is high and takes insurance if the true count is +3 or above), Cautious and Mimic.
* **Post-round menu:** current standings, last 3 rounds (history), player statistics, shoe contents (with automatic **shoe integrity verification**) and a search function to determine whether a card is still in the shoe.
* **Hot streak identification:** alerts if there are three or more consecutive wins.
* **High score table** is permanently stored in `highscores.txt`.
* **Games can be re-played:** `--seed N` allows re-creation of identical shuffles. `--echo` enables viewing of redirected input, making test transcripts readable.

# 3. Development

## 3.1 Principles

Three principles were applied:

1. **Isolate rules from players.** The `Game` class contains the table's rules (turn order, legality and payouts). Players choose their moves via the abstract `Player` interface (`chooseBet`, `chooseAction` and `chooseInsurance`). Human players input their choices and bot players use algorithms. As a result, the round loop is unaware of the type of player it is communicating with. This is run-time polymorphism using virtual functions.
2. **Match containers to required access.** For each container, the question "what operations are to be performed on this data, and which container allows these to be efficiently executed?" was asked. Justification for each container used is provided in section 4.3.
3. **Assume no input is trustworthy.** Console input is processed via the `Input` namespace. Input is repeatedly requested until valid. End-of-file is converted into an exception so that a test script which reaches end-of-file will not cause the program to crash.

Principles illustrated included: classes and encapsulation; abstract base classes and inheritance (three levels deep); virtual functions and polymorphism; `enum class`; operator overloading (`<`, `==`, `<<` and `>>`); static members; lambda functions; smart pointers (`std::unique_ptr`); exceptions; and file input/output. STL containers, iterators and algorithms were also shown.

## 3.2 Version control

Development was undertaken class by class. Each class was coded, saved and committed to Git before moving on to the next class. Commits were then pushed to GitHub. Consequently, the repository shows the program being developed in the same sequence as the design.

| # | Commit | Content |
|-|----------|--------------|
| 1 | Set up Project 1: Makefile, README, gitignore | Makefile, README and gitignore. The latter specifies files and directories to be ignored by Git: `build/`, `dist/` and `highscores.txt`. |
| 2 | Add Card class | `Card` value class. Enums for `Rank` and `Suit`. |
| 3 | Add Shoe class with shuffle, deal and discard | Multi-deck shoe (`deque`), discard (`stack`). Hi-Lo counting and integrity verification. |
| 4 | Added Hand class with totals and splitting | Hand valuation, soft hands, Blackjack and split (using `list::splice`). |
| 5 | Added basic strategy tables | `BasicStrategy` class with `map`-based lookup tables. |
| 6 | Added validated input functions | `Input` namespace. Prompts are continually re-issued until valid input is received. |
| 7 | Added Participant, Dealer and Player classes | Abstract base classes. Bankroll and statistics. |
| 8 | Added HumanPlayer class | Keyboard input. Hint (`?`). |
| 9 | Added BotPlayer class with four personalities | 4 computer player personalities. |
| 10 | Added high score table | `priority_queue`-based leaderboard. Saved to file. |
| 11 | Added Game class with round loop and reports | Round processing. Reporting. |
| 12 | Fixed error in Game.cpp | Re-instated the second half of `Game.cpp`, which was omitted from the previous commit. |
| 13 | Added main menu | `main.cpp`. The full program now compiles and executes. |
| 14 | Added test runs and recorded output | 3 test script files and corresponding results. |
| 15 | made adjustments to README format | Revised the README to ensure correct GitHub heading, hyperlink and code block presentation. |
| 16 | Use deque for high score priority queue | A plain `priority_queue` stores its data in a vector by default, so `HighScores` now names `deque` as the underlying container. |
| 17 | Added project report | This documentation, diagrams and screenshots. |
| 18 | Fixed shoe count when recycling discards | If the shoe ran out mid-round, recycled cards were not added back to the per-rank counts, so a count could show as negative (for example K:-1 in a one-deck game). The counts and Hi-Lo running count are now restored. |
| 19 | Updated report: payouts, complexity and UML | Documented whole-dollar rounding, corrected dealer play to O(k²), and added the `EndOfInput` UML diagram. |
| 20 | Updated hours in report | Updated the time spent to cover all three days of work. |

The complete version history is available on the Commits page of the repository. `build/` and `dist/` are generated by the compiler and are excluded from Git via `.gitignore`.

# 4. Architectural Design

## 4.1 Files

| File(s) | Function |
|-------|---------------|
| `main.cpp` | Command line options. Main menu (do-while loop and switch). Rules display. |
| `Card.h/.cpp` | `Card` value class. Enums for `Rank` and `Suit`. Parsing and display. |
| `Shoe.h/.cpp` | Multi-deck. Functions to shuffle, cut, deal, discard and re-shuffle. Hi-Lo counting. Integrity verification. |
| `Hand.h/.cpp` | Hand and stake. Hand valuation. Soft hands, Blackjack and bust. Splitting. Doubling down. Surrender. |
| `Strategy.h/.cpp` | Enum for `Action`. `BasicStrategy` lookup tables. |
| `Player.h/.cpp` | `Participant`, `Dealer`. Abstract `Player` class. Bankroll. Hands. Statistics. |
| `HumanPlayer.h/.cpp` | Keyboard input. Hint (`?`). |
| `BotPlayer.h/.cpp` | 4 computer player personalities. |
| `HighScores.h/.cpp` | Persistent `priority_queue`-based leaderboard. |
| `Game.h/.cpp` | Table control. Round processing. Reporting. Menus. |
| `Input.h/.cpp` | Console input validation. |

## 4.2 Classes and relationships

![UML overview: hollow arrows indicate inheritance; solid diamonds show composition.](images/uml_overview.png){width=100%}

* **Inheritance:** `Dealer` and `Player` inherit from the abstract `Participant` class. `HumanPlayer` and `BotPlayer` inherit from the abstract `Player` class. `Input::EndOfInput` inherits from `std::runtime_error`.
* **Composition:** `Game` contains a single `Shoe`, `Dealer` and `BasicStrategy`, and 1–5 `Player`s (held via `unique_ptr`). Each `Player` contains 1–4 `Hand`s. Each `Hand` contains `Card`s.
* **Reference:** `Game` maintains a reference to the `HighScores` object instantiated in `main()`, so scores are retained between games.
* **`TableView`** is a read-only data "freeze-frame". It provides the dealer's up-card, the count and the betting limits. Players are only shown information that they are permitted to view.

### Class details

**Card**: Immutable data (rank and suit). `value()` returns the Blackjack value. `hiLo()` provides the card's counting value. `operator<` is overloaded to provide a strict ordering so that sorting, merging and binary searching can be performed.

**Shoe**: Cards yet to be dealt are stored in a `deque<Card>`. Discarded cards are held in a `stack<Card>`. The Hi-Lo running count and the per-rank remaining card count are also maintained. `verifyIntegrity()` confirms that no cards were lost or duplicated.

**Hand**: A `list<Card>`. The bet and status flags are also included. `split()` transfers the second card to a new hand using `list::splice`. This is an O(1) operation and no copying occurs.

**BasicStrategy**: Three `map<pair<int,int>, char>` tables: hard, soft and pairs. `recommend()` translates codes (such as `D` for "double, otherwise hit") into permissible `Action`s.

**Participant / Dealer / Player**: `Participant` has a name. `Dealer` has one hand and a fixed `shouldHit()` rule. `Player` has a bankroll, a `list<Hand>` and a `map<string,int>` of results statistics. `Player` also has a `list<char>` of W/L/P outcomes for hot-streak analysis.

**HumanPlayer / BotPlayer**: Implement the 3 pure virtual decision-making functions.

**HighScores**: A `priority_queue<ScoreEntry, deque<ScoreEntry>>`. Populated using an `istream_iterator`. The top 10 scores are saved.

**Game**: Controls the table. `Game` possesses all table data. `playRound()` is repeatedly executed until the game ends.

**Input::EndOfInput**: A small exception class derived from `std::runtime_error`. It is thrown when input ends (for example, at the end of a redirected test file) and caught in `main()`, so the program exits cleanly instead of looping.

## 4.3 Significance of STL containers

| Container (all `std::`) | Location | Reason for use |
|-----------|------------|---------------|
| `deque<Card>` | `Shoe::cards_` | Cards are dealt using O(1) `pop_front()`. Random-access iterators are also needed for `std::shuffle`, `std::rotate` and `std::sort`. A `std::list` cannot be shuffled using `std::shuffle`. |
| `stack<Card>` | `Shoe::discard_` | As cards are discarded, the last card in the discard becomes the first to be accessed. No data other than the top card is accessed until the shoe is re-shuffled. |
| `list<Card>` | `Hand::cards_` | Cards are only added to, or transferred from (during a split), a hand. `list::splice` is O(1). |
| `list<Hand>` | `Player::hands_` | When a hand is split, a new hand is inserted immediately after the current one *during iteration*. List insertions never invalidate an iterator. |
| `list<unique_ptr<Player>>` | `Game::seats_`, `Game::departed_` | Players must play in seat order. Departed players are transferred to `Game::departed_` using an O(1) `splice`, so their statistics are preserved for the final report. |
| `list<char>` | `Player::results_` | Reverse iterators are used to scan the player's W/L/P history in reverse order for hot-streak analysis. |
| `forward_list<string>` | `Game::events_` | (SGI `slist`) Events are only ever added to the start of this list and are viewed from most recent to oldest, so a singly-linked list is sufficient. |
| `queue<Player*>` | `Game::turnQueue_` | Players play in seat order, first-come-first-served. |
| `stack<RoundRecord>` | `Game::history_` | "Show the last 3 rounds" requires the most recent round to be displayed first. |
| `priority_queue<ScoreEntry, deque<ScoreEntry>>` | `HighScores::heap_` | The highest chip count is always at the top. Insertion is O(log n). A `deque` is named as the underlying container because the default is a vector. |
| `map<pair<int, int>, char>` | `BasicStrategy` tables | Lookup by (player total, dealer card). Tables are also output in order. |
| `map<string, int>` | `Player::outcomes_`, `Game::roundStart_` | Outcome statistics ("Win", "Bust", etc.) are output in alphabetical order. The number of chips at the start of a round is also recorded for the round net calculation. |
| `multimap<int, string, greater<int>>` | `Game::showStandings`, `finalReport` | Players are ordered by chip count, highest first. Duplicates are permitted (hence *multi*map). |
| `set<string>` | `Game::namesInUse_` | Provides O(log n) checking for duplicate (case-insensitive) names. |
| `set<Action>`, `set<char>` | `Game::legalActions`, `Input::getChoice` | Set of permissible actions / keys. Membership tests and sorted output are supported. |
| `multiset<int>` | `Game::dealerTotals_` | Distribution of dealer end totals. `count(17)` and `upper_bound(21)` can then be used to obtain statistics. |
| `unordered_map<string, Player*>` | `Game::byName_` | (SGI `hash`) Average O(1) lookup of a player by name for the post-round menu. |
| `unordered_map<char, Action>` | `HumanPlayer::chooseAction` | Maps a key press to an action. |

**Rationale for not including `std::vector`:** This was prohibited by the assignment. Furthermore, in all instances where a novice programmer would use a vector, a more suitable container has been used here. For example, `deque` is needed for efficient front-card removal from the shoe, `list` for hand splitting, and `map` / `unordered_map` for keyed look-up. Container adaptors also need care: `priority_queue` uses a vector underneath unless told otherwise, so `HighScores` declares it as `priority_queue<ScoreEntry, deque<ScoreEntry>>`. The only fixed-size data structure is the per-rank card-count array in `Shoe`. This is a simple C array of 15 `int`s, reset using `std::fill`. The checkoff list's `bit_vector` is equivalent to a `vector<bool>` and was deliberately not used.

## 4.4 Importance of STL algorithms

| Algorithm | Location | Function |
|----------|------------|------------|
| `std::shuffle` | `Shoe::shuffle`, `Shoe::deal` | To randomise the shoe. A pseudo-random number generator (`mt19937`) is seeded for randomisation (modern alternative to `random_shuffle`). |
| `std::swap` | `Shoe::shuffle` (manual mode) | Manual Fisher-Yates shuffling. |
| `std::rotate` | `Shoe::cut` | The player "cuts" the shoe. |
| `std::fill` | `Shoe::build`, `Shoe::reshuffle` | To reset per-rank card counts. |
| `std::for_each` | `Shoe::build`, `Game::setup` | To calculate rank frequencies. To print the seating plan. |
| `std::accumulate` | `Hand::hardTotal`, `Game::finalReport` | To sum card values. To calculate the total number of chips on the table. |
| `std::find` | `Input::getName` | To reject certain names ("Dealer", "House", "Bank"). |
| `std::find_if` | `Hand::total`, `Game::setup` | To check if a hand contains an Ace. To find the first available bot name. |
| `std::count` / `std::count_if` | `Player::winRate`; `Hand::isSoft`, `Game::anyLiveHands` | To calculate the number of wins. To identify Aces. To find live hands. |
| `std::any_of` | `Game::anyHumansLeft` | To determine if the game should end. |
| `std::search` | `Player::onStreak` | To locate "WWW" at the end of the results history (reverse iterators are used). |
| `std::equal` | `Shoe::verifyIntegrity` | To compare all cards with those of a new shoe. |
| `std::sort`, `list::sort` | `Shoe::freshSortedShoe`, `contains`, `verifyIntegrity` | To sort cards for merging and binary searching. |
| `std::merge` | `Shoe::verifyIntegrity` | To merge the sorted shoe, discard and table cards together. |
| `std::binary_search` | `Shoe::contains` | To determine if the A♠ is still in the shoe. |
| `std::min_element` / `std::max_element` | `Game::finalReport` | To find the smallest final stack and the highest peak stack. |
| `std::transform` | `Input::toUpper`, `Game::finalReport` | To enable case-insensitive name recognition. To convert players to their chip counts. |
| `std::copy` | `Hand::toString`, `Input::getChoice` | To copy cards or valid keys to an `ostream_iterator`. |
| `std::replace` | `ScoreEntry` `>>` and `<<` | To replace spaces with underscores, and vice versa, in the high scores file. |
| `std::remove` / `std::remove_if` | `Input::readLine`, `Input::getName` | Erase-remove technique. To delete `\r` and invalid characters. |

# 5. Complexity Analysis

Let *n* be the number of cards in the shoe (52 × decks), *k* the number of cards in a hand (typically 2–5), *p* the number of players (maximum 5), *h* the number of hands per player (maximum 4), *m* the number of rows in a strategy table (approximately 290), *s* the number of high scores and *R* the number of rounds.

| Operation | Code | Complexity | Justification |
|---------|----------|-----|------------|
| Build shoe | `Shoe::freshSortedShoe` | O(n log n) | `push_back` followed by sort |
| Shuffle | `std::shuffle` or manual Fisher-Yates | **O(n)** | Random-access iterators required (deque). There is one swap for each card. |
| Cut shoe | `std::rotate` | O(n) | Each element is moved. |
| Deal card | `deque::pop_front` | **O(1)** | If the shoe runs dry mid-round, recycling t discards costs O(t) once. |
| Discard hand | `stack::push` (repeated k times) | O(k) | |
| Reshuffle | Return tray to shoe and shuffle | O(n) | |
| Hand total, softness and bust | `accumulate`, `find_if` and `count_if` | O(k) | Very small k |
| Split hand | `list::splice` and `list::insert` | **O(1)** | Only pointer links are altered. |
| Strategy table lookup | `map::find` | O(log m) | Approximately 9 comparisons for a balanced tree. |
| Valid actions | Insert into `set<Action>` | O(1) | Maximum 5 entries. |
| Turn queue | `queue::push` and `pop` | O(1) per player | A full round of turns is O(p·h·k²), because the hand total is recomputed (O(k)) after each card drawn. |
| Dealer's play | Hit until total is at least 17 | O(k²) | `shouldHit()` recomputes the total (O(k)) after each of up to k draws. With k rarely above 6, this is only a few dozen additions. |
| Game settlement | All players' hands | O(p·h·k) | Each hand's total reads its k cards. Plus O(log p) map updates per player. |
| Card verification (per round) | Sort, `merge` and `equal` | O(n log n) | Most expensive round operation. For n = 104, there are around 700 comparisons. |
| "Does the shoe contain card X?" | Copy, sort and `binary_search` | O(n log n) | Binary search is O(log n). Maintaining a sorted shoe would reduce this to O(log n), but at the expense of O(n) additional memory. |
| Cards remaining of a rank | Array index | O(1) | |
| Check for unique name | `set::count` | O(log p) | |
| Look up player by name | `unordered_map::find` | O(1) average | |
| Standings | Create `multimap` | O(p log p) | |
| Check for hot streak | `std::search` using reverse iterators | O(L) worst case | L is the number of previous results. A match or non-match for a pattern of length 3 is usually found within the first few positions. |
| Display last 3 rounds | Copy `stack` then pop | O(R) | Only 3 records are displayed. |
| Add to high scores | `priority_queue::push` | O(log s) | |
| Load and display high scores | Push s items / copy and pop | O(s log s) | |

**Main operations per round:** O(n log n + p·h·k² + p·L + p log p), where L is the length of a player's result history (checked once per player for a hot streak). The most expensive part is the card verification, which could be disabled to improve performance.

# 6. Test Runs & Screen Captures

## 6.1 Testing method

All tests are repeatable. A seed is assigned to the random number generator and input is read from a text file, which means anyone can reproduce the exact same game. A separate high scores file is created for each test so that previously played games do not affect the test output. The program and tests were compiled and executed on Windows 11 in Git Bash using g++ 15.2.0 (MSYS2):

```bash
mkdir -p dist
g++ -std=c++11 -Wall -static -o dist/blackjack src/*.cpp
rm -f /tmp/hs.txt; ./dist/blackjack --seed 15  --echo --scores /tmp/hs.txt \
    < tests/test1_full_game.in > tests/test1_full_game.out
rm -f /tmp/hs.txt; ./dist/blackjack --seed 3   --echo --scores /tmp/hs.txt \
    < tests/test2_input_validation.in > tests/test2_input_validation.out
rm -f /tmp/hs.txt; ./dist/blackjack --seed 121 --echo --scores /tmp/hs.txt \
    < tests/test3_game_over.in > tests/test3_game_over.out
```

Each test output was verified using `diff` against an expected transcript. All three agreed precisely.

The screenshots below were taken in Git Bash on Windows as the tests were executed. Full text transcripts for the tests can be found in `tests/*.out`. All screens from all three test runs are also included in Appendix A.

| Test | Purpose |
|----|-----------|
| 1. Full game (10 rounds) | Table creation, betting, insurance, dealer peek and Blackjack, plus hint, hit, stand, double, split and surrender. Player Blackjack is paid 3:2. Dealer busts. Players push. Hot streaks are detected. The cut card is reached and the shoe is reshuffled. All inter-round tools are accessed. A final report is generated. High scores are displayed. |
| 2. Input validation | Non-integer, out-of-range, decimal, blank, duplicate and reserved names. Invalid characters, actions and multi-character inputs. Invalid card strings. Non-existent players. |
| 3. End of game | The player places large bets, splits and eventually goes bankrupt. She is then removed from play and the game ends automatically. |

## 6.2 Full game (Test 1)

![Test 1 was started in Git Bash with seed 15. The main menu and table were then created with one human and three computer players.](images/cap_t1_01.png){width=88%}

![In round 1, the dealer's up-card is an Ace. Alice places $25 insurance. The bots do not. The dealer then peeks and has Blackjack.](images/cap_t1_02.png){width=88%}

![Although Alice lost her $50 bet, she received $50 for insurance and so broke even. Cleo also pushed her Blackjack against the dealer's.](images/cap_t1_03.png){width=88%}

![Following round 2, the standings (ordered via a multimap) and round history (most recent rounds first, held in a stack) were accessed.](images/cap_t1_06.png){width=88%}

![Further tools include player statistics (looked up via an unordered_map), shoe composition (with Hi-Lo counting), card verification and card searching (using binary_search).](images/cap_t1_07.png){width=88%}

![In round 7, Alice split her pair of 4s. She then doubled her first hand (total of 11) to $100 and stood on her second hand.](images/cap_t1_16.png){width=88%}

![The dealer busts. Alice's two hands both win, gaining +$150. Ava and Cleo also achieve 3 consecutive wins (hot streak). As there are 2 decks in play, it is possible for both 7 of spades to be in one hand.](images/cap_t1_17.png){width=88%}

![The cut card is reached after round 7. The shoe is then reshuffled ahead of round 8.](images/cap_t1_18.png){width=88%}

![In round 10, Alice surrenders 15 versus the dealer's King and recoups half of her $50 bet.](images/cap_t1_23.png){width=88%}

![Cleo's Blackjack is paid 3:2 (+$15 on a $10 bet). Alice then quits with Q.](images/cap_t1_24.png){width=88%}

![Final standings were displayed. Player statistics (map counters) were also shown. The largest and smallest stacks were identified (via max_element / min_element). Dealer statistics (held in a multiset) and the event log (a forward_list) were also presented.](images/cap_t1_25.png){width=88%}

![The permanent high scores table (priority_queue) was then viewed. The program was then exited from the main menu by choosing 5.](images/cap_t1_26.png){width=70%}

## 6.3 Input validation (Test 2)

!["abc" is not an integer. 9 is outside the valid range.](images/cap_t2_01.png){width=88%}

![During table creation, 0 players and 5 bots are both out of range. Blank, duplicate (case-insensitive) and reserved ("Dealer") names are invalid. "Bob!!" is sanitised to become "Bob".](images/cap_t2_02.png){width=88%}

![Bets of 5 and 1000 are out of range. "ten" and 25.5 are not integers.](images/cap_t2_03.png){width=88%}

![Only valid action keys can be entered. X, P (not a pair) and "hit" are all invalid. Bob requests a basic-strategy hint using ? and then doubles. Ava surrenders.](images/cap_t2_04.png){width=88%}

![Invalid menu keys (Z), non-card strings (ZZ) and non-existent players (nobody) are all rejected. However, 10h is a valid card present in the shoe.](images/cap_t2_05.png){width=88%}

![A valid player (bob) was looked up. Standings were then displayed. Q was then selected to exit the game.](images/cap_t2_06.png){width=88%}

![Final report for the single-round input validation game.](images/cap_t2_07.png){width=88%}

## 6.4 End of game (Test 3)

![In round 5, Alice bets her final $200 and subsequently busts (total of 24).](images/cap_t3_10.png){width=88%}

![Alice now has $0. She is unable to meet the $10 minimum bet and is removed from play. As there are no remaining human players, the game ends automatically.](images/cap_t3_11.png){width=88%}

![Final standings after 5 rounds. The event log notes Alice's bankruptcy, the dealer's bust in round 4, and Cleo's and the dealer's Blackjacks in round 2.](images/cap_t3_12.png){width=88%}

![As no humans retained chips, the high scores table remained empty.](images/cap_t3_13.png){width=70%}

# 7. Checklist

## 7.1 Container classes

| Category | Class | Usage |
|------|--------|---------------|
| **Sequences** | `list` | `Hand::cards_`, `Player::hands_`, `Player::results_`, `Game::seats_`, `Game::departed_`, `RoundRecord::lines` |
| | `slist` → `std::forward_list` | `Game::events_` (most recent events first) |
| | `deque` | `Shoe::cards_` (dealing shoe); underlying container of `HighScores::heap_` |
| | `bit_vector` | Not used (it is equivalent to `vector<bool>`, which is not permitted) |
| **Associative** | `set` / `multiset` | `Game::namesInUse_`, `legalActions()`, `Input::getChoice()` / `Game::dealerTotals_` |
| | `map` / `multimap` | `BasicStrategy` tables, `Player::outcomes_`, `Game::roundStart_` / standings (shown in `showStandings()` and `finalReport()`) |
| | `hash` → `std::unordered_map` | `Game::byName_`, `HumanPlayer::chooseAction` key map |
| **Adaptors** | `stack` | `Shoe::discard_`, `Game::history_` |
| | `queue` | `Game::turnQueue_` |
| | `priority_queue` | `HighScores::heap_` |

## 7.2 Iterators

| Concept | Usage |
|----|------------|
| Trivial | Simple `int*` pointers to elements of `remainingByRank_` are supplied to `std::fill`. `Player*` handles are used in `Game::turnQueue_`. |
| Input | `istream_iterator<ScoreEntry>` in `HighScores::load()` |
| Output | `ostream_iterator<Card>` in `Hand::toString()`, `ostream_iterator<char>` in `Input::getChoice()`. `back_inserter` is also used in `Shoe::verifyIntegrity()` and `Game::finalReport()`. |
| Forward | `forward_list<string>::const_iterator` in `Game::finalReport()`. `unordered_map` iterator in `Game::lookupPlayer()`. |
| Bidirectional | `list<Hand>::iterator` in `Game::playPlayer()` (used with `std::next`) to iterate through a player's hands. `list<char>::reverse_iterator` in `Player::onStreak()`. `const_iterator`s for `set`, `map` and `multimap` in `HumanPlayer::chooseAction()`, `Game::showStandings()` and `Game::showPlayerStats()`. `list::splice` is also used in `Hand::split()`. |
| Random access | `deque<Card>::iterator` in `Shoe::shuffle()`, `cut()` (`begin() + position`), `contains()` and `verifyIntegrity()`. Manual Fisher-Yates indexing is `cards_[i]`. |
| Const | `cbegin()` / `cend()` in `Shoe::reshuffle()`, `Game::settle()` and `Game::showStandings()`. |

### Iterators for each container

| Container | Iterator type | Usage |
|-----------|------|--------------|
| `list<Card>` (`Hand::cards_`) | Bidirectional | `begin()`/`end()` are used with `accumulate`, `find_if`, `count_if` and `copy`, with output directed to an `ostream_iterator`. `prev(end())` identifies the card to be moved by `splice` during a split. |
| `list<Hand>` (`Player::hands_`) | Bidirectional | `Game::playPlayer()` iterates through a player's hands using a `list<Hand>::iterator`. A split hand is inserted at `std::next(it)`. `const_iterator`s (`cbegin`/`cend`) are used in `Game::settle()`. |
| `list<char>` (`Player::results_`) | Bidirectional (reverse) | `rbegin()`/`rend()` are used to search from the most recent results to identify a hot streak. |
| `list<unique_ptr<Player>>` (`seats_`, `departed_`) | Bidirectional | `it++` is used to advance an iterator in `removeBrokePlayers`. Broke players are moved to `Game::departed_` using `splice`. |
| `forward_list<string>` (`events_`) | Forward | `finalReport()` reads the most recent events using a `const_iterator`. Only the 8 most recent are displayed. |
| `deque<Card>` (`Shoe::cards_`) | Random access | `shuffle`, `sort`, `binary_search` and `rotate(begin(), begin() + position, end())` are performed. Manual Fisher-Yates indexing is also used (`cards_[i]`). |
| `set<string>`, `set<Action>`, `set<char>` | Bidirectional (const) | `chooseAction()` iterates through the sorted legal actions. `getChoice()` copies valid keys to an `ostream_iterator`. |
| `multiset<int>` (`dealerTotals_`) | Bidirectional | The number of dealer busts is found using `distance(upper_bound(21), end())`. |
| `map<pair<int, int>, char>`, `map<string, int>` | Bidirectional (const) | `BasicStrategy::code` uses `find()` and a `Table::const_iterator`. `showPlayerStats()` displays outcome counters in key order. |
| `multimap<int, …, greater<int>>` | Bidirectional (const) | `showStandings()` iterates through the standings from `cbegin()`. `finalReport()` uses a range-for. |
| `unordered_map<string, Player*>`, `unordered_map<char, Action>` | Forward | `byName_.find(name)` returns an iterator that is compared with `end()`. |
| `stack`, `queue`, `priority_queue` | None (adaptors) | Adaptors have no iterators. `top`/`front`/`pop` are used. To read data from adaptors without altering them, they are copied (`showHistory()`, `HighScores::print()`). |
| `istream` (high-score file) | Input | `istream_iterator<ScoreEntry>` is used to read all stored high scores in `HighScores::load()`. |
| `ostream`, `deque`/`list` targets | Output | `ostream_iterator<Card>`, `ostream_iterator<char>`, and `back_inserter` for `merge` and `transform`. |
| `int remainingByRank_[15]` (C array) | Trivial / random access (pointer) | Simple `int*` pointers are given to `std::fill()`. |

## 7.3 Algorithms

| Category | Algorithms (location) |
|---|-------------|
| **Non-modifying** | `for_each` (Shoe::build, Game::setup), `find` (Input::getName), `find_if` (Hand::total, Game::setup), `count` (Player::winRate), `count_if` (Hand::isSoft, Game::anyLiveHands), `equal` (Shoe::verifyIntegrity), `search` (Player::onStreak), `any_of` (Game::anyHumansLeft), `accumulate` (Hand::hardTotal, Game::finalReport) |
| **Modifying** | `copy` (Hand::toString, Input::getChoice), `swap` (Shoe::shuffle), `transform` (Input::toUpper, Game::finalReport), `replace` (ScoreEntry I/O), `fill` (Shoe::build, Shoe::reshuffle), `remove` / `remove_if` (Input::readLine, Input::getName), `shuffle` (Shoe::shuffle – used in place of `random_shuffle`, which was removed from the C++ standard in C++17), `rotate` (Shoe::cut) |
| **Structuring** | `sort` and `list::sort` (Shoe), `binary_search` (Shoe::contains), `merge` (Shoe::verifyIntegrity), `min_element` / `max_element` (Game::finalReport) |

# 8. Code Documentation

## 8.1 Flowcharts

![Main program – menu (switch in a do-while loop).](images/flow_main.png){width=55%}

![One round of play – Game::playRound().](images/flow_round.png){width=62%}

![Player turn, including splitting – Game::playPlayer().](images/flow_turn.png){width=75%}

## 8.2 Pseudocode

**main**

```
parse command-line options (seed, decks, chips, rounds, echo, scores file)
seed the random generator; load high scores
DO
    show main menu; read choice 1-5 (validated)
    SWITCH choice
        1: create Game; setup(); run()
        2: print rules
        3: print basic-strategy chart
        4: print high scores
        5: say goodbye
WHILE choice != 5
```

**Game::run**

```
LOOP
    playRound()
    move players with chips < minimum bet from seats to departed
    IF no human is seated: print GAME OVER; BREAK
    IF round limit reached: BREAK
    IF betweenRounds() returns Quit: BREAK
finalReport()        // standings, statistics, events, save high scores
```

**Game::playRound**

```
round = round + 1
IF shoe has passed the cut card: reshuffle
record each player's chips (map) for the round net
FOR each seat: bet = player.chooseBet(view); take the bet; give a new Hand(bet)
deal two passes: one card to each player, then one to the dealer
IF dealer up-card is an Ace: offer insurance to each player who can afford it
IF up-card is an Ace or ten-value: dealer peeks for Blackjack
IF dealer has no Blackjack
    push every seat onto turnQueue
    WHILE turnQueue not empty: pop player; playPlayer(player)
    IF any hand is still live: dealer hits while total < 17
settle every hand; record W/L/P; announce new hot streaks
verify card integrity; push all table cards onto the discard stack
push this round's record onto the history stack
```

**Game::playPlayer**

```
FOR each hand H in player.hands (the list may grow while looping)
    IF H has 1 card (came from a split): deal its 2nd card
    IF H is Blackjack: stand; CONTINUE
    WHILE H not finished
        IF total is 21 OR H is split Aces: stand; BREAK
        legal  = {Hit, Stand} + Double/Split/Surrender if allowed
        action = player.chooseAction(H, view, legal)   // virtual call
        SWITCH action
            Hit:       deal one card
            Stand:     mark stood
            Double:    take another bet; double; deal one card; stand
            Split:     take another bet; splice 2nd card into a new hand;
                       insert it after H; deal H a new 2nd card
            Surrender: mark surrendered
```

**Game::settle** (for each hand)

```
IF surrendered           -> return half the bet
ELSE IF bust             -> lose
ELSE IF Blackjack and dealer has none -> pay bet + 1.5 x bet
ELSE IF dealer Blackjack -> push if player also has Blackjack, otherwise lose
ELSE IF dealer bust or player total > dealer total -> pay 2 x bet
ELSE IF totals equal     -> return the bet (push)
ELSE                     -> lose
insurance (if taken) pays 3 x its cost when the dealer has Blackjack
```

**Shoe::verifyIntegrity**

```
A = sorted copy of the undealt cards (deque)
B = sorted copy of the discard stack (popped from a copy)
C = sorted copy of the cards on the table (list::sort)
ALL = merge(merge(A, B), C)
RETURN size(ALL) == 52 x decks AND equal(ALL, freshly built sorted shoe)
```

## 8.3 UML class diagrams

![Card](images/uml_Card.png){width=48%}

![Shoe](images/uml_Shoe.png){width=55%}

![Hand](images/uml_Hand.png){width=55%}

![BasicStrategy](images/uml_BasicStrategy.png){width=58%}

![Participant (abstract)](images/uml_Participant.png){width=38%}

![Dealer](images/uml_Dealer.png){width=36%}

![Player (abstract)](images/uml_Player.png){width=70%}

![HumanPlayer](images/uml_HumanPlayer.png){width=48%}

![BotPlayer](images/uml_BotPlayer.png){width=62%}

![HighScores](images/uml_HighScores.png){width=65%}

![Game](images/uml_Game.png){width=70%}

![TableView](images/uml_TableView.png){width=45%}

![GameConfig](images/uml_GameConfig.png){width=42%}

![RoundRecord](images/uml_RoundRecord.png){width=38%}

![ScoreEntry](images/uml_ScoreEntry.png){width=42%}

![Input::EndOfInput (exception class)](images/uml_EndOfInput.png){width=40%}

# 9. Compilation and Execution

```bash
make                 # builds dist/blackjack (g++ -std=c++11 -Wall -Wextra -pedantic)
make run             # build and play
make clean           # removes build/ and dist/ before submitting
```

On Windows (Git Bash with MSYS2 g++), a single command compiles all the code. `dist/` is not stored on GitHub, so create it first:

```bash
mkdir -p dist
g++ -std=c++11 -Wall -static -o dist/blackjack src/*.cpp
./dist/blackjack
```

Optional command line arguments are `--seed N` (for repeatable shuffling), `--decks N` (1–8), `--chips N`, `--rounds N` (maximum number of rounds), `--manual-shuffle` (to use the manually coded Fisher-Yates), `--echo` (to echo redirected input) and `--scores FILE`.

**Visual Studio Code:** open the `Project-1-Blackjack` folder by selecting File → Open Folder. Open a terminal (Terminal → New Terminal) and set the shell to **Git Bash**. Execute the `mkdir` and `g++` commands above. The optional Microsoft *C/C++* extension provides syntax highlighting. g++ must be added to the Windows `Path` (for example, `C:\msys64\ucrt64\bin` for MSYS2).

**Other IDEs:** in NetBeans, select File → New Project → C/C++ Project with Existing Sources and choose this folder (it uses the included `Makefile`). In Visual Studio, add all `src/` files to a new C++ project. No further libraries are required. The program compiles successfully, without warnings, using g++ 15.2.0 for both C++11 and C++17.

\newpage

# Appendix A: Full Screenshots

All screens from the 3 test runs, in order, for rounds not already displayed in Section 6.

## Test 1 (seed 15)

![In round 2, Alice hit twice to raise her total to 19. She then stood.](images/cap_t1_04.png){width=80%}

![The dealer drew 4 cards and bust with a total of 24. Everyone therefore won.](images/cap_t1_05.png){width=80%}

![In round 3, Alice had a pair of Aces and took insurance. The dealer had Blackjack.](images/cap_t1_08.png){width=80%}

![Alice's insurance covered her loss.](images/cap_t1_09.png){width=80%}

![In round 4, Alice hit to increase her total from 13 to 19. The dealer peeked with a Queen up-card (but did not have Blackjack).](images/cap_t1_10.png){width=80%}

![The dealer's 20 beat Alice's 19. Ava pushed.](images/cap_t1_11.png){width=80%}

![In round 5, Alice stood on 18. Ben busts.](images/cap_t1_12.png){width=80%}

![The dealer busts with 23.](images/cap_t1_13.png){width=80%}

![In round 6, Ava (Basic) hit twice to raise her total from 7 to 15. She then stood against the dealer's 6, correctly following basic strategy.](images/cap_t1_14.png){width=80%}

![The dealer busts with 26.](images/cap_t1_15.png){width=80%}

![Round 8 commenced with a newly shuffled shoe (104 cards).](images/cap_t1_19.png){width=80%}

![The dealer busts with 25. Ben is on a hot streak.](images/cap_t1_20.png){width=80%}

![In round 9, Alice hit 15 and busts.](images/cap_t1_21.png){width=80%}

![Ben's 21 was automatically stood and won. The dealer stood on his soft 18.](images/cap_t1_22.png){width=80%}

## Test 3 (seed 121), rounds 1–4

![One human and 3 computer players were set up.](images/cap_t3_01.png){width=80%}

![In round 1, Alice bet $200 and split a pair of ten-value cards.](images/cap_t3_02.png){width=80%}

![The bots played their hands. The dealer stood on 20.](images/cap_t3_03.png){width=80%}

![One of Alice's split hands pushed. The other lost her $200 bet.](images/cap_t3_04.png){width=80%}

![In round 2, Alice's Blackjack pushed against the dealer's Blackjack.](images/cap_t3_05.png){width=80%}

![In round 3, Alice no longer had sufficient funds to double, so D was not an available action.](images/cap_t3_06.png){width=80%}

![Alice lost $200, leaving her with $100. Cleo's Blackjack was paid 3:2.](images/cap_t3_07.png){width=80%}

![In round 4, Alice bet her entire $100.](images/cap_t3_08.png){width=80%}

![The dealer busts. Alice's funds then returned to $200.](images/cap_t3_09.png){width=80%}
