# R0408 — ESYNC Implementation Specification (binding)

Authority (§11.1): ADR-0024 rev 2 + the design rev 2. Sites and
observables are theirs; this spec binds them.

## S-1 The shared E-period constant
`include/aminds/am_timing.h`: `#define AM_TIMING_E_PERIOD_CCK 5u`
with a doc comment (E = CPU/10 = CCK/5; F-CC1/node014D).
`src/machine/am_chipset.c`'s tick uses it (no behaviour change).

## S-2 The class
`include/aminds/am_bus.h`: `AM_BUS_ACCESS_ESYNC` added; the class
doc block rewritten per ADR-0016 D3's controlled redefinition (the
"one engine" sentence scoped to the two original classes; the "until
the E clock exists" note discharged). `src/machine/am_bus.c`: the
`cls` validation guard accepts the third value (still rejecting
everything else).

## S-3 The cost and the transfer point
In `am_bus_cpu_cycle`, ESYNC branch at the granted-cycle point:
`duration = AM_TIMING_E_PERIOD_CCK + ((AM_TIMING_E_PERIOD_CCK -
(cck % AM_TIMING_E_PERIOD_CCK)) % AM_TIMING_E_PERIOD_CCK)` — the
C-safe spelling ONLY. **The FULL ESYNC duration is elapsed before
the function returns; `cycle_cck_debt` is 0 on return** (transfer at
the anchor, ADR-0024 D4 — re-attempt condition 4 removed the "wait
portion" ambiguity: no 2-CCK residue may be left as debt).
`cpu_word_cycles++` sits BEFORE the wait (the grant happened,
ADR-0015 D6). The accounting keeps
documented-total-plus-excess-on-top (F-7's property, re-derived by
the re-attempt reviewer under this exact shape). `granted_cck`'s
comment, the X-C6 note, and `cycle_cck_debt`'s own doc block in
`am_bus.h` ("0 or 2"; "observable trace identical either way")
corrected per the §24.2 redefinition of ADR-0015 D4. No new failure
mode; no new state beyond S-5's trace field.

## S-4 The rows and their comments
`src/machine/am_memory.c`: both CIA rows → ESYNC; the two "class
H-M4 until the E clock exists" comments discharge with the citation.

## S-5 Trace visibility (contracts fixed by ADR-0024, not chosen here)
A **sibling `uint16_t` field taken from the record's `reserved`
word** carries the E wait (`waits` stays H-3's denied-before-grant
observable, untouched); the record stays **exactly 24 bytes**, the
remaining reserved half asserted zero (size test updated to the new
layout); the record is written **after** the wait so `rec->cck`
keeps its "machine time at the transfer" meaning.

## S-6 Tests
- Pin `test_memory_map.c:561-574`: the CIA probe asserts 8 CCK AT ITS
  STATED PHASE (drive to phase 2 deliberately), and the two
  neighbours pin their phase assumptions.
- New `tests/machine/test_esync_access.c` per design §4 (eight
  groups, including the transfer-at-anchor observable and the
  long-access always-5 invariant).
- All other suites byte-unchanged; `verify` green; frozen CIA core
  untouched (88/88 standalone).

## S-7 Acceptance
`cmake --build build --target verify` fully green; zero diffs outside
the named files; the R0407 interrupt suites and `test_machine_cia.c`
pass byte-unchanged. **The full-suite sweep is re-run against THIS
shape** (re-attempt condition 3: the attempt-1 sweep measured
cost-at-grant; transfer-at-anchor has never been executed) and the
result recorded in the validation report with the attribution
explicit.
