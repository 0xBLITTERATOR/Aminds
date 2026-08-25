# R0388 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-25.

## V-1 — Full suite

`verify`: **25,454 PASS, zero FAIL.** MCL68: `ALL_DONE`.

## V-2 — CHK against the corpus

| | before | after |
|---|---|---|
| cycles | 298 / 2500 (11.92%) | **599 / 2500 (23.96%)** |
| ALL FIVE | 13 | **48** |
| registers / sr / pc / memory | 86.40 / 45.72 / 100.00 / 14.40 | unchanged, by design |

## V-3 — The residual is uniform, and that is the point

| bucket | cases |
|---|---|
| Address Error — CONVENTION, not comparable | 977 |
| agrees exactly | 599 |
| ours − corpus = **+2** | 924 |
| any other difference | **0** |

Every non-trapping case agrees. The +2 is the manual's figure standing
against the corpus's lower value, which appears in every one of the
eleven modes as the pair `(38+EA, 40+EA)`; the manual's `40+EA` is
always the upper.

## V-4 — Predicates tested for the +2 split, all rejected

Signed `Dn > bound`; unsigned `Dn > bound`; sign of the bound; `Dn ==
bound`; bit 15 of `Dn − bound`; borrow out of `Dn − bound`; initial T;
initial S; resulting N; `Dn == 0`. **None separates the two
populations.** The transaction streams differ only in the leading idle
count (`n 8` vs `n 10`), everything else being identical — so the split
is internal microcode sequencing, which is exactly what the manual does
not publish.

## V-5 — What was verified and deliberately NOT changed

- **Defined flag bits: 0 divergences** in 1,326 trapping cases; X never
  affected, S always set, T always cleared.
- **Group-0 frame on the 977 Address Error cases: 977/977 (100%)** on
  SSW defined bits, access address and status register.
- **Stacked PC: correct in all eleven modes**, verified case by case
  against the corpus.
- **Registers: 340/340** unanimous side-effect commit — the withdrawn
  ADR-0019's open question, recorded as evidence.

## V-6 — Corpus-wide regression

**317,500 cases, 0 refused, 0 unparsed** — unchanged from R0387.
