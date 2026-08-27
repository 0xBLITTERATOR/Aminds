# ADR-0025 — The Agnus skeleton: beam registers, DMACON, VERTB

- **Status:** **Proposed, revision 2** (2026-08-28). Revision 1
  FAILED its Gate 2: the decisions survived but two stated reasons
  were inventions — I-6's "steady state is the long frame" (the
  cache's only polarity statement, node018A's "0=short frame", plus
  node004D's field order indicate the OPPOSITE value), and six
  on-topic cached nodes were unread (the completeness family's third
  occurrence, first by reading selection). All ten conditions
  applied; Gate 2 re-attempt before freeze. Ratification
  Francesco's.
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
- **Ground truth:** R0409's research record F-AG1…F-AG9, quoted
  verbatim from the COMPLETE AHRM cache (745 nodes, closure verified
  — the three standing correctives structurally satisfied for this
  source).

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
   - `VPOSR = LOF<<15 | (vpos >> 8 & 1)` — bit 0 is V8 ("Allows PAL
     line counts (313)"; the literal 313 is unreachable in a
     312-line model — one line, stated). **Bits 14-1 read 0 —
     interpretation I-8 over a SOURCE CONFLICT, not a silence**:
     node015F says "Unused", node018A says "Chip ID code. Do not
     depend on value!" (F-AG10). Observable: a guest reading $DFF004
     sees $0000/$8000-pattern bits where an ECS Agnus would show an
     ID; node018A itself forbids depending on the value, which is
     what makes 0 compatibility-safe. Discharge: ECS/Agnus-ID
     documentation or hardware evidence (an ECS milestone concern).
   - **Interpretation I-6, re-derived at Gate 2: LOF reads constant
     0.** Constancy is SOURCED: LACE is "reset on power up" (F-AG13)
     and its carrier BPLCON0 does not exist in the model, and LOF is
     its "auto toggle control bit" (F-AG7) — no interlace, no
     toggling. The VALUE is the cache's own polarity statement
     applied to the model's fixed frame: "0=short frame" (F-AG10),
     and the 312-line PAL frame is the SHORT field ("in PAL, 312,
     then 313 lines" — F-AG12; 262 likewise for NTSC). Revision 1's
     LOF=1 rested on an invented "steady state is the long frame"
     and is reversed. Reversible again when the playfield releases
     bring BPLCON0/LACE (the named discharge); if OS-era evidence
     ever shows non-interlaced hardware holding LOF=1, that is
     hardware evidence against this interpretation and it flips in
     one literal.

3. **DMACON/DMACONR — register semantics through the R0407
   mechanism, gating nothing yet, and saying so.** Stored mask
   **$07FF** (bits 10-0: BLTPRI, DMAEN, BPLEN, COPEN, BLTEN, SPREN,
   DSKEN, AUD3-0); SET/CLR per node0166 (the same transcription
   INTENA/INTREQ already implement — node0166 itself covers "the DMA
   control register"); bits 12-11 unassigned: write-ignored,
   read-zero. `DMACONR` returns the stored bits with **BBUSY (14)
   and BZERO (13) both reading 0 — numbered choice I-7**: BBUSY=0 is
   honest (no blitter exists to be busy); BZERO before any blit is
   genuinely unstated (its definition begins "during a blitter
   operation") — deterministic 0, re-derived by the blitter release.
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
   real consumer, or the interlace work.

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
   - **H-1 (NTSC long-line phase) — narrowed, still open.** F-AG11
     sources the LENGTHS ("every other line is a long line (228)…
     In PAL, they are all 227 long" — the model's
     `current_line_length` confirmed) but not the PHASE (which vpos
     parity is long). The model's odd-vpos convention stands as
     convention; `am_timing.c`'s verification trigger is updated to
     record "lengths sourced at R0409 (F-AG11); phase still
     conventional". **The acceptance suite must not assert the
     phase as fact**: any long-line test derives its expectation
     from `current_line_length()` and says so.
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
- **(D) Model VPOSW/VHPOSW as writes to the master clock.**
  Rejected — Decision 4's reason; would amend ADR-0013 for a
  consumer that does not exist.
- **(E) LOF toggling per frame (interlace-ready).** Rejected: no
  BPLCON0 exists to control it, and a toggling LOF with no display
  path is unobservable-but-stateful — the wrong side of §6.4.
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
- No oracle covers any of this; purpose-built tests per the design.

## Future implications

- The Copper release consumes the beam through its WAIT comparisons
  (ch.2, cached) and the COPEN enable becomes load-bearing.
- The playfield releases bring BPLCON0, discharge I-6 (LOF), and
  make BPLEN steal even slots per F-AG2 — the first real arbiter
  change, against this ADR's Decision 6 record.
- The blitter release re-derives I-7 (BBUSY/BZERO) and implements
  BLTPRI's partial-priority rule (deliberately not quoted here —
  F-AG4's scope note).
- VPOSW/VHPOSW's deferral discharges per Decision 4's trigger.
