#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>

#include "align.hpp"
#include "export.hpp"
#include "report.hpp"
#include "session.hpp"
#include "stats.hpp"
#include "suggest.hpp"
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
                 "  suggest      fingerlog suggest <sessions.csv> <words.txt>: words to drill next\n"
                 "options:\n"
                 "  --learner NAME   --deck NAME   --since YYYY-MM-DD   --until YYYY-MM-DD\n"
                 "  --top N          (confusions and suggest, default 10)\n"
                 "  --format F       text (default), json or csv; for report, weekly, speed, confusions\n";
    return 2;
}

struct Options {
    Filter filter;
    int top = 10;
    Format fmt = Format::Text;
};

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
        } else if (a == "--format") {
            if (!parse_format(v, o.fmt)) {
                std::cerr << "--format must be text, json or csv\n";
                return false;
            }
        } else if (a == "--top") {
            char* end = nullptr;
            errno = 0;
            const long top = std::strtol(v.c_str(), &end, 10);
            if (end == v.c_str() || *end != '\0' || errno == ERANGE ||
                top <= 0 || top > std::numeric_limits<int>::max()) {
                std::cerr << "--top needs a positive number\n";
                return false;
            }
            o.top = static_cast<int>(top);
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
    // suggest takes the word list as a third positional argument
    int optstart = 3;
    if (cmd == "suggest") {
        if (argc < 4) return usage();
        optstart = 4;
    }
    if (!parse_options(argc, argv, optstart, opt)) return 2;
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
        write_report(std::cout, st, title, opt.fmt);
        return 0;
    }
    if (cmd == "weekly") {
        write_groups(std::cout, "week of", group_by_week(res.items, opt.filter), opt.fmt);
        return 0;
    }
    if (cmd == "speed") {
        write_groups(std::cout, "speed", group_by_speed(res.items, opt.filter), opt.fmt);
        return 0;
    }
    if (cmd == "confusions") {
        Stats st = aggregate(res.items, opt.filter);
        write_confusions(std::cout, st, opt.top, opt.fmt);
        return 0;
    }
    if (cmd == "suggest") {
        std::ifstream wf(argv[3]);
        if (!wf) {
            std::cerr << "cannot open " << argv[3] << "\n";
            return 1;
        }
        std::vector<std::string> skipped;
        std::vector<std::string> words = load_words(wf, skipped);
        for (auto& s : skipped) std::cerr << "skipping word '" << s << "' (letters only)\n";
        Stats st = aggregate(res.items, opt.filter);
        if (st.items == 0) {
            std::cerr << "no items match, suggestions would be a guess\n";
            return 1;
        }
        for (auto& s : suggest(st, words, opt.top)) {
            std::string note = s.weak.empty() ? "" : "weak: " + s.weak;
            char row[96];
            std::snprintf(row, sizeof row, "  %-12s %5.2f   %s\n", s.word.c_str(), s.score,
                          note.c_str());
            std::cout << row;
        }
        return 0;
    }
    return usage();
}
