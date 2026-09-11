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


- **Status:** **Amendment A1 (R0458: a Copper MOVE to a protected register halts the Copper, CC-18 replaced) PROPOSED 2026-09-11; see the end of this document.** **RATIFIED by Francesco, in writing, 2026-08-28**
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
   WAITING / WAKEUP — no HALTED state at rev 2; FETCH1 pinned = 0). **Reset — convention CC-17**: the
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
     discharge: hardware evidence; row at ratification. **A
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
     (skip one instruction); then FETCH1.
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
  row.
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
  recorded rival | trigger: hardware evidence; owner: ditto");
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

## Amendment A1 (R0458, PROPOSED 2026-09-11) — a Copper MOVE to a register it may not write halts the Copper until a jump strobe or the vertical-blank reload (CC-18 replaced)

**Status:** PROPOSED. It comes from R0458's Gate 0,
`releases/R0458_KS13_PreHand_Screens/docs/research_gate0.md`. A blind
Gate 2 (Opus) follows, then Francesco's ratification. Until ratification
the code keeps CC-18 (Manifest §11.1). It is its own release under §28.3,
because a validated machine behaviour changes.

**Amends:**
- D4's paragraph "A BLOCKED move — CC-18 … the Copper CONTINUES";
- Alternative (D), which recorded the halt as the rejected rival;
- the Consequences paragraph on "an unbroken stream of suppressed MOVEs";
- the state-file rows CC-18 and "unbounded denial under a Copper MOVE
  run".

Each passage is annotated in place at Gate 3. The rest of D4 is
unchanged: MOVE, WAIT, SKIP, the destination ranges (SRC-2), and a legal
MOVE's two slots. D1–D3 and D5 are unchanged too.

### A1.1 — The conflict

- **ADR-0027 left the question open, with a trigger.** It adopted CC-18
  on node0052's full sentence, which gates the WRITE ("prevents a runaway
  Copper … from accidentally affecting system memory"), and on node0057's
  "No stop instruction is provided for the Copper". The halt was recorded
  as the rival, with the trigger "hardware evidence".
- **What the evidence now shows.** Kickstart 1.3 sets its second Copper
  list twice to memory whose first instruction is a MOVE to `$000`
  (research record §2.2, each writer traced to its instruction):
  1. graphics init sets `gb_LOFlist := copinit + $A0` (`$4C0`, 64 bytes
     past copinit's 96-byte allocation, zeroed by exec's chip-RAM clear);
  2. intuition's first LoadView copies a list pointer through a NULL
     `LOFCprList`, which reads address 4 (ExecBase `$C00276` → `$276`
     after the 18-bit truncation).
- **What CC-18 does with that.** The Copper walks 17,097 illegal MOVEs,
  68 KB, per frame. The CPU gets about 3 % of its slots for 3 s. The walk
  then reaches memory intuition wrote and executes garbage: the green HAM
  frame and the `$780`/`$380` bands Francesco saw on the Pi. The hand
  arrives at 7.9 s.
- **So the model has diverged from every observed 1.3 boot.** The OS
  shipped, and it boots cleanly on the machine, twice per boot relying on
  what happens after an illegal MOVE.

### A1.2 — What the sources establish, and what they do not

- **Primary (the AHRM corpus, the complete sweep in research record §3.1):**
  - The AHRM establishes the gate: node0052 ("cannot be written by the
    Copper"), node0029 and Appendix C.
  - It establishes the documented stops: node004B and node0057, the
    impossible WAIT and COPEN.
  - It establishes the reload paths: node0050 and node0051, a strobe and
    the VB reload at COP1LC.
  - **It is silent on what the Copper does after fetching a MOVE whose
    destination it cannot write.**
  - node0057's "No stop instruction is provided" describes the documented
    instruction set. It does not describe the illegal-access path.
  - node0052's sentence is compatible with both readings.
- **Secondary (Manifest §4.3.1, each evaluated in research record §3.3):**
  - **Commodore's own Kickstart 1.3 on the original machine** (the
    admitted class, gross outcome only). It depends on a halt twice per
    boot and boots cleanly.
  - **Francesco's recollection** of the real A500, the same class: no such
    artefacts.
  - **Two independent, hardware-calibrated emulators.** WinUAE 5.0.0
    (`custom.cpp`, `test_copper_dangerous`) and vAmiga (`CopperEvents.cpp`)
    both stop the Copper on an illegal MOVE, until a COPJMP strobe or the
    vertical blank. Their register boundaries are exactly AHRM Appendix
    C's (node00AC). They are code, not documents, so they are hypothesis
    grade, read as a cross-check and never as a code donor (the Emu68
    footing).
  - **Nothing points the other way.**

**H-1 is therefore adopted as a convention with a hardware trigger, not
as fact** (§6.4). Its trigger is a Copper bus trace of a MOVE to a
protected register on an OCS A500. This is the same shape as C-BL13 at
R0450: a convention replaced when its own trigger fires in the admitted
evidence class.

### A1.3 — The decision

**CC-18 is replaced by CC-18′.** A Copper MOVE whose destination
`cop_move_allowed` refuses:
- consumes its two fetch slots (4 CCK). This is node002A's cycle shape,
  as before: the IR2 fetch is the cycle the MOVE executes in.
- **Then halts the Copper.** A halted Copper is off the bus: it claims no
  slot, fetches nothing and compares nothing.
- **Leaves the halt only by the existing reload paths:** a COPJMP1/2
  strobe, by a CPU access in either direction or a Copper self-strobe, or
  the vertical-blank reload at (hpos 0, vpos 0) from COP1LC. The model
  already implements both; each sets FETCH1 and reloads the PC.

**Mechanism:**
- one new `cop_state` value, `AM_CHIPSET_COP_HALTED`, added after WAKEUP.
  FETCH1 stays pinned to 0, and the reset state is unchanged (CC-17);
- in `cop_execute`, a refused MOVE sets HALTED instead of returning to
  FETCH1;
- in `cop_tick`, HALTED returns before the WAIT comparison and the slot
  claim.

**Left open, with the same trigger** (neither is exercised by the
Kickstart boot):
- whether toggling DMACON's COPEN restarts a halted Copper at its current
  PC. The two emulators disagree. The model keeps its current COPEN
  semantics, under which a halted Copper stays halted until a strobe or
  the VB reload;
- the exact instant, within the IR2 cycle, at which the halt takes
  effect.

### A1.4 — Alternatives

- **(a) Keep CC-18.** Rejected: the model then contradicts the observed
  gross outcome of Commodore's own OS on the machine, in the admitted
  class, and no source supports continuing.
- **(b) Halt until the vertical-blank reload only** (the rev-1 rival, as
  first drafted). Rejected: both secondary implementations also resume on
  a jump strobe, and the strobe is the documented way to restart the
  Copper (node0051, node0056). Under (b) a CPU strobe written to recover a
  list would be ignored until the next frame, with no source for that.
- **(c) Halt on any fetch from outside chip RAM, or on any "poorly formed"
  list.** Rejected: no source defines a malformed list beyond the
  protected-register gate, and it would invent a mechanism.

### A1.5 — Consequences

- **The host Kickstart 1.3 boot**, demonstrated on a scratch patch
  (research record §4.3), goes black → `$444` → `$888` → white → **the hand
  at f212, 4.24 s**, where it was f394. It shows no green frame and no
  bands, and its longest CPU step is **248 CCK** (was 68,239). The hand's
  pixels are identical.
- **G3-F1 dissolves for this boot.** The 68,241-CCK Copper-held steps
  were CC-18's. So do the step-granular field boundary's 300-row case and
  the polled path's clicks in this phase.
  - R0454's DMA delivery keeps its general rationale: waits the HAL does
    not own, such as the stage's own status prints (ADR-0056 A2).
  - Its motivating measurement, however, is annotated as CC-18's
    artefact, not the machine's.
- **Legal MOVE runs are unchanged.** A list of legal MOVEs still starves
  the CPU (node0048, "steals memory cycles … from the 680x0"). The
  unbounded-denial row is narrowed to legal runs, where it stays true.
- **From the model's own reset state** (COPEN with no location-register
  init), the Copper now halts at the first zero pair. It is re-armed at
  each VB reload and halts again, so the CPU is not starved.
- **Tests:**
  - `test_copper.c` group 3: three assertions flip, and the halt/resume
    cases are added;
  - `test_agnus_skeleton.c`'s `park_the_copper` is kept and annotated;
  - `am_bus.c`'s comment gains one sentence.
- **R0449's Gate 0 hypothesis** ("the copper-garbage flicker should also
  occur on a real A500") is superseded by this amendment's evidence.
- **The reference corpus and MCL68 do not use the Copper**, so they are
  unchanged.

### A1.6 — Decisions for Francesco

1. **Ratify A1:** CC-18 is replaced by the halt, as a convention on
   convergent secondary evidence, with a hardware trigger. It is not a
   fact.
2. **Optional corroboration, in the admitted class.** Does he recall the
   real A500 (Kickstart 1.3, 512 KB + A501) going grey → grey → white →
   the hand with no other colour, the hand within about 4–5 seconds? A
   "yes" corroborates. A "no" is weighed against A1.2, not over it.
