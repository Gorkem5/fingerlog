#include "trend.hpp"

#include <cstdio>
#include <map>

namespace fl {

Date week_start(const Date& d) {
    long days = d.days();
    // 1970-01-01 was a thursday, so (days + 3) % 7 == 0 on mondays
    long dow = ((days + 3) % 7 + 7) % 7;
    return date_from_days(days - dow);
}

std::vector<Group> group_by_week(const std::vector<Item>& items, const Filter& f) {
    std::map<long, std::vector<Item>> buckets;
    for (auto& it : items) {
        if (!f.accepts(it)) continue;
        buckets[week_start(it.date).days()].push_back(it);
    }
    std::vector<Group> out;
    for (auto& kv : buckets) {
        Group g;
        g.label = date_from_days(kv.first).str();
        g.st = aggregate(kv.second, Filter{});
        out.push_back(g);
    }
    return out;
}

std::vector<Group> group_by_speed(const std::vector<Item>& items, const Filter& f) {
    static const char* labels[] = {"< 2.5 lps", "2.5 - 3.4", "3.5 - 4.4", "4.5 +"};
    std::vector<Item> buckets[4];
    for (auto& it : items) {
        if (!f.accepts(it)) continue;
        int b = it.lps < 2.5 ? 0 : it.lps < 3.5 ? 1 : it.lps < 4.5 ? 2 : 3;
        buckets[b].push_back(it);
    }
    std::vector<Group> out;
    for (int i = 0; i < 4; i++) {
        if (buckets[i].empty()) continue;
        Group g;
        g.label = labels[i];
        g.st = aggregate(buckets[i], Filter{});
        out.push_back(g);
    }
    return out;
}

void print_groups(std::ostream& os, const std::string& first_col, const std::vector<Group>& g) {
    if (g.empty()) {
        os << "no items match\n";
        return;
    }
    char row[160];
    std::snprintf(row, sizeof row, "%-12s %6s %8s %8s %8s %8s\n", first_col.c_str(), "items",
                  "letters", "perfect", "ms/ltr", "doubles");
    os << row;
    for (auto& x : g) {
        const Stats& st = x.st;
        LetterStat t = st.total();
        char dbl[16] = "-";
        if (st.doubles.attempts)
            std::snprintf(dbl, sizeof dbl, "%.1f%%", st.doubles.accuracy() * 100.0);
        std::snprintf(row, sizeof row, "%-12s %6d %7.1f%% %7.1f%% %8.0f %8s\n", x.label.c_str(),
                      st.items, t.accuracy() * 100.0, 100.0 * st.perfect_items / st.items,
                      st.ms_per_letter(), dbl);
        os << row;
    }
}

}  // namespace fl
