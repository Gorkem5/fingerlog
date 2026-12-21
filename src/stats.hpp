#pragma once
#include <array>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "session.hpp"

namespace fl {

struct LetterStat {
    int attempts = 0;
    int correct = 0;
    int missed = 0;
    int subbed = 0;
    double accuracy() const { return attempts ? double(correct) / attempts : 0.0; }
};

struct Filter {
    std::string learner;  // empty = everybody
    std::string deck;     // empty = every deck
    bool has_since = false;
    Date since;
    bool has_until = false;
    Date until;

    bool accepts(const Item& it) const;
};

struct Stats {
    std::array<LetterStat, 26> letters;
    // (target letter, typed letter) -> times
    std::map<std::pair<char, char>, int> confusions;
    LetterStat doubles;  // the 2nd letter in LL, NN, ...
    int items = 0;
    int perfect_items = 0;
    int empty_answers = 0;
    int extras = 0;
    long total_ms = 0;       // only items that got an answer
    long total_letters = 0;  // target letters of those same items
    Date first, last;

    LetterStat total() const;
    double ms_per_letter() const { return total_letters ? double(total_ms) / total_letters : 0.0; }
};

Stats aggregate(const std::vector<Item>& items, const Filter& f);

}  // namespace fl
