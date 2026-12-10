# R0585 - Gate 1 specification, section D: the goldens' plan (expected UNCHANGED: a check, not a regeneration)

2026-12-10. Sonnet 5.5. Status: PROPOSED for ratification with the specs.

R0565 regenerated every golden; R0580, R0583 and R0584 held them. R0585 is the second kind. The rule does not touch the acceptance set's output by Gate 0's measurement (`docs/gate0/t3_regression.txt` sections 0 and 3): *Workbench 1.3* (6,000 fields), *Capricorn One* (12,000) and *State of the Art* (12,800): the Reference with the rule, the machine with the rule and the unmodified machine are F-line identical to `golden/*/manifest.txt` (0 lines differ in all three), and the rule fired 0 times in each. Only *State of the Art* takes a SKIP at all (31,351 taken SKIPs, all over an ALLOWED MOVE, `t3` section 4), and none over a refused MOVE.

## 1. Why the three cannot move (the premise, checked at Gate 3)

The rule changes the PC only where a taken SKIP precedes a MOVE that `cop_move_allowed` refuses. Gate 3 PROVES the premise on the three titles by counting, in a scratch build with a counter (not committed), the taken SKIPs over a refused MOVE: expected 0 on all three. If it is not 0 the first field is reported and the Gate stops. *Workbench 1.3* and *Capricorn One* take no SKIP at all (the counting build of `t3` section 4 registers 4 titles with a taken SKIP, neither of them among them).

## 2. The check

`tests/host/goldens_r0585_check.sh <build-dir> <work-dir>` (R0584's `goldens_r0584_check.sh`, re-titled):
1. The corrected Reference (`refexport`) exports each of the three titles with its own `--title`, `--stages golden/<t>/stages.txt` and length, `--commit scratch`: its `F` lines equal `golden/<t>/manifest.txt` line by line, and its `END` line is equal.
2. The machine (`refexport_new`, serial) and the machine with the cores schedule: equal as well.
3. The corrected machine and the unmodified machine of the base the release builds on (`git archive <BASE>`, built in a scratch tree; BASE = R0584's tip): the three F-line streams equal.
Nothing is written to `golden/`. The ROM and the ADFs are read in place.

## 3. If a line differs

Gate 3 STOPS (a finding, not a task): the difference is decomposed (which field, the first differing F line), reported, and the choice (regenerate by R0565's decomposition method, or fix the rule) is his. No `golden/` file is modified without his word.

## 4. What is recorded

At Gate 3: the three comparisons' output (line counts, END lines) in `docs/gate3_record.md`; the counter of section 1 with its zeros; `sha256sum golden/*/manifest.txt` before and after, equal.
