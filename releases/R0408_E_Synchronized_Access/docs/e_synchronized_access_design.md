# E-Synchronized CIA Access — Design Document (R0408, Gate 1)

**Status:** design for ADR-0024 revision 2 (rev 1 FAILED Gate 2;
all thirteen conditions applied). Ground truth: the research record —
F-ES1 (Figure 10-6's text-layer extraction) now corroborated by
**Appendix B decoded and read in full** (F-ES2…F-ES6: best 10 /
worst 19 clocks printed; the latch instant; the IACK's
E-synchronization).

## 1. The mechanism in one paragraph

A CIA-window access is a VPA peripheral cycle: it synchronizes to E
(§3.7), the peripheral "runs its cycle during the high portion of the
E signal" (F-ES3), best case exactly one E period — 10 CPU clocks, 5
CCK (F-ES1, corroborated by F-ES4) — worst case **19 clocks, printed**
(F-ES5). The model: a new bus access class whose duration is
`5 + ((5 - (cck % 5)) % 5)` CCK (the one C-safe spelling — ADR-0024
D2), settled **before** the storage transfer so the transfer occurs
at the anchor (D4: the latch instant, "as E goes low internally" —
F-ES2). **I-5 — the anchor is SOURCED, not conventional:** the cycle
completes where E falls (§10.11 Note 2: E falls at S6's falling edge;
F-ES3: E goes low at S7) and the E tick fires at the same model
boundary (`cck % AM_TIMING_E_PERIOD_CCK == 0`, CC-3) — the physical
offset between "cycle completes" and "timer decrements" is zero, and
anchor = phase 0 encodes exactly that. Residuals: the S6/S7
half-clock rounds to the anchor (below one CCK), and the
E-to-CPU-grid parity is convention **CC-11** (even grid; durations
{5,9,8,7,6} CCK exact under it; the odd alignment would add 1 clock
to every access).

## 2. Code shape (all sites named — completed per Gate 2 F-8/F-9/F-15)

- `include/aminds/am_timing.h`: **`AM_TIMING_E_PERIOD_CCK` (= 5)** —
  the ONE spelling of the E period (F-9); both consumers use it.
- `include/aminds/am_bus.h`: `AM_BUS_ACCESS_ESYNC` joins the enum;
  the class doc block (its "one engine" invariant sentence and the
  "until the E clock exists" note) is REWRITTEN per ADR-0016 D3's
  controlled redefinition; the trace-record documentation gains the
  E-wait visibility (F-15).
- `src/machine/am_bus.c`: the granted-cycle point (`am_bus_cpu_cycle`
  — the reviewer verified `bus->timing->cck` there is the cycle-start
  CCK) branches on the class: ESYNC computes the duration, elapses
  the wait portion so the transfer lands at the anchor (D4), and the
  boundary composition keeps documented-total-plus-excess (F-7); the
  `cls` validation guard accepts the third value (F-8); the
  `granted_cck` comment and X-C6 note corrected to name the nominal
  quantity; the trace record carries the E wait (F-15).
- `src/machine/am_chipset.c`: the tick's `% 5` becomes
  `% AM_TIMING_E_PERIOD_CCK` (F-9; no behaviour change).
- `src/machine/am_memory.c`: the two CIA rows' class →
  `AM_BUS_ACCESS_ESYNC`; the "class H-M4 until the E clock exists"
  comments discharge.
- No CPU or machine changes. No new fields (determinism surface
  unchanged).

## 3. Casualty sweep (verified at Gate 2 by the reviewer's own build)

The attempt-1 reviewer applied **revision 1's shape**
(cost-at-grant) and ran all 124 registered targets: exactly one
failing assertion — `test_memory_map.c:561-565` (2 → **8** CCK: that
access starts at phase 2). **Attribution explicit (re-attempt
condition 3): that sweep does not cover revision 2's
transfer-at-anchor, which changes values read, never totals; Gate 3
re-runs the full sweep against this shape (spec S-7).** Its two order-dependent
neighbours (:570 hpos parity, :574 chip-from-odd-slot) survive only
because phase 2 gives an even cost: **pin both deliberately** (drive
the machine to a stated phase before the access). R0407's
`test_machine_interrupts.c` and `test_machine_cia.c` pass unchanged —
verified, and by construction. `verify` green with only the named
casualty and its pinned neighbours changed.

## 4. Acceptance suite

New `tests/machine/test_esync_access.c` (composed machine):
1. Per-phase table: for each start phase 0..4, one CIA byte read
   costs exactly `5 + ((5 - phase) % 5)` CCK.
2. Best case = 5 CCK at phase 0; worst = 9 at phase 1.
3. **Transfer at the anchor (D4's observable):** start a CIA timer,
   arrange an access whose E-wait spans a timer decrement — the read
   returns the POST-decrement value (rev 1 would have returned the
   pre-decrement one).
4. Word access: one ESYNC cycle cost; **long access: the second word
   cycle starts at the anchor and costs exactly 5 CCK — always**
   (F-16's invariant).
5. Boundary composition: a MOVE from a CIA address costs its
   documented total plus the E-wait on top, never inside (F-7's
   verified property, asserted).
6. Non-CIA classes unchanged: chip RAM ARBITRATED and ROM
   UNCONDITIONED costs identical to pre-R0408 figures.
7. Determinism: two machines, same steps, byte-identical.
8. Trace visibility: the trace record of an ESYNC cycle exposes the
   E wait (F-15).

## 5. Accuracy classification (§17.6)

| mechanism | class | note |
|---|---|---|
| ESYNC duration | **cycle-accurate in machine time — exact under CC-11** | best 10 clocks (F-ES1/F-ES4), worst 19 printed (F-ES5); the even-grid parity convention makes the model's {10,18,16,14,12} exact realizations of one physical alignment, not approximations (the odd alignment adds 1 clock to every access) |
| Transfer point | cycle-accurate: **at the anchor** (D4) | = the S6 latch / E-fall instant; residual = the S6/S7 half-clock, below one CCK; the other classes' pre-existing ≤2-CCK transfer-at-grant skew is now NAMED and unchanged |
| Anchor (I-5) | **cycle-accurate** (a sourced alignment, not a free convention) | offset zero between cycle completion and the E tick (§10.11 Note 2 + F-ES2/F-ES3 + node014D); residuals: the S6/S7 half-clock (< 1 CCK) and CC-12's post-tick ordering (± one tick if the unsourced 8520 edge is the other one) |
| IACK timing | **event-accurate** (ADR-0013 D3's assigned level), carrying D5's disclosed deviation | hardware E-synchronizes the vector fetch (F-ES6); the model keeps X-C7's printed 44(5/3): short by 6..15 clocks per autovectored entry, one-sided; §24.3 entry with impact and resolution |
