# R0586 - Gate 1 specification, section D: the goldens' plan (expected UNCHANGED: a check, never a regeneration)

2026-12-12. Sonnet 5.5. Status: PROPOSED for ratification with the specs. His rule, as received: **if a golden changes the work stops and he is asked** ("b: parte con la deroga 6.4"; "a: niente piu' errore").

## 1. The prediction and its grade
*Workbench 1.3* (exposure 0: `docs/gate0/evidence/pf_exposure.tsv`), *Capricorn One* (12,000 fields; [B] 56 hits, [C] 2,458) and *State of the Art* (12,800; [B] 817, [C] 1,226) are predicted F-line identical to `golden/*/manifest.txt`. The static basis (Gate 1, `specs/order_table.md` section 5): *State of the Art*'s writer at `$50A9A` is `MOVE.L D2,($50AA2).L` (row W15, np after: no word is held); *Capricorn One*'s writer at `$7DE` is `ADD.B D0,($7E6).L` (row W01, np BEFORE: `[B]` is held) but the instruction at `$7E4` is `BRA.B` taken, which refills both words: the held word is never executed; the `[C]` hits are read after the write. **This is a prediction from the logged hits (40 per title, capped) and the two emulators' orders; it is not a measurement.** The 35-title set's other decoded writers (Altered Beast, Double Dragon, Last Ninja 3, Pang, Shinobi, Xenon) are likewise followed by a flow change or are np-after forms.

## 2. The check (Gate 3's FIRST measurement, before anything else is run)
`tests/host/goldens_r0586_check.sh <build-dir> <work-dir>` (R0585's `goldens_r0585_check.sh`, re-titled):
1. The corrected Reference (`refexport`) exports each of the three titles with its own `--title`, `--stages golden/<t>/stages.txt` and length, `--commit scratch`: its `F` lines equal `golden/<t>/manifest.txt` line by line, and its `END` line is equal.
2. The machine (`refexport_new`, serial) and with the cores schedule: equal as well.
3. The corrected machine and the unmodified machine of the base the release builds on (`git archive 9ebca7a5`, built in a scratch tree): the F-line streams equal, **for ALL 35 titles of R0585's regression set plus King's Quest I and RoboCop 3, not the three goldens only** (Gate 2, change 10: the Oracle at epsilon = 0 compares two trees that carry the same rule and cannot see a shared behaviour change; goldens exist for three titles). The F lines do not carry the three new hashed members, so this comparison is against the base directly. Any title other than KQ1 and RoboCop 3 whose F lines change STOPS the Gate and he is asked (his own rule for the goldens, "se cambiano mi fermo e ti chiedo", applied to all 37; no title but KQ1 and RoboCop 3 is expected to change), decomposed as section 3 says.
Nothing is written to `golden/`. The ROM and ADFs are read in place.

## 3. If a line differs
Gate 3 STOPS (a finding, not a task). The difference is decomposed (the first differing F line, which field, which instruction wrote which held word: the probe `AM_PFPROBE` of Gate 0 is the instrument), reported to the orchestrator for his decision (regenerate by R0565's decomposition method, change the rule's row, or drop the row). No `golden/` file is modified without his word, and the stop is not resolved by the implementer.

## 4. What is recorded
At Gate 3: the three comparisons' output (line counts, END lines) in `docs/gate3_record.md`; a counter (scratch, never committed) of the times a HELD word differed from the fresh peek at consume, for ALL 37 titles of item 3, with the first field of each; **and a DMA counter: the times a word held in `Q` was written by DMA between its read into `Q` and its consume** (the class Gate 0's probe excluded, `docs/gate0/t3_titles.txt` section 2; both directions of R-PQ-DMA); `sha256sum golden/*/manifest.txt` before and after, equal.
