# R0367 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro), GCC, CMake.
**Date:** 2026-08-24.
**Build configuration:** Debug for `verify`; `am68k_vectors` built and
run clean in both Debug and Release (R0363's rule: a measurement is
reported with the configuration that produced it).

## V-1 — `verify` unchanged

`cmake --build build --target verify` — full suite PASS. This release
changes no machine code, and the run confirms it: no suite's result
moved.

## V-2 — The harness builds clean

`cmake --build build --target am68k_vectors` — exit 0, **zero
warnings**, Debug and Release.

## V-3 — The measurement

Seven families fetched and run, 17,500 cases:

```
  NOP      casi  2500   eccezioni     0   senza eccezione  2500   accordo  2500  -> 100%
  ADD.b    casi  2500   eccezioni     0   senza eccezione  2500   accordo  2500  -> 100%
  ADD.l    casi  2500   eccezioni   936   senza eccezione  1564   accordo  1564  -> 100%
  MOVE.w   casi  2500   eccezioni  1487   senza eccezione  1013   accordo  1013  -> 100%
  CMP.l    casi  2500   eccezioni   953   senza eccezione  1547   accordo  1547  -> 100%
  ASL.w    casi  2500   eccezioni   279   senza eccezione  2221   accordo  2221  -> 100%
  LSR.b    casi  2500   eccezioni     0   senza eccezione  2500   accordo  2500  -> 100%
  ---
  TOTALE: 17500 casi, 3655 con eccezione, 13845 senza.
  Accordo sui casi senza eccezione: 13845 / 13845  = 100%
```

"Accordo" means all five dimensions simultaneously: registers, sr, pc,
memory, cycles.

**Exclusion, stated as S-5 requires:** 3,655 cases (20.9%) are excluded
because this model raised an Address Error in them, which makes the
cycle dimension non-comparable. They are analysed in the Release
Document §7 and are the next release's subject. The 100% figure is over
the 13,845 non-excluded cases and is not a claim about the other 3,655.

## V-4 — The two Gate 0 blockers, re-confirmed

The pc offset (S-2) and the flat-memory requirement (S-3) were each
established by measurement before any figure above was taken:

- Offset: with no offset applied, NOP's pc column read 0%; with −4,
  100%. Held in all 13,845 non-exception cases across all seven
  families.
- Map: NOP against the historical map read registers 100%, sr 12%,
  pc 6%, cycles 6%. Filtered to the 74 of 2,500 cases entirely within
  chip RAM, all four read 100% — establishing that the map, not the
  CPU, produced the shortfall, before the map was replaced.

## V-5 — Boundary invariants

- `git diff` on `src/` and `include/`: empty.
- `am68k_vectors` is not a dependency of `verify`, directly or
  transitively.
- The corpus is not committed; `.gitignore` excludes the fetch
  destination.

## What this validates, and what it does not

It validates that for seven instruction families, on well-formed
operands, this CPU's arithmetic, flags, pc arithmetic and **cycle
counts** agree exactly with an independent implementation. The cycle
column is the part no self-written test could have established.

It does **not** validate exception behavior — which the exclusion makes
explicit — nor the machine's address map or timed bus path, both of
which this harness deliberately bypasses and both of which remain the
property of their own suites.
