#pragma once
#include <ostream>
#include <string>
#include <vector>

#include "stats.hpp"

namespace fl {

struct Group {
    std::string label;
    Stats st;
};

// Monday of the week the date falls in
Date week_start(const Date& d);

// one group per week that has at least one item, oldest first
std::vector<Group> group_by_week(const std::vector<Item>& items, const Filter& f);

// buckets by signer speed (letters per second): <2.5, 2.5-3.4, 3.5-4.4, 4.5+
std::vector<Group> group_by_speed(const std::vector<Item>& items, const Filter& f);

void print_groups(std::ostream& os, const std::string& first_col, const std::vector<Group>& g);

}  // namespace fl
