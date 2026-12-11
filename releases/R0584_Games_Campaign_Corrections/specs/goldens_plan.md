# R0584 - Gate 1 specification, section D: the goldens' plan (expected UNCHANGED: a check, not a regeneration)

2026-12-10. Sonnet 5.5. Status: PROPOSED for ratification with the specs.

R0565 regenerated every golden (its rule G changed every title's output); R0580 and R0583 held them. R0584 is the second kind. The three corrections do not touch the acceptance set's output by Gate 0's measurement (`docs/gate0/t3_regression_cost.txt` section 2): *Workbench 1.3* (6,000 fields), *Capricorn One* (12,000) and *State of the Art* (12,800), the machine with the fixes compiled in is F-line identical to the unmodified machine (`main` 9d7aecb5) AND to `golden/*/manifest.txt` (0 lines differ in all three; no Copper hit), and none of the three scripts uses port 1 or the select-with-motor write pair of A or a CIA alias of B. The plan states the CHECK; it does not state a regeneration.

## 1. Why each correction cannot move them (the premises, each checked at Gate 3)

- **A.** The latch changes only where MTR\* was LOW in the previous pin state and is HIGH in the new one, in a write that lowers SEL0\*. Kickstart's drive code and the three titles' loaders use the standard sequences ($7F/$77 and $FF/$F7: low in both, high in both) and the existing "high before, low after" case. Gate 3 PROVES the premise on the three titles by counting, in a scratch build with a counter (not committed), the SEL0\* falling edges at which the old and the new rule disagree: expected 0 on all three. (If it is not 0 the counter's first field is reported and the Gate stops.)
- **B.** The fold fires only for an address with A23-A21 = 101 and (A13,A12) in {(1,0),(0,1)} that is not already in $BFD000-$BFEFFF. Kickstart and the three titles' own accesses to the CIAs go to the windows. Gate 3 PROVES it by counting, in a scratch build with a counter, the cycles on which `cia_fold(masked) != masked`: expected 0 on all three (and non-zero on Overlander, as the control).
- **C.** With the macro undefined (the default Reference and both default exporters) the six blocks keep their `#else` text and the header's new constants and members are absent: the preprocessed files are those of R0580's (`check_r0584_off_identity.sh`). The three titles' scripts post no player-2 events.

## 2. The check

`tests/host/goldens_r0584_check.sh <build-dir> <work-dir>` (R0565's `goldens_r0565.sh` without its variants and without `--write`):
1. The corrected Reference (`refexport`, DEFAULT build, macro off) exports each of the three titles with its own `--title`, `--stages golden/<t>/stages.txt` and length, `--commit scratch`; its `F` lines equal `golden/<t>/manifest.txt` line by line, and its `END` line is equal.
2. The same with the PAD2 exporters (`refexport_pad2`, `refexport_new_pad2`): equal as well (the macro on, no player-2 events in the three scripts: nothing may change). This is the check that the bench build is the same instrument.
3. The machine (`refexport_new`, serial) and the machine with the cores schedule: equal as well.
4. The corrected machine and the unmodified machine of the base commit (`git archive <BASE>`, built in a scratch tree): the three F-line streams equal (the A and B counters of section 1 are the explanation, not a substitute).
Nothing is written to `golden/`. The ROM and the ADFs are read in place.

## 3. If a line differs

Gate 3 STOPS (it is a finding, not a task): the difference is decomposed (which correction, which field, the first differing F line), reported, and the choice (regenerate with R0565's decomposition method, or fix the rule) is his. No `golden/` file is modified without his word. The stage rule (`golden/*/stages.txt`) is untouched by this release.

## 4. What is recorded

At Gate 3: the four comparisons' output (line counts, END lines) in `docs/gate3_record.md`; the counters of section 1 with their zeros and the Overlander control; the goldens' `sha256` unchanged (`sha256sum golden/*/manifest.txt` before and after, equal).
