#include "../src/stats.hpp"
#include "check.hpp"

using namespace fl;

static Item mk(const char* date, const char* learner, const char* target, const char* answer,
               int ms = 3000) {
    Item it;
    parse_date(date, it.date);
    it.learner = learner;
    it.deck = "common";
    it.target = target;
    it.answer = answer;
    it.ms = ms;
    it.lps = 3.0;
    return it;
}

static void test_basic() {
    std::vector<Item> items = {
        mk("2026-10-01", "mira", "MAN", "MAN"),
        mk("2026-10-01", "mira", "MAN", "NAN"),
        mk("2026-10-02", "mira", "HELLO", "HELO"),
    };
    Stats st = aggregate(items, Filter{});
    CHECK(st.items == 3);
    CHECK(st.perfect_items == 1);
    LetterStat t = st.total();
    CHECK(t.attempts == 11);
    CHECK(t.correct == 9);
    CHECK(t.subbed == 1);
    CHECK(t.missed == 1);

    CHECK(st.letters['M' - 'A'].attempts == 2);
    CHECK(st.letters['M' - 'A'].correct == 1);
    CHECK((st.confusions[{'M', 'N'}]) == 1);

    // the missed one is the second L
    CHECK(st.doubles.attempts == 1);
    CHECK(st.doubles.missed == 1);
    CHECK(st.letters['L' - 'A'].missed == 1);
    CHECK(st.first.str() == "2026-10-01");
    CHECK(st.last.str() == "2026-10-02");
}

static void test_filter() {
    std::vector<Item> items = {
        mk("2026-10-01", "mira", "CAT", "CAT"),
        mk("2026-10-05", "tomas", "CAT", "CAT"),
        mk("2026-10-09", "mira", "DOG", "DOG"),
    };
    Filter f;
    f.learner = "mira";
    CHECK(aggregate(items, f).items == 2);
    f.has_since = true;
    parse_date("2026-10-02", f.since);
    CHECK(aggregate(items, f).items == 1);
    f.has_until = true;
    parse_date("2026-10-08", f.until);
    CHECK(aggregate(items, f).items == 0);
}

static void test_extras_and_blank() {
    std::vector<Item> items = {
        mk("2026-10-01", "mira", "CAT", "CATS"),
        mk("2026-10-01", "mira", "CAT", "", 8000),
    };
    Stats st = aggregate(items, Filter{});
    CHECK(st.extras == 1);
    CHECK(st.empty_answers == 1);
    CHECK(st.perfect_items == 0);
    CHECK(st.total().missed == 3);
    // the blank one was a timeout, it must not count towards speed
    CHECK_NEAR(st.ms_per_letter(), 3000.0 / 3);

    // nothing but timeouts: no speed at all, and no division by zero
    Stats only_blank = aggregate({mk("2026-10-01", "mira", "CAT", "", 8000)}, Filter{});
    CHECK_NEAR(only_blank.ms_per_letter(), 0.0);
}

int main() {
    test_basic();
    test_filter();
    test_extras_and_blank();
    TEST_MAIN_END();
}
