#pragma once
#include <istream>
#include <string>
#include <vector>

namespace fl {

struct Date {
    int y = 0, m = 0, d = 0;
    // days since 1970-01-01
    long days() const;
    std::string str() const;
};

bool parse_date(const std::string& s, Date& out);
Date date_from_days(long days);

// one drill item: the clip showed `target`, the learner typed `answer`
struct Item {
    Date date;
    std::string learner;
    std::string deck;
    std::string target;
    std::string answer;
    int ms = 0;        // time to answer
    double lps = 0.0;  // letters per second of the signer in the clip
    int line = 0;      // line in the source file, for messages
};

struct LoadResult {
    std::vector<Item> items;
    std::vector<std::string> errors;
};

// keeps letters only, uppercased
std::string normalize_answer(const std::string& s);

LoadResult load_sessions(std::istream& in);

}  // namespace fl
