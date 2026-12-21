# fingerlog

Command line tool that digests the logs from fingerspelling receptive practice
(a clip of someone spelling a word, you type what you saw) and tells you which
letters you keep losing, what you confuse them with, whether you are getting
better week over week, and which words from your word list to drill next.

It only reads CSV and prints text, JSON or CSV. No network, no dependencies
besides a C++17 compiler and CMake.

## Build

```
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

The binary ends up at `build/fingerlog`.

## Log format

One row per clip, with a header row:

```
date,learner,deck,target,answer,ms,lps
2026-09-09,mira,names,hannah,hanna,3980,2.5
```

| column  | meaning |
|---------|---------|
| date    | `YYYY-MM-DD` |
| learner | who was practising |
| deck    | free text, e.g. names / places / common |
| target  | the word that was signed (letters only) |
| answer  | what was typed. Blank = timed out. Case, spaces and hyphens are ignored (`h-a-n-n-a` is fine) |
| ms      | time to answer in milliseconds |
| lps     | how fast the signer in the clip was, in letters per second |

Blank lines and lines starting with `#` are skipped. Bad rows are skipped too;
`fingerlog check` lists them with line numbers. `data/sample_sessions.csv` is an
invented log for two learners (about 570 rows) to play with.

## Commands

```
fingerlog check       <log.csv>              list rejected rows
fingerlog explain     <log.csv>              show how each answer was aligned to its target
fingerlog report      <log.csv>              per-letter accuracy, worst first
fingerlog confusions  <log.csv>              most common letter swaps
fingerlog weekly      <log.csv>              accuracy / speed per week (weeks start on Monday)
fingerlog speed       <log.csv>              accuracy by signer speed bucket
fingerlog suggest     <log.csv> <words.txt>  words to practise next
```

Options (where they make sense): `--learner NAME`, `--deck NAME`,
`--since YYYY-MM-DD`, `--until YYYY-MM-DD`, `--top N`,
`--format text|json|csv` (report, weekly, speed, confusions).
`--top N` requires a positive integer that fits in an `int`; malformed or
out-of-range values produce an error and exit status 2.

## Example

```
$ build/fingerlog report data/sample_sessions.csv --learner mira
mira
  310 items, 2026-09-09 .. 2026-12-19
  letters: 1780 tried,  86.2% right, 131 swapped, 115 missed, 13 extra
  perfect words: 134/310 (43.2%)
  701 ms per letter, 5 blank answers
  double letters: 76/150 (50.7%)

  letter  tries  right     acc  missed  most common mistake
    Z        16     11   68.8%       1  D x4
    M        74     55   74.3%      10  S x4
    J        12      9   75.0%       1  I x2
    ...

$ build/fingerlog suggest data/sample_sessions.csv data/words.txt --learner mira --top 3
  PUZZLE        0.72   weak: UZ
  SUMMER        0.72   weak: MSU
  GRAMMAR       0.70   weak: M
```

## How it works

Each answer is aligned to its target with edit distance, so a dropped letter
doesn't turn the rest of the word into errors. Every target letter ends up as
right, swapped for another letter, or missed; letters you typed that were not
in the word count as extras. When a double letter loses one of its copies, the
second one is the one reported as missed, and double letters are tracked on
their own because they are a separate skill in fingerspelling.

`suggest` scores each word by the smoothed weakness of its letters (a letter
you have only seen twice doesn't count as terrible) and adds a bonus for words
with double letters if those are your weak spot.

## Known limitations

- A-Z only. No accents, no numbers, no fingerspelled abbreviations.
- Letters are treated as independent; there is no notion yet of look-alike
  handshape groups (see issue #9).
- `ms` is for the whole word, so ms per letter is only an average. Blank answers
  are left out of it.
- Weeks with just a few items look like a trend in `weekly` but are noise.
- The sample data is generated, not from real learners.

MIT licensed.
