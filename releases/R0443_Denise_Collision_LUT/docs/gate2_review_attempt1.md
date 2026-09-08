# R0443 (Denise collision LUT) — Gate 2 Architecture Review, attempt 1 (blind, Opus)

**Verdict: PASS WITH CONDITIONS** — 0 BLOCKING, 4 CONDITIONS (C1-C4), 4 MINOR
(M1-M4). The mechanism, the factored decomposition, and the bit-identical-CLXDAT
guarantee were all independently verified sound against the source; the
conditions are all about the STATE MACHINE around the tables — the one place a
silent collision defect could hide. All findings applied 2026-09-08. Full
review verbatim archived at Gate 5 in `docs/adr_history.md`.

## Verified clean by the reviewer (the hard claims)
- **Purity:** `den_collide` reads exactly `clxcon` + its args `code`/`present`;
  writes only `clxdat`. Nothing else. A table keyed on `(code,present)` per
  `clxcon` is the correct shape.
- **Factoring is exact:** `cpf1/cpf2` from `code`+ENBP/MVBP only; `sp0..3` from
  `present`+ENSP only; the 15 output bits are combinations of ONLY those six
  bits with no `clxcon` term → `hits_lut` genuinely `clxcon`-independent.
- **Domain complete:** all 16 `clxcon` bits, 8 `present` bits, 6 `code` bits.
- **Citations, amendment-only, no-heap, §6.5:** all clean.

## Findings and disposition (all APPLIED)
- **C1 (fidelity-critical) — reset also writes `clxcon` (`:876`).** If reset
  didn't refresh the tables, an unprogrammed machine would read CLXDAT=$0000
  not the ratified $0001 (obligation 9(ii)). **APPLIED:** D3 now rebuilds
  eagerly at reset AND on the register write.
- **C2 — D2's proof covered table CONTENTS but not the state machine.**
  **APPLIED:** D2 adds the reset→$0001 and write-then-same-tick sequences.
- **C3 — struct/determinism discipline + eager-vs-lazy.** **APPLIED:** switched
  to EAGER rebuild (tables a pure function of `clxcon`, no history in the
  memcmp'd state); D5 places the tables after `den_hist` and states obligation
  9(i)/(iii). Eager is affordable because the factored tables are 320 entries.
- **C4 — name both dirty-setting paths + invariant.** **APPLIED:** D3/D5 name
  `:1508` and `:876`, both through one rebuild helper; No-Magic invariant that
  `clxcon` is written only via rebuilding paths.
- **M1 — quantify the sweep.** **APPLIED:** 1,073,741,824 cases stated; "~tens
  of seconds", not "seconds"; full sweep as its own run, subset in `verify`.
- **M2 — oracle = preserved function, not a re-typed copy.** **APPLIED** (D2).
- **M3 — mask the LUT index.** **APPLIED:** `cpf_lut[code & 0x3F]` (D1).
- **M4 — sweep all `sizeof(am_machine_t)` sites.** **APPLIED:** `main.c:134`,
  `mmu.h`, `am_chipset.h:2589` (D5).
