#include <sstream>

#include "../src/export.hpp"
#include "check.hpp"

using namespace fl;

static Item mk(const char* target, const char* answer) {
    Item it;
    parse_date("2026-11-02", it.date);
    it.learner = "mira";
    it.deck = "common";
    it.target = target;
    it.answer = answer;
    it.ms = 3000;
    it.lps = 3.0;
    return it;
}

static bool has(const std::string& hay, const std::string& needle) {
    return hay.find(needle) != std::string::npos;
}

static void test_escape() {
    CHECK(json_escape("plain") == "plain");
    CHECK(json_escape("a\"b") == "a\\\"b");
    CHECK(json_escape("back\\slash") == "back\\\\slash");
    CHECK(json_escape("tab\there") == "tab\\there");
    CHECK(json_escape(std::string("x\x01y")) == "x\\u0001y");
    CHECK(csv_field("abc") == "abc");
    CHECK(csv_field("a,b") == "\"a,b\"");
    CHECK(csv_field("say \"hi\"") == "\"say \"\"hi\"\"\"");
}

static void test_format_names() {
    Format f;
    CHECK(parse_format("json", f) && f == Format::Json);
    CHECK(parse_format("csv", f) && f == Format::Csv);
    CHECK(parse_format("text", f) && f == Format::Text);
    CHECK(!parse_format("xml", f));
}

static void test_outputs() {
    std::vector<Item> items = {mk("MAN", "NAN"), mk("MAN", "MAN")};
    Stats st = aggregate(items, Filter{});

    std::ostringstream csv;
    write_report(csv, st, "mira", Format::Csv);
    CHECK(has(csv.str(), "letter,attempts,correct,missed,swapped,accuracy\n"));
    CHECK(has(csv.str(), "M,2,1,0,1,0.5000\n"));
    CHECK(!has(csv.str(), "Z,"));

    std::ostringstream js;
    write_report(js, st, "mi\"ra", Format::Json);
    CHECK(has(js.str(), "\"title\": \"mi\\\"ra\""));
    CHECK(has(js.str(), "\"items\": 2"));
    CHECK(has(js.str(), "{\"letter\":\"M\",\"attempts\":2"));
    CHECK(has(js.str(), "\"doubles\": {\"attempts\":0"));
    CHECK(!has(js.str(), "\"letter\":\"2\""));

    std::ostringstream cf;
    write_confusions(cf, st, 5, Format::Csv);
    CHECK(cf.str() == "target,typed,count\nM,N,1\n");

    std::ostringstream cj;
    write_confusions(cj, st, 5, Format::Json);
    CHECK(has(cj.str(), "{\"target\":\"M\",\"typed\":\"N\",\"count\":1}"));

    // empty stats must still produce valid-looking output
    Stats empty = aggregate({}, Filter{});
    std::ostringstream ej;
    write_report(ej, empty, "nobody", Format::Json);
    CHECK(has(ej.str(), "\"items\": 0"));
    CHECK(has(ej.str(), "\"letters\": [\n  ]"));
}

static void test_groups() {
    std::vector<Item> items = {mk("MAN", "NAN"), mk("MAN", "MAN")};
    Group g;
    g.label = "wk, 1";
    g.st = aggregate(items, Filter{});
    std::ostringstream csv;
    write_groups(csv, "week", {g}, Format::Csv);
    CHECK(has(csv.str(), "\"wk, 1\",2,"));
    std::ostringstream js;
    write_groups(js, "week", {g}, Format::Json);
    CHECK(has(js.str(), "\"double_accuracy\":null"));
}

int main() {
    test_escape();
    test_format_names();
    test_outputs();
    test_groups();
    TEST_MAIN_END();
}
