#pragma once
#include <ostream>

#include "stats.hpp"

namespace fl {

// overall numbers + per-letter table (worst letters first)
void print_report(std::ostream& os, const Stats& st, const std::string& title);

// ((target, typed), count)
using Confusion = std::pair<std::pair<char, char>, int>;

// most common first, ties by letter
std::vector<Confusion> sorted_confusions(const Stats& st);

// most common target -> typed substitutions
void print_confusions(std::ostream& os, const Stats& st, int top);

}  // namespace fl
