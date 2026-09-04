# R0434 — Gate 4 validation report (host)

**Date:** 2026-09-04. **Branch:** `release/r0434-serial-quiescence-gate`
at 9d5df8e (three commits on main 0f2d9b7: c1225e1 the suite and
eighteen goldens from the unmodified engine, 16772fa the gate, 9d5df8e
mutations/G9/sweep/annotations/notes). **Gate 4 performed by:** the
orchestrating session, independently. **Model in force, read from the
settings files:** project `.claude/settings.json` — `permissions` only;
`~/.claude/settings.json` — `"model": "opus"`.

## Independent verification

```
cmake --build build --target verify        (Debug tree)
verify exit 0
28567 [PASS]   0 [FAIL]
```

Baseline at main 0f2d9b7: 28,462 / 0. Delta +105 = `test_serial_quiescence`'s
checks; no frozen suite moved (`test_serial_uart.c` unmodified, 111
green). Structural scripts green; `sizeof(am_machine_t)` unchanged at
1,319,000 (`offsetof(den_spr_quiet)` 8,050 in an 8,056-byte struct: five
bytes of tail padding, the new byte lands there); HAL untouched, erratum
3b's trigger does not fire (D-2).

## Goldens (D4, obligation 1)

Eighteen files under `tests/machine/frozen/serial_state_*.golden`,
commit c1225e1 with parent 0f2d9b7 (the last commit before any engine
edit); generated twice, identical; reproduced byte for byte by the gated
build. Scenarios: R0417's groups 2–8 as drivers including the
two-machine determinism run (the seam's heaviest client), and the
release's own (i)–(vii).

## Obligations 1–8

| obligation | checked |
|---|---|
| 1 goldens | as above |
| 2 invariant | both bits, both directions, at every post-tick instant (G1); `ser_quiet == 0x03` directly after `am_chipset_reset` (G2, the only detector of M9a) and after `am_machine_reset`; the one precision Gate 3 recorded: between a value-neutral SERDAT write and the next tick the TX bit is 0 while the predicate is true — over-approximation in the safe direction, checked (G8) |
| 3 suites | R0417's 111 green, unmodified; full `verify` green |
| 4 the 372-clock window | G3: the TX bit 0 on every clock of the final bit interval, 1 when the rest arc zeroes the count |
| 5 two seam calls between ticks | G-rxbounce golden and the invariant |
| 6 break then release | G-breakrx golden: one character then silence |
| 7 host figure | Gate 3: 3.261 → 3.154 s (24.19 → 23.40 ns/CCK, −3.3%; expected ≈4%). Gate 4 re-run, this session, Release, three runs: 3.117 / 3.120 / 3.141 s → median 3.120 s (23.1 ns/CCK; the same session's pre-R0434 base was not re-measured, Gate 3's 24.19 stands as the base). The target figure (88 ns/CCK ungated in session 1) is owed to RTF-3's campaign |
| 8 mutations | eleven of D5's plus three of Gate 3's; all caught except **M2, M3 and M11, which are EQUIVALENT MUTANTS** (Gate 3 §5a): at the re-derivation instant `ser_dat == 0` and `ser_tsr == $0001` are implied by `ser_tx_cnt == 0` (every other exit of `ser_tx` leaves the count ≥ 1) and `ser_rx_prev == ser_rxd` by `ser_rx`'s unconditional `ser_rx_prev = level`; the terms are kept (D1 is ratified; ADR-0042's `den_out` precedent for redundant defence) and G9 pins the fact by counting sole-falsifier instants over 7.2 M post-tick instants (`ser_tx_cnt == 0` 4,760; `ser_rx_cnt == 0` 71,434; the other three 0). ADR-0043 D5 obligation 8 predicted detectors for two mutations that cannot exist — a specification defect, disclosed, not a code defect |

## Bounds audit (Manifest §6.5)

26 files: the two engine files, the new suite, eighteen goldens,
`CMakeLists.txt`, ADR-0032 (D7 annotated; the code's stale "Decision 6"
citation corrected to 7 — D-5, with the out-of-bounds twin in
`test_serial_uart.c:1064` left with an owner and trigger), ADR-0043
(Gate 3 block), the release folder. Deviations D-1 (G9), D-2 (HAL
untouched, measured), D-3 (register to Gate 5), D-4 (`ser_tx`'s header
annotated — a now-conditional sentence explained), D-5 accepted. One
process incident: a code comment reading "order free (see …)" tripped
`check_no_dynamic_allocation.sh`'s prose-blind grep for `free(`; reworded.

## Verdict

**Gate 4 PASS.** The release proceeds to merge and Gate 5.
