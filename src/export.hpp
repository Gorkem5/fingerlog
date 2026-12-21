#pragma once
#include <ostream>
#include <string>
#include <vector>

#include "stats.hpp"
#include "trend.hpp"

namespace fl {

enum class Format { Text, Json, Csv };

bool parse_format(const std::string& s, Format& out);

std::string json_escape(const std::string& s);
// quotes the field only if it needs it
std::string csv_field(const std::string& s);

// per-letter table (+ summary in json)
void write_report(std::ostream& os, const Stats& st, const std::string& title, Format fmt);
void write_groups(std::ostream& os, const std::string& first_col, const std::vector<Group>& g,
                  Format fmt);
void write_confusions(std::ostream& os, const Stats& st, int top, Format fmt);

}  // namespace fl
