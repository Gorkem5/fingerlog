#include "report.hpp"

#include <algorithm>
#include <cstdio>

namespace fl {

static std::string pct(double v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%5.1f%%", v * 100.0);
    return buf;
}

static std::string pct_tight(double v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%.1f%%", v * 100.0);
    return buf;
}

// letters with fewer tries than this get a * in the table
static const int kFewTries = 10;

// most frequent wrong letter for a target letter, "" if there is none
static std::string top_mistake(const Stats& st, char letter) {
    char best = 0;
    int n = 0;
    for (auto& kv : st.confusions) {
        if (kv.first.first != letter) continue;
        if (kv.second > n) {
            n = kv.second;
            best = kv.first.second;
        }
    }
    if (!n) return "";
    return std::string(1, best) + " x" + std::to_string(n);
}

void print_report(std::ostream& os, const Stats& st, const std::string& title) {
    os << title << "\n";
    if (st.items == 0) {
        os << "  no items match\n";
        return;
    }
    LetterStat t = st.total();
    os << "  " << st.items << " items, " << st.first.str() << " .. " << st.last.str() << "\n";
    os << "  letters: " << t.attempts << " tried, " << pct(t.accuracy()) << " right, "
       << t.subbed << " swapped, " << t.missed << " missed, " << st.extras << " extra\n";
    os << "  perfect words: " << st.perfect_items << "/" << st.items << " ("
       << pct_tight(double(st.perfect_items) / st.items) << ")\n";
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.0f ms per letter", st.ms_per_letter());
    os << "  " << buf << ", " << st.empty_answers << " blank answers\n";
    if (st.doubles.attempts)
        os << "  double letters: " << st.doubles.correct << "/" << st.doubles.attempts << " ("
           << pct_tight(st.doubles.accuracy()) << ")\n";

    // worst first, ignore letters we have hardly seen
    std::vector<int> order;
    for (int i = 0; i < 26; i++)
        if (st.letters[i].attempts > 0) order.push_back(i);
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        return st.letters[a].accuracy() < st.letters[b].accuracy();
    });

    os << "\n  letter  tries  right     acc  missed  most common mistake\n";
    for (int i : order) {
        const LetterStat& ls = st.letters[i];
        char row[128];
        std::snprintf(row, sizeof row, "    %c%c    %5d  %5d  %s  %6d  %s\n", 'A' + i,
                      ls.attempts < kFewTries ? '*' : ' ', ls.attempts, ls.correct,
                      pct(ls.accuracy()).c_str(), ls.missed,
                      top_mistake(st, static_cast<char>('A' + i)).c_str());
        os << row;
    }
    os << "\n  * fewer than " << kFewTries << " tries, don't read much into it\n";
}

std::vector<Confusion> sorted_confusions(const Stats& st) {
    std::vector<Confusion> v(st.confusions.begin(), st.confusions.end());
    std::sort(v.begin(), v.end(), [](const Confusion& a, const Confusion& b) {
        if (a.second != b.second) return a.second > b.second;
        return a.first < b.first;
    });
    return v;
}

void print_confusions(std::ostream& os, const Stats& st, int top) {
    std::vector<Confusion> v = sorted_confusions(st);
    if (v.empty()) {
        os << "no substitutions found\n";
        return;
    }
    int shown = 0;
    for (auto& e : v) {
        if (shown++ >= top) break;
        const LetterStat& ls = st.letters[e.first.first - 'A'];
        if (ls.attempts == 0) continue;  // can't happen, aggregate() counts the attempt first
        char row[96];
        std::snprintf(row, sizeof row, "  %c -> %c  %4d   (%s of all %c)\n", e.first.first,
                      e.first.second, e.second, pct(double(e.second) / ls.attempts).c_str(),
                      e.first.first);
        os << row;
    }
}

}  // namespace fl
