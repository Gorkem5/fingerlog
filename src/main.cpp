#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

#include "align.hpp"
#include "report.hpp"
#include "session.hpp"
#include "stats.hpp"
#include "trend.hpp"

using namespace fl;

static int usage() {
    std::cerr << "usage: fingerlog <command> <sessions.csv> [options]\n"
                 "commands:\n"
                 "  check        load the file and list rows that were rejected\n"
                 "  explain      show how each answer lines up with its target\n"
                 "  report       per-letter accuracy for the whole log\n"
                 "  confusions   most common letter swaps\n"
                 "  weekly       accuracy and speed per week\n"
                 "  speed        accuracy by signer speed (letters per second)\n"
                 "options:\n"
                 "  --learner NAME   --deck NAME   --since YYYY-MM-DD   --until YYYY-MM-DD\n"
                 "  --top N          (confusions, default 10)\n";
    return 2;
}

struct Options {
    Filter filter;
    int top = 10;
};

// TODO: no tests for this yet
static bool parse_options(int argc, char** argv, int start, Options& o) {
    for (int i = start; i < argc; i++) {
        std::string a = argv[i];
        if (i + 1 >= argc) {
            std::cerr << "option " << a << " needs a value\n";
            return false;
        }
        std::string v = argv[++i];
        if (a == "--learner") {
            o.filter.learner = v;
        } else if (a == "--deck") {
            o.filter.deck = v;
        } else if (a == "--since") {
            if (!parse_date(v, o.filter.since)) {
                std::cerr << "bad date for --since: " << v << "\n";
                return false;
            }
            o.filter.has_since = true;
        } else if (a == "--until") {
            if (!parse_date(v, o.filter.until)) {
                std::cerr << "bad date for --until: " << v << "\n";
                return false;
            }
            o.filter.has_until = true;
        } else if (a == "--top") {
            o.top = std::atoi(v.c_str());
            if (o.top <= 0) {
                std::cerr << "--top needs a positive number\n";
                return false;
            }
        } else {
            std::cerr << "unknown option " << a << "\n";
            return false;
        }
    }
    return true;
}

int main(int argc, char** argv) {
    if (argc < 3) return usage();
    std::string cmd = argv[1];
    std::ifstream in(argv[2]);
    if (!in) {
        std::cerr << "cannot open " << argv[2] << "\n";
        return 1;
    }
    Options opt;
    if (!parse_options(argc, argv, 3, opt)) return 2;
    LoadResult res = load_sessions(in);

    if (cmd == "check") {
        for (auto& e : res.errors) std::cout << argv[2] << ": " << e << "\n";
        std::cout << res.items.size() << " items ok, " << res.errors.size() << " rejected\n";
        return res.errors.empty() ? 0 : 1;
    }

    // everything below is allowed to run on a partly broken file, but say so
    if (!res.errors.empty())
        std::cerr << "warning: " << res.errors.size() << " rows skipped (run check to see them)\n";

    if (cmd == "explain") {
        for (auto& it : res.items) {
            if (!opt.filter.accepts(it)) continue;
            std::cout << it.date.str() << " " << it.learner << "  " << it.target << " -> "
                      << (it.answer.empty() ? "(nothing)" : it.answer) << "   "
                      << render_ops(align(it.target, it.answer)) << "\n";
        }
        return 0;
    }
    if (cmd == "report") {
        Stats st = aggregate(res.items, opt.filter);
        std::string title = opt.filter.learner.empty() ? "all learners" : opt.filter.learner;
        print_report(std::cout, st, title);
        return 0;
    }
    if (cmd == "weekly") {
        print_groups(std::cout, "week of", group_by_week(res.items, opt.filter));
        return 0;
    }
    if (cmd == "speed") {
        print_groups(std::cout, "speed", group_by_speed(res.items, opt.filter));
        return 0;
    }
    if (cmd == "confusions") {
        Stats st = aggregate(res.items, opt.filter);
        print_confusions(std::cout, st, opt.top);
        return 0;
    }
    return usage();
}
