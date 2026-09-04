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
