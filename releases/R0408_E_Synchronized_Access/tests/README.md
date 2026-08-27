# R0408 acceptance suites — what covers what

Written at Gate 3, **before** the implementation existed (Manifest
§5.1/§5.5). Host-Side Automated Validation only; the Bare-Metal Target
Validation this release will eventually need is *named* in
`../host/validation_report.md` §8 and was neither performed nor
simulated.

The tests themselves live in the repository's own tree
(`/home/francesco/projects/Aminds/tests/machine/`), where every suite in
this project lives; this file is the map from them to the binding
specification.

## The new suite

`tests/machine/test_esync_access.c` — **179 checks**, eight groups, one
per numbered group of the design document's §4. Registered in
`CMakeLists.txt` as target `test_esync_access`, as CTest `esync_access`,
and in the `verify` command list and its `DEPENDS`.

| group | function | asserts | spec / ADR |
|---|---|---|---|
| 1 | `test_the_per_phase_cost_table` | one CIA byte read from each of the five reachable E phases costs exactly 5/9/8/7/6 CCK; the cycle ends **on** an anchor from every phase; `cycle_cck_debt == 0` on return; the grant is counted | S-3; ADR-0024 D2, D4 |
| 2 | `test_the_best_and_worst_cases` | best case 5 CCK = 10 clocks at the anchor; model worst 9 CCK = 18 clocks one CCK past it, against hardware's printed 19 | ADR-0024 D2, CC-11 |
| 3 | `test_the_transfer_happens_at_the_anchor` | a read whose E-wait spans two timer decrements returns the **post**-decrement byte, and *not* the byte revision 1 would have returned | S-3; ADR-0024 D4 (the release's own fidelity decision) |
| 4 | `test_word_and_long_accesses` | a word access is one ESYNC cycle at the phase's figure; the **second** word cycle of a 32-bit CIA access costs exactly 5 CCK from every start phase | ADR-0024 Consequences / Gate 2 F-16 |
| 5 | `test_the_e_wait_composes_on_top_of_the_documented_total` | at the bus, over all five phases: documented 8 CCK + (duration − 2) on top, never inside; and at the machine, `MOVE.B ($00BFE001).L,D0` costing 15 CCK where it cost 8 | ADR-0024 D4 Accounting / Gate 2 F-7 |
| 6 | `test_the_other_classes_are_unchanged` | chip 2/3 CCK (even/odd slot), ROM 2/2 — the pre-R0408 figures; a class outside the enumeration still **refused** | S-2; ADR-0016 D3/C7 as redefined |
| 7 | `test_determinism` | forty rounds at walking phases leave two machines byte-identical at every round; wiring sound; negative control not vacuous | ADR-0024 "no new state anywhere" |
| 8 | `test_the_trace_exposes_the_e_wait` | record still exactly 24 bytes; `e_wait` carries the duration; `waits` untouched at 0; `cck` is the **transfer** instant; reserved half still zero; the comparison reports `"E wait"` by name | S-5; ADR-0024 re-attempt condition 4(i)(ii)(iii) |

Group 3 is the one that separates ADR-0024 revision 2 from revision 1,
and it is built to be decidable **without** convention CC-12: the
decrement it turns on at +4 CCK is strictly interior to the wait, so
the pre-versus-post question is settled even if the 8520's unsourced
count edge is the other one.

## The two pinned suites (S-6)

`tests/machine/test_memory_map.c` — the **named casualty**. Its CIA
probe read 2 CCK; it now reads **8**, and its E phase is *driven and
stated* rather than inherited, so the figure follows from a
precondition the test names. Its two order-dependent neighbours (the
hpos-parity check and the chip-from-odd-slot check) gain explicit pins
for the slot parity **and** the E anchor they now sit on. Group 8's
header comment is corrected where it asserted the CIA windows were
UNCONDITIONED. 197 → **200** checks.

`tests/machine/test_bus_trace.c` — the record layout. `sizeof == 24`
is unchanged and now says *why* it is unchanged; a new assertion pins
`e_wait` beside the reserved half in the same 32 bits the old reserved
word occupied. 25 → **26** checks. It was measured **not** to be a
casualty: its pre-R0408 text passes unmodified against the new layout
(`../host/validation_report.md` §2).

## Suites deliberately NOT touched

- `tests/machine/test_cia_core.c`, `include/aminds/am_cia.h`,
  `src/machine/am_cia.c` — the frozen R0405 chip core. Zero diff;
  standalone **88/88**.
- `tests/machine/test_machine_cia.c` — byte-unchanged, and its check
  count moves 112 → **110** for a structural reason explained in
  `../host/validation_report.md` §4. Not a regression; two `[PASS]`
  lines from a `while` loop whose body now runs zero times because the
  machine already sits on an E anchor.
- `tests/machine/test_machine_interrupts.c` (R0407) — output
  **byte-identical**. ADR-0023 D7's rider wrote that suite ordering-only
  precisely so this release could land without rewriting it; that
  prediction is confirmed by measurement, not by assertion.

## Running them

```
cmake --build build --target verify      # whole corpus: 26,040 [PASS] / 0 [FAIL]
build/test_esync_access                  # this release's own suite: 179 / 0
build/test_cia_core                       # the frozen core: 88 / 0
ctest --test-dir build -R esync_access
```

`verify` prints an oracle-coverage note at the end, unconditionally:
SingleStepTests is **not** run by that target, and in any case covers
none of this release — it and MCL68 are CPU-only and never touch the
CIA windows. No oracle covers E cycles at all; the evidence here is
purpose-built assertions against quoted primary sources.
