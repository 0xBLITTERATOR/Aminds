# ADR-0027 — The Copper: the second DMA participant

> **AMENDED IN PLACE by ADR-0036 (R0426, 2026-09-03) — the BFD bit gains
> its real semantics, on BOTH instructions.** This ADR recorded that the
> WAIT's blitter-finished-disable bit (IR2 bit 15) "has no effect this
> release", which was true only because interpretation I-7 rendered BBUSY
> permanently 0. From R0426 a WAIT's condition is
> `cop_condition_met(...) && (BFD || !blt_busy)`, and **the SKIP's skip
> condition is the SAME expression** — one rule, no special case
> (ADR-0036's convention C-BL7, on node0059 naming bit 15 "The
> blitter-finished-disable bit" for the SKIP word and cross-referencing
> node005D's definition rather than giving a second one). The test reads
> `blt_busy` as of the current colour clock and `cop_tick` runs before
> `blt_tick`, so a blit that ends in colour clock c releases a waiting
> Copper in c+1 — recorded, not tuned. This ADR's `steal_wait` widening
> ("any Agnus DMA claimant") is NOT amended: the blitter is one more
> claimant and the record format is unchanged.


- **Amendment A1** (R0458: a Copper MOVE to a protected register halts the Copper, CC-18 replaced): **RATIFIED by Francesco in writing, 2026-09-11 ("Ratifico tutto"), with WinUAE and vAmiga admitted as secondary chipset cross-checks and his A500 recollection on the record; target-validated the same day and SHIPPED by R0458 (merge `132f71e1`); see the end of this document.**
- **Amendment A2** (R0585: a taken SKIP over a MOVE the Copper may not write halts the Copper, CC-50): **RATIFIED by Francesco 2026-12-10** ("a: ratifico A2 (Recommended)"; the Reference's eleventh correction, "a: accetto, undicesima patch (Recommended)"); placed by R0585 Gate 3, 2026-12-11; see the section "Amendment A2" at the end.
- **Status:** **RATIFIED by Francesco, in writing, 2026-08-28**
  ("OK ratifico ADR-0027"). Previously: Accepted subject to
  ratification (2026-08-28, revision 2 + condition pass; the Gate 2 re-attempt returned PASS
  WITH CONDITIONS — twelve, all text, applied and diff-verifiable;
  both grave blockers verified fixed by the reviewer's independent
  execution). History: revision 1
  FAILED its Gate 2 on five blockers, two of them grave: the
  comparison mask zeroed VP7, which the encoding makes UNMASKABLE
  (no VE7 exists — the manual's own sample list fired at line 22
  instead of 150, verified by execution), and the Copper's parity
  was REVERSED against F-13's ratified resolution (rev 1 kept half
  of node0048's sentence and discarded the half that justifies it).
  This revision is the reviewer-recommended **Gate 1 rework around
  the even-parity Copper** — the release grows: the Copper is the
  arbiter's SECOND real competitor, and the "changes nothing"
  headline is retracted. The meta-corrective governs. Ratification
  Francesco's.
- **Date:** 2026-08-29
- **Release:** R0411 (single release; Gate 3 on Opus per rule 13 —
  a new instruction-executing participant in the per-CCK tick).
- **Amends (§24.2, all declared — rev 1's "changes nothing" was
  the artifact of the parity error):** **R0356's eligibility
  clause** — `cpu_slot_is_eligible` consults a second claim
  (`cop_claimed`, the single-spelling pattern). **R0410's
  `steal_wait` definition WIDENS** — from "bitplane theft" to
  "denials caused by a DMA claimant" (bitplane or Copper): H-3's
  load-bearing discrimination (theft vs mis-phase) survives intact;
  per-thief attribution is deferred, named, until evidence needs it
  (the record stays 24 bytes; no field change). **ADR-0016 D1**:
  seven addresses claimed. **ADR-0023 D2 / ADR-0026's classes**:
  two composing pairs join direct-register; a new **STROBE class**
  fires on ANY access (F-CP12 — the manual's own startup code
  strobes with a READ; node002B's "when written to" is the recorded
  outlier), which needs a third direction category in memory's
  decode — a DECLARED memory change. **The offset→select decode
  moves behind the chipset boundary** (Decision 4a): ONE spelling,
  chipset-owned; memory's window router delegates to it — a
  declared refactor, not silent plumbing. R0410's threaded storage
  view is consumed unchanged.
- **Ground truth:** R0411's research record **F-CP1…F-CP13** (sweep
  shown first; the "odd cycles" sentence is printed TWICE — node0048
  and node002A near-verbatim — and F-13's resolution covers both
  instances, stated so the completeness family does not recur on the
  finding that repaired it; node002B's own direction column prints
  COPJMP as **"S"** where every other register is R/W — the
  manual's own third direction category, the STROBE class's
  strongest single corroboration), nodes 0028/002A/002B read BEFORE
  deciding COPINS, R0409's beam counters, R0410's slot machinery.

## Context

The milestone order reaches the Copper with its two dependencies
live: the beam is readable (R0409) and a DMA participant can fetch
storage from inside the tick (R0410). The Copper is the first
GUEST-PROGRAMMABLE agent in the machine: its lists live in chip RAM,
its MOVEs exercise the ratified register paths (including SET/CLR
into INTREQ — the first fully guest-driven interrupt chain), and its
WAIT/SKIP consume the beam counters R0409 exposed.

## Decisions

1. **Seven addresses claimed** ($DFF000 window, word clause):
   COP1LCH/L $080/$082 and COP2LCH/L $084/$086 — direct-register
   class, composing 18-bit pointers exactly as BPLxPT (bits 18:16 /
   15:1, bit 0 forced; the ECS "high 5 bits" note is out of OCS
   scope, banked); COPCON $02E — direct-register, stored mask $0002
   (bit 1 = CDANG; the rest unassigned, write-ignored); **COPJMP1
   $088 / COPJMP2 $08A — the STROBE class, new: fires on ANY
   ACCESS** (F-CP12, the rev-1 blocker: the manual's own startup
   code strobes with `MOVE.W COPJMP1(a1),d0` — a READ; so do two of
   the three example listings; node002B's "when written to" is the
   recorded outlier, resolved on the manual's own executable code).
   A read returns the window placeholder $0000 AND strobes — a
   DECLARED side effect on the const read path (the re-attempt's
   NF-5), on the CIA precedent `am_memory.c` already documents (a
   CIA read clears ICR / latches TOD through a const memory): the
   read path calls a dedicated non-const strobe entry
   (`am_chipset_custom_strobe`), the const contract of
   `am_chipset_custom_read` untouched. Mechanics, determinate: a
   word access strobes ONCE; a byte access to $088 or $089 strobes
   (same select via the address mask — a SCOPED EXCEPTION to CC-7,
   carried by the convention's own rationale: CC-7 ignores byte
   writes because nothing states what half a written word means,
   and a strobe holds no value to have half of; every
   value-holding register keeps CC-7 unchanged); a longword at $088 strobes
   COPJMP1 then COPJMP2 (two word cycles — the documented $09A/$09C
   longword shape). The third direction category in memory's decode
   is the declared change. **COPINS $08C is
   NOT claimed — sourced**: node002A calls it "a dummy address that
   is generated by the Copper whenever it is loading instructions
   into its own instruction register" — it is bus traffic the Copper
   emits, not a register anyone writes; a CPU write falls to the
   placeholder, and the IR is internal Copper state (Decision 2).

2. **The Copper's state — chipset scalars, memcmp-safe:** `cop_pc`
   (uint32, bits 18:1, masked after every advance), `cop1lc`,
   `cop2lc` (uint32, same shape), `copcon` (uint16), `cop_ir1`,
   `cop_ir2` (the internal instruction register — observable state,
   COPINS's referent), `cop_state` (uint8: FETCH1 / FETCH2 /
   WAITING / WAKEUP — no HALTED state at rev 2; FETCH1 pinned = 0).
   *(Amendment A1, R0458, ratified 2026-09-11: a fifth value, HALTED, follows WAKEUP; FETCH1 stays pinned = 0.)* **Reset — convention CC-17**: the
   hardware's own startup is UNDETERMINED by the source's admission
   (node002A: a jump register "initialized and its jump strobe
   address hit after power-up … insures a determined startup address
   and state" — i.e. without software's act, none is guaranteed);
   the model fixes: all zeros, `cop_state = FETCH1` at PC 0 —
   nothing happens until `DMAEN && COPEN` anyway, and the first
   frame wrap reloads PC from COP1LC regardless. Deterministic;
   discharge: hardware evidence; row at ratification.

3. **Slot claiming — the EVEN class, the arbiter's second real
   competitor (F-CP11; rev 1's odd reading is retracted).** The
   Copper shares the open boxes with the blitter and the 68000 —
   Figure 6-9's own label, already transcribed in `am_chipset.h`;
   node012B locks the three out TOGETHER under a hires display; and
   F-13's ratified resolution rules node0048's sentence the outlier
   WHOLE (rev 1 kept its "odd" while discarding the clause that
   justified it). Eligible claim: **even hpos**, not claimed by a
   bitplane cell this CCK (display DMA outranks the Copper —
   F-AG1), `DMAEN && COPEN`. Priority Copper > CPU (F-CP8's "steals
   memory cycles from … the 680x0" — now MODELLED, not banked): the
   tick claims for the Copper before the CPU's eligibility test by
   the tick-at-entry ordering; `cpu_slot_is_eligible` becomes
   even && !bpl_claimed && !`cop_claimed` — the eighth scalar, the
   single-spelling pattern, cleared each CCK and set on a claim.
   Copper denials land in the WIDENED `steal_wait` (see Amends).
   The bounded-denial argument survives: a back-to-back MOVE run
   takes every even slot — which is exactly what the source's
   "steals" means — but WAIT lists release the bus (F-CP3), the VB
   reload bounds every frame, and the acceptance suite asserts the
   CPU's progress under a worst-case MOVE run explicitly. Timing
   consequence, in the even class's favour: F-CP1's printed 4-CCK
   best case holds EVERYWHERE except under bitplane theft (the odd
   reading confined it to hpos ≥ $39 — one more falsifier
   retracted).

4. **Execution semantics — the sourced cycle shape.** Per claimed
   slot, one memory cycle: FETCH1 reads IR1 at `cop_pc` (the
   storage view — R0410's threaded argument, zero new plumbing),
   `cop_pc += 2` masked; FETCH2 reads IR2, advances likewise; then:
   - **MOVE** (IR1 bit 0 = 0): destination = IR1 bits 8-1 (DA8-1,
     a register offset in the $000-$1FE window). **The offset→select
     decode is CHIPSET-OWNED — Decision 4a, the COMPLETE interface
     (the re-attempt's NF-4 — rev 2 named the write half only):**
     one PURE LOOKUP both directions share —
     `am_chipset_custom_decode(offset, *select, *class)` returning
     the select and its class/direction attributes (SET/CLR,
     direct-register, strobe, beam, read-only, none) — plus the
     dispatch entries: `am_chipset_custom_write_offset` (writes,
     Copper and memory alike), and for the READ path memory keeps
     only the ROUTING (beam selects to `am_chipset_beam_read` with
     memory's own timing attach — the clock precondition stays
     memory's because the timing pointer is memory's), consulting
     the same lookup. ONE table, one spelling, memory→chipset calls
     only (no reverse edge); the rejected placements recorded: a
     duplicate table (the two-spelling defect) and a tick→memory
     callback (a §14.2 inversion). **The CDANG gate —
     SRC-2 resolved on node0052's ranges** (the self-consistent
     statement, aligned with Appendix B; node004A the recorded
     dissent): offsets $00-$3E never writable (COPCON itself inside
     — the source's own irony, noted); $40-$7E writable iff CDANG;
     $80+ always. An ALLOWED move dispatches through the chipset's
     own register classes (SET/CLR, direct-register, strobe — the
     Copper writing COPJMP2 is the documented programmed-jump
     idiom, F-CP6); a write to an unclaimed offset vanishes
     (placeholder-equivalent). **A BLOCKED move — CC-18, INVERTED
     from rev 1 (the F-3 blocker): the write is SUPPRESSED and the
     Copper CONTINUES.** The sources gate the WRITE, not the
     machine: node0052's FULL sentence — "Preventing the Copper
     from ACCESSING the blitter control registers prevents a
     runaway Copper … from accidentally AFFECTING SYSTEM MEMORY"
     (rev 1's truncation inverted it) — and node0057: "**No stop
     instruction is provided for the Copper**", enumerating the
     only two stop mechanisms (the impossible WAIT; COPEN). Rev 1's
     halt is the recorded rival; deterministic either way;
     discharge: hardware evidence; row at ratification.
     *(Amendment A1, R0458, ratified 2026-09-11: CC-18 is REPLACED by CC-18′. A refused MOVE consumes its
     two slots and HALTS the Copper until the vertical-blank reload or a
     CPU access to COPJMP1/2. node0057 does not say "only"; the primary
     sources are silent, and the halt rests on the admitted class plus
     WinUAE/vAmiga cross-checks, with a hardware trigger. The two-slot
     cost below stands.)* **A
     suppressed MOVE still consumes its two slots — 4 CCK — because
     the gate blocks the DESTINATION, never the cycle**: node002A's
     own "RD = RAM data moved by MOVE instruction at IR2 time
     directly from RAM to the address given by the DA field" makes
     the fetch and the write one cycle (the re-attempt's NF-7a,
     sourced). **A NULL-storage Copper claims nothing** (the
     `bpl_tick` precedent: no fetch, no claim — CPU timing on the
     bench is unchanged; NF-7b). Unimpeded, MOVE spans two even slots = 4 CCK —
     F-CP1's printed figure, now available EVERYWHERE outside
     bitplane theft (the even class's own dividend).
   - **WAIT** (IR1 bit 0 = 1, IR2 bit 0 = 0): enter WAITING — "off
     the bus" (F-CP3): no slot claims while waiting. The comparison,
     each CCK, free:
     **`mask = $8000 | (IR2 & $7F00) | (IR2 & $FE)` — VP7 is ALWAYS
     compared** (F-CP10, the rev-1 blocker: "the V7 comparison
     cannot be masked"; "you can not mask the most significant
     bit"; IR2 bit 15 is BFD, no VE7 exists, the enable field is 14
     bits) — `beam = ((vpos & $FF) << 8) | (hpos & $FE)`;
     `target = (IR1 & $FF00) | (IR1 & $FE)`; satisfied iff
     `(beam & mask) >= (target & mask)` — node005A's if-and-only-if
     rule on the 14 MASKABLE bits, VP7 forced. Verified against the
     manual's own listings: $9601,$FF00 waits for line 150 (rev 1's
     formula fired at line 22); node005B's two-loop program holds.
     **V8 is not comparable** (sourced: "line 256 will appear as a
     zero in the comparison") and **H0 is never compared**
     (structural). On satisfy: one WAKEUP slot claim (F-CP1's "one
     extra memory cycle to wake up", CONFIRMED a real bus cycle by
     node002A's COPINS-every-cycle statement — 3 cycles; **the
     printed 6-CCK total holds when the condition is already
     satisfied at FETCH2**, the general case being fetches + the
     wait + the wake-up; the wake-up claims the FIRST eligible slot
     at-or-after satisfaction, which lands within one CCK of the
     satisfying edge since the composite changes only at even
     hpos), then FETCH1.
   - **SKIP** (IR1 bit 0 = 1, IR2 bit 0 = 1): same comparison,
     evaluated ONCE at execute; if satisfied, `cop_pc += 4` masked
     (skip one instruction); then FETCH1. *[R0505, ratified by Francesco 2026-09-30
     in the release document (`releases/R0505_Copper_Skip_Instant/`):
     **evaluated three Copper cycles after IR2** — two free even slots
     unused, the comparison on the third, IR1 on the fourth; the mask and
     the `>=` unchanged; WAIT unchanged. Convention C-CP-A2 (trigger: a
     hardware trace of a SKIP's cycles); corpus: node0049's "two memory
     cycles" are the fetches; WinUAE `975a167c` custom.cpp:10982–11010,
     vAmiga `7ae95310` (next fetch, beam + 2 — dissent recorded).]*
   - **BFD (IR2 bit 15)**: with no blitter, blitter-finished is
     vacuously TRUE (I-7's own BBUSY=0), so BFD changes nothing —
     its full semantics are the blitter release's, named on the
     deferral list with that release as trigger.

5. **The vertical-blank reload — sourced to the instant,
   unconditional.** At the frame wrap the tick already observes:
   `cop_pc := cop1lc`, `cop_state := FETCH1` — "COP1LC is
   automatically used at the beginning of each vertical blank time"
   (node002A), and the INSTANT is sourced: node0169's "at line 0
   (start of vertical blank)" = the wrap (condition 9). node0050's
   own "end of vertical blanking" sentence is the recorded outlier,
   reconciled by node005B: the end-of-VB restart is a SOFTWARE act
   (the graphics interrupt handler rewriting COP1LC). Re-arms a
   WAITING Copper (the stop idiom's own mechanism) and closes
   CC-17's startup path.

6. **The COPER chain, end-to-end.** A Copper MOVE to INTREQ $09C
   (offset ≥ $80: always allowed) drives the ratified SET/CLR path;
   SET|COPER latches bit 4 (level 3 — and node005E's Table 2-1
   misprints the bit's name as "COPEN"; node0036's summary wins,
   corroborated by node005B's own `DC.W INTREQ,$8010`; recorded
   beside node002A's inverted SKIP parenthetical — two misprints,
   one standard). The acceptance suite runs the full documented loop:
   list in chip RAM → WAIT for a beam position → MOVE
   SET|COPER → level-3 autovector entry at $06C.

7. **Scope boundary:** no blitter semantics (BFD, the CDANG-
   protected blitter registers' actual effects — $40-$7E writes with
   CDANG land on unclaimed offsets and vanish, stated); interlace
   Copper behaviour banked (node005C) — **TAKEN at R0431 (ADR-0040),
   2026-09-04, WITH NO COPPER CHANGE**: node005C's technique is a
   software one (a separate list per field, swapped by a 68000 handler
   the Copper itself interrupts), and the only machine-side part of it —
   "during the vertical blanking interval, COP1LC will be automatically
   reset" — is `cop_tick`'s existing restart at (hpos 0, vpos 0), which
   fires once per field of EITHER length. R0431's acceptance suite runs
   the whole documented technique end to end across a long field and a
   short one; not one line of the Copper moved. One faithful consequence
   is recorded there rather than here: a WAIT for VP 56 is re-satisfied
   at vpos 312 in a long PAL field, because `cop_condition_met` masks
   the vertical count to eight bits and $138's low byte is $38 — the
   same aliasing this file already documents for 44/300 —; the ECS
   location-register
   width banked. The Copper's own bus-trace visibility: its fetches
   are chipset-internal storage reads (like bitplane fetches, not
   traced as bus cycles) — consistent with R0410's precedent, stated
   so the trace's silence about Copper cycles is a documented
   property, not an accident.

## Alternatives considered

- **(A) Model Copper fetches as arbitrated bus cycles.** Rejected:
  the bus arbitrates the CPU; DMA participants live in the tick on
  the grid's own slots (R0410's ratified shape) — a second
  arbitration path would duplicate the machinery for zero
  observable difference under the ratified CPU-parity convention.
- **(B) Claim COPINS as a writable register.** Rejected — the
  source calls it a dummy address the COPPER generates; claiming it
  would invent a register the map does not have.
- **(C) Resolve SRC-2 on node004A's ranges.** Rejected: node004A is
  internally thinner (no rationale, no self-reference), conflicts
  with Appendix B's own layout, and node0052 names COPCON's address
  inside its never-range self-consistently.
- **(D) Suppress-and-continue for a blocked MOVE — ADOPTED at rev
  2** (rev 1 rejected it on a truncated quote and this entry said
  so until the re-attempt's NF-3): node0052's full sentence gates
  the WRITE ("prevents a runaway Copper … from accidentally
  affecting system memory" — the runaway RUNS, harmlessly), and
  node0057 enumerates the only stop mechanisms. Rev 1's
  halt-until-reload is the rejected rival, recorded in CC-18's
  row. *(Amendment A1, R0458, ratified 2026-09-11: (D) is SUPERSEDED. The halt is adopted as CC-18′, and
  "node0057 enumerates the only stop mechanisms" is retracted.)*
- **(E) Compare WAIT only at claimed slots.** Rejected: the source
  says the waiting Copper is OFF the bus; its comparison is
  internal, per-CCK, and costs one masked compare in the tick.

## Consequences

- `am_chipset_t` gains **EIGHT scalars** — the seven of Decision 2
  plus `cop_claimed` (rev 1 wrote "eight" while enumerating seven;
  the even-parity rework makes it true) — all memcmp-safe; the NINE
  equality suites cover them free; `am_chipset_reset` gains eight
  explicit lines. **`FETCH1 == 0` is PINNED** (the enum's zero, so
  init's memset and reset's explicit lines agree). **§24.3 — the
  pre-first-VB window:** R0409's disclosed first-frame gap means no
  VB reload lands in frame 1; a guest following node0056 verbatim
  before then relies on the strobe (which now fires on its
  documented read) — the CC-17 zero-PC window is real only for a
  guest that enables COPEN with NEITHER strobe nor VB, disclosed.
  *(Amendment A1, R0458, ratified 2026-09-11: Kickstart 1.3 is exactly such a guest: it enables COPEN at f109
  with neither a strobe nor a prior reload. Under CC-18′ the Copper halts
  at the first refused pair from PC 0.)*
- The tick gains the Copper stage after the bitplane engine, gated
  behind `DMAEN && COPEN` (one mask test idle); Gate 4 measures the
  per-CCK delta (the R0408 shape).
- **The blast radius, stated once and matching the Amends block**
  (the re-attempt's NF-2 — rev 1's "changes nothing" line survived
  here and is deleted): the arbiter (`cpu_slot_is_eligible` gains
  the second claim), `steal_wait`'s semantics (widened), memory's
  decode (the strobe direction category; the delegation refactor).
  The fetch itself uses R0410's threaded view and the register
  classes unchanged.
- **R0410's bounded-denial guarantee is RETIRED, honestly (the
  re-attempt's NF-1 — rev 2 claimed it survived; it does not):** a
  back-to-back MOVE run claims every even slot with no gap (H,
  H+2, next FETCH1 at H+4), so no register value bounds the denial
  loop any more. This is historically faithful — F-CP8's "steals
  memory cycles from … the 680x0" is exactly this — and the joint
  product of four CORRECT decisions (even parity; Copper > CPU;
  CC-18's suppression; the zero-PC reset): from the model's own
  reset state, COPEN enabled with no location-register init runs an
  unbroken stream of suppressed MOVEs from zeroed chip RAM and
  starves the CPU indefinitely — re-armed every frame by the VB
  reload, since `cop1lc` is also 0 (the §24.3 zero-PC row,
  corrected: the window is NOT bounded by the first VB).
  *(Amendment A1, R0458, ratified 2026-09-11: under CC-18′ the Copper halts at the first zero pair and is
  re-armed at each VB reload, so the CPU is not starved. The unbounded
  denial holds for LEGAL MOVE runs only.)*
  **Amends, extended:** `am_bus.c`'s bounded-denial comment and its
  acceptance assertion are amended by this release. **§24.3 row:**
  "Unbounded denial under a Copper MOVE run | faithful (the
  hardware hangs the same way); impact: a guest bug can hang the
  machine's ARBITRATED accesses, presenting as a CPU/memory defect
  during Historical Boot | resolution: the model keeps the faithful
  non-termination posture; a DIAGNOSTIC step budget (debug aid, not
  semantics) is the named option if debugging ever needs it; owner:
  the milestone release flow; trigger: Historical Boot's first
  encounter or Francesco's request". **Demonstrated on day one, at
  Gate 3:** `test_agnus_skeleton.c`'s own DMACON writes enable
  COPEN over zeroed chip RAM and the suite hung exactly as
  predicted (measured: zero free even slots in 2000 CCK); repaired
  with the manual's own stop idiom (`park_the_copper`), the
  hazard's status upgraded from disclosed to demonstrated. Design §6 group 9 asserts what
  is TRUE: total CPU starvation for the run's duration, progress
  once the list reaches a WAIT.
- **State-file rows, verbatim at ratification:** CC-17 ("Copper
  reset state | undetermined by node002A's own admission; the model
  fixes all-zero/FETCH1 (pinned = 0); COPCON reset-0 is SOURCED
  (node0029) | trigger: hardware evidence; owner: the milestone
  release flow"); CC-18 ("**blocked MOVE: write suppressed, Copper
  continues** — node0052's full sentence gates the WRITE and
  node0057 enumerates the only stop mechanisms; rev 1's halt is the
  recorded rival | trigger: hardware evidence; owner: ditto")
  *(Amendment A1, R0458, ratified 2026-09-11: the CC-18 row is rewritten as CC-18′ at R0458's Gate 5, with its
  trigger and the open details of A1.3.)*;
  SRC-2 ("Copper destination ranges — THREE printed statements:
  node0052 ($80+/CDANG $40-$7E/never $00-$3E, modelled — its own
  '$FF' ceiling contradicted by node0054's $100/$180 MOVEs and read
  as $80+), node004A ($20/$10, incoherent against Appendix A's
  layout), node00AC ($03E-$07E, the ECS subtext SOURCED) | trigger:
  hardware evidence; owner: ditto"); the H-3 row appends "the
  Copper is the second even-class claimant since R0411; steal_wait
  widened to cover both DMA claimants (per-thief attribution
  deferred, named)"; the BFD deferral joins the blitter-release
  trigger list. **Gate 3's model, restated against the enlarged
  scope: Opus via gate-new-mechanism-implementation — the release
  touches the arbiter and memory's decode, which strengthens rule
  13's case.** **The R0410 regression check, SHOWN (the
  re-attempt's condition 12):** `test_bitplane_dma.c`'s
  `configure()` writes `DMAEN|BPLEN` and never COPEN, so
  `cop_claimed` stays 0 throughout that suite — both group-2
  steal_wait assertions are numerically untouched and their texts
  ("the denial Agnus caused") stay true, the Copper being inside
  Agnus. Verified by the re-attempt reviewer and carried here as
  the §24.2 demonstration.
- No oracle covers the Copper; purpose-built tests per the design,
  crowned by the full documented loop (list → WAIT → MOVE →
  COPER → $06C entry).

## Future implications

- The blitter release brings BFD's real semantics, the CDANG-
  protected registers' effects, and F-CP8's blitter half.
- The sprite release inherits SRC-1 (unchanged) and the Copper's
  mid-frame writes to sprite registers.
- Denise consumes the Copper's mid-screen register writes (the
  device's whole purpose); the interlace-timing release takes
  node005C.

---

## Amendment A1 (R0458, RATIFIED and SHIPPED 2026-09-11, revision 2) — a Copper MOVE to a register it may not write halts the Copper until the vertical-blank reload or a CPU jump strobe (CC-18 replaced)

**Status:** **RATIFIED by Francesco in writing, 2026-09-11 ("Ratifico tutto")**, revision 2, with A1.6's three decisions (below). **Target-validated** on the Pi the same day: the pre-hand screens are clean, and `max_step_cck` is 248. **SHIPPED by R0458** (merge `132f71e1`). This is the clean ratified text. The Gate 0 record is `releases/R0458_KS13_PreHand_Screens/docs/research_gate0.md`. The Gate 2 history (three attempts) and the target reading are in `releases/R0458_KS13_PreHand_Screens/docs/adr_history.md`. It is its own release under §28.3.

**Amends** (each annotated in place at Gate 3):
- **ADR-0027 itself:**
  - **D2:** the state list "WAITING / WAKEUP — no HALTED state at rev 2"
    gains HALTED;
  - **D4:** the paragraph "A BLOCKED move — CC-18 … the Copper CONTINUES",
    and its reliance on node0057 enumerating "the only two stop
    mechanisms";
  - **Alternative (D):** it recorded the halt as the rejected rival;
  - **the Consequences paragraph** on "an unbroken stream of suppressed
    MOVEs" from the reset state;
  - **the Consequences' §24.3 pre-first-VB bullet:** Kickstart 1.3 is
    exactly such a guest, enabling COPEN at f109 with neither strobe nor a
    prior reload;
  - **the Consequences' bullet "State-file rows, verbatim at
    ratification":** it restates CC-18 as "write suppressed, Copper
    continues … node0057 enumerates the only stop mechanisms", and SRC-2
    as well.
- **Other ratified ADRs:**
  - **ADR-0052 A1.6**, "the step-granular field boundary": the G3-F1
    300-row case;
  - **ADR-0056:** its Context ("the measured wait the HAL cannot own
    (G3-F1)"), D3's reliance on that wait, and Alternatives (A) and (J),
    which argue from it.
- **Register rows** (`HISTORICAL_BOOT_MILESTONE_STATE.md`, by title):
  - CC-17 (the reset state, now exercised by Kickstart);
  - CC-18;
  - SRC-2 (the destination ranges, which now decide halting);
  - both "unbounded denial under a Copper MOVE run" rows, the carried one
    and the one whose trigger fired, which is dispositioned by this
    amendment;
  - the polled-audio row ("FIRED again (G3-F1)");
  - G3-F1 ("a model step can hold the core for ~19 ms");
  - the step-granular field boundary.
- **R0449's Gate 0 record:** its hypothesis that the flicker occurs on a
  real A500 is superseded.

**Unchanged:**
- **D1 and D3.**
- **D4's other contents:** MOVE, WAIT, SKIP, the SRC-2 ranges and a legal
  MOVE's two slots.
- **D5, D6 and D7:** the vertical-blank reload, the COPER chain (INTREQ is
  ≥ $80), and the scope.

### A1.1 — The conflict, and the finding it reverses

- **The original decision.** ADR-0027 adopted CC-18 at rev 2 on R0411's
  Gate 2 finding **F-3**, which was BLOCKING
  (`releases/R0411_Copper/docs/gate2_review_attempt1.md`, "F-3 — BLOCKING.
  CC-18 (blocked MOVE halts the Copper) invents a stop mechanism the
  sources contradict, on a truncated quote"). F-3 had two arguments, and
  this amendment answers both.
  - **(a) The source argument:** node0052 gates the WRITE, and node0057
    "states no stop mechanism exists beyond an impossible WAIT and COPEN".
    - node0052's full sentence is correctly quoted by F-3. It gives the
      purpose of the gate, and it is compatible with the halt as much as
      with continuing: it does not say what the Copper does after a
      refused fetch.
    - **node0057 does not say "only".** Its text is "No stop instruction
      is provided for the Copper" followed by "You can also stop the
      Copper by disabling …" (COPEN). The claim that it "enumerates the
      only stop mechanisms", made by F-3 and by D4 and Alternative (D),
      was an inference. This amendment retracts it.
    - node0057 describes the documented instruction set. It does not
      describe the illegal-access path.
    - **The primary sources are silent**, so F-3's "the sources speak, and
      they speak the other way" does not hold. It is a convention over a
      silence. ADR-0027 recorded CC-18 as a convention with the trigger
      "hardware evidence", even though D4 argued it from node0057's "only".
  - **(b) The observable cost F-3 named** ("one stray MOVE … stops the
    Copper for the remainder of the frame, losing every subsequent
    mid-screen write"). It is real, and under A1 it is the model's
    behaviour: any MOVE to a protected register truncates the list until
    the next VB reload or CPU strobe. This consequence stands or falls with
    H-1 (A1.5), and it is exactly what the evidence below bears on.
- **The evidence.** Kickstart 1.3 sets the Copper's second list to memory
  whose first instruction is a MOVE to `$000` (research record §2.2, each
  writer traced to its instruction).
  - The decisive case: graphics init sets `gb_LOFlist := copinit + $A0`
    (`$4C0`, 64 bytes past copinit's 96-byte allocation, zeroed by exec's
    chip-RAM clear), and it is in force from f111 to intuition's first
    LoadView.
  - Two more bad pointers occur: COP2LC `$000` at f109, and intuition's
    LoadView through a NULL `LOFCprList` (address 4, ExecBase `$C00276`,
    truncated to `$276`). The `$4C0` case alone carries the argument.
- **What CC-18 does with the `$4C0` pointer.** The Copper walks 17,097
  illegal MOVEs (68 KB) per frame, and the CPU gets about 3 % of its slots
  for 3 s. The walk then reaches memory intuition wrote and executes
  garbage: **the green HAM frame**, reached past 503 illegal MOVEs from
  `$4C0`.
- **What CC-18 does with the `$276` pointer.** It produces **the
  `$780`/`$380` bands**, past 99 illegal MOVEs from `$276` (research record
  §2.2 items 5–6). Francesco saw both on the Pi. The hand appears at 7.9 s.

### A1.2 — What the sources establish, and what they do not

**Primary** (the AHRM corpus; the complete sweep and dispositions are in
research record §3.1, with node0036 and node0047 added as irrelevant):
- **The gate:** node0052 ($00–$3E "cannot affect at all"; $40–$7E only with
  CDANG); node0029 (COPCON, cleared at reset).
- **The documented stops:** node004B (the impossible WAIT) and node0057
  (COPEN).
- **The reload paths:**
  - the vertical-blank reload: node002A ("COP1LC is automatically used at
    the beginning of each vertical blank time"), ratified as unconditional
    in D5. node0050's "no matter what the Copper is doing" sits in the
    "end of vertical blanking" sentence, which D5 records as the timing
    outlier, so it is not relied on;
  - the strobes: node0050 and node0051.
- **The cycle shape:** node002A.
- **No node says what follows a refused MOVE.**
- **node0050's "Instruction fetch continues sequentially until the Copper
  is interrupted by another jump address strobe"** describes sequencing, not
  an exhaustive list of states. Read literally, it would also exclude WAIT,
  which node004B documents. It is noted as the one text that, read alone,
  leans towards continuing.

**Secondary** (Manifest §4.3.1; the reliability evaluation is in research
record §3.3; hypothesis grade throughout):
- **Commodore's own Kickstart 1.3 on the original machine** (the admitted
  class, gross outcome only).
  - An original 1.3 A500 does not show the green HAM frame or the bands.
    The green frame requires the Copper to run past 503 illegal MOVEs from
    `$4C0` (research record §3.2(b)), and the bands past 99 from `$276`. So a refused MOVE does not
    let the Copper continue through the following memory.
  - It does **not** decide the exit (strobe versus VB), the halt instant or
    the COPEN behaviour.
- **Emulator source code**, read as a cross-check and never as a code
  donor. **This is the first use of emulator source as evidence about
  chipset behaviour in this project**; earlier ADRs recorded WinUAE as not
  consulted, and the Emu68 approval is CPU-scoped. The admission is put to
  Francesco (A1.6).
  - **WinUAE 5.0.0** (tag `5.0.0`, commit `975a167c`, `custom.cpp`):
    - `test_copper_dangerous` stops the Copper after the IR2 fetch is
      charged;
    - **it does not resume on a CPU strobe.** `COPJMP` computes `wasstopped
      = … COP_stop && !vblank` and keeps the Copper stopped. The only exit
      is the vertical-blank `COPJMP`.
  - **WinUAE master** (commit `d9a702b5`, `custom.cpp`):
    - the cycle path never re-arms the IR1 fetch after an invalid MOVE
      (`validmove`, around lines 9122–9134);
    - `COPJMP` resumes it on a strobe (`startstrobe`, around lines
      2936–2945), and the vertical blank's `COPJMP(1, true)` (around line
      10934) resumes it at the frame.
  - **vAmiga** (commit `db1d4e5a`):
    - `CopperEvents.cpp:144–145` stops the Copper on an illegal address
      ("Stop the Copper if address is illegal");
    - `CopperRegs.cpp` `pokeCOPJMP1/2` → `Copper::switchToCopperList` →
      `COP_REQ_DMA` resumes it on a strobe;
    - the vertical blank resumes it too.
  - **Boundaries.** All three treat every destination below $80 as illegal
    without CDANG and below $40 with it on OCS, which matches node0052 (the
    model's SRC-2 reading). Their ECS CDANG-set rule (every register
    writable) matches node00AC's ECS CDANG-set clause.
    - node00AC's own OCS lower bound ($03E) differs, as SRC-2 already
      records.
    - node00AC's ECS CDANG-clear clause also differs: neither emulator
      implements it.
  - **Independence is not established.** The implementations share the
    identical three-way rule, and no calibration basis is cited.
  - **Francesco's FS-UAE run** (`evidence_fsuae_2026-09-11.md`) runs a
    WinUAE-derived core. No version is recorded, so it corroborates the
    gross outcome of that core, not the pinned revisions. It is not a
    further line of evidence.
- **Francesco's recollection of a real A500 boot** (the admitted class,
  gross outcome only): "Il mio ricordo dell'amiga 500 non ha quegli
  artefatti verdi all'avvio della rom" (2026-09-11). His A500 shows no
  green artefacts when the ROM starts. This is the first instance of the
  class on the record for this question, and it corroborates the gross
  outcome.

**H-1 is adopted as a convention with a hardware trigger, not as fact**
(§6.4): the gross-outcome argument, plus emulator cross-checks. The
trigger is a Copper bus trace of a MOVE to a protected register on an OCS
A500. This is C-BL13's shape at R0450.

### A1.3 — The decision

**CC-18 is replaced by CC-18′.** A Copper MOVE whose destination
`cop_move_allowed` refuses:
- **Consumes its two fetch slots (4 CCK).** This is node002A's cycle
  shape, as before.
- **Halts the Copper.** A halted Copper is off the bus: it claims no slot,
  fetches nothing and compares nothing.
- **Leaves the halt only by:**
  - the **vertical-blank reload** at (hpos 0, vpos 0) from COP1LC, which is
    unconditional (D5, node002A; the three emulators agree). HALTED is
    tested after that reload;
  - a **CPU access to COPJMP1 or COPJMP2**, read or write (node0051; F-4's
    read strobe). The model already implements both exits; each sets FETCH1
    and reloads the PC.
  - A halted Copper executes nothing, so it cannot strobe itself.

**The strobe exit.** The strobe loads the location "into the Copper
program counter … from which its next instruction will be fetched"
(node0050, node0051), and the AHRM's startup rule relies on a strobe: it
"insures a determined startup address and state" (node002A) and "ensures a
known start address and known state" (node0056). WinUAE master
and vAmiga agree. **WinUAE 5.0.0 dissents** (VB only) and is recorded as
such. The Kickstart boot does not discriminate between the two: a VB-only
variant produces identical output over 600 frames, because no CPU strobe
occurs while the Copper is halted.

**SKIP.** In the model a satisfied SKIP over a protected MOVE never
fetches it, so it does not halt. All three secondary implementations
halt. The divergence is a consequence of D4's SKIP shape, and it is
recorded with H-1's trigger and pinned by a test.

[Amended by ADR-0027 A2 (R0585), RATIFIED 2026-12-10 ("a: ratifico A2 (Recommended)"); placed 2026-12-11: a taken SKIP over a protected MOVE now halts (CC-50); "pinned by a test" is now: tests/machine/test_copper.c group 3's last case, amended, and R0585's own tests.]

**Mechanism:**
- one new `cop_state` value, `AM_CHIPSET_COP_HALTED`, added after WAKEUP.
  FETCH1 stays pinned to 0, and the reset is unchanged (CC-17);
- in `cop_execute`, a refused MOVE sets HALTED;
- in `cop_tick`, HALTED returns before the WAIT comparison and the slot
  claim;
- the class table `am_ep_cop_class` and the header comments follow.

**Left open, with the same trigger:**
- **the strobe exit** (WinUAE 5.0.0's dissent);
- **whether toggling DMACON's COPEN restarts a halted Copper.** The model
  keeps it halted until an exit;
- **the exact instant**, within the IR2 cycle, at which the halt takes
  effect.

### A1.4 — Alternatives

- **(a) Keep CC-18.** Rejected: the model then contradicts the gross
  outcome of Commodore's own OS on the machine (the admitted class), and
  no source, read in context, supports continuing (node0050's sequencing
  sentence, A1.2).
- **(b) A halt that only the vertical-blank reload ends** (WinUAE 5.0.0's
  behaviour). Not chosen:
  - the strobe is the documented way to load the program counter and
    restart the Copper (node0050, node0051, node0056, node002A);
  - WinUAE master and vAmiga resume on it;
  - the Kickstart boot cannot tell (b) from A1.3.

  It is kept as the recorded dissent.
- **(c) Halt on any "poorly formed" list** beyond the protected-register
  gate. Rejected: no source defines one, and it would invent a mechanism.

### A1.5 — Consequences

- **The host Kickstart 1.3 boot** (research record §4.3; reproduced
  independently by Gate 2 attempt 1):
  - black, then `$444`, `$888`, white, and **the hand at f212 (4.24 s)**
    where it was f394;
  - no green frame and no bands;
  - the longest CPU step is **248 CCK**, where it was 68,239;
  - the hand is pixel-identical.
- **F-3's cost, under H-1.** A stray MOVE to a protected register now
  truncates its list until the next VB or CPU strobe. Software that
  relied on continuing past such a MOVE would lose the rest of that
  frame's Copper writes. That is the behaviour H-1 asserts for the
  machine, and its trigger decides it.
- **G3-F1 dissolves for this boot**, and so does the field boundary's
  300-row case.
  - **After R0458 the Kickstart stage no longer has G3-F1's long model
    steps** (ADR-0056 A2.3). Its in-run status print remains, bounded by
    ADR-0056 A2.2(1). R0454's DMA delivery keeps its general rationale: any
    core-blocking wait longer than the polled FIFO's budget, whether the
    HAL owns it or not (the polled-audio row; ADR-0056 Context). After A1,
    a legal MOVE run is still one, per the narrowed unbounded-denial row.
    Its motivating G3-F1 measurement is annotated as CC-18's.
  - How R0454's pre-declared Kickstart readings are taken is fixed by
    ADR-0056 A2.3's composition rule, now under its own Gate 2 re-review.
    The images carry this amendment if Francesco ratifies it, because that
    is the configuration that ships. This applies by analogy his
    instruction "niente configurazioni intermedie e niente misure
    comparative — si punta direttamente alla configurazione target", which
    `releases/R0377_Target_Performance_Measurement/R0377_Target_Performance_Measurement.md`
    records as standing for its campaign (R0374–R0377, the target
    bring-up).
  - The G3-F1 tolerance rests on boot 3's first window, and is not read
    vacuously.
- **Legal MOVE runs are unchanged:** node0048's "steals memory cycles" still
  holds. The unbounded-denial row is narrowed to legal runs.
- **From the model's reset state** (COPEN with no location-register
  init), the Copper halts at the first zero pair and is re-armed at each VB
  reload.
- **Tests,** as executed by Gate 2 attempt 1 under the halt:
  - **Four `test_copper.c` group-3 assertions flip,** including the MOVE to
    $040 without CDANG, which now halts.
  - **`test_denise_collisions.c` group 6's positive control** (ADR-0039 D5
    obligation 6) relied on the list continuing past a MOVE to $00E. It is
    re-shaped.
  - **Added cases:**
    - HALTED is off the bus: the CPU's exact even-slot count after the IR2
      slot;
    - a COPEN toggle keeps HALTED;
    - the VB reload clears HALTED with COPEN off;
    - a CPU **read** strobe resumes it;
    - a satisfied SKIP over a protected MOVE does not halt.
      [Amended by ADR-0027 A2 (R0585), RATIFIED 2026-12-10 ("a: ratifico A2 (Recommended)"); placed 2026-12-11: now it halts (CC-50).]
  - `test_agnus_skeleton.c`'s `park_the_copper` is kept and annotated.
- **The reference corpus and MCL68 do not use the Copper,** so they are
  unchanged.

### A1.6 — Decisions for Francesco (all taken 2026-09-11)

1. **RATIFIED ("Ratifico tutto").** CC-18 is replaced by the halt, as a convention on the
   admitted class plus emulator cross-checks, with a hardware trigger. It
   is not a fact.
2. **ADMITTED ("Ammetto winUaE e vaniva come riscontro secondario"),**
   recorded in `docs/guides/GATE0_RESEARCH_PROTOCOL.md`. WinUAE and vAmiga
   source code are admitted as hypothesis-grade secondary
   cross-checks for chipset behaviour, on the Emu68 terms: never code
   donors, cited at pinned commits. This is the first such use.
   *(Extended 2026-09-13 by ADR-0060 S6, ratified: the same admission
   now also covers the Amiga disk's on-disk format — R0462's G1, G3, G4 and the
   gap and track length in bit cells — and, by Francesco's further decision
   the same day, the drive's rotation speed.)*
   **If declined,** A1.3 rests on the admitted class and on the primary
   strobe reading (node0050, node0051), and the emulators are recorded as
   consulted, not relied on.
3. **GIVEN:** no green artefacts at the ROM's start on his A500 (A1.2).
   The question asked was: his recollection of a real A500 (Kickstart 1.3, 512 KB +
   A501) booting grey → grey → white → the hand with no other colour. It
   would be the first concrete instance of the admitted class on the
   record for this question. A recollection of green or bands would fire
   the trigger.

---

## Amendment A2 (R0585, RATIFIED 2026-12-10) — a taken SKIP does not step over a MOVE the Copper may not write: it halts (CC-50: CC-18' extended)

**Status:** **RATIFIED by Francesco 2026-12-10** (ratification questions `releases/R0585_Copper_Skip_Halt/docs/gate1/risposte_ratifica.txt`, all "a": Q1 *"a: ratifico A2 (Recommended)"* (the rule, a declared convention under his Section 6.4 waiver *"b: regola da WinUAE/vAmiga"*); Q2 *"a: accetto, undicesima patch (Recommended)"* (the Manifest 2.3.1 reading for the Reference patch); Q3 *"a: accetto dichiarata (Recommended)"* (the four-clock residue, declared and pinned by T-S11); Q4 *"a: approvo il testo (Recommended)"* (register row R-COP-SKIP-MOVEONLY)); placed by R0585 Gate 3, 2026-12-11; IMPLEMENTED on the host at Gate 3; SITTING PASSED 2026-12-12 (rule L 181 of 181 windows, none negative, +7 us at t=325; the board Oracle PASS over 10,011 fields on Rainbow Islands, click at field 1678); **FROZEN 2026-12-12 (R0585)**, his "a: congela e unisci (Recommended)" (releases/R0585_Copper_Skip_Halt/docs/gate5_freeze.txt); the Frozen Reference's eleventh correction, tag `frozen-reference-r0585`; A2 shares H-1's hardware trigger (CC-18''s). Follows A1 (R0458). Amends the "SKIP" paragraph of A1.3 and annotates A1.5's last test bullet; Decision D4's SKIP shape is otherwise untouched. The text below is the ratified `docs/gate1/adr_amendments.txt`, section A2, verbatim (its "PROPOSED" status line replaced by this one). Frozen text elsewhere in this file is only annotated, never rewritten.

```
**A2.1 Context.**
  A1.3 recorded, under "SKIP": "In the model a satisfied SKIP over a protected MOVE never fetches it, so it does not halt. All three secondary implementations
  halt. The divergence is a consequence of D4's SKIP shape, and it is recorded with H-1's trigger and pinned by a test." The pin is
  tests/machine/test_copper.c group 3's last case (:955-972): "a satisfied SKIP over a refused MOVE does NOT halt".
  The games campaign (2026-12-10) found that the divergence is not harmless. Rainbow Islands (Taito, 1987; the cracked ADF read in place) never enables DMA
  again after its loader hands over; the model's Copper clears DMAEN at field 3294. The chain, from the model's own Copper log: the game's list at COP1LC =
  $214E has no end WAIT ($FFFF,$FFFE); after its last WAIT (V=$FF, H>=$7E) the Copper reads the game's entry code as instructions: MOVE $1FA (harmless); a WAIT
  (passes at once on line 255); a SKIP, words $41F9,$00DF (taken at line 255); and the instruction after the SKIP is a MOVE to register $000 (words $F000,$317C,
  the high word of the code's "lea $dff000,a0"), which the Copper may never write (node0052: "Those it cannot affect at all are numbered $00 to $3E
  inclusive"). The model steps over that MOVE without reading it and goes on through the rest of the entry code read as instructions (WAIT, MOVE $17C, MOVE INTENA, WAIT, MOVE $17C: rainbow_copper.txt section 5) to MOVE DMACON <- $43E8, which clears DMAEN, BPLEN, COPEN,
  BLTEN, SPREN and AUD3. Both emulators halt at that MOVE. vAmiga, RUN at the pin, plays the game with DMAEN set for 200 s and stops its Copper exactly at
  the MOVE. The same chain recurs every field once the Copper restarts at the vertical-blank reload: the rule fires 9,401 times in 13,500 fields (7,888 at the entry-code MOVE $F000, 1,513 in the game's earlier lists at $9A46).

**A2.2 What the sources establish, and what they do not.**
  PRIMARY (the AHRM corpus, /home/francesco/ahrm_adcd21/txt; nodes reread at Gate 1): SILENT on the question. node0059: "The SKIP instruction causes the Copper to
    skip the next instruction if the video beam counters are equal to or greater than the value given". node002A (the instruction table): "SKIP  Skip if beam
    counter is equal to or greater than (skips following MOVE instruction unless beam position has been reached)" - read for the word MOVE only; its "unless"
    runs opposite to node0059 and to its own first clause and is NOT relied on (recorded dissent inside the source). node002A on COPINS: generated "every Copper
    cycle except for the second (IR2) cycle of the MOVE instruction". node0052: the Copper cannot write $00-$3E; $40-$7E only with CDANG. node0057 names the
    documented stops ("No stop instruction is provided ... WAIT for an event that cannot occur"; disabling COPEN) without saying "only". No node says whether
    the protection applies to the destination of a MOVE that is skipped. Two readings:
      (R1, the model's before this amendment) a skipped MOVE is not executed at all, so its destination is never tested;
      (R2, both emulators') the MOVE's two cycles happen and the skip only inhibits the WRITE; the protection is a test on the address and fires. [INFERRED: no
        node states the order of the test and the skip.]
  SECONDARY (HYPOTHESIS GRADE: admitted by ADR-0027 A1.6 item 2 and recorded in GATE0_RESEARCH_PROTOCOL.md; never code donors; the weighting is theirs):
    vAmiga, pinned 7ae9531039c54669eb821e748220652a3854d34b, Core/Components/Agnus/Copper/CopperEvents.cpp: COP_FETCH :89-102 (a SKIP sets the skip flag at :99,
      :102 "if (!getBFD()) skip &= !agnus.blitter.isActive()"); COP_MOVE :127: IR2 read :135, advancePC :136, the protection test :145 ("if (isIllegalAddress(reg))
      { agnus.cancel<SLOT_COP>(); break; }"), the skip honoured AFTER it :151 ("if (skip) { skip = false; break; }"); the flag cleared at :208 (COP_WAIT2), so only a
      MOVE is skipped. Copper.cpp :395-402 isIllegalAddress ("if (cdang) return agnus.isOCS() ? addr < 0x40 : false; else return addr < 0x80;"), the same set as
      cop_move_allowed on OCS. The two files are the pinned blobs BY CONTENT (git blob sha 29b51949ef02... and 4089ccc7f93c..., equal to the pin's tree listing).
    WinUAE, pinned 975a167c7636d563db1c8b3292f690b6f30e71d2 (5.0.0), custom.cpp (the copy read, sha256 9385a46bb06c...; the pin is R0584 Gate 0's): COP_read2 :10617;
      IR2 read and its slot charged first :10678-10679; the stop :10687 test_copper_dangerous(reg) then "if (!copper_enabled_thisline) return;"; the skip turns
      the write into a NOOP only AFTER it :10693 ("if (cop_state.ignore_next > 0) reg = 0x1fe;"); test_copper_dangerous :8204-8214 ("addr < ((copcon & 2) ?
      (ecs_agnus ? 0 : 0x40) : 0x80)" stops the Copper); COP_skip :11002-11010 (ignore_next = 1 when "!coppercomp(hpos, false)", i.e. the beam has reached the
      position); ignore_next is cleared at :10643 and :10732 and read only at :10693: only a MOVE is skipped.
    Two emulators, two code bases, the same order: protection first, skip second. INDEPENDENCE IS NOT ESTABLISHED (one lineage is possible; A1.2 says so for the
      same pair). vAmiga was RUN by the research and by the fresh check (Copper breakpoints at the SKIP and the MOVE; DMAEN set 400 of 400 samples over 200 s);
      WinUAE was NOT run (read from source only).
  ADMITTED CLASS (gross outcome only): original software that runs. Rainbow Islands ships and plays on a real A500; under R1 the model's Copper kills the display.
    The ADF is a cracked copy; the junk the Copper executes is the game's own entry code, so a crack-specific cause is unlikely but not excluded.
  CONVENTION, NOT FACT (Manifest 6.4): the step "real silicon behaves as R2" is an inference from one game that runs plus two emulators. It is adopted under his
    explicit 6.4 waiver ("b: regola da WinUAE/vAmiga", 2026-12-10), the same class as CC-18' (R0458), with a hardware trigger (A2.7).

**A2.3 The decision.**
  RULE (CC-50): when a SKIP's condition holds (the beam compare and the Blitter gate, as today) and the instruction following it is a MOVE (IR1 bit 0 = 0) whose
  destination cop_move_allowed refuses (offset < $40, or $40-$7E with CDANG clear), the Copper does not step over it. The MOVE is fetched in the ordinary way
  (IR1, IR2: two slots, 4 CCK, as CC-18' prescribes) and refused; the Copper halts (COP_HALTED) and leaves it only as A1.3 says (the vertical-blank reload; a CPU
  access to COPJMP1/2).
  UNCHANGED: a taken SKIP over an allowed MOVE, a WAIT or a SKIP steps over it (four bytes, no slot) as today; a SKIP not taken changes nothing.
  TIMING (his Q1 a, "spende i due slot"). The halt spends the refused MOVE's two slots, like CC-18' and like both emulators (both read IR2 before the protection test).
  DECLARED RESIDUES (stated, not tuned):
    (a) the refusal is decided at IR2 time (COPCON as of that slot); the decision "do not step over" is made at the SKIP's compare slot from the word then in
        chip memory and COPCON then. A write to the skipped word or to COPCON in the interval (about four colour clocks, longer where bitplane DMA denies the Copper its even slots) can make the two disagree in EITHER
        direction: peek "refused" / IR2 "allowed" EXECUTES the MOVE (the emulators skip it); peek "allowed" / IR2 "refused" SKIPS it (the emulators halt). The
        Copper cannot write COPCON ($02E is in its never range) and the blitter writes chip memory, not registers: the skipped word can be rewritten by the CPU or
        the blitter, COPCON only by the CPU. Not observed in the 35 titles run, but not measured on purpose: a reasonable expectation, not a proof
        (Gate 1 ratification_check.txt U4/U5).
    (b) the halted Copper's PC is past both words, as after CC-18' and in the emulators (advancePC before the test).
  MECHANISM (no new state): in cop_tick's SKIP_CMP, when the condition holds, read the word at cop_pc (the call the fetch makes: no bus cycle, no side effect); if it
  is a MOVE and cop_move_allowed refuses its destination (word & $1FE), leave cop_pc where it is; otherwise advance it by four as before. cop_state returns to
  FETCH1. The next fetch reads the MOVE and cop_execute's existing refusal halts. One hunk in src/machine/am_chipset.c and the same hunk in
  reference/src/machine/am_chipset.c; cop_move_allowed, cop_execute and the class table are unchanged. The exact text is specs/spec.md section 3.

**A2.4 What this amendment does NOT decide (recorded, not fixed; his Q2 a).**
  The model skips ANY instruction after a taken SKIP; both emulators skip only a MOVE (vAmiga clears the flag at COP_WAIT2 :208; WinUAE reads ignore_next only in the
  MOVE branch :10693); node002A says "skips following MOVE instruction", node0059 says "the next instruction" (A2.2 on the "unless"). This amendment does not touch
  it: register row R-COP-SKIP-MOVEONLY (docs/gate1/register_row.txt). Measured trigger: three of 35 titles exercise it (Giana Sisters 1,100 times, Desert Strike 2,
  Rainbow Islands' earlier lists 1,513; t3_regression.txt section 4). Also left open, with A1.3's own triggers: the strobe exit, COPEN's toggling, the exact instant
  of the halt within IR2.

**A2.5 Alternatives.**
  (a) Keep R1. Rejected for the game it stops (Rainbow Islands): the admitted class (original software that runs) contradicts it.
  (b) Halt in the SKIP's compare state, spending no slots (the research's scratch form). Rejected (his Q1 a): it halts four colour clocks earlier than CC-18' and
      both emulators and needs the same read; the proposed form is no larger and IS the existing halt.
  (c) A skip flag carried to the MOVE's IR2 (the emulators' exact order, which would also remove residue (a)). Rejected: a new Copper state and field for the same
      observable; the four-clock residue is the only difference.
  (d) The campaign's first scratch rule, "a MOVE to $1C0-$1FC halts" (C2). Rejected: neither emulator has it; it was a coincidence of the first junk MOVE ($1FA);
      it changes Desert Strike (88 fields from 13150) and touches Giana Sisters ($1C2) and Turbo Outrun ($1E0).
  (e) Also correct the any-instruction skip here (his Q2 b). Not chosen (his Q2 a): its effect on three titles is not measured and it is not Rainbow Islands' cause.

**A2.6 Consequences.**
  - One assertion of tests/machine/test_copper.c flips (the A1.3 pin; measured at Gate 0 on a scratch build with the rule: 1 FAILED, evidence/copper_tests_flip.txt).
    It is amended where it lives (a ratified rule changed) and the new behaviour gets its own tests in R0585's tests/host/ (specs/spec.md sections 4-5).
    test_copper_skip_instant, test_agnus_skeleton and test_denise_collisions are unchanged (measured).
  - The acceptance set, R0565's nine titles and the campaign's other titles: unchanged, F line for F line (34 of 34; the rule fires 0 times; t3_regression.txt).
    Rainbow Islands changes (first hit about field 1770, first F line that differs 1851, for the campaign's script, whose first click is at 35 s; the first hit follows the click) and plays level 1 (t2_proof.txt; Oracle PASS at epsilon = 0, 13,500 fields).
  - THE MANIFEST 2.3.1 READING. 2.3.1 allows the Reference to be corrected "only to correct a behaviour shown wrong against the Authorized Technical Ground Truth (4.3.1) - never to follow the new machine". The primary ground truth is silent here (A2.2): the Reference is NOT shown wrong against a primary source. The reading offered to him: the Reference's Copper kills Rainbow Islands' display, a game that runs on a real A500 (the admitted class of A1.2/A1.3), so it is corrected under the declared convention CC-50 - the same ground as R0458's CC-18' - and not to follow the machine. A reading of 2.3.1 at the grade of the convention, not a finding; the Oracle at epsilon = 0 cannot test the rule (both trees carry it). If he does not ratify the reading, no Reference patch is cut and the title is not compared by the Oracle.
  - The Frozen Reference is corrected: the eleventh correction (after R0584's tenth), tag frozen-reference-r0585, one hunk in one file (specs/reference_correction_plan.md).
  - check_cck_structure.sh reads DIFFERS at SC1 (enter_one_cck.part.0, 3,612 -> 3,644 instructions, measured at Gate 0; SC2 SAME): a Spooky Town rule-L row and
    a board-Oracle row on Rainbow Islands in the sitting (spec section 9).

**A2.7 Convention row (written into the register at Gate 5).**
  CC-50 | convention | Custom Chipset (the Copper) | "a taken SKIP does not step over a MOVE to a register the Copper may not write; the MOVE is fetched (two slots) and
  refused (halt, CC-18')" | trigger: a Copper bus trace on an OCS A500 of a list in which a taken SKIP precedes a MOVE to $000-$03E, showing whether the Copper
  stops, and at which slot; discharge as for CC-18' (H-1's trigger is shared). Evidence grade: hypothesis (two emulators at pinned commits, one of them run; original
  software that runs). Declared under his 6.4 waiver.

**A2.8 Decisions (taken at Gate 0 and to ratify here).**
  Taken at Gate 0 (docs/gate0/risposte.txt, all "a"; "Gate 0 Q1-Q5" there, not the ratification questions' numbers): Q1 two slots spent; Q2 the any-instruction skip is a register row outside R0585; Q3 Sonnet for every Gate; Q4 two board
  rows; Q5 one Reference patch, the eleventh. To ratify at Gate 1 with this text: (1) the rule as a declared convention under the 6.4 waiver (A2.2, A2.3);
  (2) the 2.3.1 reading for the Reference patch (A2.6); (3) the timing and the residue (A2.3); (4) the register row R-COP-SKIP-MOVEONLY's text (docs/gate1/register_row.txt). (docs/gate1/ratification_questions.txt.)

**A2.9 AMENDS / ANNOTATES (placed at Gate 3; every older text is annotated, never rewritten).**
  | ADR-0027 text | place | annotation |
  | A1.3 "SKIP." paragraph | docs/adr/0027-copper.md :635-637 | "[Amended by ADR-0027 A2 (R0585): a taken SKIP over a protected MOVE now halts (CC-50).]" |
  | A1.5 last test bullet "a satisfied SKIP over a protected MOVE does not halt" | :723 | the same annotation |
  | the A1.3 sentence "pinned by a test" | :637 | "now: tests/machine/test_copper.c group 3's last case amended; R0585's own tests" |
  | tests/machine/test_copper.c comment :955-956 and message :966-968 | the file | "[R0585, ADR-0027 A2: was: does NOT halt]" |
  | cop_tick SKIP_CMP comment (new text) | src/machine/am_chipset.c, Ref | the R0585 comment of the hunk |
  Not annotated: D4's SKIP shape (the model's three-cycle compare of R0505 is unchanged).
```
