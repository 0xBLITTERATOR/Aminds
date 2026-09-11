# ADR-0024 — E-synchronized CIA access

- **Status:** **RATIFIED** by Francesco in writing, 2026-08-28 — **Amendment A1 (R0451, the autovectored acknowledge as an ESYNC cycle) PROPOSED 2026-09-10, revision 4 2026-09-11; see the end of this document.** Originally ratified ("ok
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
   Table 8-14 prints 44(5/3) as the entry's total (X-C7's ratified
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

   > **Corrections, 2026-09-10/11 (R0451, Gate 0 F-IA4 and Gate 2
   > attempt 1 B-1), and status under Amendment A1.** (a) "the PRM's
   > Table 8-14": the table is the MC68000 **User's Manual's** Table 8-14
   > (§8.12, p. 8-11); the PRM has no execution-time tables. (b) "Two
   > authorized sources now stand in tension": they do not. The table's
   > figure is conditional on a four-clock acknowledge (its footnote),
   > and the table counts the acknowledge among its five reads, so the
   > same manual's Section 8 rule, that a longer cycle's wait states are
   > added to the total, composes with it: 40 + L clocks (A1.1 gives the
   > reading and its bridge). (c) "(… not edited, §11.2)": Manifest §11.2
   > is the authority order after a freeze. The rule that frozen
   > artifacts are not modified is **§36.2** (with §24.2 for a controlled
   > redefinition). (d) Status: this decision is **re-decided by
   > Amendment A1** (the entry performs the acknowledge; X-C7
   > discharged), and the H-6 disposition above is superseded by it —
   > effective at A1's ratification; until then A1 is PROPOSED.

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

## Amendment A1 (R0451, PROPOSED 2026-09-10, revision 4 2026-09-11) — the autovectored interrupt acknowledge as an E-synchronized cycle

**Status:** PROPOSED, revision 4 (Gate 1 of R0451).

**Review.** Blind Gate 2 (`gate-architecture-review`, Opus), escalated under
rule 13 at Gate 0: a new bus-cycle kind on the timed bus path, and a ratified
convention overturned.
- Attempts 1, 2 and 3 returned FAIL, bounded
  (`releases/R0451_IACK_ESYNC/docs/gate2_review_attempt1.md`, `…attempt2.md`,
  `…attempt3.md`). The design was endorsed each time; attempt 3's two
  blockers were a wrong finding label and a wrong freeze commit.
- This revision applies every finding of the three attempts, with one exception:
  attempt 1's optional M-8 (committing image crops of the scanned manual
  pages) is **declined**. The quotations are verbatim with page and figure
  locations, and the committed tools (`evidence/tools/pdf*.py`, R0408's
  `g4dec.py`) re-derive them from the public PDF, whose sha256 is recorded.

**Ratification** is Francesco's, and five decisions inside it are named for
him (A1.6).

**Evidence:**
- `releases/R0451_IACK_ESYNC/docs/research_gate0.md` (F-IA1…F-IA9);
- `docs/blast_radius.md`, measured on scratch implementations that never
  touch the branch (`evidence/scratch_iack.diff`; revision 2's EXACT variant
  `evidence/scratch_iack_rev2.diff`);
- `verify` and Kickstart 1.3 re-measured on `main` at `246fe66c`/`633cf84e`
  (the same code).

**Amends** (§24.2, controlled redefinitions; the shape of this ADR's own
header). Each passage listed is annotated in place at Gate 3 with the
content given here (D5's annotation is already in place):

1. **ADR-0024 D5** (the entry keeps X-C7's printed constant) is re-decided
   by A1.2.1:
   - its **H-6 disposition** is superseded: the IACK half is repaid, not
     merely source-answered;
   - its closing citation "(… not edited, §11.2)" is corrected to §36.2 (the
     Corrections block below D5).

   **ADR-0024 D1** (ESYNC's membership) is no longer "the two CIA windows"
   alone: the acknowledge is an ESYNC cycle reached outside the map
   (A1.2.2). **Alternative (C)** ("Amend X-C7 now") is marked "taken by A1".
2. **ADR-0013 D3** (`:253-263`) and **ADR-0015 Consequences** (`:447-450`),
   the accuracy classification:
   - exception-entry duration stays **event-accurate** (§17.6);
   - its ground changes: it no longer rests on H-6, and now rests on C-IA1
     (the acknowledge's placement), HYP-VPA1 (VPA's timing) and CC-11 (the
     even-clock grid), together with H-3 (the slot-parity CCK the entry can
     carry, A1.2.3) and H-7 (the poll boundary it starts at), which remain
     from ADR-0015's list;
   - the annotation says so, so that "H-6 DISCHARGED" is never read as a
     claim of cycle accuracy.
3. **ADR-0015 D3** (`:208-209`): "the six existing accessors … the CPU's
   bus-cycle path". The CPU's timed path gains a seventh entry,
   `am_memory_iack_cycle`, which is timed, has no window and moves no data.
4. **ADR-0015 D10** (`:360-388`), the X-C7 entry: "X-C7 DISCHARGED by
   ADR-0024 A1 (R0451): Table 8-14's cell published EXACT, its footnote's
   condition now modelled (40 + L); H-6 repaid". The number X-C7 is not
   reused.
5. **ADR-0015 Future Implications** (`:472-475`): "totals unaffected" is no
   longer true of the interrupt entry. The entry's internal cycle order now
   decides the acknowledge's E phase, and so the entry's total (C-IA1).
6. **ADR-0016 D1, U1** (`:155-163`: "each cycle resolves its own masked
   address against the table") and **D2** (`:165-167`: "One shared resolver
   feeds all twelve accessors … timing class, per 16-bit cycle"). A
   one-line controlled extension is added: **CPU space is not a window.**
   - The one CPU-space cycle the A500 issues, the autovectored acknowledge,
     is performed outside the table by `am_memory_iack_cycle`.
   - Its class is fixed by the cycle's termination (VPA), not by its
     address.
   - The table's rows, frozen by Francesco on 2026-09-02 (`:122-141`), are
     **untouched**.
7. **ADR-0014 D2** (`:155-157`) and **Consequences** (`:286-288`):
   "interrupt entry is excluded until H-6 is resolved … the mapping in
   Decision 2 is extended there". H-6 resolves here, but **the mapping is
   not extended**. `am_cpu_raise_exception` still publishes nothing for
   vectors 24–31, because the entry path publishes the Interrupt cell
   itself, as it has since R0353. Now it publishes it as EXACT (A1.2.3).
8. **ADR-0012** (`:388-392`): "the interrupt-acknowledge bus cycle … out
   of scope by construction — each requires machinery … that does not
   exist". The machinery now exists and the cycle is performed (A1.2.1).
9. **ADR-0035 D4/D5** (`:155-160`, `:175-176`), X-P16's "reaches (4/3)":
   annotated from the measurement (A1.2.7).
10. **Code-comment sites** (added to `blast_radius.md` §7):
    - `am_memory.c`'s file header (`:11-37`: "the six public accessors … the
      CPU's TIMED bus-cycle path", and the CIA rows as ESYNC's only
      members);
    - `am_machine.c:317-319` ("its frame pushes and vector read already ran
      as timed bus cycles through the six accessors");
    - `include/aminds/am_memory.h:41` and `:458` ("THE SIX ACCESSORS BELOW
      ARE THE CPU'S BUS-CYCLE PATH", the public echo of ADR-0015 D3), and
      `:331-332` (`am_memory_attach_bus`: "turning the six accessors below
      into the CPU's timed bus-cycle path");
    - `am_memory.c:935` (the banner "The six timed accessors - the CPU's
      bus-cycle path").

    The full sweep of that premise, with a disposition for every hit, is
    `evidence/verify/rev4_six_accessor_sweep.txt`: 98 hits, of which 9 are
    stale sites listed here, 70 are the `--wrap` harnesses (A1.7), and the
    rest are unaffected or false hits.
11. **Not amended, recorded so every sweep hit has a disposition.**
    ADR-0022 (`:342`, `:385`, `:472`) and ADR-0023 (`:299`) mention H-6.
    Each is a forward statement that the E-synchronized release closes H-6's
    residual. ADR-0024 D5 fulfilled the data-access half and A1 fulfils the
    acknowledge half, so no annotation is needed.

### A1.1 — Why

D5 kept X-C7's printed 44(5/3) as the entry's whole cost. It disclosed the
one-sided deviation (the model performs no acknowledge, while hardware runs
an E-synchronized one) and named this exact resolution. H-6's trigger ("no
later than the Historical Boot milestone opens") fired on 2026-09-10.

**The sources** (F-IA1–F-IA3, all in the MC68000 User's Manual, used under
the project's standing §4.3.1 disclosure for the UM: R0325's research
record, row S2):
- **What the cycle is.** The autovectored acknowledge is a CPU-space,
  word-strobed read (UM p. 5-9 and p. 5-10). VPA turns it into an M6800
  read cycle (Appendix B, p. B-4) of 10..19 clocks, depending on where VPA
  falls against E (Figures B-4/B-5; Figure B-6 draws one 14-clock
  instance).
- **What the table says.** Table 8-14 (§8.12, p. 8-11) prints the entry's
  44(5/3) with the footnote "The interrupt acknowledge cycle is assumed to
  take four clock periods".
- **The composition rule.** Section 8 opens (p. 8-1): "it is assumed that
  both memory read and write cycles consist of four clock periods. A
  longer memory cycle causes the generation of wait states that must be
  added to the total instruction times."

The bridge between the table's footnote and that rule is that **the table
counts the acknowledge among its five reads.** Three observations support
it:
- **§8.12's header** (p. 8-10) says the times "include the times for all
  stacking, the vector fetch, and the fetch of the first instruction of the
  handler routine". That accounts for 3 writes and 4 reads, so the fifth
  counted read is the acknowledge (`am_cpu.c`'s X-C7 block argues it the
  same way).
- **F-IA3's decomposition.** (5/3) is 8 cycles × 4 = 32 clocks, which leaves
  12 internal clocks. The MC68008's Table 7-15 leaves the same 12 on byte
  cycles.
- **The MC68010's Table 9-19.** Its footnote names the acknowledge among
  the cycles "assumed to take four clock periods". That footnote is the
  table's only contribution: its own cell leaves 10 internal clocks, not 12.

So the acknowledge is one of the memory cycles the section's rule speaks
of. A longer acknowledge adds its excess to the total, and the hardware
entry is **40 + L clocks**. This is a well-supported reading of passages of
one manual, not a sentence the manual prints. It is the reading this
amendment adopts.

This ADR's mechanism already computes exactly 40 + L once the acknowledge
is one granted ESYNC word cycle: D2's cost, D3's parity, and D4's anchor
and accounting (measured: 20 + dur CCK, plus any chip-bus slot wait,
A1.2.3).

### A1.2 — The decisions

1. **D5 re-decided: the entry performs the acknowledge.**
   - **The cycle.** At an autovectored interrupt entry the CPU performs ONE
     timed word read in CPU space, class ESYNC (D2's cost function
     unchanged), at address `$FFFFF0 | level << 1`. UM p. 5-10: the cycle
     "places the level of the interrupt being acknowledged on address bits
     A3–A1 and drives all other address lines high".
   - **Why the recorded address ends in 0.** The MC68000's address bus is
     A23–A1 (§3.1, p. 3-3, and Figure 3-1, p. 3-1). §3.1 states the
     acknowledge address for that bus: "address lines A1, A2, and A3 provide
     the level number of the interrupt being acknowledged, and address lines
     A23–A4 are driven to logic high". It names no A0. p. 3-4's "A23–A4 and
     A0 are driven to logic high" applies to the parts that have an A0 pin. The cycle is
     word-strobed (Figure 5-11's note, p. 5-10: "both data strobes are
     asserted"). Like every word cycle in this model, it is represented by
     its even word address, so the recorded bit 0 is 0 by representation.
   - **No data is transferred.** The vector number is generated internally
     (p. 5-10). D4's transfer at the anchor is therefore vacuous for this
     cycle. What the cycle contributes is its duration and the instant it
     ends.
2. **The new entry point (the one new interface).**
   - **Why it cannot go through the map.** The acknowledge's address lies in
     ADR-0016's System ROM row. Reaching D2 through the address map would
     make it a 2-CCK ROM read, silently the wrong class (F-IA7).
   - **What it does.** A new memory-module function,
     `am_memory_iack_cycle(memory, level)`, issues exactly one timed word
     cycle, class ESYNC. It performs **no window resolution and no storage
     transfer**.
   - **Its contract** is the accessors' contract:
     - a NULL memory is `AM_ERROR_INVALID_ARGUMENT`;
     - an uninitialised memory is `AM_ERROR_NOT_INITIALIZED`;
     - **a level outside 1..7 is `AM_ERROR_INVALID_ARGUMENT`**, rejected
       before time moves. It is never masked or clamped, which is the
       validation posture ADR-0016 D3 states for `cls` (asserted under its
       C7);
     - it is a no-op when no bus is attached (the bench posture every
       accessor has);
     - a bus failure is returned unchanged.
   - **What stays true.**
     - ADR-0015 D13's guarantee holds: the CPU still makes no
       storage-sextet call.
     - The acknowledge cannot select a CIA. A23–A21 are 111, not 101 (AHRM
       node014B; UM p. B-5's VMA caution), so it has no CIA side effect.
     - ADR-0016 gains the controlled extension of Amends item 6.
   - **The bus-discipline guard learns the new entry point.** Before this
     change, `tests/check_bus_discipline.sh` passed only because it could
     not see the function, which is a blind spot, not compliance.
     - Check (3) adds `am_memory_iack_cycle` to the pattern of timed
       accessors a participant may not call.
     - A new confinement check, shaped like check (4), sweeps
       `src/machine/*.c` with comments stripped and fails on any call
       outside `am_cpu.c`, the one legitimate call site. `am_memory.c`, the
       defining translation unit, is excluded. `tests/` is outside the sweep
       (A1.5's validation items call the function directly).
     - R0425 set the precedent for encoding a new memory entry point in this
       script (ADR-0035's Consequences).
3. **The accounting is D4's, unchanged. X-C7 is DISCHARGED: the cell is
   published EXACT.**
   - **The cell.** The published cell stays Table 8-14's `44(5/3)`. The
     acknowledge is one of its five counted reads: its nominal 2 CCK are
     inside the 22, and its `(dur − 2)` is on top.
   - **The charge.** The machine charges `20 + dur` plus any slot wait.
     That is the manual's `40 + L` under CC-11. The slot wait depends on
     where the anchor falls and what follows:
     - with the chip-RAM vector read and an anchor at an odd `hpos`, it is
       one H-3 parity CCK;
     - with the overlay asserted, the vector read is UNCONDITIONED and
       there is no wait;
     - under DMA load, `steal_wait` adds more.
   - **Why EXACT** (ADR-0014 D1 defines EXACT as "the documented cell or
     formula"):
     - The published values are the printed cell exactly.
     - The only ground X-C7 ever had for CONVENTION was that "the printed
       cell carries a footnote this machine does not satisfy"
       (`am_cpu.c:1419-1424`). A1 removes that ground: the footnote's
       condition is now modelled.
     - The E wait composing on top of a documented total is D4's rule for
       every CIA-accessing instruction since R0408, and those forms publish
       EXACT.
     - H-2's placement conventions sit under every EXACT form and have
       never made a cell CONVENTION.
     - X-P16's remainder is no ground either: ADR-0014 D5 publishes P-class
       forms EXACT, "totals unaffected".
   - **The precedent** is R0425's X-C1 → EXACT (ADR-0035 D5, `:168`).
   - **Named casualties.** Three kind checks, included in A1.2.6's set.
4. **Placement convention C-IA1: the acknowledge at the entry's start (P0).
   This is a departure from Figure 5-11, made on a ground §7.3 ranks
   second.** It is put to Francesco as a decision (A1.6).
   - **What the figure shows** (F-IA5). Figure 5-11 (p. 5-10) orders a step
     under the bracket "STACK PCL (SSP)", then the acknowledge, then "STACK
     AND VECTOR FETCH". **Both layers put a step of non-zero length before
     the acknowledge.** The line art draws an interval of about two clocks
     with AS negated. The text layer shows a full S0–S7 bus cycle, and its
     bracket label names a stack write.
   - **What remains unresolved.** The figure does not say which of the two
     the step is: two textual elements (a write cycle) against the drawing
     (an idle interval). Protocol B-ii gives no ground on which one layer of
     one figure outranks the other, so the kind and the length of the
     pre-acknowledge step are recorded as **unresolved**.
   - **Fidelity ranks on the one point the figure settles.** The step is
     non-zero, and P0 makes it zero. Take the step as about 1 CCK (the line
     art) or 2 CCK (a write cycle). Any placement with a non-zero offset is
     then at least as close as P0 under both readings, and closer under at
     least one. P0 is the one placement both layers contradict.
   - **Why P0 prevails anyway (Architectural Correctness, rank 2).** It is
     the model's standing convention H-2, applied to the entry. Each step's
     bus cycles are front-loaded and its internal time is elapsed at the
     end (`am_bus.c:876-883`). The entry's pushes already follow the vector
     read, ADR-0015's recorded deviation from hardware's push-first order
     (Future Implications, `:472-475`). That order is parked, whole, with
     the bus-trace track. Three reasons let this ground prevail over the
     Fidelity preference here:
     1. **The error is unbiased over power-ons, and measured small for
        Kickstart.**
        - E "is generated by an internal ring counter that may come up in
          any state. (At power-on, it is impossible to guarantee phase
          relationship of E to CLK.)" (UM §3.7, p. 3-8; the ground CC-11
          already uses).
        - Over power-on phases, the offset shifts each entry's E wait by up
          to ±4 CCK (plus a slot-parity CCK), with zero mean.
        - **Within one run the relation is fixed.** E-locked code, such as an
          idle loop whose period is a multiple of 10 clocks, sees the same
          phase at every entry, so P0 shifts every such entry's E wait by the
          same amount. The acknowledge's phase relative to the same run's
          CIA accesses is shifted too.
        - Measured on the one interrupt-heavy workload available (Kickstart
          1.3, `633cf84e`), the effect does not accumulate. The uncontended
          entry mean is 27.63 CCK at P0 and 27.64 at P1, although the
          acknowledge-length histogram is not uniform.
     2. **The true offset is unsourced in length and in kind.** Choosing
        1 CCK idle, or a 2-CCK write, would be a convention too, with no
        better sourcing than P0.
     3. **A mixed placement carries its own unquantified error.** Examples
        are a stack write before the acknowledge while the vector read stays
        ahead of the other pushes, or internal time before the first cycle.
        Either would re-decide ADR-0015's parked order piecemeal, or break
        H-2, for a gain the figure cannot size.
   - **Impact** (§24.3, with its sign). Measured on `main` at `633cf84e`
     (`evidence/kickstart/rev2_main_633cf84e_*`), P0 against P1 (the
     acknowledge after the vector read): Kickstart 1.3's display-enable is
     at frame 394 (P0) against 395 (P1). The first bitplane-DMA switch-off
     is at frame 326 (P0) against 321 (P1, and the base). The hand screen
     is identical in all three (frame hash `8cb947e0…` at frames 400, 700
     and 1000).
   - **P0 stays until** bus-trace evidence of the entry's cycle order exists.
     **Owner:** the CPU-validation track (the bus-trace/Visual68000 track),
     which already owns H-2 and ADR-0015's push order. One trace settles all
     three.
5. **HYP-VPA1 numbered: the premise every ESYNC cycle carries.**
   - **What the source says.** UM p. B-4: "When external circuitry asserts
     VPA as soon as possible following the assertion of AS, the assertion
     of VPA is recognized on the falling edge of S4. In this case, no extra
     wait states are inserted (waiting for the assertion of VPA). The only
     wait states inserted are those required to synchronize with the E
     clock." D2's cost function is exactly this case.
   - **What no source says.** No authorized source says when the A500
     asserts VPA, for a CIA access or for the acknowledge (the AHRM is
     silent, F-IA6). The premise has been implicit in every CIA access
     since R0408. It is now **numbered HYPOTHESIS HYP-VPA1**.
   - **Its impact** (§24.3, with its shape). Under D2's rule the cycle ends
     at the first anchor at or after start + 5 CCK (`am_bus.c:587-590`). A
     VPA recognised d CCK later raises that minimum to start + 5 + d, and
     the cycle still ends on an anchor. So:
     - each affected cycle is longer by a whole number of E periods,
       ⌊d/5⌋ or ⌈d/5⌉, depending on its start phase;
     - for d < 5 CCK, each cycle is either unchanged or exactly one E
       period (5 CCK = 10 clocks) longer;
     - the increase equals d only in the mean over uniformly distributed
       start phases (d = 1: +5 CCK at one phase of five; d = 2: at two);
     - it is one-sided: a late VPA never shortens a cycle;
     - it applies to every CIA access and to the acknowledge alike.
   - **Trigger:** an authorized A500 source for the VPA decode timing, or
     bus-trace evidence. **Owner:** the CPU-validation track.
6. **The named casualty: the live regression suites R0353 and R0326
   contributed, revised at their true scope.**
   - **How the set was found.** The set was not taken from the failing
     checks. It was generated in two sweeps:
     - a name sweep over `X_C7_*`, `ENTRY_*` and the X-C7 kind, re-run on
       the scratch (`blast_radius.md` §2, corrected);
     - a premise sweep: every CHECK in the seven test functions that take a
       bus-attached entry (the suite's 11 entries), with its condition and
       narration read against A1 and dispositioned
       (`evidence/verify/rev3_suite_entry_sweep.txt`, 91 CHECKs, plus the
       narration hits).
   - **14 assertions change their expected value or kind:**
     - **In `tests/machine/test_machine_boundary_poll.c` (R0353), 13:**
       - nine exact-CCK or cycle-count checks that fail on the scratch:
         :471, :495, :500, :551, :689, :740, :765, :786, :796;
       - two X-C7 kind checks that fail once the cell is EXACT: :464, :694;
       - two that pass only because they compare constants, and are false
         under A1:
         - :503, the 22 − 10 = 12 split (A1 makes it six cycles, 12 CCK,
           remainder 10);
         - :556, `ENTRY_REAL_READS + 3u` with the narration "the
           interrupt-acknowledge cycle this model does not perform at all".
           It becomes `+ 2u`: the reads are 3, and the remainder is the
           prefetch pair.
       - The constants at :96–115 are also revised.
     - **In `tests/machine/test_cpu_timing_exposure.c` (R0326), 1:** the
       X-C7 publication check in
       `test_the_interrupt_primitive_publishes_convention_x_c7` (:756; the
       check at :782).
   - **Three premise checks keep their conditions but are re-narrated,**
     with no change of value. Each states a premise A1 makes false:
     - **:444**, "the entry pays no parity wait and the step's total is the
       documented one exactly". The anchor falls at an odd `hpos`, so +1
       CCK, total 28.
     - **:677**, with the block comment at **:662-676** ("the wake-up entry's
       first bus cycle … pays exactly one denial CCK"). The first cycle is
       now the ESYNC acknowledge, which never contends. The check itself (an
       odd boundary after one halted step) stays true.
     - **:702**, with the comment at **:699-701** ("the denial re-phased the
       bus"). It is still true, but for a different reason: an uncontended
       chip-vector entry that does not cross a line ends on an even `hpos`
       (an odd anchor adds 1, and 20 is even).

     `:553` (three writes) is unchanged. The sweep file dispositions every
     other hit.
   - **Measured on `main` at `246fe66c`** (170 `verify` commands): the base
     passes all 170. The EXACT scratch fails exactly two commands, these two
     suites, with 11 and 1 failing checks. **No golden moves.**
   - **How the new values are derived: from the rule, not from output.** For
     the eleven value and constant assertions, Gate 3 computes each expected
     value inside the test:
     - `dur` from `cck mod 5`;
     - the slot wait from the anchor's `hpos` parity (H-3's
       `cpu_slot_is_eligible`), since `cck` parity does not equal `hpos`
       parity in general (a PAL line is 227 CCK, so they differ on every odd
       line);
     - for :765 and :796, the value is chained through the earlier entries
       of the same test, whose growth moved those boundaries (48 → 52 and
       58 → 64).

     The three kind checks assert EXACT.
   - **The governing reading of Manifest §36.2** (with §24.2; §11.2 is only
     an authority order):
     - **What stays immutable.** §36.2 makes a frozen release's artifacts
       immutable, naming among them "Acceptance Tests" and "ADRs". R0353's
       and R0326's frozen records are not touched:
       - their release folders;
       - R0353's `tests/README.md`, which names the suite and its 135 checks;
       - their freeze commits: `36fb127a` for R0353, and `a9887986` for
         R0326 (whose source state is `db3a3378`, the commit it froze).
     - **What is edited.** The files in `tests/machine/` are the suites those
       releases contributed, which `verify` runs today. The project's records
       call them **frozen suites with disclosed revisions**:
       - R0353's release document (`:13-14`), on "the disclosed … rewrite of
         R0326's frozen `test_the_interrupt_primitive_publishes_nothing`";
       - R0353's `tests/README.md`, "Revised frozen suite (disclosed, one
         cause)";
       - `MACHINE_TIMING_MILESTONE_STATE.md:942` and `:1365`, on R0327's
         correction to R0326's frozen file.

       "Live regression suite" below means the same thing: the file in
       `tests/machine/`, as distinct from the frozen record. §36.2's own
       closing sentence names the path for changing them: "Any correction or
       evolution must occur through a new release".
     - **Why it is allowed.** §36.2 allows a baseline to break when
       "intentional architectural evolution is approved". §24.2 requires the
       behaviour to be "explicitly redefine[d] … through a controlled
       release". R0451 is that release, and ratifying this amendment is that
       approval.
     - **The four things §36.2 requires to be documented:**
       - reason: A1.1;
       - expected impact: A1.4 and `blast_radius.md`;
       - migration strategy: this item's derivation from the rule;
       - validation approach: A1.5.
     - **Ratified ADRs are handled the same way.** This amendment annotates
       ratified ADRs in place (the Amends list), with dated notes carried by
       this new release. That is the project's practice: ADR-0054 (R0446)
       annotated ADR-0038 D4, and ADR-0055 (R0452) annotated ADR-0031 and
       ADR-0022. The ratified text is never rewritten; the annotation points
       to the release that changes it.
     - **The history of the two files** (reading (i), the project's
       practice), taken from `git log` on each file:
       - R0353's file was edited by eight releases after its freeze: R0355
         `a7acd779`, R0357 `b737ca83`, R0358 `e4e32ac3`, R0406 `446fae23`,
         R0407 `819a02bc`, R0409 `f282637e`, R0410 `120a1743` and R0425
         `4e4bda22`. Four of them changed CHECK lines (R0357, R0407, R0410,
         R0425); the other four edited helpers, seeds or comments. The
         closest precedent is R0425: the same file and the same kind of
         change, exact-CCK assertions resting on a convention its ADR
         discharged (`STOP_STEP_CCK` 4 → 2, X-C1 → EXACT, ADR-0035's
         "declared, expected churn").
       - R0326's file has 13 later commits since `db3a3378`. Among them,
         R0353 (`36fb127a`) rewrote the very test at :756, and R0425 re-derived
         timing suites (`7e5c6fa2`).
     - **The explicit request stays.** Francesco is asked to approve this
       revision by name, at its true scope. He may withhold it, in which case
       the release stops and D5 stands.
7. **X-P16: the acknowledge half is discharged, and the remainder is stated
   from measurement.**
   - With the acknowledge, the entry performs **3 reads + 3 writes**: the
     acknowledge, the two vector reads and three pushes. The documented
     figure is (5/3).
   - The handler-prefetch pair is the remainder. The interrupt entry is not
     reached through `am_cpu_execute_instruction`, so the tail fetch-ahead
     never follows it.
   - **Impact** (§24.3): the two handler reads never occupy chip-bus slots.
     So an entry under DMA load is not delayed by them, while uncontended
     totals are unaffected (the published total is charged in full).
   - ADR-0035's "(4/3)" is annotated from this measurement: the shipped
     entry performs 2 reads + 3 writes today.
   - Owner and trigger are in A1.7.
8. **The trace representation.**
   - The bus trace has no function-code field. An acknowledge record is
     identified by the pair (address `$FFFFFx`, class ESYNC).
   - Under ADR-0016's frozen map no memory access can produce that pair:
     `$FC0000–$FFFFFF` is ROM, class UNCONDITIONED.
   - The record carries `e_wait = dur` (the full duration, `am_bus.h`'s
     documented meaning) and `cck` at the anchor (D4's record-after-wait
     rule). There is exactly one record per entry.
   - This is a decision, not a hypothesis. Its dependency on the map is
     stated in A1.7.

### A1.3 — Alternatives considered

- **Keep D5 (the status quo).** Rejected. H-6's trigger fired, and the bias
  is one-sided and accumulates in interrupt-heavy code (Kickstart 1.3:
  1,066 entries in 20 s on `633cf84e`).
- **Add a fixed average acknowledge cost to X-C7.** Rejected. The real cost
  depends on the E phase at the cycle; an average is neither
  deterministic-faithful nor sourced.
- **Perform the acknowledge through the address map.** Rejected: it would
  be a 2-CCK ROM read, the wrong class (A1.2.2).
- **Placement P1 (after the vector read).** Measured, not chosen. Its offset
  is the vector read's, which neither layer of the figure shows either. It
  also needs a flag or a signature change inside the primitive every
  exception shares.
- **A figure-consistent placement.** Two candidates: the text layer's (a
  stack write, then the acknowledge), or the line art's (a short idle
  interval, then the acknowledge).
  - On the one point the figure settles, a non-zero offset, either is at
    least as close as P0 (A1.2.4).
  - Not chosen, on the Architectural Correctness ground stated in A1.2.4,
    which §7.3 ranks below Fidelity. The three reasons that ground prevails
    here are A1.2.4's.
  - This is a choice Francesco makes at ratification (A1.6), not one hidden
    as a tie.
- **Keep X-C7 CONVENTION.** Rejected. Its only ground is removed (A1.2.3),
  and keeping it would need a §24.3 item that disagrees with ADR-0014 D1's
  definitions.
- **A third trace `kind` value instead of the (address, class) pair.**
  Available: the record is full (`am_bus.h`), but `kind` has spare values.
  Not chosen, because the pair is already unique under the frozen map and
  adds no field or value. Revisit if a CPU-space ESYNC window ever becomes
  possible (A1.7).
- **A function-code field on the bus and trace path.** Not chosen. The model
  carries no function code (ADR-0016 decodes by address alone), and adding
  one would widen every cycle for the single CPU-space cycle the A500
  issues.
- **The CPU passes the address it drives** (e.g.
  `am_memory_cpu_space_cycle(memory, address)`), and Memory supplies only
  the VPA class. Not chosen:
  - the A500 issues exactly one CPU-space cycle, and its address is fully
    determined by the level (UM p. 3-3, p. 5-10);
  - taking the level keeps the entry point's domain to the seven legal
    values, which it validates, instead of accepting arbitrary CPU-space
    addresses that the board never decodes.

  `am_memory_iack_cycle` thus places the CPU's pin encoding inside Memory,
  the module that owns the board decode.
- **A new ADR.** Rejected. D5 named this resolution and the mechanism is
  this ADR's; the one new interface exists only to reach D2.

### A1.4 — Consequences

- **Host-only.** No golden moves. The three frozen guests and `execution68k`
  are unaffected (zero acknowledges; `blast_radius.md` §4, measured at
  `b2ba6bfd`; no guest takes an interrupt, so no later merge can change
  that).
- **Kickstart 1.3**, measured on `main` at `633cf84e` (R0450's LINE fix and
  R0452's sense lines merged, no patch; `ks_iack_rev2.c`, 1000 PAL frames,
  the ROM read from its path outside the tree):
  - The ROM reaches the hand screen at frame 394, as the base does.
  - The screen is **pixel-identical** to the base (frame hash `8cb947e0…` at
    frames 400, 700 and 1000).
  - Entries: 1,064 in the base, 1,066 with A1.
  - Uncontended entries (16–31 CCK) go from a mean of 22.04 CCK (730
    entries) to 27.63 (717).
  - Acknowledge lengths are 5:174, 6:200, 7:283, 8:179 and 9:230 CCK (mean
    7.09).
  - Share of machine time: the non-starved entries add 4,286 CCK over
    70.8 M, under 0.01 %. The raw total of entry time rises by 74,716 CCK
    (0.105 %), because of two extra starved entries (four against two).
    Those are trajectory coincidences with long blits (`blast_radius.md`
    §5), not a per-entry cost.
  - The earlier Gate 0 "+ lf" outputs (`b2ba6bfd` with R0449's scratch LINE
    patch) are line-identical to these. Two earlier figures differ because
    they came from different runs: the uncontended mean (22.08 → 27.22) and
    the acknowledge histogram (5:251 … 9:223, mean 6.92) were no-patch runs,
    and the wall times there were five-run means.
- **An intermediate ROM event moves:** the first bitplane-DMA switch-off
  goes from frame 321 to 326 (sampled at frame end). This is the observable
  that C-IA1's placement also moves.
- **No measurable wall-clock effect** (2.557 s against 2.540 s for 1000
  frames, a single run each).
- **Accuracy classification:** entry duration stays event-accurate (Amends
  item 2).
- **Register.**
  - H-6 and X-C7 are DISCHARGED at Gate 5.
  - C-IA1 and HYP-VPA1 enter with owners and triggers.
  - X-P16's remainder is re-stated (A1.7).
  - The stale "§11.2" shorthand for frozen-artifact immutability is a
    register row with owner housekeeping (58 tracked files at `2c9b8cb3`).
    R0451 corrects only ADR-0024 D5's hit, under A1.6 item 5. The hits in
    the other files R0451's Gate 3 edits (ADR-0012/0013/0014/0015,
    `am_cpu.c`) are left to the housekeeping release.
- **Gate 3's stale-site list** is the Gate 0 repository sweep
  (`blast_radius.md` §7, with the code-comment sites added), plus the Amends
  list above. Closed state files and frozen release folders are not edited.

### A1.5 — Acceptance (purpose-built tests; the Gate 3 brief binds them)

1. **The entry total at all five boundary phases:** `20 + dur(p) + slot
   wait`, dur 5..9. Phase 1 (dur 9) is taken twice by the suite (once per
   machine in `test_reset_zeroes_the_new_state_and_the_bench_posture_survives`,
   `:986-998`) but never asserted today.
2. **Both anchor parities:** one slot-parity CCK before a chip-RAM vector
   read after an anchor at an odd `hpos`, none after an even one.
3. **An acknowledge followed by an UNCONDITIONED vector read** (overlay
   asserted): no parity CCK.
4. **An acknowledge under a saturated chip bus** costs exactly `dur`; only
   the vector read waits. This pins "ESYNC never contends".
5. **The trace record:**
   - address `$FFFFF0 | L<<1` for each L in 1..7;
   - class ESYNC, `e_wait = dur`, `cck` at the anchor;
   - exactly one acknowledge record per entry, and none for a non-taken
     request.
6. **The bench no-op:** with no bus attached, no time moves and no record is
   made.
7. **Level validation:** a direct call with level 0 or 8 is rejected with
   `AM_ERROR_INVALID_ARGUMENT`, with no time moved and no record made.
8. **A participant failure during the E wait:**
   - the grant stays charged (`cpu_word_cycles` counted before the wait);
   - no trace record is made (the record is written after the wait);
   - no boundary remainder is charged;
   - there is no mask update and no publication, and `taken` stays 0.
9. **A vector-read failure after a successful acknowledge:** the
   acknowledge's time stays charged, there is no mask update and no
   publication.
10. **X-P16's real count:** (3/3) against the published (5/3).
11. **X-C7's publication:** `44(5/3)`, kind EXACT, at both the bench and the
    wired posture.
12. **The re-derivation clause** (A1.2.6):
    - the eleven value and constant assertions compute their expected values
      from the rule inside the test, chained for :765 and :796;
    - the three kind checks assert EXACT;
    - the three premise checks carry their new narration.
13. **`check_bus_discipline.sh`:**
    - check (3) fires on a participant that calls `am_memory_iack_cycle`
      (a mutation run on a scratch copy);
    - the confinement check fires on a call in any `src/machine/*.c` other
      than `am_cpu.c` and `am_memory.c`.
14. **Gate 4, Kickstart 1.3 on the release's actual merge base.** Re-run
    `evidence/kickstart/ks_iack_rev2.c`, base against the release, for the
    hand frame, the frame hash at 400/700/1000 and the entry histogram.
    - **If the hand frame or any of the three hashes differs from the
      base's,** the release goes back to Gate 1.
    - If only intermediate events move, the figures in A1.4 are updated with
      the date and the base.

`verify` stays green; no golden is regenerated.

### A1.6 — What Francesco decides at ratification

1. **The amendment itself:** the acknowledge as one CPU-space ESYNC word
   cycle through `am_memory_iack_cycle`, with H-6 and X-C7 discharged.
2. **The live-suite revision at its true scope,** under the reading of
   §36.2 stated in A1.2.6. R0353's and R0326's frozen records are not
   touched.
   - 14 assertions with new expected values or kind: 13 in R0353's file, 1
     in R0326's;
   - 3 premise checks re-narrated, with their conditions unchanged.
3. **X-C7's kind: EXACT** (A1.2.3). Both Gate 2 reviewers and this amendment
   recommend it. The alternative, CONVENTION, would be a §24.3 item in
   disagreement with ADR-0014 D1.
4. **C-IA1, the acknowledge at the entry's start (P0)** (A1.2.4).
   - It departs from Figure 5-11, both of whose layers show a non-zero step
     before the acknowledge.
   - It is chosen on H-2's uniformity, which §7.3 ranks below Fidelity,
     because:
     - the error is unbiased over power-on E phases (UM §3.7's ring
       counter), though fixed within one run;
     - it is measured not to accumulate for Kickstart (uncontended mean
       27.63 at P0 against 27.64 at P1);
     - the true offset is unsourced in length and in kind.
   - Its measured observable is a one-frame shift of Kickstart's
     display-enable against P1, with the hand pixel-identical.
   - The alternative is a figure-consistent placement, which would
     re-decide ADR-0015's order piecemeal or break H-2.
5. **Manifest §28.3: the minor corrections this release carries** in
   ratified text. They change no behaviour:
   - the D5 Corrections block's items (a)–(c): a misattributed manual, a
     false "tension" premise and a mis-cited Manifest section;
   - the correction of ADR-0035 D4/D5's "reaches (4/3)" (Amends item 9).
     That count has been false since R0425: the shipped entry performs
     (2/3). The half of the annotation that records A1's own effect (3/3
     with the acknowledge) is the §24.2 redefinition, not a minor
     correction. §28.3 allows them in an active release
   "only if explicitly approved". If he does not approve, they go to the
   housekeeping release with the other §11.2 hits.

### A1.7 — Future implications

- **The bus-trace/Visual68000 track** now owns C-IA1 together with H-2 and
  ADR-0015's push order. One trace of an autovectored entry settles all
  three, including the kind and length of the pre-acknowledge step Figure
  5-11 leaves unresolved.
- **HYP-VPA1's trigger** reopens every CIA access and the acknowledge at
  once.
- **X-P16's remainder** (the handler-prefetch pair after an interrupt entry)
  needs no evidence to establish it: §8.12's header and ADR-0035 D4 already
  establish the pair. Owner: the CPU-validation track. Trigger (scheduled):
  the next release that touches the CPU's exception-entry path, and in any
  case before the Historical Validation milestone opens.
- **The trace pair's uniqueness depends on ADR-0016's class column.** An
  ESYNC window at `$FFxxxx` would break it. That is impossible under the
  frozen map, and any change to the map's top row must revisit A1.2.8.
- **A DTACK-terminated (vectored) acknowledge** is not an A500 case. It would
  need its own class decision, because such a cycle is not E-locked.
- **The `-Wl,--wrap` interposition harnesses** assume the six timed
  accessors are the CPU's whole bus interface:
  - `tests/machine/memfault.h` (the `MEMFAULT_SUITES`);
  - `tests/vectors/vecmem.c`;
  - `test_cpu_timing_access_count`, which counts CPU bus cycles.

  After A1, an interrupt entry performs one bus cycle they can neither see
  nor fault. Nothing moves today: no harness-linked test takes a
  bus-attached entry, and the bench acknowledge is a no-op
  (`rev4_six_accessor_sweep.txt`). The first counting or flat-memory test
  that took an interrupt would otherwise count (2/3) and pass silently.
  **Owner:** the CPU-validation track. **Trigger:** the first
  harness-linked test that takes an interrupt entry. That test's release
  must also wrap `am_memory_iack_cycle`, or state why it does not need to.
  This is recorded in the register at Gate 5.
