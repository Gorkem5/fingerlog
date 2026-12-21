#include "session.hpp"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "csv.hpp"

namespace fl {

static bool leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

static int days_in_month(int y, int m) {
    static const int dm[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && leap(y)) return 29;
    return dm[m - 1];
}

// howard hinnant's days_from_civil
long Date::days() const {
    int yy = y - (m <= 2);
    long era = (yy >= 0 ? yy : yy - 399) / 400;
    long yoe = yy - era * 400;
    long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

Date date_from_days(long z) {
    z += 719468;
    long era = (z >= 0 ? z : z - 146096) / 146097;
    long doe = z - era * 146097;
    long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long y = yoe + era * 400;
    long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    long mp = (5 * doy + 2) / 153;
    Date out;
    out.d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    out.m = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
    out.y = static_cast<int>(y + (out.m <= 2));
    return out;
}

std::string Date::str() const {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%04d-%02d-%02d", y, m, d);
    return buf;
}

bool parse_date(const std::string& s, Date& out) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (size_t i = 0; i < s.size(); i++) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    }
    Date d;
    d.y = std::atoi(s.substr(0, 4).c_str());
    d.m = std::atoi(s.substr(5, 2).c_str());
    d.d = std::atoi(s.substr(8, 2).c_str());
    if (d.m < 1 || d.m > 12) return false;
    if (d.d < 1 || d.d > days_in_month(d.y, d.m)) return false;
    out = d;
    return true;
}

static bool all_letters(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s)
        if (!std::isalpha(static_cast<unsigned char>(c))) return false;
    return true;
}

static std::string upper(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

// "h-e-l-l-o", "Hello " and "h e l l o" all become HELLO
std::string normalize_answer(const std::string& s) {
    std::string out;
    for (char c : s)
        if (std::isalpha(static_cast<unsigned char>(c)))
            out += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return out;
}

LoadResult load_sessions(std::istream& in) {
    LoadResult res;
    std::string line;
    int lineno = 0;
    while (std::getline(in, line)) {
        lineno++;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trim(line).empty() || line[0] == '#') continue;

        std::vector<std::string> f;
        auto err = [&](const std::string& msg) {
            res.errors.push_back("line " + std::to_string(lineno) + ": " + msg);
        };
        if (!split_csv_line(line, f)) {
            err("unterminated quote");
            continue;
        }
        // header row
        if (f[0] == "date") continue;
        if (f.size() != 7) {
            err("expected 7 fields, got " + std::to_string(f.size()));
            continue;
        }

        Item it;
        it.line = lineno;
        if (!parse_date(f[0], it.date)) {
            err("bad date '" + f[0] + "'");
            continue;
        }
        it.learner = f[1];
        it.deck = f[2];
        if (it.learner.empty()) {
            err("empty learner");
            continue;
        }
        if (!all_letters(f[3])) {
            err("target must be letters only: '" + f[3] + "'");
            continue;
        }
        it.target = upper(f[3]);
        it.answer = normalize_answer(f[4]);
        char* end = nullptr;
        long ms = std::strtol(f[5].c_str(), &end, 10);
        if (f[5].empty() || *end != '\0' || ms < 0) {
            err("bad ms '" + f[5] + "'");
            continue;
        }
        // ms == 0 is kept on purpose (probably a glitch, but it is still an answer)
        it.ms = static_cast<int>(ms);
        it.lps = std::strtod(f[6].c_str(), &end);
        if (f[6].empty() || *end != '\0' || !std::isfinite(it.lps) || it.lps <= 0) {
            err("bad lps '" + f[6] + "'");
            continue;
        }
        res.items.push_back(it);
    }
    return res;
}

}  // namespace fl
