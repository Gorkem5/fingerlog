#include <fstream>
#include <iostream>
#include <string>

#include "session.hpp"

using namespace fl;

static int usage() {
    std::cerr << "usage: fingerlog <command> <sessions.csv> [options]\n"
                 "commands:\n"
                 "  check     load the file and list rows that were rejected\n";
    return 2;
}

int main(int argc, char** argv) {
    if (argc < 3) return usage();
    std::string cmd = argv[1];
    std::ifstream in(argv[2]);
    if (!in) {
        std::cerr << "cannot open " << argv[2] << "\n";
        return 1;
    }
    LoadResult res = load_sessions(in);

    if (cmd == "check") {
        for (auto& e : res.errors) std::cout << argv[2] << ": " << e << "\n";
        std::cout << res.items.size() << " items ok, " << res.errors.size() << " rejected\n";
        return res.errors.empty() ? 0 : 1;
    }
    return usage();
}
