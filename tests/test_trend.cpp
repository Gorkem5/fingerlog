#include <sstream>

#include "../src/trend.hpp"
#include "check.hpp"

using namespace fl;

static Item mk(const char* date, const char* target, const char* answer, double lps = 3.0) {
    Item it;
    parse_date(date, it.date);
    it.learner = "mira";
    it.deck = "common";
    it.target = target;
    it.answer = answer;
    it.ms = 3000;
    it.lps = lps;
    return it;
}

static void test_week_start() {
    Date d, m;
    // 2026-12-21 is a monday
    parse_date("2026-12-21", d);
    CHECK(week_start(d).str() == "2026-12-21");
    parse_date("2026-12-27", d);
    CHECK(week_start(d).str() == "2026-12-21");
    parse_date("2026-12-28", d);
    CHECK(week_start(d).str() == "2026-12-28");
    // across a year boundary
    parse_date("2027-01-01", d);
    CHECK(week_start(d).str() == "2026-12-28");
    parse_date("1970-01-01", d);
    CHECK(week_start(d).str() == "1969-12-29");
    // round trip
    parse_date("2024-02-29", d);
    CHECK(date_from_days(d.days()).str() == "2024-02-29");
    // before 1970 (negative day counts)
    parse_date("1965-07-14", d);  // a wednesday
    CHECK(d.days() < 0);
    CHECK(week_start(d).str() == "1965-07-12");
    CHECK(date_from_days(d.days()).str() == "1965-07-14");
}

static void test_weeks() {
    std::vector<Item> items = {
        mk("2026-11-02", "CAT", "CAT"),
        mk("2026-11-08", "CAT", "CAR"),
        mk("2026-11-16", "DOG", "DOG"),
    };
    auto g = group_by_week(items, Filter{});
    CHECK(g.size() == 2);
    CHECK(g[0].label == "2026-11-02");
    CHECK(g[0].st.items == 2);
    CHECK(g[1].label == "2026-11-16");
    CHECK(g[1].st.perfect_items == 1);
}

static void test_speed() {
    std::vector<Item> items = {
        mk("2026-11-02", "CAT", "CAT", 2.0),
        mk("2026-11-02", "CAT", "CAT", 2.5),
        mk("2026-11-02", "CAT", "CAR", 3.4),
        mk("2026-11-02", "CAT", "CAR", 4.0),
        mk("2026-11-02", "CAT", "CAR", 5.0),
    };
    auto g = group_by_speed(items, Filter{});
    CHECK(g.size() == 4);
    CHECK(g[0].label == "< 2.5 lps");
    CHECK(g[0].st.items == 1);
    CHECK(g[1].st.items == 2);  // 2.5 and 3.4
    CHECK(g[2].st.items == 1);
    CHECK(g[3].st.items == 1);

    std::ostringstream os;
    print_groups(os, "speed", g);
    CHECK(os.str().find("items") != std::string::npos);
}

int main() {
    test_week_start();
    test_weeks();
    test_speed();
    TEST_MAIN_END();
}
