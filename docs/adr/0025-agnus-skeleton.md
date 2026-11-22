# ADR-0025 — The Agnus skeleton: beam registers, DMACON, VERTB

> **AMENDED IN PLACE by ADR-0036 (R0426, 2026-09-03) — interpretation
> I-7 RETIRES.** D3 composes DMACONR as `dmacon | 0`, with bits 14 (BBUSY)
> and 13 (BZERO) rendered 0 because no blitter existed to set them. The
> blitter exists: DMACONR now composes
> `dmacon | (blt_busy << 14) | (blt_zero << 13)` **at read time**.
> `AM_CHIPSET_DMACON_MASK` ($07FF) is UNCHANGED and must stay so — the two
> bits are not storage, and a program's DMACON write can no more set them
> than it could before, so D3's "one place responsible for what the
> register can HOLD" survives whole. Nothing else in ADR-0025 changes; for
> a machine that never writes BLTSIZE both scalars are 0 and the
> observable is byte-identical to R0425's (ADR-0028's C-15).


- **Status:** **RATIFIED** by Francesco in writing, 2026-08-28 ("ok
  committa, ratifico ADR0025"), with the residual-registration rows
  (I-8's two residuals, CC-13) added to the live register in the
  same act. History: revision 3 + condition pass; the third Gate 2
  attempt returned PASS WITH CONDITIONS — ten documentary
  conditions, applied and verified BY DIFF per the review's own
  condition 10 — after two FAILs whose reports are archived in the
  release's docs/. Revision 1
  FAILED its Gate 2 (invented reasons; six unread nodes; LOF
  reversed to 0 on the sources — the completeness family's FOURTH
  occurrence, first by reading selection). The **re-attempt ALSO
  FAILED**, with the sharpest finding of the milestone: the sweep
  corrective revision 2 itself authored was written and not
  executed, and running it (F-AG16…F-AG20) resolved I-8 outright —
  node00A2 documents VPOSR's chip-ID field per profile. This is
  revision 3: all twelve re-attempt conditions applied, the sweep
  EXECUTED and recorded as a second Gate 0 erratum. Third Gate 2
  attempt before freeze. Ratification Francesco's.
- **Date:** 2026-08-28
- **Release:** R0409 (single release; Gate 3 on Opus per rule 13 —
  new chipset state and a new memory attach).
- **Amends:** **ADR-0023's custom-register set — extended** (four
  claimed word addresses become eight; the routing, protocol and
  bench-posture rules are REUSED unchanged). Nothing else: ADR-0013's
  clock authority is consumed, not changed (the beam registers READ
  the master clock's counters; nothing writes them — Decision 4);
  R0395's slot grid and R0356's parity eligibility are confirmed,
  not modified (Decision 6).
- **Ground truth:** R0409's research record **F-AG1…F-AG20**, quoted
  verbatim from the complete AHRM cache. The cache's completeness
  closes fetch failure modes ONLY; coverage is the register sweep's
  job, executed and recorded per the fourth standing corrective (the
  record's own two errata document the road here).

## Context

The CIA phase is complete; the milestone order reaches Agnus. Agnus
proper is the beam and the DMA arbiter — but the arbiter's clients
(bitplanes, Copper, blitter, sprites, audio, disk) do not exist yet,
and the fixed channels' slots are the ODD slots the R0356 parity rule
already denies the CPU (F-AG3: "The 68000 uses only the
even-numbered memory access cycles"). What the machine can honestly
claim today is Agnus's *skeleton*: the beam made readable, the DMA
control register with its documented protocol, and the first
hardware-driven interrupt source beyond the CIAs.

## Decisions

1. **Three register groups claimed in the $DFF000 window** (joining
   ADR-0023's word routing, same decode, same CC-7/CC-8-family
   conventions, same bench posture):
   - **VPOSR $004 R, VHPOSR $006 R** — the beam (F-AG7).
   - **DMACON $096 W, DMACONR $002 R** — DMA control (F-AG5).
   - **VPOSW $02A, VHPOSW $02C — deliberately NOT claimed**
     (Decision 4): they fall to the placeholder.
   Direction mismatches and unclaimed window addresses: placeholder,
   exactly as ADR-0023 D2 rules.

   > **Annotated in place by R0427 (ADR-0037 D2, RATIFIED 2026-09-03) —
   > this Decision is not rewritten.** The window's UNCLAIMED SET
   > shrinks by thirty-four even offsets: $102 BPLCON1, $104 BPLCON2
   > and $180–$1BE COLOR00–COLOR31 become live WRITE registers. The
   > window PLACEHOLDER itself is unchanged, and so is the rule that
   > produces it; what changes is which offsets reach it. One
   > consequence for the test suites, recorded because it moved five
   > witness assertions: $DFF180 is no longer an unclaimed-address
   > witness, and the permanent witness R0416 established — $DFF1F6,
   > inside node0060's RESERVED block $1E6–$1FC — takes its place.

2. **The beam registers read the master clock, through an explicit
   attach — no stored pointer in the chipset, no state duplication.**
   New entry point `am_chipset_beam_read(const am_chipset_t *, const
   struct am_timing *, uint8_t reg, uint16_t *out)`: the timing
   arrives as a call argument (the tick's own E3 pattern). **A
   stated departure** from ADR-0023 D2's single custom-read entry
   (that one cannot carry timing without storing a pointer); the
   `chipset` argument currently serves only the initialized check —
   forward provision for BPLCON0/the light-pen latch, said rather
   than silent (§7.2). Memory
   obtains it via **`am_memory_attach_timing`** (the third attach,
   wired only in `am_machine_init`; NULL = bench posture →
   placeholder — ADR-0022 D3's shape verbatim). The arrow is one-way
   and read-only (memory → timing, const). Composition, exact
   (F-AG7's bit layouts):
   - `VHPOSR = ((vpos & $FF) << 8) | (hpos & $FF)` — **H8-H1 IS the
     CCK index**: the register's stated resolution is 280 ns = one
     colour clock, there is no H0 bit, and `timing.hpos` counts
     exactly that. The long line's `hpos = 227` encodes without
     special-casing (8 bits carry 0..255). Pinned by test on both
     line lengths.
   - `VPOSR = (LOF << 15) | (chip_id << 8) | ((vpos >> 8) & 1)` —
     with `chip_id` = $00 (PAL) / $10 (NTSC) per I-8 below, so NTSC
     VPOSR reads $1000 at vpos < 256 (the formula rev 2 carried
     omitted the ID term — the third attempt's NF-2). Bit 0 is V8
     ("Allows PAL
     line counts (313)"; the literal 313 is unreachable in a
     312-line model — one line, stated). **Annotated in place by R0431
     (ADR-0040 D2/D4, RATIFIED WITH CONDITIONS 2026-09-04): the
     parenthesis is now FALSE and is superseded, not rewritten.** A long
     PAL field has 313 lines, so `vpos` reaches 312 and V8 is the bit
     that distinguishes it from line 56 — the gloss this clause quotes
     became load-bearing. The composition itself is unchanged except for
     LOF's source (below). **Bits 14-8 are the Agnus chip-ID field, SOURCED PER PROFILE —
     I-8 re-derived on node00A2 (F-AG16), found by the EXECUTED
     register sweep** (the re-attempt's blocker: rev 2's "awaits ECS
     documentation" pointed at evidence already in the cache): **PAL
     Agnus (8367/8371) = $00 — the reference machine's documented
     value; NTSC Agnus (8361/8370) = $10** — modelled per profile
     (Historical Fidelity first; one constant per profile; the hex
     reading of node00A2's {00,10,20,30} value set is stated in
     F-AG16 as a reading). **Bits 7-1 read 0 — a CONVENTION over an
     unstated hardware behaviour, not a derivation** (third
     attempt's NF-5): LOL and v10/v9 are ECS-only fields
     (corroborated hard by node00AD — the ECS register map marks
     VPOSR "chg", changed BY ECS), but node00A2 itself documents
     that OCS hardware lacking a feature can return BUS RESIDUE
     ("whatever value is left over on the bus from the last cycle
     will be there" — DENISEID). The model has no residue mechanism
     and Reproducibility (§7.3) demands a fixed value: 0, numbered
     into I-8's residual. node018A's "bits 14-1" was the imprecise
     extent, node015F's "Unused" describes the OCS PAL rendering.
     Residual: the hex reading AND the unimplemented-bit rendering;
     discharge: hardware evidence or further documentation — the
     OCS ID values themselves are NO LONGER deferred. **Source
     and ownership of the ID (third attempt's NF-4): derived
     per-read from `timing->standard`** — no chipset state, no
     seeding, nothing to reset (the §15.6 choice made here, not left
     to Gate 3); and stated plainly: **the beam attach now carries
     the video STANDARD as well as the counters** — a chip-identity
     datum, disclosed per §16.3, still read-only and const.
   - **Interpretation I-6, re-derived at Gate 2: LOF reads constant
     0.** Constancy is SOURCED: LACE is "reset on power up" (F-AG13)
     and its carrier BPLCON0 does not exist in the model, and LOF is
     its "auto toggle control bit" (F-AG7) — no interlace, no
     toggling. The VALUE is the cache's own polarity statement
     applied to the model's fixed frame: "0=short frame" (F-AG10),
     and the 312-line PAL frame is the SHORT field ("in PAL, 312,
     then 313 lines" — F-AG12; 262 likewise for NTSC). Revision 1's
     LOF=1 rested on an invented "steady state is the long frame"
     and is reversed. **The interpretive step, named (re-attempt
     condition 5):** node004D scopes long/short FIELDS to
     "(interlace only)"; mapping a non-interlaced fixed frame onto
     the short-field polarity is itself the interpretation. Two
     strengtheners shrink the residual to nearly nothing: (a) the
     residual-free argument — LOF's own name is "long frame", one
     extra line, and a 312-line machine reading LOF=1 would assert
     a 313th line it does not have; (b) the repository's own prior
     record — `am_timing.h` has classified 313/263 as the LONG
     fields since R0325, so revision 1 contradicted the project's
     own header and this revision agrees with it. Second
     corroboration: Commodore's own example code, "If LOF = 0, this
     is a short frame" (node02CD/F-AG19). Discharge: BPLCON0/LACE
     at the bitplane-DMA release; contrary hardware evidence flips
     one literal.

     > **I-6 DISCHARGED at R0431 (ADR-0040 D4), 2026-09-04.** The
     > literal is gone: LOF is the master clock's FIELD FLOP, read by
     > the composition through `am_timing_field_is_long`. I-6's ratified
     > VALUE survives as that flop's reset and forced value — the
     > non-interlaced frame IS the short field — and the interpretive
     > step named above is now corroborated by a second, independent
     > source, node0085's Table 3-13 (241 = 262 − 21 and 283 = 312 − 29
     > for the NORMAL frame; 483 = 525 − 42 and 567 = 625 − 58 for the
     > interlaced pair). The trigger transfers to the flop's base value
     > (hardware evidence), and the register row closes at R0431's
     > Gate 5.

3. **DMACON/DMACONR — register semantics through the R0407
   mechanism, gating nothing yet, and saying so.** Stored mask
   **$07FF** (bits 10-0: BLTPRI, DMAEN, BPLEN, COPEN, BLTEN, SPREN,
   DSKEN, AUD3-0); SET/CLR per node0166 (the same transcription
   INTENA/INTREQ already implement — node0166 itself covers "the DMA
   control register"); bits 12-11 unassigned: write-ignored,
   read-zero. `DMACONR` returns the stored bits with **BBUSY (14)
   and BZERO (13) both reading 0 — I-7, now SOURCED (re-attempt
   condition 3)**: BBUSY "is set when a blit is in progress"
   (node0123/F-AG17 — no blit can be); BZERO "is only valid after
   the blitter has completed its operation" (node0126/F-AG18 —
   pre-blit invalidity is the register's own definition; 0 is the
   deterministic rendering of an invalid read). The blitter release
   re-derives both.
   **No enable bit gates anything this release** — verified: no
   production path consults any DMA enable; the bits are stored,
   readable, and become load-bearing as each channel arrives
   (DMAEN's master role, F-AG5, binds those successors). Stated
   plainly so the register is not machinery pretending to work.
   DMACONR's bit 15 reads 0 under the CC-8 precedent (it falls out
   of the stored mask; cited, not accidental). **Reset value —
   convention CC-13 over a genuine silence** (Gate 2 condition 8):
   node0171 sources THAT the chipset resets ("works much like
   external reset or power on"); no cached node states DMACON's
   power-on value. `dmacon = 0` is the deterministic choice
   (numbered, not "safe posture" — that phrasing was Development
   Convenience standing in for a reason and is retired); discharge:
   Kickstart-era evidence or hardware documentation of the power-on
   register state.

4. **VPOSW/VHPOSW — documented-but-deferred, with the architectural
   reason named**: the beam counters are Master Machine Time's own
   (ADR-0013's authority — the clock is the ONE source of time);
   a device-window write that rewrites `hpos`/`vpos` would let a
   memory access move machine time backwards, a decision far above
   this release. The documented use is "counter synchronization with
   chip test patterns" (F-AG7) — no modelled consumer. Trigger: a
   real consumer, or the interlace work. — **NARROWED at R0431
   (ADR-0040 D4), 2026-09-04: "a real consumer", full stop.** The
   interlace work arrived and needed neither register: the field
   mechanism never writes the counters, it lengthens the field the tick
   already derives. Both places that STATE the trigger are corrected in
   the same release (`include/aminds/am_memory.h`, and the R0409 suite's
   own assertion message).

   *[R0565, ADR-0025 Amendment A1 (= ADR-0040 A1), RATIFIED 2026-11-22: **AMENDED - VPOSW's bit 15 is claimed**; the frame flop is not a counter, so the reason above does not hold for it. V8 and VHPOSW stay unclaimed.]*

5. **VERTB wires into the R0407 backbone at the frame wrap.** The
   chipset tick already observes `hpos == 0 && vpos == 0` (the CIA-A
   TOD point); the same observation sets **INTREQ bit 5** — "at line
   0 (start of vertical blank)", F-AG8's own words — a request that
   latches regardless of INTENA (the R0407 model: INTENA gates
   presentation, never latching) **and regardless of DMAEN — a
   derivation, stated**: Table 7-6 enumerates what DMAEN enables
   ("the channels at bits 8-0") and the beam counter is not among
   them, so the frame wrap fires whatever DMACON holds. **Ordering:
   the VERTB set folds into the tick's existing `changed` flag**, so
   exactly one level derivation runs per CCK and ADR-0023 D3's
   two-derivation-points statement stays true. The first custom-chip
   hardware source; a SOFT-style set of bit 5 remains possible (a
   latch has many writers — a capability, not an existing suite).
   **§24.3 note — the first-frame gap:** the machine's reset ends at
   CCK 20 and the chipset never observes CCK 0, so no VERTB latches
   in the first frame; the first fires at the first true frame wrap
   (~70,804 CCK after reset). Inherited from the tick's own
   observation model; disclosed, not hidden.

6. **The arbiter: CONFIRMED, not modified — with checked and
   conventional separated (Gate 2 condition 9).** The fixed
   channels occupy ODD slots and the R0356 parity rule already
   denies the CPU every odd slot: TRUE against the grid's own
   constants (`am_chipset_slot_class` claims no even position;
   `AM_SLOT_CPU_ELIGIBLE` is exactly the complement), and against
   ch. 6 TWICE — F-AG3's prose and Figure 6-10's own labels
   > **AMENDED by ADR-0030 (2026-08-28):** both halves of the next
   > two sentences are falsified by the first actual reading of
   > Figure 6-9. Count-plus-parity settled the COUNTS, never the
   > ANCHORS — "CHECKED" overclaimed when written; the true
   > positions are disk $07/$09/$0B, audio $0D-$13, sprites
   > $15-$33, and H-M8 is RETIRED (its question mooted: disk is
   > not inside $08-$0F at all).

   (F-AG15). What is CHECKED: refresh/audio/sprite positions
   (count-plus-parity per R0395's record). What is CONVENTION:
   the disk region's exact positions ($09/$0B/$0D — **H-M8**, still
   open). What DISSENTS: node0048, the Copper's own chapter, states
   the reversed parity labelling (F-AG14) — R0395's F-13 resolved it
   2-to-1 against, and **the Copper release inherits that dissent
   directly**. The strobe duty and 227/228 identification (F-AG9)
   are recorded semantics, not implemented. What WILL change the
   arbiter: bitplane DMA (steals EVEN slots at >4 bpl) and
   blitter/Copper competition — each with its device.

7. **Open-hypothesis dispositions this release owes (Gate 2's F-3
   and F-6):**
   - **H-1 (NTSC long-line phase) — RE-CONFIRMED, still open on
     the phase.** Provenance stated honestly (re-attempt condition
     9): `am_timing.c` has quoted node004C's lengths verbatim SINCE
     R0325 and already scoped H-1 to the phase — R0409
     **re-confirms** the lengths from the cache (F-AG11), it does
     not source them anew, and no production comment changes. The
     PHASE (which vpos parity is long) remains conventional. **The
     acceptance suite must not assert the phase as fact**: any
     long-line test derives its expectation from the public
     `am_timing_line_length()` (the static `current_line_length` is
     unreachable from a test TU) and says so.
   - **H-M7 (custom-reg ARBITRATED, by inference) — becomes the
     substrate of every beam value.** VHPOSR is the first register
     whose VALUE is a function of when the cycle is granted; every
     beam assertion rests on the arbitration timing H-M7
     hypothesises, and one existing test already pins the 3-CCK
     figure through $DFF002. The ADR-0023 D7 rider, restated in the
     form the beam suite can honour: beam tests assert the
     COMPOSITION (the value equals the counters at the granted
     CCK), never a hardcoded position reached by counting access
     costs — so an H-M7 correction changes the numbers tests
     compute with, not the assertions' truth.
   - **The light-pen latch — documented-but-deferred** (F-AG10,
     F-AG15): with BPLCON0 LPEN set, VPOSR freezes; LPEN is "reset
     on power up" (F-AG13), so the live read is the power-up
     default. Joins D4's deferral list with the BPLCON0 trigger.

## Alternatives considered

- **(A) Claim the full arbiter now (slot-level requester queue).**
  Rejected (§6.5): machinery with zero requesters is untestable
  structure; the parity rule already produces every observable the
  machine has today.
- **(B) Store a timing pointer in `am_chipset_t` for beam reads.**
  Rejected: breaks the no-pointer constraint (memcmp determinism,
  ADR-0022 D2) — the call-argument shape costs nothing and keeps it.
- **(C) Cache hpos/vpos into chipset state each tick.** Rejected:
  state duplication of the master clock (§15.6 — one owner), and a
  stale-by-one-CCK read hazard the argument shape cannot have.
  — **Confronted, and NOT contradicted, by R0431 (ADR-0040 D3),
  2026-09-04.** R0431 mirrors a participant's register bit INTO the
  clock (`lace`), which is this alternative reflected. It differs in the
  four ways that matter: the mirror is COMPARED with its source before
  every tick and corrected whenever they differ, so it cannot drift; it
  has no public reader, so no second source of truth is exposed; the
  clock never DECIDES the value, only consumes it at the wrap; and the
  direction is participant → clock INPUT, not clock-state duplication.
  The hardware has the same copy — node0022's summary writes BPLCON0 to
  both chips.
- **(D) Model VPOSW/VHPOSW as writes to the master clock.**
  Rejected — Decision 4's reason; would amend ADR-0013 for a
  consumer that does not exist.
- **(E) LOF toggling per frame (interlace-ready).** Rejected: no
  BPLCON0 exists to control it, and a toggling LOF with no display
  path is unobservable-but-stateful — the wrong side of §6.4.
  — **SPENT at R0431 (ADR-0040), 2026-09-04.** Both halves of the
  rejection expired in order: BPLCON0 arrived at R0410 and the display
  path at R0427, so a toggling LOF is now observable — through VPOSR,
  through the field's own extra line, and through Commodore's own
  hires_playfield.asm, whose LOF = 1 arm executes for the first time.
  What R0431 ships is not this alternative as written, though: the flop
  toggles only while LACE stands and is FORCED to 0 otherwise
  (conventions C-IL2/C-IL3), because node0045 calls LACE the flop's
  "auto toggle control bit".
- **(F) Resolve beam reads through the already-attached bus
  (`memory->bus->timing`), avoiding a third attach.** Rejected
  (Gate 2 condition 10 asked for this to be weighed on the record):
  reaching timing through the bus's private wiring is the exact
  two-hop implicit path §16.3 prohibits and ADR-0023's F-4 already
  rejected for the chipset; an explicit const attach at the one
  wiring site costs one pointer and keeps every edge visible.

## Consequences

- Reads of $DFF004/$DFF006 stop returning the placeholder and return
  the LIVE BEAM; $002/$096 likewise for DMACON. **The casualty sweep
  is enumerated, not presumed** (Gate 2 condition 7 — rev 1's "none
  is known" was luck presented as a sweep): four existing sites
  touch the claimed addresses — `test_machine_interrupts.c:79,457`
  ($DFF002 asserted as "UNCLAIMED… still reads the placeholder") and
  `test_memory_map.c:155,333,634`. All four survive NUMERICALLY
  (dmacon resets 0; $096 is write-only so reads stay placeholder;
  bench memories elsewhere) but three carry assertion text and
  comments that become FALSE when $002/$096 are claimed —
  documentary casualties under the R0400 precedent, reworded at
  Gate 3. H-M2's stance unchanged (documented addresses only).
- `am_chipset_t` gains `uint16_t dmacon;` (scalar — memcmp holds);
  `am_memory_t` gains the timing pointer. **The wiring obligation is
  stated by predicate, not by count** (Gate 2 condition 7 — rev 1
  said "five"; there are SEVEN files defining
  `machine_wiring_is_sound`, and four still carry a stale "four" in
  their own comments): **every file defining
  `machine_wiring_is_sound` learns the new attach** — Gate 3
  derives the list by grep, and fixes the stale counts it touches.
  `machine_state_equal` is unaffected (memory compared
  field-by-field, pointers excluded — verified). The new attach also
  creates a wiring state with no hardware analogue (chipset
  attached, timing NULL: $002 live, $004 placeholder) — exactly what
  `machine_wiring_is_sound` exists to exclude, which is why the
  predicate obligation is load-bearing.
- The tick gains one compare-and-set at the frame wrap (VERTB) —
  infallibility rule untouched.
- `test_machine_interrupts`' ordering suites must pass unchanged;
  VERTB's own chain test (frame wrap → INTREQ 5 → INTEN+VERTB → a
  level-3 entry at $06C) joins the acceptance suite.
- **Two inherited couplings, said out loud (re-attempt condition
  11):** adding DMACON to `am_chipset_custom_write` means a
  DMA-register write runs the interrupt-level derivation at the
  switch's tail — idempotent, harmless, a new CALLER of ADR-0023
  D3's second derivation point, not a new point; and the SET/CLR
  constant is the interrupt-named `AM_CHIPSET_INT_SETCLR`, shared
  deliberately (node0166 defines one protocol for both register
  families). The wiring predicate asserts **pointer IDENTITY**
  (`m->memory.timing == &m->timing`), not mere non-NULL — the real
  hazard is divergence between `memory->timing` and
  `memory->bus->timing`; the existing helpers' identity pattern is
  adopted, not inherited by accident.
- No oracle covers any of this; purpose-built tests per the design.

## Future implications

- The Copper release consumes the beam through its WAIT comparisons
  (ch.2, cached) and the COPEN enable becomes load-bearing.
- **Component-order settlement (re-attempt condition 10):** bitplane
  FETCH — DDFSTRT/DDFSTOP, the slot stealing — is **Agnus's own
  successor work** (Roadmap v1.4's own text:
  "Agnus's first real piece of work"), not Denise's; Denise later
  consumes BPLCON0's display bits. The three discharge triggers
  anchored here — I-6 (LOF), the light-pen latch, BPLCON0 generally
  — fire at **the bitplane-DMA release, in the Agnus phase**. BPLEN's
  even-slot stealing (F-AG2) is that release's arbiter change,
  against this ADR's Decision 6 record; the Roadmap's "the Blitter … is
  the first real competitor" is reconciled by **this ADR's own
  reading** (stated as such — the Roadmap, a non-normative document,
  does not draw the distinction): the first DISCRETIONARY competitor,
  bitplane stealing being unconditional within its windows. No R0409
  promise changes: an anchoring clarification, not a scope move.
- The blitter release re-derives I-7 (BBUSY/BZERO) and implements
  BLTPRI's partial-priority rule (deliberately not quoted here —
  F-AG4's scope note).
- VPOSW/VHPOSW's deferral discharges per Decision 4's trigger.

## Amendment A1 (R0565) — VPOSW bit 15 writes the frame flop; a non-interlaced wrap keeps it; the field ends at the line wrap that reaches its count (bug G, *Shinobi*; C-IL3 re-decided, C-IL7 new)

**Status: IMPLEMENTED and FROZEN 2026-11-22 (R0565)**, by his choice, as received, *"a: congela e unisci (Recommended)"* (without a further boot; merged to `main`; the Frozen Reference corrected by `reference/corrections/R0565_games_corrections.patch`, tag `frozen-reference-r0565`; the shipped image `kernel8-r0565-shipped.img`; `releases/R0565_Games_Corrections/docs/gate5_freeze.txt`) (one text with ADR-0040 A1); no text of A1 changes at the freeze. **RATIFIED 2026-11-22** by his advance words, as received, *"ok ratifico a priori tutto quello che avrai da richiedermi al punto 2"*, within his Q1-Q11, and by his answers of 2026-11-22 to the five points outside them, as received (`releases/R0565_Games_Corrections/docs/gate0/risposte.md`). The ratified text is `releases/R0565_Games_Corrections/docs/gate1/adr_0040_a1_0025_a1.md` at commit `242f8c21` (the Gate 2 rework of attempts 1 and 2; the first ratified text is `eb8c6adf`), reproduced below with its headings demoted one level and nothing else changed. Appended at R0565's Gate 3 (2026-11-22, Opus 5.5). **Paths:** in this text `docs/...` and `specs/...` are under `releases/R0565_Games_Corrections/` unless they name `docs/adr/`. One text, appended whole to ADR-0040 and to ADR-0025 (R0556's precedent).

*One text, appended WHOLE to both ADRs at ratification (R0556's precedent, ADR-0026 A2 / ADR-0037 A2: one decision crossing two ADRs, ratified as one text, not split). **ADR-0040's part:** G1's flop write, G2 (C-IL3), G3, G4, C-IL7. **ADR-0025's part:** its Decision 4 ("VPOSW/VHPOSW - documented-but-deferred") is amended for VPOSW's bit 15 alone.*

**Status: RATIFIED 2026-11-22 by his advance words (risposte.md); text at commit 242f8c21 (also reworked for Gate 2 attempt 2, N-4: `docs/gate2/blind_review_2.md`, `docs/gate2/response_2.md`).** G4 and C-IL7's line-312 case were decided by his answers, as received: G4 *"a: solo l'accensione (Recommended)"*; the line-312 case within *"a: tutte raccomandate (Recommended)"* (`docs/gate0/risposte.md`, 2026-11-22). This is the Gate 2 rework of attempt 1 (`docs/gate2/blind_review_1.md`, findings 2, 11, 12, N2; `docs/gate2/response_1.md`), which changes no rule; the first ratified text is `eb8c6adf`, where C-IL7 was spelled C-IL6. Model: Opus 5.5.

- **His answer, as received (2026-11-22, `docs/gate0/risposte.md`):** Q3 *"a: accetto (Recommended)"*. As asked (`docs/gate0/domande.md`, Q3): *"a) Accetto G: VPOSW bit 15 scrive LOF; senza LACE il flop resta com'e'; al reset resta 0."*, with the warning he read: *"TUTTI i titoli che avviano il Kickstart (anche i tre dell'insieme di accettazione) dopo il campo 105 hanno campi di una riga in piu'. I golden si rigenerano tutti ... sulla scheda il campo passa da 50,08 a 49,92 Hz"*.
- **Letters, checked.** `docs/adr/0040-interlace-timing.md` and `docs/adr/0025-agnus-skeleton.md` have no `## Amendment` heading on any branch, so this is **A1** in each. **C-IL7**, not C-IL6 (Gate 2 finding 12). ADR-0040's family has C-IL1..C-IL5 (D5, `:329-337`). R0431 drafted a C-IL6 for the POT wrap and struck it at its Gate 2 attempt 3 (`releases/R0431_Interlace_Timing/docs/adr_history.md:24`), so the identifier is not reused. Gate 1's text at `eb8c6adf` spelled this convention C-IL6; nothing else changed with the name.

### A1.1 - Why

*Shinobi*'s second protection polls the beam for line 312 (Gate 0 `t1_titles.md` section 2b). In the model a non-interlaced PAL field is always short (lines 0..311), for two reasons:
- (1) VPOSW ($DFF02A) is unclaimed, so every write is dropped, the LOF bit included (ADR-0025 D4, `docs/adr/0025-agnus-skeleton.md:213-224`; ADR-0040 D4 `:311-327`);
- (2) a field wrap with LACE clear **forces** the flop to 0 (C-IL3, `docs/adr/0040-interlace-timing.md:335`; `reference/src/machine/am_timing.c:195`).

On the original machine, **Kickstart 1.3 itself** sets the long-frame bit at boot. graphics.library's display initialisation, decoded from the ROM at stated offsets (Gate 0 `t2_sources.md` G), does this:

```
$FCAF70 MOVEQ #0,D0 / MOVE.W VHPOSR,D0 / ANDI.L #$FF00,D0 / CMPI.L #$FF00,D0 / BEQ $FCAF70
$FCAF84 MOVEQ #0,D0 / MOVE.W VPOSR,D0 / ORI.L #$8000,D0 / MOVE.W D0,VPOSW   ; LOF := 1
```

**Two VPOSW write cycles**, not one (Gate 2 finding 2, which corrects Gate 1's text). Gate 0's probe logged two write cycles to $DFF02A in the first 3,000 fields of both *Shinobi* and *Workbench 1.3*, at lines 273 and 274 of field 105, and no other (`docs/gate0/evidence/vposw_writes.txt`). Its tap recorded no data, and its PC column was sampled at the line start, so it did not say which instruction wrote them.

The Gate 2 rework recorded each write's value and its writer (`docs/gate2/evidence/vposw_values.txt`: a scratch hook in the word-write path, the new machine at `71a71467`, 400 fields per title). On both titles:
- **both writes are the same instruction**, $FCAF90 `MOVE.W D0,42(A1)` (op $3340, A1 = $DFF000), executed twice, at colour clocks 7,498,569 (line 273, hpos 78) and 7,498,784 (line 274, hpos 66);
- **both values are $8001**: bit 15 (LOF) is 1, and bit 0 (V8) is 1 because VPOSR was read past line 255. LOF was 0 before the first;
- no other VPOSW write occurs in fields 0-399.

Gate 0's second PC, $FC16D8, was the line-start sample (AllocMem), not a writer. Under G1 the first write sets LOF and the second writes the same value, so field 105 is the first long field, as Gate 0 measured with its scratch. V8 = 1 in the written word moves no counter (G1: V8 stays unclaimed; T-G10). With LACE clear nothing toggles the flop afterwards. So **after Kickstart's boot every non-interlaced field is long, 313 lines (0..312)**, and *Shinobi* relies on line 312.

### A1.2 - The decision

- **G1 - VPOSW bit 15 writes the frame flop, at once.**
  - A CPU word write to $DFF02A sets `timing.lof` to bit 15 of the written word, in the colour clock of the write's transfer. VPOSR bit 15 then reads it (ADR-0040 D4's composition, unchanged), and the current field's length follows it (G4, C-IL7).
  - **VPOSW's other bits (V8 among them) and VHPOSW stay unclaimed.** ADR-0025 D4's reason, *"a device-window write that rewrites `hpos`/`vpos` would let a memory access move machine time backwards"*, holds for them. It does not hold for bit 15, which moves no counter.
  - **A byte write to $DFF02A** stays ignored (CC-7, ADR-0023 D2, `am_memory.c` `timed_byte_write`, unchanged).
  - **The Copper cannot write it.** node0052: *"Those it cannot affect at all are numbered $00 to $3E inclusive"*. `cop_move_allowed` (Ref `am_chipset.c:4614`, new `:4620`) already refuses offsets below $40, whatever CDANG holds.
  - **The bench posture** (a memory with no bus, or no clock) keeps the window's placeholder, as VPOSR does without a clock (ADR-0025 D2).
- **G2 - C-IL3 re-decided: a wrap that finds LACE clear KEEPS the flop.** With LACE set the flop toggles at every wrap, as before (C-IL2). "Auto toggle" belongs to LACE (node0045); nothing states that a non-interlaced wrap forces the flop. This is a convention (A1.4), his Q3 a.
- **G2's consequence for interlace, stated** (Gate 2 finding 11). C-IL2's rule is unchanged: with LACE set the flop toggles at every wrap. But its phase now follows the written flop. Today a program that sets LACE finds LOF = 0, and the first interlaced field is LONG (C-IL2's comment, `am_timing.c:183-194`: "the first field after the wrap that finds it set is the LONG one"). After Kickstart's VPOSW write LOF is 1, so **the first interlaced field is SHORT** (1 -> 0) and the long one follows. node004D prints the alternation, "312, then 313", but **it fixes the alternation, not which field comes first relative to the LACE write** (Gate 2 attempt 2, N-4). The phase stays C-IL2's convention ("anchoring to the wrap conventional"), and under G2 it follows the written flop. The board's weave and present gate follow LOF itself, not the order: `am_fb_rpi4_set_field` sets field parity from LOF (`am_fb_rpi4.c:1340`), and the gate is `!lace || lof` (`main.c:1441`, `:2173`). So rows stay where LOF puts them, and the first presented interlaced frame comes one field later. T-G5 asserts the order. C-IL2's row is annotated with this consequence.
- **G3 - the power-on and `am_timing_reset` value stays 0** (D1; I-6's value; WinUAE's hard reset). The boot fields are short until Kickstart's write. vAmiga starts long; that is the recorded dissent, R-LOF-POWERON.
- **G4 - the RESET instruction does not reset the clock** (ADR-0040 D3 (vi): a chipset-only reset). Decided by his answer, as received: *"a: solo l'accensione (Recommended)"*. The flop therefore keeps its value across a RESET instruction. Under G2 it stays where VPOSW or the last interlaced wrap left it, until the next VPOSW write. This is part of C-IL3's re-decision.
  - *Weighed (Gate 2 N2).* node0171 reads the other way in general terms: *"The 68000 RESET instruction works much like external reset or power on. All memory and AUTOCONFIG(TM) cards disappear, and the ROM image appears at location $00000000. The difference is that the CPU continues execution with the next instruction."* It names the memory map and the overlay, not Agnus's counters or the frame flop. G4 keeps the model's existing boundary: the RESET instruction resets the chipset's registers and not the clock (ADR-0040 D3 (vi)). It is a convention with C-IL3's trigger.
  - Gate 1's ratification sheet said *"come gia' per LACE"*, which was loose. After a RESET instruction LACE **does** become 0: BPLCON0 is cleared and republished to the clock at step (0). What is not reset is the clock's own state, `lof` among it.
- **C-IL7 - the field ends at a line wrap, when `vpos` reaches base + LOF or passes it** (spec section G). Today `am_timing_tick` tests `vpos == frame_line_count` on every colour clock (`reference/src/machine/am_timing.c:179-196`, both trees). ADR-0040 D2's invariant argument rested on *"away from the wrap `lof` never changes"* (`am_timing.c:160-164`). G1 removes that premise: a write clearing LOF during line 312 of a long field would leave `vpos == 312 == count`, and the field would never wrap. (Gate 0's scratch had this hazard; it was not reached on the titles it ran.) The test therefore moves inside the line-wrap branch as `vpos >= base + lof`.
  - It is **behaviour-identical for every sequence without a mid-field VPOSW write**: `vpos` changes only at a line wrap, and `lof` changes only at the field wrap, so the two spellings agree everywhere they can both run.
  - With a write, it gives:
    - LOF set at any line up to 311 makes the field 313 lines;
    - LOF cleared at a line up to 311 makes it 312;
    - LOF cleared during line 312 lets that line complete and ends the field after it (313 lines). Decided by his answer, as received, within *"a: tutte raccomandate (Recommended)"*.
  - `vpos < base + lof` then holds at every colour clock except during that one line.

### A1.3 - Sources and weighing

**[established] Primary (AHRM):**
- node0045 (VPOSR, VPOSW): *"VPOSW 02A W A Write vertical most significant bit (and frame flop) ... USE LOF ... V8 ... LOF=Long frame (auto toggle control bit in BPLCON0)"*.
- node015F (Table 7-5): *"Bit 15 LOF (Long-frame bit). Used to initialize interlaced displays."* ... *"Bit 0 High bit of the vertical position (V8). Allows PAL line counts (313) to appear in PAL versions of the Amiga."* ... *"VPOSW Write only Bits same as VPOSR above."*
- node018A: *"VPOSR: Bit 15 Long frame/short frame. 0=short frame"*.
- node0052 (the Copper's register ranges, quoted under G1). Gate 0 attributed this to "COPCON danger bit", but CDANG governs $40-$7E only (`citation_check.md` G6).

**[established] The text that reads the other way, weighed and set aside (A-v; `citation_check.md` G3, which Gate 0 omitted):**
- **node004D**, earlier in the same node as the "(interlace only)" sentence: *"The vertical beam position can be resolved to one line, with a maximum value of 255. There are actually 262 NTSC (312 PAL) possible vertical positions."* Then: *"there are also long and short fields (interlace only). In NTSC, the fields are 262, then 263 lines and in PAL, 312, then 313 lines."*
- **node0085 Table 3-13**: PAL Normal, 283 displayable lines (312 - 29, I-6's corroboration).

**Weighing (B-ii).** node004D's 312 and Table 3-13's 283 describe the normal, short field: the frame a machine has before anything writes the flop, and the one the model keeps for the first 105 fields (G3). Neither says what the flop holds after a program writes it through VPOSW. node0045 and node015F say a program can. Read together, "long and short fields (interlace only)" makes the alternation a property of interlace (C-IL2) and is silent on a written flop with LACE clear. So G1 is stated by the primary sources, and G2 is the convention that fills the silence (A1.4), his Q3 a.

**Original Commodore software (ADR-0036 A1's class).** Kickstart 1.3's write at $FCAF90 is Commodore's own system software setting the bit on every boot. It is evidence that the flop is written in normal operation, and that every program after boot runs on whatever field length that write produces.

**[hypothesis grade] Cross-check.**
- WinUAE 975a167c `custom.cpp`: the frame is maxvpos (312) + lof_store (`:12569-12574`); it toggles at vsync only with LACE (`:12050-12052`); a hard reset sets lof_store = 0 (`:14222`); VPOSW writes it (`:7768-7770`); 313 lines is 49.920 Hz and 312 is 50.080 Hz (`:7030-7032`).
- vAmiga 7ae95310: *"Start with a long frame"* (`Agnus.cpp:114-115`); it toggles only with LACE (`Beam.cpp:278`); VPOSW writes it (`AgnusRegs.cpp:282-296`).

They disagree at power-on and agree after Kickstart's write: both run long fields from then on.

### A1.4 - Conventions

| id | convention | trigger |
|---|---|---|
| **C-IL3** (re-decided; ADR-0040 D5 `:335`) | At a field wrap that finds LACE = 0 the flop **keeps its value**. A RESET instruction does not change it (the clock is not reset by it; his G4 a; node0171 weighed, G4). Power-on and `am_timing_reset` give 0. | hardware evidence of the flop's value after a non-interlaced wrap following a VPOSW write, or after a RESET instruction |
| **C-IL2** (rule unchanged; consequence annotated) | The toggle's phase follows the written flop: after Kickstart's write the first interlaced field is short (G2's consequence). | C-IL2's own trigger |
| **C-IL7** (new) | The field-end test is made at each line wrap, as `vpos >= base + lof`. A VPOSW write takes effect at once, so a LOF change during a field decides that field's length, and a LOF clear during line 312 lets the line complete and ends the field after it. | a hardware trace of a VPOSW LOF write landing in a field's last two lines |
| **R-LOF-POWERON** (dissent row) | vAmiga's long field at power-on is not followed (G3). | hardware evidence of the power-on field length |

### A1.5 - What changes, and the texts annotated

- **The clock (both trees, `am_timing.c`, `include/aminds/am_timing.h`):**
  - the wrap line (`:195`) becomes `timing->lof = (uint8_t)(timing->lace ? (timing->lof ^ 1u) : timing->lof);` (or the equivalent `if (lace) lof ^= 1`), and its C-IL3 comment block (`:183-194`) is annotated;
  - the field test (`:179`) moves inside the line-wrap branch as `>=` (C-IL7), and the invariant comment (`:150-164`) is annotated;
  - a new setter, `am_status_t am_timing_set_field_long(am_timing_t *timing, int is_long)`, which stores 0 or 1 and advances nothing (the shape of `am_timing_set_interlace`, `:227`).
- **The write path, a seam that already exists (memory -> bus -> clock).** The memory holds only a const clock pointer (ADR-0025 D2's attachment; ADR-0040 D3 rejected a non-const pointer in a participant). The write therefore travels the route R0467 opened for the drive's pin event (`am_memory.c` calls `am_bus_drive_pins_event(memory->bus)`, `reference/src/machine/am_memory.c:712`):
  1. `am_chipset_custom_decode` claims offset $02A in a new class, `AM_CHIPSET_CUSTOM_CLASS_BEAM_WRITE` (write only; `include/aminds/am_chipset.h:678-716`, both trees);
  2. `custom_reg_for_cycle` admits it for a write only when `memory->bus` and `memory->timing` are both attached (else the placeholder);
  3. `path_word_write`'s custom branch (Ref `:784`, new `:805`) routes that class to a new bus entry, `am_bus_field_flop_write(memory->bus, (value >> 15) & 1u)`;
  4. the entry calls `am_timing_set_field_long(bus->timing, ...)`. The bus owns the only non-const clock pointer (ADR-0015 E3).

  The test is made only inside the custom-register write branch, which a VPOSW write already reaches, so no per-colour-clock cost is added. `tests/check_bus_discipline.sh`'s rules are respected: the call is memory -> bus, not participant -> bus. Gate 3 runs the script, and if any check names the new entry, it is listed in the script deliberately.
- **ADR-0025 annotated in place:** D4 (`:213-224`), "AMENDED by A1 (R0565): VPOSW's bit 15 is claimed, the frame flop is not a counter; V8 and VHPOSW stay unclaimed"; `include/aminds/am_memory.h:413-416` (both trees), the same; the R0409 suite's assertion (`tests/machine/test_agnus_skeleton.c:949-983`, "VPOSW is unclaimed") is amended where it lives, for bit 15.
- **ADR-0040 annotated in place:** D1's I-6 sentence (`:120-122`); D2's wrap rule `lof = lace ? lof ^ 1 : 0` (`:139-147`) and its "with `lace` 0 the tick is bit-for-bit R0430's" consequence (`:151-154`); D4's "VPOSW and VHPOSW remain unclaimed" (`:324-327`); D5's C-IL3 row (`:335`), re-decided, and C-IL7 added; Future implications `:605`.
- **The register:** I-6's row and C-IL3's row annotated; C-IL7 and R-LOF-POWERON added at the freeze.
- **The HAL (the board), Gate 1 item 4: no code change** (`specs/pacing_313.md`):
  - the governor paces by total colour clocks (`src/hal/rpi4/main.c:1285-1294`);
  - rule L's window is 5 s of colour clocks (`guest.c:758-759`);
  - the audio rates are per 64 CCK;
  - the LACE-clear presentation path ignores LOF (`main.c:1441`, `:2173`), and line 312 is outside the presented window (lines 44..299).

  Annotations only, at Gate 3: `AM_KS_FIELD_US` 19,967 us and `RX_FIELD_US` (main.c:1694-1717; `tools/refexport/refexport.c:37`) are the short field's, and become 0.32 % short of a long field (register row **R-KS-FIELD-US**, A1.7); also `main.c:2784` ("50.08"), `main.c:1164-1167`, `am_pointing_model.h:79-84` and `am_audio_rs_window.h:50`.
- **State:** none new (`lof` exists).

### A1.6 - Acceptance

1. *Shinobi*'s stage plays on (host, Oracle epsilon = 0).
2. Host tests (spec section G):
   - T-G1: VPOSW $8000 during line 255 of a short field gives that field 313 lines, and VPOSR bit 15 reads 1 at the next read.
   - T-G2: LACE clear; the following fields stay 313.
   - T-G3: VPOSW $0000 during line 100 of a long field gives 312.
   - T-G4: VPOSW $0000 during line 312 completes line 312 and wraps; the field had 313 lines (C-IL7).
   - T-G5: with LOF = 1 written, the first wrap that finds LACE set makes the next field SHORT (312), then long (313), alternating (C-IL2's phase under G2, Gate 2 finding 11); with LOF = 0, the first is long, as today.
   - T-G6: a RESET instruction keeps LOF (C-IL3).
   - T-G7: `am_timing_reset` gives LOF 0.
   - T-G8: a byte write to $DFF02A changes nothing (CC-7).
   - T-G9: a Copper MOVE to $02A is refused (the Copper halts, CC-18').
   - T-G10: VPOSW's V8 and VHPOSW writes move no counter.
   - T-G11: the bench posture keeps the placeholder.
   - T-G12: the old and new field tests agree over 10,000 fields of every interlace sequence of the existing suite.
3. **The goldens are regenerated** (spec section H, `specs/goldens_plan.md`). Every field from 105 on is 313 lines with 1,110/1,111 samples, so every frame and audio hash from field 105 changes on every title that boots Kickstart. Each difference is explained by decomposition: the corrected Reference built without G must reproduce the old golden except for C's one field.
4. **The board** (sitting rows 1 and 2):
   - rule L on *Spooky Town*;
   - the board Oracle on *Workbench 1.3* PASS;
   - after t = 5 s the status line's `aw: fields=` reads 249/250, not 250/251: the board's own evidence of 313-line fields, with `ratio = 100`.

### A1.7 - Register

- C-IL3 re-decided; C-IL7, R-LOF-POWERON.
- **R-KS-FIELD-US**: the keyboard model's field interval, 19,967 us, is the short field's. After Kickstart's VPOSW write it runs 0.32 % slow against Amiga time, so the 143 ms resync fires at about 143.5 ms, on host and board alike, and the Oracle is untouched. Kept by the smallest correct change. Trigger: a title whose keyboard timing depends on it, or a decision to derive the interval from the field actually closed.
- R-DM-GAMES gains "G corrected".

### A1.8 - Alternatives

- **Force long fields with LACE clear** (Gate 0's first scratch, vG). Rejected: it ignores the program's write, makes the boot fields long against I-6, and was superseded by vG2.
- **Take the write at the next field wrap** (as LACE is, C-IL1). Rejected: node0045 writes the flop itself. *Shinobi* and Kickstart then read VPOSR bit 15 back in the same field. Gate 0's measurement (field 105 long) is the at-once reading.
- **A non-const clock pointer in the memory.** Rejected: ADR-0040 D3's alternative (b), for the same reason. The bus seam exists.
- **Keep `==` and forbid a mid-field LOF clear.** Rejected: a program can write VPOSW at any line, and the machine must not run away.

### A1.9 - What his advance words ratify

His words, as received (2026-11-22, `docs/gate0/risposte.md`, "Advance ratification"): *"ok ratifico a priori tutto quello che avrai da richiedermi al punto 2"*. Within their bounds they ratify the following.

This one text, in both ADRs: G1, G2 (C-IL3 re-decided for the wrap, and its stated consequence for C-IL2's phase), G3, G4 (his answer *\"a: solo l'accensione (Recommended)\"*), C-IL7 with its line-312 case (his answer within *\"a: tutte raccomandate (Recommended)\"*), R-LOF-POWERON and R-KS-FIELD-US. His Q3 a accepted the 313-line fields, the regenerated goldens and 49.92 Hz. Gate 2's corrections change no rule: the second VPOSW write writes the same value, the interlace phase is a consequence of G2 as ratified, and C-IL7 is a name.
