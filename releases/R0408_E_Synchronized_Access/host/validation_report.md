# R0408 host validation

Gate 3 (Acceptance Test Definition + Implementation), run on Opus via
`gate-new-mechanism-implementation` per the Gate Model Policy's rule 13
— the escalation ADR-0024's own header records ("Gate 3 on Opus per
rule 13 — bus timing path"), decided at Gate 0 and carried by both Gate
2 attempts. Model and effort are stated per rule 14's
no-silent-escalation discipline: `.claude/settings.json` carries a
`permissions` block and **no model pin** (the Machine Timing design-phase
pin closed 2026-08-24), so the subagent's frontmatter default governs
and there is no substitution to record.

**Host-Side Automated Validation only.** Bare-Metal Target Validation
was NOT performed, NOT simulated, and is NOT claimed anywhere in this
release. See §7 for what it will eventually need to cover.

Acceptance tests were written **before** the implementation existed
(Manifest §5.1/§5.5): `tests/machine/test_esync_access.c` was authored
in full against `../specs/esync_implementation.md` S-6 and the design's
§4 — all eight groups — and committed to disk before
`AM_TIMING_E_PERIOD_CCK` existed. It did not compile until the
implementation caught up with it, which is the point.

---

## 1. Build and verify

```
cmake --build build --target verify      ->  exit 0
```

| | before R0408 | after R0408 | delta |
|---|---|---|---|
| `verify` `[PASS]` lines | **25,859** | **26,040** | **+181** |
| `verify` `[FAIL]` lines | 0 | **0** | 0 |
| suites reporting a failure | none | **none** | — |

The "before" figure is **measured, not inherited**: the pristine tree
was run through the same `verify` target before any edit and gave
25,859 / 0, which agrees with R0407's own report.

The delta decomposes exactly, with nothing unaccounted for:

| source | checks |
|---|---|
| `test_esync_access` (new) | **+179** |
| `test_memory_map` (S-6 pinning: the drive, the stated precondition, the anchor pin) | **+3** |
| `test_bus_trace` (S-5: the new layout's own assertion) | **+1** |
| `test_machine_cia` (structural, §4) | **−2** |
| every other suite | **0** |
| **total** | **+181** |

25,859 + 181 = 26,040. A per-suite `[PASS]`-count diff of the two full
logs shows **exactly those four suites** changed and no other.

**The frozen R0405 chip core is untouched.** `include/aminds/am_cia.h`,
`src/machine/am_cia.c` and `tests/machine/test_cia_core.c` do not
appear in this release's diff, and the standalone check is unchanged:

```
build/test_cia_core   ->  ALL TESTS PASSED, 88 [PASS] / 0 [FAIL], exit 0
```

**88/88**, unchanged.

Release-mode compilation was checked separately for every changed
translation unit and all three touched suites (`-O2 -Wall -Wextra
-Werror -Wframe-larger-than=4500000`): all six clean. R0364 exists
because a warning that appeared only in Release went unnoticed while
`verify` — a Debug build — stayed green.

No performance bench this release. R0406 and R0407 both named "the
E-sync release" as the moment for the per-CCK delta bench, and this
release declines it deliberately rather than by omission: the honest
figure for what R0408 costs is a **target** figure, not a host one, and
it is named in §7.1. What R0408 adds to the per-CCK loop itself is
**nothing** — `enter_one_cck` is byte-identical. What it adds is
`enter_one_cck` *iterations*: a CIA access now runs 5..9 of them where
it ran 2.

## 2. The S-7 sweep, re-run against THIS shape — with the attribution explicit

This is spec S-7's binding obligation and Gate 2 re-attempt condition
3, and it is the one measurement in this release that had never been
taken.

**What the prior evidence actually was.** The 124-target sweep quoted
in the design's §3, ADR-0024's Consequences and the Release Document
was performed by the *attempt-1* reviewer against **revision 1's
shape — cost-at-grant**. Revision 2 moves the transfer instant 5..9 CCK
later inside the cycle. That changes *values read*, never *totals*, so
the exposure was small and analysable; but "exactly one failing
assertion across 124 targets" was never established for the design
being approved.

**What was measured here.** The implementation was applied in full
(transfer-at-anchor), the two test-side casualties were reverted to
their **pre-R0408 text**, and every registered target was run:

```
cmake --build build --target verify   (unpinned tests, R0408 implementation)
  ->  exit 2, 25,459 [PASS] / 1 [FAIL]
```

`verify` aborts on first failure, so the tail it skipped was then run
target by target — `test_cia_core`, `test_machine_cia`,
`test_machine_interrupts`, `test_esync_access`,
`test_cpu_dispatch_index`, `test_cpu_dispatch_restore`,
`test_mcl68_suite`, `test_bus_trace`, `test_chipset_slot_grid`, and the
four shell/Python checks. **All green, exit 0 each.**

**Result: exactly ONE failing assertion in the whole corpus, under the
transfer-at-anchor shape** —

```
[FAIL] the CIA window from an odd slot costs 2 CCK - UNCONDITIONED per
       H-M4 until the E clock exists (R0356, ADR-0016 D3; ...)
```

`tests/machine/test_memory_map.c`, the CIA probe. Its measured cost is
**8 CCK**, because that access starts at E phase 2 — precisely the
figure and the reason ADR-0024's Consequences names. Its two
order-dependent neighbours (the hpos-parity check and the
chip-from-odd-slot check) **survived**, as predicted, because 8 is
even.

Two things the re-run establishes that the attempt-1 sweep could not:

1. The casualty **set** is identical under both shapes — the transfer
   move really does change values read and not totals, as the
   re-attempt reviewer argued analytically and this measures.
2. **`test_bus_trace.c` was never a casualty.** Splitting the 32-bit
   `reserved` word into two `uint16_t` halves is source-compatible with
   its pre-R0408 assertions (`sizeof == 24` still holds, `r.reserved =
   0u` still compiles), so its unmodified text passes 25/25 against the
   new layout. Its +1 is a purely *additive* new assertion, not a
   repair. This was not known before the sweep.

**Attribution, stated once more so it cannot be lost:** every "exactly
one casualty" claim in ADR-0024, the design and the Release Document
was measured on revision 1. The claim above is measured on revision 2.

## 3. The per-phase table, verified

The whole release reduces to one derived quantity, and it is shown
rather than asserted. `phase = cck mod AM_TIMING_E_PERIOD_CCK`, and

```
duration = AM_TIMING_E_PERIOD_CCK
         + ((AM_TIMING_E_PERIOD_CCK - phase) % AM_TIMING_E_PERIOD_CCK)
```

| start phase | duration derived | duration MEASURED | 68000 clocks | ends on anchor? | debt on return |
|---|---|---|---|---|---|
| 0 | 5 + ((5−0)%5) = 5 | **5** | 10 | yes | 0 |
| 1 | 5 + ((5−1)%5) = 9 | **9** | 18 | yes | 0 |
| 2 | 5 + ((5−2)%5) = 8 | **8** | 16 | yes | 0 |
| 3 | 5 + ((5−3)%5) = 7 | **7** | 14 | yes | 0 |
| 4 | 5 + ((5−4)%5) = 6 | **6** | 12 | yes | 0 |

Measured by `test_esync_access.c` group 1, one composed machine per
phase, driven to the phase deliberately. The suite asserts the
**literal table** rather than re-deriving it with the implementation's
own expression — a test that computes its expectation the same way the
code does asserts only that the code equals itself.

Sources for the two ends: 5 CCK = 10 clocks is F-ES1 (Figure 10-6's 20
half-states) corroborated by F-ES4 (Figure B-4's axis, `S0 S2 S4` + 6
waits + `S6`). Hardware's worst is **19** clocks, printed in Figure B-5
(F-ES5); the model reaches 18. The missing clock is convention
**CC-11** — machine time is quantised to CCK = 2 clocks by ADR-0013
Decision 1, so only 5 of E's 10 clock phases are reachable, and CC-11
fixes E's edges on the even grid. Under it these five durations are
**exact realizations of one physical alignment**, not approximations of
both.

The C-safe spelling is the only one that appears anywhere in the tree
(implementation, header documentation, and the test's own helper). The
modular form `(0 − phase) % 5` is wrong at **four of five** phases
under C's unsigned semantics — 2³² and 2⁶⁴ are both ≡ 1 (mod 5), so the
wrapped subtraction computes `(1 − phase) mod 5` at either width, an
off-by-one in *phase* rather than one bad value at the extreme — and the
reason is written at the implementation site so a future edit cannot
"simplify" it back.

## 4. Casualty pinning, and the one suite whose count moved for free

**`test_memory_map.c` — the named casualty, pinned at a STATED phase.**
Spec S-6 requires the probe to assert 8 CCK *at its stated phase*, with
the phase driven deliberately. It is:

- the machine is driven to E phase 2 by an arithmetic correction that
  holds **two** invariants at once — the target phase *and* the odd
  `hpos` the two neighbours assert. Advancing by 5 preserves the phase
  but flips slot parity, so an odd correction takes one more whole E
  period. Today the correction computes to **zero** (the lines above
  land on phase 2 by construction), and that is exactly the point: the
  8 becomes a consequence of a stated phase rather than an accident of
  arithmetic performed elsewhere in the function;
- the precondition is then asserted explicitly (phase 2, odd slot);
- the neighbour at the chip probe gains its own two pins — the odd slot
  it needs, *and* the E anchor the ESYNC cycle left it on — so the
  order dependency a class change breaks silently is now visible.

**`test_machine_cia.c` — byte-unchanged file, −2 checks, and the reason
is structural.** Its CC-3 probe steps to the next E boundary with

```c
while (m.timing.cck % 5u != 0u) { CHECK(am_bus_elapse(&m.bus, 1u) == AM_OK, ...); }
```

Before R0408 the four CIA writes above it cost 2 CCK each and left the
machine at `cck ≡ 3 (mod 5)`, so the loop ran twice and printed two
`[PASS]` lines. Under ESYNC every one of those writes ends **on** an
anchor, and 1,000 is a multiple of 5, so the machine is already at
phase 0 and the loop body runs zero times. A message-level diff of that
suite's whole output shows those two lines and **nothing else**. Every
substantive assertion — the 200 decrements in 1,000 CCK, "no E fires at
1, 2, 3 or 4", "the decrement lands exactly on `cck % 5 == 0`" — still
runs and still passes. The file is not edited (S-6: all other suites
byte-unchanged).

**`test_machine_interrupts.c` (R0407) — output byte-identical.** Zero
diff lines between the baseline and the post-R0408 log. ADR-0023 D7's
rider — that suite was written ordering-only *precisely* so this
release could land without rewriting it — held exactly as designed.
That is a design prediction confirmed, and worth recording as such.

## 5. What changed, one line each

Implementation (S-1 … S-5):

- `include/aminds/am_timing.h` — S-1. `AM_TIMING_E_PERIOD_CCK` (= 5) in
  **its own block**, not inside the "documentation constants … NEVER
  used in machine arithmetic" block above it, because this one is used
  in machine arithmetic (Gate 2 NF-7's placement hazard, avoided). Doc
  comment carries §3.7, node014D, F-CC1 and the one-spelling-two-
  consumers reason.
- `src/machine/am_chipset.c` — S-1. The tick's `% 5u` becomes
  `% AM_TIMING_E_PERIOD_CCK`. **No behaviour change**, stated at the
  site.
- `include/aminds/am_bus.h` — S-2/S-5. `AM_BUS_ACCESS_ESYNC = 2`; the
  class doc block rewritten (ADR-0016 D3's invariant redefined under
  §24.2 to hold "for the two original classes"); the `cycle_cck_debt`
  block's "0 or 2" and "the observable trace is identical either way"
  corrected for ESYNC and named as ADR-0015 D4's §24.2 redefinition;
  the trace record's `reserved` word split into `e_wait` + a 16-bit
  reserved half with all three ADR contracts written at the type; four
  further stale statements corrected (the file header's "WHAT A GRANT
  COSTS" and bookkeeping bullet, `am_bus_cpu_cycle`'s time-advance
  paragraph, its `cls` parameter line, and R0356's "it selects whether
  the eligibility loop runs, **and nothing else**").
- `src/machine/am_bus.c` — S-2/S-3/S-5. The `cls` guard accepts the
  third value (still rejecting everything else); the ESYNC branch at
  the granted-cycle point, with `cpu_word_cycles++` **before** it and
  the full duration settled **inside** it; `trace_record` gains
  `e_wait` and is called **after** the wait; `am_bus_trace_compare`
  learns the new field (named `"E wait"`); the `granted_cck` comment
  and the X-C6 note corrected to name the **nominal** quantity.
- `src/machine/am_memory.c` — S-4. Both CIA rows → `AM_BUS_ACCESS_ESYNC`
  with H-M4 marked **discharged** at each row; the file header's R0406
  paragraph — which described the 2-CCK cost as a live §24.3 debt —
  rewritten to record the debt as repaid.

Tests and build (S-6):

- `tests/machine/test_esync_access.c` — **new, 179 checks**, eight
  groups.
- `tests/machine/test_memory_map.c` — S-6 pinning (§4) plus its group-8
  header comment, which asserted "ROM and CIA cycles are UNCONDITIONED"
  (rule-14 item 2).
- `tests/machine/test_bus_trace.c` — S-5's layout assertion.
- `CMakeLists.txt` — target, `add_test`, `verify` command and its
  `DEPENDS` list.

**Zero diffs outside the files the specification names.**

## 6. The project's own documentation conventions, applied honestly

Several of these come from CPU *instruction* releases and have no
subject here. They are answered rather than skipped, because "not
applicable" is itself information.

- **MASK/MATCH derivation — N/A, and both analogues shown explicitly.**
  R0408 adds no opcode row. The two derived artefacts it *does* have
  are shown in full:

  *The window decode* is unchanged in shape — `k_window_table`'s two
  CIA rows are matched by inclusive base/limit over the 24-bit-masked
  address, `{$BFD000…$BFDFFF}` and `{$BFE000…$BFEFFF}`. Bounds
  untouched, region kind untouched (`DEVICE`); **only the `cls` column
  moved**, which is the smallest correct change the mechanism admits.

  *The phase decode* is §3's table, derived above rather than quoted.

- **The cost formula, stated, with its origin named.** The analogue of
  the CCR formula. Stated once, in §3, in the one C-safe spelling.
  **Origin: NEWLY DERIVED** at Gate 1 (ADR-0024 D2) from §3.7's
  10-clock E period, §4.1.1's S6 latch clause, §10.11 Note 2's
  E-falls-at-S6 clause, and Appendix B's F-ES1…F-ES5. It is not reused
  from any prior release, because no prior release had an E clock.

- **What IS reused — the point of looking for precedent, and the answer
  is "more than expected".** Three idioms come across unchanged, and
  naming them is what reduced the risk here:
  1. **The deferred-elapse debt idiom.** ADR-0024 D4 needed "elapse N
     CCK through the per-CCK order, and leave the remainder outstanding
     if a participant fails". That is `cycle_cck_debt` + `settle_debt`
     verbatim, from R0352/ADR-0015 D4 — the ESYNC branch sets a larger
     value into the same `uint8_t` (9 fits) and calls the same helper.
     No new loop, no new failure path.
  2. **The next-multiple-of-N anchor arithmetic** is the same shape
     `am_chipset.c`'s E tick already used (`cck % 5 == 0`), which is
     exactly why ADR-0024 D6 could make both consumers share one
     constant instead of one learning the other's rule.
  3. **The class column itself** is ADR-0016 D3's mechanism, used as
     built: one enum value, one table column, one guard.
  What is genuinely new is only the **duration branch** and the
  **transfer point**.

- **Fallible-operation counts, per changed path.**
  - `am_bus_cpu_cycle`: **2 → 3** fallible call sites. The new one is
    the ESYNC branch's `settle_debt`, whose status is **checked and
    returned**, never discarded. Argument rejections unchanged at 4
    (NULL bus, uninitialized, `width`, `cls`) — the `cls` guard accepts
    one more *value*, it does not gain a code path.
  - **No new failure mode**, as ADR-0024 states. A participant tick
    failing during the E wait is the same failure `settle_debt` already
    had, and it leaves the *remaining* wait outstanding as debt rather
    than forgiving it — identical to a nominal cycle's two CCK. The
    grant is already counted at that point (ADR-0015 D6: a grant that
    happened cannot be uncharged), which is why `cpu_word_cycles++`
    sits before the wait and not after it.
  - `am_chipset_tick`: **unchanged at 0** on the real-work path. The
    `% 5u → % AM_TIMING_E_PERIOD_CCK` substitution calls nothing; the
    two `am_cia_e_tick` discarded statuses are unchanged in count and
    in reasoning.
  - `am_memory`'s timed path: **unchanged**. The class is data in a
    table; `bus_cycle` already propagated `am_bus_cpu_cycle`'s status.
  - `trace_record`: **0**, unchanged (void, non-fallible; the new
    parameter is a store).
  - `am_bus_instruction_boundary`: **unchanged**.

- **A7 aliasing — NOT APPLICABLE.** R0408 introduces no addressing
  mode, no register-field decode and no register operand of any kind;
  nothing in it can name A7. (A CIA access reached *through* an
  A7-relative mode is unaffected: the class is decided by the resolved
  address, not by how the address was computed.)

- **PC advancement — unchanged, and stated.** No instruction's PC
  behaviour is touched, and no instruction gains or loses a bus cycle.
  What changes is how long one of its existing cycles lasts. Group 5's
  machine-level case pins this: `MOVE.B ($00BFE001).L,D0` still
  advances PC by 6 and still publishes 16(4/0); it now costs 15 CCK
  instead of 8.

- **Check counts — stated.** New suite **179**; `test_memory_map`
  197 → **200**; `test_bus_trace` 25 → **26**; `test_machine_cia`
  112 → **110** (§4); frozen chip core **88**; whole `verify`
  25,859 → **26,040**.

## 7. Deviations and findings (rule 14 — disclosed, not silent)

1. **A test-authoring bug of mine, found by the first run and recorded
   rather than quietly corrected.** Group 5's composition message was
   built into a `char message[240]` and `snprintf` **silently truncated
   it** at "…the excess survives to the tota" on the first run. Every
   assertion passed; the report of one of them stopped mid-sentence.
   That is a small version of the exact failure R0387 exists about — an
   instrument quietly losing part of what it reports — so the buffer is
   now 300 and the reason is written beside it in the test rather than
   fixed in silence.

2. **`test_memory_map.c`'s group-8 header comment was edited, slightly
   beyond the "lines ~555-580 only" instruction.** It read "ROM and CIA
   cycles are UNCONDITIONED (no slot-eligibility wait, 2 CCK from any
   slot…)", which R0408 makes false. Leaving it would have left a test
   file describing its own subject wrongly (§7.2). The correction names
   R0408 as the CIA half's own scheduled expiry, arriving — which is
   the same shape R0356's correction of R0355's comment used, kept
   "the way R0326's quarantine trail is kept".

3. **`e_wait` carries the FULL ESYNC duration (5..9), not the excess
   over a nominal cycle (3..7) — a Gate-3 shape decision inside S-5's
   latitude, taken deliberately.** ADR-0024 fixes three contracts
   (sibling `uint16_t` from `reserved`, 24 bytes kept, record written
   after the wait) and leaves the field *mechanics* to Gate 3. It says
   the field "carries the E wait" without giving a number. The full
   duration was chosen because it is the primitive quantity: with
   `cck` now meaning the **transfer** instant, `cck − e_wait` recovers
   the instant the cycle *started*, which is otherwise unrecoverable
   from the trace; the on-top excess that composes with a documented
   total is the derived quantity `e_wait − 2`. Both readings are
   written at the field so neither can be assumed. Flagged here so Gate
   4 can overrule it cheaply — it is one subtraction at one site.

4. **`am_bus_trace_compare` learned the new field.** Not named in the
   spec, and not optional: a trace that carries a quantity its own
   comparison cannot see is a quantity the instrument only pretends to
   carry — the R0387 defect exactly. The divergence is reported as
   `"E wait"`, and group 8 asserts it directly.

5. **Four stale statements in `am_bus.h` were corrected beyond the
   three the spec enumerates.** The spec names `granted_cck`, the X-C6
   note and the `cycle_cck_debt` block; the class doc block is S-2's.
   Also corrected, because R0408 makes each false: the file header's
   "one granted word bus cycle is exactly 2 CCK" and its bookkeeping
   bullet ("the most recent grant's own **two** colour clocks"),
   `am_bus_cpu_cycle`'s "plus the previous grant's outstanding two
   CCK", its `cls` parameter line, and R0356's own "it selects whether
   the slot-eligibility loop runs, **and nothing else**" — which R0408
   makes two things, and no more than two.

6. **`am_memory.c`'s file-header paragraph was edited as well as the
   two row comments.** S-4 names "the two 'class H-M4 until the E clock
   exists' comments". The header carried a third statement of the same
   fact — "the CIA pages cost 2 CCK where the hardware would cost up to
   an E period more — a live, disclosed fidelity debt (§24.3)" — and a
   debt recorded as live in the file that repays it would be the §7.2
   failure in its purest form.

7. **`test_machine_cia.c`'s check count moved without the file being
   touched.** §4. Recorded because a count that changes for a reason
   nobody wrote down is indistinguishable from a count that changed
   because something broke.

8. **No oracle covers any of this**, disclosed per R0402 S-6's
   precedent: SingleStepTests and MCL68 are CPU-only and never touch
   the CIA windows, and this project holds no reference bus trace of an
   E cycle. The evidence in §3 is purpose-built assertions against
   quoted primary sources. The CPU-side half — the instruction's
   published total, its r/w counts, its PC — *is* oracle-covered and
   does not move.

9. **CC-12 is load-bearing for every CIA access now, and the acceptance
   test is deliberately built not to depend on it.** Under D4 every CIA
   access completes exactly on an E boundary, the same CCK the E tick
   fires on, and the model's order (`enter_one_cck` ticks before the
   transfer) makes every anchored read **post-tick**. Which Φ2 edge the
   8520 actually counts on is unsourced — node0146 says only "counts 02
   pulses". Group 3 therefore asserts the exact model value *and*, in a
   separate check, the CC-12-independent core: the decrement at +4 CCK
   is strictly interior to the wait, so the pre-versus-post-decrement
   distinction between revision 1 and revision 2 is settled without
   reference to the convention at all. If CC-12 is ever reversed, one
   assertion in group 3 changes and the observable it exists for does
   not.

10. **ADR-0024's status is "Accepted subject to ratification."**
    Francesco's ratification had not been recorded when this Gate ran.
    Nothing here presumes it; the implementation follows the ADR as
    written, and the two conventions it introduces (CC-11 permanent,
    CC-12 reversible at one call-order site) keep their stated
    dispositions.

11. **No fabricated knowledge was needed, and nothing was left
    uncertain.** No question arose during implementation that the
    Authorized Technical Ground Truth did not already answer through
    ADR-0024's own record — which is the expected outcome when a Gate 2
    re-attempt has already decoded and re-read the primary source. Had
    one arisen it would have paused the release rather than been
    guessed (§6.4); recorded here so the absence is a statement rather
    than a silence.

## 8. Target Validation — named, not performed

**Bare-Metal Target Validation on physical Raspberry Pi 4 hardware is
performed by Francesco alone.** Nothing below was executed, simulated,
or approximated by this Gate. This section exists so the eventual step
has a written scope instead of being improvised.

What R0408 will eventually need from it, and why each item cannot be
settled on the host:

1. **The per-CCK / per-access cost on the real target — the bench R0406
   and R0407 both deferred to "the E-sync release".** R0408 adds
   nothing to `enter_one_cck` itself; it multiplies how many times that
   loop runs for a CIA access, from 2 to **5..9** — a 2.5× to 4.5×
   increase in the machine's hottest loop for one class of access.
   Kickstart-era code polls CIA timers heavily, so the aggregate matters
   and the honest figure is a target figure. What to measure: elapsed
   target time for a fixed CIA-access-dominated workload, before and
   after, on the same build settings.
2. **The `am_bus_trace_record_t` layout on the target toolchain.** The
   record's 24-byte size and absence of implicit padding are a
   *contract* the byte-wise trace comparison rests on, and R0408 has
   just re-laid it out (`uint16_t` + `uint16_t` where a `uint32_t` was).
   The host asserts `sizeof == 24`; the target's own ABI and alignment
   are a target fact, and the same assertion must hold there.
3. **Determinism of the E-synchronized path on the target** — the
   target-side analogue of group 7: two machines, the same walking-phase
   CIA script, state-identical afterwards. Host determinism does not
   imply target determinism across a different compiler and ABI.
4. **A 64-bit modulo in the machine's hot path, on ARM64.**
   `bus->timing->cck % AM_TIMING_E_PERIOD_CCK` is a `uint64_t` remainder
   by a compile-time constant. It should compile to a multiply-shift
   sequence rather than a division, and on AArch64 it almost certainly
   does — but "almost certainly" is not this project's standard for
   something in the bus path, and the generated code is a target fact.
5. **No new HAL surface to validate.** R0408 adds no hardware
   interaction, no timer, no interrupt-controller usage and no
   allocation — `check_no_dynamic_allocation.sh` passes unchanged. The
   validation above is about **cost, layout and codegen**, not about
   new platform behaviour.

What target validation **cannot** settle, and must not be asked to:
convention **CC-11** (the E-to-CPU-grid parity) and convention
**CC-12** (the anchor-tick ordering) are about the *A500's* electrical
reality, not the Raspberry Pi's. CC-11 has no discharge trigger by its
own §3.7 physics — the ring counter is re-randomised at every power-on,
so there is no "actual A500 parity" to measure. CC-12's trigger is an
8520 count-edge source or hardware evidence. Likewise the §24.3
deviation ADR-0024 D5 discloses — the interrupt entry keeping X-C7's
printed 44(5/3) while hardware E-synchronizes the IACK cycle, short by
6..15 clocks per autovectored entry, one-sided — is resolved by a
**dedicated entry-timing release**, not by running this one on
hardware.

## 9. Authority boundary

This Gate implemented and validated at the host-testing layer only. It
did not perform Bare-Metal Target Validation and does not declare the
release frozen — Gate 5 remains a separate, explicit step, and Gate 4's
acceptance review comes first. **Nothing was committed by this Gate.**


## Gate 4 — orchestrating session's independent confirmation (2026-08-27)

Re-run independently: `verify` = **26,040 [PASS] / 0 [FAIL]**
(matches; +181 over 25,859, decomposed exactly as Gate 3 states);
standalone CIA core **88/88**; the three frozen files zero-diff; the
diff's file list matches the spec's sites. Key sites read in full:
the ESYNC branch (C-safe spelling verbatim from the ADR, full
duration through `cycle_cck_debt` + `settle_debt` — the
fail-mid-wait posture argued in place), `cpu_word_cycles++` before
the wait, the trace written after the wait with `e_wait` carrying
the full duration (Gate 3's flagged shape choice ACCEPTED at Gate 4:
`cck − e_wait` recovering the start instant is worth more than
storing the excess, and either is one subtraction from the other).
Gate 4's own addition: one stale sentence in the eligibility
comment ("identical for both classes") scoped to the two original
classes with the ESYNC pointer added — re-verified green after it.
All eleven rule-14 items reviewed and accepted; the group-5
truncated-message fix is the correct honesty pattern.
