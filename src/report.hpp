#pragma once
#include <ostream>

#include "stats.hpp"

namespace fl {

// overall numbers + per-letter table (worst letters first)
void print_report(std::ostream& os, const Stats& st, const std::string& title);

// most common target -> typed substitutions
void print_confusions(std::ostream& os, const Stats& st, int top);

}  // namespace fl
