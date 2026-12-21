#include <sstream>

#include "../src/csv.hpp"
#include "../src/session.hpp"
#include "check.hpp"

using namespace fl;

static void test_split() {
    std::vector<std::string> f;
    CHECK(split_csv_line("a,b,c", f));
    CHECK(f.size() == 3);
    CHECK(f[2] == "c");

    CHECK(split_csv_line("a,\"b,c\",d", f));
    CHECK(f.size() == 3);
    CHECK(f[1] == "b,c");

    CHECK(split_csv_line("x,\"say \"\"hi\"\"\",y", f));
    CHECK(f[1] == "say \"hi\"");

    CHECK(split_csv_line("a,,c", f));
    CHECK(f.size() == 3);
    CHECK(f[1].empty());

    CHECK(!split_csv_line("a,\"oops", f));
}

static void test_dates() {
    Date d;
    CHECK(parse_date("2026-03-02", d));
    CHECK(d.y == 2026 && d.m == 3 && d.d == 2);
    CHECK(!parse_date("2026-02-30", d));
    CHECK(parse_date("2024-02-29", d));
    CHECK(!parse_date("2025-02-29", d));
    CHECK(!parse_date("26-03-02", d));
    CHECK(!parse_date("2026/03/02", d));

    Date a, b;
    parse_date("1970-01-01", a);
    CHECK(a.days() == 0);
    parse_date("2026-12-21", a);
    parse_date("2026-12-28", b);
    CHECK(b.days() - a.days() == 7);
}

static void test_load() {
    std::istringstream in(
        "date,learner,deck,target,answer,ms,lps\n"
        "2026-11-02,mira,names,anna,anna,3100,2.5\n"
        "2026-11-02,mira,names,hello,helo,4200,3.0\n"
        "\n"
        "# a comment\n"
        "2026-11-03,mira,names,bob,,6000,2.5\n"
        "2026-13-03,mira,names,bob,bob,2000,2.5\n"
        "2026-11-03,mira,names,b0b,bob,2000,2.5\n"
        "2026-11-03,mira,names,bob,bob,abc,2.5\n"
        "2026-11-03,mira,names,bob,bob\n");
    LoadResult r = load_sessions(in);
    CHECK(r.items.size() == 3);
    CHECK(r.errors.size() == 4);
    CHECK(r.items[0].target == "ANNA");
    CHECK(r.items[2].answer.empty());
    CHECK(r.items[1].line == 3);
    CHECK(r.errors[0].find("line 7") == 0);
}

static void test_odd_files() {
    // crlf line endings, comment before the header, nan speed
    std::istringstream in(
        "# exported from the app\r\n"
        "date,learner,deck,target,answer,ms,lps\r\n"
        "2026-11-02,mira,names,anna,anna,3100,2.5\r\n"
        "2026-11-02,mira,names,anna,anna,3100,nan\r\n");
    LoadResult r = load_sessions(in);
    CHECK(r.items.size() == 1);
    CHECK(r.errors.size() == 1);
    CHECK(r.items[0].answer == "anna");
}

int main() {
    test_split();
    test_dates();
    test_load();
    test_odd_files();
    TEST_MAIN_END();
}
