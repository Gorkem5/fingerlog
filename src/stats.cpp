#include "stats.hpp"

#include "align.hpp"

namespace fl {

bool Filter::accepts(const Item& it) const {
    if (!learner.empty() && it.learner != learner) return false;
    if (!deck.empty() && it.deck != deck) return false;
    if (has_since && it.date.days() < since.days()) return false;
    if (has_until && it.date.days() > until.days()) return false;
    return true;
}

LetterStat Stats::total() const {
    LetterStat t;
    for (auto& l : letters) {
        t.attempts += l.attempts;
        t.correct += l.correct;
        t.missed += l.missed;
        t.subbed += l.subbed;
    }
    return t;
}

Stats aggregate(const std::vector<Item>& items, const Filter& f) {
    Stats st;
    for (auto& it : items) {
        if (!f.accepts(it)) continue;

        if (st.items == 0 || it.date.days() < st.first.days()) st.first = it.date;
        if (st.items == 0 || it.date.days() > st.last.days()) st.last = it.date;
        st.items++;
        if (it.answer.empty()) {
            st.empty_answers++;  // timeout, the ms value says nothing about speed
        } else {
            st.total_ms += it.ms;
            st.total_letters += static_cast<long>(it.target.size());
        }

        auto ops = align(it.target, it.answer);
        bool perfect = true;
        size_t ti = 0;  // index into the target
        for (auto& o : ops) {
            if (o.op == Op::Extra) {
                st.extras++;
                perfect = false;
                continue;
            }
            bool dbl = ti > 0 && it.target[ti] == it.target[ti - 1];
            ti++;
            int idx = o.t - 'A';
            LetterStat& ls = st.letters[idx];
            ls.attempts++;
            if (dbl) st.doubles.attempts++;
            if (o.op == Op::Match) {
                ls.correct++;
                if (dbl) st.doubles.correct++;
                continue;
            }
            perfect = false;
            if (o.op == Op::Sub) {
                ls.subbed++;
                st.confusions[{o.t, o.a}]++;
                if (dbl) st.doubles.subbed++;
            } else {
                ls.missed++;
                if (dbl) st.doubles.missed++;
            }
        }
        if (perfect) st.perfect_items++;
    }
    return st;
}

}  // namespace fl
