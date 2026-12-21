#include "export.hpp"

#include <algorithm>
#include <cstdio>

#include "report.hpp"

namespace fl {

bool parse_format(const std::string& s, Format& out) {
    if (s == "text") out = Format::Text;
    else if (s == "json") out = Format::Json;
    else if (s == "csv") out = Format::Csv;
    else return false;
    return true;
}

std::string json_escape(const std::string& s) {
    std::string out;
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof buf, "\\u%04x", c);
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
        }
    }
    return out;
}

std::string csv_field(const std::string& s) {
    if (s.find_first_of(",\"\n\r") == std::string::npos) return s;
    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += '"';
        out += c;
    }
    out += '"';
    return out;
}

static std::string num(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.4f", v);
    return buf;
}

static void letter_json(std::ostream& os, char letter, const LetterStat& ls) {
    os << "{\"letter\":\"" << letter << "\",\"attempts\":" << ls.attempts
       << ",\"correct\":" << ls.correct << ",\"missed\":" << ls.missed
       << ",\"swapped\":" << ls.subbed << ",\"accuracy\":" << num(ls.accuracy()) << "}";
}

void write_report(std::ostream& os, const Stats& st, const std::string& title, Format fmt) {
    if (fmt == Format::Text) {
        print_report(os, st, title);
        return;
    }
    if (fmt == Format::Csv) {
        os << "letter,attempts,correct,missed,swapped,accuracy\n";
        for (int i = 0; i < 26; i++) {
            const LetterStat& ls = st.letters[i];
            if (!ls.attempts) continue;
            os << char('A' + i) << "," << ls.attempts << "," << ls.correct << "," << ls.missed
               << "," << ls.subbed << "," << num(ls.accuracy()) << "\n";
        }
        return;
    }
    LetterStat t = st.total();
    os << "{\n  \"title\": \"" << json_escape(title) << "\",\n";
    os << "  \"items\": " << st.items << ",\n";
    if (st.items) {
        os << "  \"first\": \"" << st.first.str() << "\",\n  \"last\": \"" << st.last.str()
           << "\",\n";
    }
    os << "  \"perfect_items\": " << st.perfect_items << ",\n";
    os << "  \"blank_answers\": " << st.empty_answers << ",\n";
    os << "  \"extra_letters\": " << st.extras << ",\n";
    os << "  \"ms_per_letter\": " << num(st.ms_per_letter()) << ",\n";
    os << "  \"letter_accuracy\": " << num(t.accuracy()) << ",\n";
    os << "  \"doubles\": ";
    letter_json(os, '2', st.doubles);
    os << ",\n  \"letters\": [";
    bool first = true;
    for (int i = 0; i < 26; i++) {
        if (!st.letters[i].attempts) continue;
        os << (first ? "\n    " : ",\n    ");
        first = false;
        letter_json(os, static_cast<char>('A' + i), st.letters[i]);
    }
    os << "\n  ]\n}\n";
}

void write_groups(std::ostream& os, const std::string& first_col, const std::vector<Group>& g,
                  Format fmt) {
    if (fmt == Format::Text) {
        print_groups(os, first_col, g);
        return;
    }
    if (fmt == Format::Csv) {
        os << "group,items,letter_accuracy,perfect_items,ms_per_letter,double_accuracy\n";
        for (auto& x : g) {
            os << csv_field(x.label) << "," << x.st.items << "," << num(x.st.total().accuracy())
               << "," << x.st.perfect_items << "," << num(x.st.ms_per_letter()) << ","
               << (x.st.doubles.attempts ? num(x.st.doubles.accuracy()) : "") << "\n";
        }
        return;
    }
    os << "[";
    for (size_t i = 0; i < g.size(); i++) {
        const Stats& st = g[i].st;
        os << (i ? ",\n  " : "\n  ");
        os << "{\"group\":\"" << json_escape(g[i].label) << "\",\"items\":" << st.items
           << ",\"letter_accuracy\":" << num(st.total().accuracy())
           << ",\"perfect_items\":" << st.perfect_items
           << ",\"ms_per_letter\":" << num(st.ms_per_letter()) << ",\"double_accuracy\":"
           << (st.doubles.attempts ? num(st.doubles.accuracy()) : "null") << "}";
    }
    os << "\n]\n";
}

void write_confusions(std::ostream& os, const Stats& st, int top, Format fmt) {
    if (fmt == Format::Text) {
        print_confusions(os, st, top);
        return;
    }
    std::vector<std::pair<std::pair<char, char>, int>> v(st.confusions.begin(),
                                                         st.confusions.end());
    std::sort(v.begin(), v.end(), [](auto& a, auto& b) {
        if (a.second != b.second) return a.second > b.second;
        return a.first < b.first;
    });
    if (static_cast<int>(v.size()) > top) v.resize(top);
    if (fmt == Format::Csv) {
        os << "target,typed,count\n";
        for (auto& e : v) os << e.first.first << "," << e.first.second << "," << e.second << "\n";
        return;
    }
    os << "[";
    for (size_t i = 0; i < v.size(); i++) {
        os << (i ? ",\n  " : "\n  ") << "{\"target\":\"" << v[i].first.first << "\",\"typed\":\""
           << v[i].first.second << "\",\"count\":" << v[i].second << "}";
    }
    os << "\n]\n";
}

}  // namespace fl
