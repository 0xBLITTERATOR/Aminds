# Release R0365
## CPU Architecture — The Direct Dispatch Index

**Release ID:** R0365 · **Status:** FROZEN (Gate 5, 2026-08-24)
**Manifest** 1.3 · **Roadmap** 1.3
**Authority:** ADR-0018 (Accepted subject to ratification). Francesco
authorised the work on 2026-08-24 and, after both Gate 2 verdicts and
the amended ADR were reported to him, authorised proceeding to freeze.
**Milestone position, recorded rather than inferred:** no milestone is
open — `MEMORY_SYSTEM_MILESTONE_STATE.md` records the Memory System
milestone closed and ratified. R0359–R0364 all ran on Francesco's
direct written instruction outside any milestone, and R0365 stands on
the same footing. R0363's frozen record explicitly parked this exact
idea ("Registrato e non fatto: l'indice… §7.3 mette Performance
quinta"); R0365 un-parks it on his instruction.
**Roadmap §9 answered:** that section states "Correctness always has
priority over execution speed." Correctness here is not traded at all —
Gate 4 proves behavioural identity over the whole 65,536-opcode space
and over a 26.9-million-instruction guest run.
**Gate 3 model:** ESCALATED to `gate-new-mechanism-implementation`
(Opus), decided and recorded by this release's own Gate 2 as
`CLAUDE.md` requires. Both reviews recommended it independently, on the
ground that a single wrong entry out of 44,944 is invisible to every
test that exists today.

# 1. One concept

Replace the dispatcher's linear scan of 1,394 rows with a direct index
over the 16-bit opcode space. Nothing else.

# 2. Why, in one number

The model spends **95–98% of its execution time deciding which function
to call**. Measured, fitted at R² ≈ 0.998 on two independent hosts, and
confirmed by a working prototype during Gate 2.

# 3. Gate trail

Gate 0: the measurement campaign (per-opcode timing at known depths,
the memory path isolated, the build-cost arithmetic verified).
Gate 1: `specs/dispatch_index_semantics.md`.
Gate 2: two independent reviews, the second blind and prototyping;
both PASS WITH CONDITIONS; 30 merged conditions applied to ADR-0018;
both archived verbatim in `docs/`.
Gate 3: the escalated subagent.
Gate 4: full-opcode-space behavioural identity, the timed guest
re-measured, `verify` in **both** Debug and Release.
Gate 5: frozen 2026-08-24. Target: N/A (host-side; the `.bss` analysis
for the Raspberry Pi 4 is recorded in ADR-0018 Decision 11, and what a
future target release must confirm is listed in `target/`).

# 3b. Gate 4 results, verified independently

Run in the orchestrating session from clean build directories, not
accepted from Gate 3's report:

- **Debug**: 0 warnings; `verify` **25,356 [PASS] / 0 [FAIL]**.
- **Release**: 0 warnings; `ctest` **120/120**.
- **`k_opcode_table` byte-identical to `HEAD`** — 137,308 bytes both
  sides, compared programmatically, not asserted.
- Zero-diff on every protected file; `g_dispatch_index` confirmed a
  local `.bss` symbol.
- **Timed guest, measured here: 15.339 s → 0.773 s**, i.e.
  **2.477x → 49.139x real Amiga speed**, with **26,916,013 steps and
  134,782,605 colour clocks bit-identical** to the pre-change run.

Gate 3's own discipline is worth recording: it wrote the acceptance
tests FIRST, against the unchanged linear-scan dispatcher, establishing
a green baseline before a line of implementation existed — and then
**proved the tests can fail** with three mutants (one corrupted entry
out of 44,944, caught at the exact opcode; a `match`-outside-`mask` row
with the guard intact, which fails the guard while identity still
passes, exactly as Decision 6 specifies; the same row with the guard
removed, which breaks identity at `0x0E04`, turning dead code into live
dispatch). That last mutant demonstrates Decision 6's whole point
rather than arguing it.

# 3c. Deviations recorded (rule 14, §7.2)

1. Gate 3 ran on the escalated Opus subagent as Gate 2 decided; no
   fallback was needed.
2. `CMakeLists.txt` gained two things beyond "the new suite only": the
   committed benchmark's build target (deliberately not
   `EXCLUDE_FROM_ALL`, so an ordinary build keeps it warning-clean —
   R0364 exists precisely because a Release-only warning went
   unnoticed), and the R0365 identity assertion added to the existing
   `timed68k` target rather than to `verify`, so the mandatory gate
   acquires no dependency on the cross toolchain or a minute of wall
   clock.
3. The acceptance suite `#include`s `src/machine/am_cpu.c`, because
   `k_opcode_table` is file-static and the identity test must call the
   first-matching row's handler. It never reads `g_dispatch_index` or
   its guard — every assertion goes through observable behaviour
   (ADR-0018 Decision 10, §15.7).
4. **Two measurement defects were found in the inherited benchmark and
   fixed**: A7 was never reset between iterations, so stack-touching
   opcodes walked out of chip RAM into unmapped space — which is
   UNCONDITIONED and therefore *cheaper* — and **under**-reported their
   cost; and the first opcode measured paid a host frequency-ramp
   warm-up. Both are written into the benchmark's own header. The
   ADR's six published points are stack-neutral and unaffected.

# 4. What Gate 2 changed

Both reviews returned PASS WITH CONDITIONS and the architecture stood.
Four corrections mattered:

1. **A measurement of mine was wrong in the posture that counts.** The
   3.1 ns opcode fetch was measured with no bus attached; with the bus
   attached — the way the machine runs — it is **10.4 ns**. So the
   memory path was not "eliminated as a candidate", it was
   mis-measured, and it becomes ~90% of the cost once the scan is gone.
2. **The headline number was overstated and under-qualified.**
   Projected ~70x; the blind review's prototype **measured 50.5x**, on
   the most scan-unfavourable workload in the repository. Restated with
   build, host and workload, as R0363 requires.
3. **The wrong ADR was named as amended.** ADR-0017 Decision 6 is the
   decision actually in force and it was ratified; amending only
   ADR-0007 would have let one approval do two jobs silently.
4. **§16.3 was never engaged.** This introduces the machine model's
   first file-scope mutable object — verified: today there are zero.

# 5. Registered, not resolved

- After R0365, ~90% of per-instruction cost is one bus-charged
  `am_memory_read16`. Any further speed is an ADR-0015 access-path
  question, not a dispatch question (§24.3).
- A future savestate restoring an `am_cpu_t` into a fresh process would
  bypass the index build and make every opcode report
  `NOT_IMPLEMENTED` silently (ADR-0018 Decision 5, §24.3).
- Alternative E's reopen trigger: if a Raspberry Pi 4 measurement after
  the Custom Chipset milestone cannot hold 50 Hz, threaded dispatch
  returns as a §4.5.1 Historical Fidelity question, not a rank-5 one.
