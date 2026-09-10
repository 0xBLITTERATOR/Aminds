# ADR-0024 — E-synchronized CIA access

- **Status:** **RATIFIED** by Francesco in writing, 2026-08-28 — **Amendment A1 (R0451, the autovectored acknowledge as an ESYNC cycle) PROPOSED 2026-09-10; see the end of this document.** Originally ratified ("ok
  ratifica"), after his own three-check pre-ratification verification
  (executed per-phase test all five phases; the sweep re-run
  confirmed against the transfer-at-anchor shape by two independent
  executions; the entry-bias recording gap closed in the H-6 row in
  the same act). History: revision 2 + condition pass; the Gate 2
  re-attempt returned PASS WITH CONDITIONS — eight conditions, none
  decision-moving, applied same day; the reviewer independently
  verified the Appendix B decode and re-counted both figure axes. Revision 1
  FAILED its Gate 2 (five blockers: no Gate 1 artifacts; the wrong
  ADR named as amended; Appendix B unconsulted while sitting in the
  cached PDF as scanned pages; the transfer point silently moved
  5..9 CCK from its historical instant; CC-10 justified by a false
  equivalence claim). This revision applies all thirteen conditions.
  The scanned Appendix B was decoded and READ this session (research
  record F-ES2…F-ES6) — it sources the worst case, the latch
  instant, and the IACK cycle's E-synchronization. Gate 2 re-attempt
  before freeze; ratification Francesco's.
- **Date:** 2026-08-27
- **Release:** R0408 (single release; Gate 3 on Opus per rule 13 —
  bus timing path).
- **Amends:** three controlled redefinitions under **§24.2**, the
  shape ADR-0016 D2 itself used (re-attempt condition 1 added the
  third and the section citation):
  1. **ADR-0016 Decision 1** — the two CIA-window rows of the
     normative table change class.
  2. **ADR-0016 Decision 3** — the class set
     `{ARBITRATED, UNCONDITIONED}` gains `ESYNC`, and D3's invariant
     "what the class changes is only whether the eligibility loop
     runs; the debt, the transfer and the accounting are identical"
     is redefined to "…identical **for the two original classes**;
     ESYNC derives its debt from the master clock's E phase and
     settles it before the transfer".
  3. **ADR-0015 Decision 4** — "a granted word cycle performs its
     transfer at the grant CCK and then elapses two CCK" is
     redefined for ESYNC cycles only (transfer at the anchor, full
     duration elapsed first); an obligation **created by revision
     2's own fidelity fix**, not inherited. Code echo named:
     `am_bus.h`'s `cycle_cck_debt` block ("0 or 2"; "the observable
     trace is identical either way") joins the site list — both
     statements go stale for ESYNC. ADR-0015 D4's normative reset
     example (cck == 20) is unaffected: reset fetches ROM,
     UNCONDITIONED. **ADR-0022 D7 —
  consumed** (second successor release: H-M4 + H-6's residual).
  **H-M4 — discharged.** The §24.3 access-timing debt disclosed by
  ADR-0022/0023 is **repaid**. X-C7 is NOT amended — but its
  situation changes: see Decision 5.
- **Ground truth:** R0408's research record — F-ES1 (Figure 10-6's
  best case, extracted from the UM text layer: 20 half-states = 10
  clocks = 5 CCK) now corroborated by **Appendix B read in full**
  (F-ES2…F-ES6: best 10 / worst 19 clocks in prose AND printed
  axes; "the data is latched as E goes low internally"; the cycle
  length "entirely dependent on the relationship of the assertion of
  VPA to the E clock"; the IACK completes "a normal M6800 read
  cycle"), §4.1.1's S4 sampling and S6 latch clauses, §10.11 Note 2
  (E falls at S6's falling edge), §3.7's free-running E and 10-clock
  period, node014E's Φ2-high response window, F-CC2.

## Context

Since R0406 the CIA registers are live but their pages still cost an
UNCONDITIONED 2 CCK per access — the debt both prior ADRs classified.
The real access is a VPA/E-synchronized peripheral cycle whose length
is "entirely dependent on the relationship of the assertion of VPA to
the E clock" (F-ES3). R0407's interrupt suites were written
ordering-only precisely so this release could land without rewriting
them.

## Decisions

1. **A third bus access class: `AM_BUS_ACCESS_ESYNC`.** The two CIA
   windows move to it (ADR-0016 D1's rows; region kind stays
   DEVICE). UNCONDITIONED = fixed 2 CCK; ARBITRATED = grant-gated;
   ESYNC = duration derived from the master clock's E phase at cycle
   start.

2. **The cost function — now sourced at both ends:** an ESYNC cycle
   completes at the next E-period **anchor**; its duration in CCK is
   `5 + ((5 - (cck % 5)) % 5)` — the one C-safe spelling, carried
   exclusively (Gate 2 F-13, re-measured at the re-attempt: the
   modular spelling `(0 - phase) mod 5` under C unsigned semantics
   is wrong at **four of five phases** — 2^32 ≡ 1 mod 5 makes it
   compute `(1 - phase) mod 5` — not merely at the worst case). Range **5..9 CCK** = 10..18 CPU clocks;
   best case 10 clocks is F-ES1/F-ES4 (two independent sources);
   hardware's worst case **19 clocks is now printed** (F-ES5), and
   the model's reachable worst is 18 — see CC-11.

3. **Convention CC-11 — the E-to-CPU-grid parity** (replacing rev
   1's wrong "granularity approximation" row): machine time is
   quantised to CCK = 2 CPU clocks by **ADR-0013 Decision 1** — the
   load-bearing reason (re-attempt condition 5; the
   even-published-totals rule is true but derivative) — so every bus
   cycle starts on the even clock grid and only 5 of E's 10 clock
   phases are reachable. **CC-11 fixes E's edges on the even grid**;
   under it the per-phase durations {10, 18, 16, 14, 12} clocks =
   {5, 9, 8, 7, 6} CCK are **exact** — one of the two physical
   alignments realized, not both approximated. The odd alignment
   would add exactly 1 clock to every access. **CC-11 is PERMANENT,
   and that is its strength**: §3.7's ring counter "may come up in
   any state" at every power-on, so no fixed A500 parity exists to
   discharge against — and precisely therefore **no historical
   software can depend on any particular phase**, which makes the
   fixed choice compatibility-safe by the source's own physics
   (§17.6's justification, stated). No discharge trigger; saying so
   plainly is the §24.3 resolution (the CC-3 precedent).

4. **The transfer point moves to the anchor — the release's own
   fidelity decision** (Gate 2's blocking F-4, resolved in favour of
   fidelity): the ESYNC cycle's cost is **settled before the storage
   transfer**, so the transfer occurs at the anchor — the model's
   encoding of "the processor latches the peripheral data in state 6
   … and E goes low at this time" (F-ES3) and "the data is latched
   as E goes low internally" (F-ES2). A CIA read returns the value
   as of the cycle's END; a write takes effect there — up to 9 CCK
   (one to two E ticks) later than rev 1's transfer-at-grant, which
   is exactly the skew that would otherwise have moved every
   Kickstart-era timer poll. **Residual, classified (§17.6/§24.3):**
   the other classes keep their pre-existing ≤2-CCK transfer-at-grant
   skew, now NAMED (it predates this release and changes no
   behaviour); and the S6-vs-S7 half-clock (latch one half-clock
   before E's fall) rounds to the anchor under CC-11 — impact below
   one CCK, resolution: none available above sub-CCK time.
   **CC-12 — the anchor-tick ordering (re-attempt condition 2):**
   under this decision every CIA access completes exactly on an E
   boundary — the same CCK the E tick fires on. The model's order is
   fixed by `enter_one_cck` (tick before transfer): **an anchored
   read returns the POST-tick value**. Which Φ2 edge the 8520
   actually counts on is unsourced (node0146 says only "counts 02
   pulses"), so this ordering is a numbered convention, disclosed
   beside the half-clock residual: if hardware latches before the
   decrement, every CIA counter read is one tick high, uniformly.
   Reversible at one call-order site; discharge: an 8520 edge
   source or hardware evidence.
   **Accounting:** the instruction's documented total is still
   charged in full with the E-wait composing on top, never inside —
   the same rule R0353's suites assert for arbitration waits (Gate 2
   F-7 verified the composition; the `granted_cck` comment and the
   X-C6 note in `am_bus.c` are corrected to read against the nominal
   quantity they now name).

5. **The interrupt entry keeps X-C7's printed constant — now as a
   DISCLOSED DEVIATION, not an evidence gap** (rev 1's D4 rewritten;
   Gate 2 F-3/F-11). Appendix B settles what rev 1 said was
   unavailable: the autovectored IACK "completes a normal M6800 read
   cycle" (F-ES6, Figure B-6) — the entry IS E-synchronized on
   hardware. Two authorized sources now stand in tension: the PRM's
   Table 8-14 *[Correction, 2026-09-10 (R0451 Gate 0, F-IA4): the table is
   the MC68000 **User's Manual's** Table 8-14 (§8.12, p. 8-11); the PRM
   has no execution-time tables. And there is no tension between two
   sources: the table's figure is conditional on a four-clock acknowledge
   (its footnote) and the same manual's §8 opening rule says the wait
   states of a longer cycle are added to the total — a conditional figure
   and its condition compose (40 + L clocks). See Amendment A1 below.]*
   prints 44(5/3) as the entry's total (X-C7's ratified
   basis, four-clock-acknowledge footnote disclosed), and the UM's
   Appendix B makes one of those cycles phase-variable. **Decision:
   the model keeps the printed constant this release**, recorded
   under §24.3 with all three fields: *explanation* — changing the
   entry's cost is out of this release's scope (§6.5) and overturns
   a ratified convention on which every timing suite since R0353
   rests (a Development Convenience consideration, NAMED as such and
   subordinate to the evidence argument, per §7.3); *impact, with
   its sign* (re-attempt condition 6) — the deviation is
   **one-sided, never symmetric**: Table 8-14's 44(5/3) assumes a
   four-clock acknowledge (ADR-0013's own note) and X-P16 records
   that the model performs no acknowledge cycle at all, while
   hardware's autovectored acknowledge is an E cycle of 10..19
   clocks — so **the model is short by 6..15 clocks (3..7.5 CCK) on
   every autovectored entry, always in the same direction**, a bias
   that accumulates in interrupt-heavy code rather than averaging
   out; *resolution* — a dedicated release makes the entry's IACK
   cycle ESYNC, reusing this mechanism unchanged.
   **H-6 disposition:** the data-access half is discharged HERE; the
   IACK half is now source-answered (F-ES6) with the model's
   deviation disclosed — the milestone H-6 row records both. R0353's
   own frozen record named "an E-clock model built for the CIAs" as
   a discharge path; that narrowing is recorded in the milestone
   state and this release's document (the frozen R0353 folder is not
   edited, §11.2).

6. **One spelling of the E period** (Gate 2 F-9): a shared
   `AM_TIMING_E_PERIOD_CCK` (= 5) joins `am_timing.h`, and BOTH
   consumers — the chipset tick's E derivation (R0406's `% 5`) and
   the bus's ESYNC cost — use it. The bus does not learn the
   chipset's rule; both learn the clock's.

7. **H-7 disposition** (Gate 2 F-10): recorded deferral, again with
   its reason — the IPL sample point needs intra-instruction
   sampling granularity to matter, and R0408 adds none (the ESYNC
   cost changes cycle DURATIONS; the poll still samples at the
   boundary). H-7's re-read moves to the bus-trace/Visual68000
   track, where intra-instruction evidence first exists. The
   milestone row updates.

## Alternatives considered

- **(A) Model per-CPU-clock (10-phase) durations.** Rejected:
  requires sub-CCK machine time — a Master Clock change (§6.5) for a
  refinement below the machine's resolution; CC-11 makes the
  even-grid model exact rather than approximate.
- **(B) Keep UNCONDITIONED with a fixed 5-CCK cost.** Rejected: the
  phase-dependence is now doubly sourced ("entirely dependent on the
  relationship of the assertion of VPA to the E clock"); a fixed
  cost is the silent wrong constant §7.2 forbids.
- **(C) Amend X-C7 now.** Rejected — Decision 5's §6.5/§7.3
  reasoning, with the Development Convenience component named and
  subordinated; the deviation is disclosed instead of the change
  smuggled.
- **(D) Transfer at grant (rev 1's silent shape).** Rejected —
  blocking F-4: it moves every CIA read/write up to two E ticks from
  its historical instant, precisely the class of skew Kickstart-era
  timer polling would hit as intermittent misbehaviour.

## Consequences

- The two CIA rows change class; every CIA register access costs
  5..9 CCK by phase. **Named casualties:** `test_memory_map.c:561-565`
  (the 2-CCK figure becomes 8 — phase 2 at that point) and its two
  order-dependent neighbours (:570, :574), pinned deliberately.
  **Attribution, corrected (re-attempt condition 3):** the
  124-target sweep was measured on REVISION 1's shape
  (cost-at-grant); revision 2 moves the transfer instant, which
  changes values read, never totals (the re-attempt reviewer traced
  the exposed cases: costs carry by construction, the two most
  exposed suites survive structurally) — **Gate 3 re-runs the full
  sweep against the transfer-at-anchor shape before it closes**, and
  the spec binds it.
- `am_bus.c` gains the class branch at the granted-cycle point (the
  reviewer verified `bus->timing->cck` there IS the cycle-start
  CCK), the settle-before-transfer path, and **two further edits
  named** (Gate 2 F-8): the `cls` validation guard (ADR-0016 D3:
  values outside the enumeration are rejected, never defaulted) and
  the class doc block in `am_bus.h` (whose invariant sentence and
  "until the E clock exists" note both go stale).
- **The bus trace learns the E wait — three contracts settled HERE**
  (re-attempt condition 4; they are Gate 2's, not Gate 3's):
  (i) `waits` is H-3's observable ("denied before the grant") and is
  NOT overloaded — a **sibling `uint16_t` field taken from the
  record's `reserved` word** carries the E wait; (ii) the record
  stays **exactly 24 bytes**, with the `reserved` invariant restated
  (the remaining reserved half asserted zero) and the size test
  updated; (iii) `rec->cck` keeps its documented meaning — machine
  time AT the transfer — so the record is written **after** the
  wait. Also stated: `cpu_word_cycles++` sits **before** the wait
  (the grant happened; ADR-0015 D6's a-grant-cannot-be-uncharged
  posture), and `cycle_cck_debt` is 0 on return from an ESYNC cycle.
- **Long accesses specified** (Gate 2 F-16): a 32-bit CIA access is
  two word cycles; the second starts at the anchor and always costs
  exactly 5 CCK — a stated, asserted invariant.
- No new state anywhere: the cost is computed from `cck`, the
  determinism surface is unchanged.
- No oracle covers E cycles; purpose-built tests assert the
  per-phase table (all 5 phases), the transfer-at-anchor observable
  (a read taken mid-wait returns the anchor-instant value — e.g. a
  timer counter that decrements during the wait is read
  post-decrement), the long-access invariant, boundary composition,
  and the R0407 suites' survival.

## Future implications

- The dedicated entry-timing release (Decision 5's resolution path)
  makes the IACK cycle ESYNC and re-derives the entry total against
  Table 8-14's footnote.
- Agnus's ARBITRATED world and ESYNC compose on one bus (different
  windows; a CIA access never contends for chip-RAM slots).
- CC-11 is permanent by its own §3.7 physics; I-5 (the anchor, see
  design §1) is sourced and carries the half-clock rounding and
  CC-12's ordering as residuals. **CC-10's disposition, for the
  ledger** (re-attempt condition 8): retired unratified at the rev 2
  condition pass, superseded by the sourced I-5 — the number is not
  reused, hence the CC-9 → CC-11 gap.

---

## Amendment A1 (R0451, PROPOSED 2026-09-10) — the autovectored interrupt acknowledge as an E-synchronized cycle

**Status:** PROPOSED (Gate 1 of R0451). Blind Gate 2 (`gate-architecture-review`,
Opus — escalated under rule 13 at Gate 0: a new bus-cycle kind on the
timed bus path, and a ratified convention overturned) pending;
ratification Francesco's — **including, explicitly, the revision of nine
assertions in a frozen release's suite (A1.6), which is the edit of a
frozen document and needs his approval.** Evidence:
`releases/R0451_IACK_ESYNC/docs/research_gate0.md` (F-IA1…F-IA9) and
`docs/blast_radius.md` (measured on a scratch implementation, never on
the branch).

### A1.1 — Why

D5 kept X-C7's printed 44(5/3) as the entry's whole cost and disclosed the
one-sided deviation (the model performs no acknowledge; hardware runs an
E-synchronized one), with this exact resolution named. H-6's trigger
("no later than the Historical Boot milestone opens") fired on
2026-09-10. The sources (F-IA1–F-IA3, all in the MC68000 User's Manual):
the autovectored acknowledge is a CPU-space, word-strobed read that VPA
turns into an M6800 read cycle (UM p. 5-9, p. 5-10, Appendix B p. B-4) of
10..19 clocks depending on where VPA falls against E (Figures B-4/B-5; B-6
draws one 14-clock instance); Table 8-14 (§8.12, p. 8-11) prints the
entry's 44(5/3) with the footnote "The interrupt acknowledge cycle is
assumed to take four clock periods", and Section 8's opening rule (p. 8-1)
adds a longer cycle's wait states to the total — so the hardware entry is
**40 + L clocks**. This mechanism (D2's cost, D3's parity, D4's anchor and
accounting) already computes exactly that once the acknowledge is one
granted ESYNC word cycle (measured: 20 + dur CCK, plus a slot-parity CCK
when the anchor falls odd — H-3).

### A1.2 — The decisions

1. **D5 re-decided: the entry performs the acknowledge.** At an
   autovectored interrupt entry the CPU performs ONE timed word read in
   CPU space, class ESYNC (D2's cost function unchanged), at address
   `$FFFFF0 | level << 1` (UM p. 5-10 and p. 3-4: A3–A1 carry the level,
   all other address lines high; the MC68000 has no A0 pin — the recorded
   address's bit 0 is 0 by representation). No data is transferred (the
   vector number is generated internally, p. 5-10), so D4's transfer at
   the anchor is vacuous for this cycle; its duration and its end instant
   are what it contributes.
2. **The new entry point (the one new interface).** The acknowledge's
   address lies in ADR-0016's System ROM row; reaching D2 through the
   address map would make it a 2-CCK ROM read — silently the wrong class
   (F-IA7). A new memory-module function `am_memory_iack_cycle(memory,
   level)` issues exactly one timed word cycle, class ESYNC, **no window
   resolution and no storage transfer**, a no-op when no bus is attached
   (the bench posture every accessor has), with the accessors' failure
   contract. ADR-0015 D13's guarantee holds (the CPU still makes no
   storage-sextet call) and `tests/check_bus_discipline.sh` passes
   unchanged (measured). **ADR-0016 gains a one-line controlled
   extension, annotated in place: CPU space is not a window.** The
   acknowledge cannot select a CIA (A23–A21 are 111, not 101 — AHRM
   node014B; UM p. B-5's VMA caution), so it has no CIA side effect.
3. **The accounting is D4's, unchanged; X-C7 is re-based, not replaced.**
   The published cell stays Table 8-14's `44(5/3)`; the acknowledge is one
   of its five counted reads, its nominal 2 CCK inside the 22 and its
   `(dur − 2)` on top — the machine charges `20 + dur` (+ any slot wait),
   the manual's `40 + L`. X-C7's kind stays **CONVENTION** while the
   acknowledge's placement (A1.2.4) is itself a convention; ADR-0015 D10's
   X-C7 entry is annotated in place ("re-based by ADR-0024 A1: the printed
   figure with its footnote's condition now modelled").
4. **Placement convention C-IA1 — the acknowledge at the entry's start
   (P0).** Figure 5-11 orders a "STACK PCL" step, then the acknowledge,
   then the remaining stacking and the vector fetch, but its two layers
   disagree about the interval before the acknowledge, so the OFFSET is
   not sourced (F-IA5). The model performs the acknowledge first, at the
   boundary, and keeps its existing order after it (the vector read, then
   the pushes — ADR-0015's recorded deviation from hardware's
   push-first order, unchanged). P0 is chosen as the smallest change: it
   inserts one cycle and moves nothing else. The alternative P1 (after
   the vector read) was measured: the same blast radius, different
   per-entry values (Kickstart 1.3's display-enable at frame 394 at P0,
   395 at P1). **Trigger:** bus-trace evidence of the entry's cycle order
   (the Visual68000 track, where ADR-0015 already parked it); owner:
   R0451 / the CPU-validation track.
5. **HYP-VPA1 numbered — the premise every ESYNC cycle carries.** UM
   p. B-4: when VPA is asserted "as soon as possible following the
   assertion of AS … it is recognized on the falling edge of S4 … The only
   wait states inserted are those required to synchronize with the E
   clock." D2's cost is exactly this case. No authorized source says when
   the A500 asserts VPA — for a CIA access or for the acknowledge (the
   AHRM is silent, F-IA6). The premise has been implicit in every CIA
   access since R0408; it is now **numbered HYP-VPA1** (HYPOTHESIS), its
   impact one-sided (a later VPA would lengthen every ESYNC cycle by the
   same delay). **Trigger:** an authorized A500 source for the VPA decode
   timing, or bus-trace evidence; owner: the CPU-validation track.
6. **The named casualty — nine assertions of R0353's frozen suite.** The
   change moves exactly one `verify` command (of 167):
   `test_machine_boundary_poll` (R0353), 9 of its 135 checks — each an
   exact assertion of X-C7's 22 CCK or of the entry's five bus cycles
   (measured: +4..+6 CCK per probed entry, +1 bus cycle, every value
   explained by `20 + dur(cck mod 5) + slot wait`). **No golden moves**
   (none of the 66 records an interrupt entry; every golden consumer and
   every frozen guest takes zero acknowledges). Gate 3 re-derives the
   nine expected values from the rule, not from observed output, as
   ADR-0024's own named casualties were ("`test_memory_map.c:561-565` …
   pinned deliberately"). **Editing a frozen release's suite requires
   Francesco's explicit approval (Manifest §11.2); ratifying this
   amendment is that approval, and he may withhold it** (then the release
   stops and D5 stands).
7. **X-P16's acknowledge half discharged; the remainder stated from
   measurement.** With the acknowledge the entry performs 3 reads + 3
   writes (the acknowledge, the two vector reads, three pushes) against
   the documented (5/3); the handler-prefetch pair is the remainder
   (ADR-0035's "(4/3)" wording is annotated from the measurement: the
   shipped entry performs 2 reads + 3 writes today).
8. **The trace representation.** The bus trace has no function-code field;
   an acknowledge record is identified by the pair (address `$FFFFFx`,
   class ESYNC), which no memory access can produce (every ROM read is
   class UNCONDITIONED). Recorded as a decision, not a hypothesis.

### A1.3 — Alternatives considered

- **Keep D5 (the status quo).** Rejected: H-6's trigger fired; the bias is
  one-sided and accumulates in interrupt-heavy code (Kickstart 1.3: 1,064
  entries in 20 s).
- **A fixed average acknowledge cost added to X-C7.** Rejected: the real
  cost depends on the E phase at the cycle; an average is neither
  deterministic-faithful nor sourced.
- **Performing the acknowledge through the address map.** Rejected: a
  2-CCK ROM read — the wrong class (A1.2.2).
- **Placement P1** (after the vector read). Measured; not chosen (A1.2.4).
- **A new ADR.** Rejected: D5 named this resolution and the mechanism is
  this ADR's; the one new interface exists only to reach D2.

### A1.4 — Consequences

Host-only: no golden moves; the three frozen guests and `execution68k`
are unaffected (zero acknowledges); Kickstart 1.3 reaches the hand screen
at the same frame and pixel-identical (uncontended entries 22.08 → 27.22
CCK on average; < 0.01 % of machine time); no measurable wall-clock
effect. Gate 3's stale-site list is the Gate 0 repository sweep
(`blast_radius.md` §7: `am_cpu.c`'s X-C7 block and publication comment,
`am_machine.c` clause (ii), the `am_cpu.h`/`am_machine.h`/`am_bus.h`
contracts, the new `am_memory.h` entry point, the narrations in five test
files, CMake's R0353 label, and the annotations in ADRs 0012–0016, 0022,
0023, 0035); closed state files are not edited. Register: H-6
DISCHARGED at Gate 5; C-IA1 and HYP-VPA1 enter with owners and triggers.
