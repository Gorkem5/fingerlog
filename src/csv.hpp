#pragma once
#include <string>
#include <vector>

namespace fl {

// Splits one CSV line into fields. Understands "quoted, fields" and "" as an
// escaped quote. Returns false if a quote is left open.
bool split_csv_line(const std::string& line, std::vector<std::string>& out);

std::string trim(const std::string& s);

}  // namespace fl
