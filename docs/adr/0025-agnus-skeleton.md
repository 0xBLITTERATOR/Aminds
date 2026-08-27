# ADR-0025 — The Agnus skeleton: beam registers, DMACON, VERTB

- **Status:** **Proposed** (2026-08-28). Gate 2 independent review
  before freeze (R0398). Ratification Francesco's.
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
   arrives as a call argument (the tick's own E3 pattern). Memory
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
     line counts (313)"); bits 14-1 read 0 (unused — the R0407
     precedent).
   - **Interpretation I-6: LOF reads constant 1.** LOF is "auto
     toggle control bit in BPLCON0" (F-AG7) and BPLCON0 does not
     exist yet; the reference configuration's timing is
     non-interlaced (312 lines fixed, R0325), whose steady state is
     the long frame. Reversible when the playfield releases bring
     BPLCON0/LACE; named on the deferral list.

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
   **No enable bit gates anything this release** — there is no
   requester to gate; the bits are stored, readable, and become
   load-bearing as each channel arrives (DMAEN's master role, F-AG5,
   binds those successors). Stated plainly so the register is not
   machinery pretending to work.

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
   latches regardless of enables (the R0407 model: INTENA gates
   presentation, never latching), then the level derivation runs.
   The first custom-chip hardware source; SOFT-set tests of bit 5
   remain valid (a latch has many writers).

6. **The arbiter: CONFIRMED, not modified — the disposition of the
   research record's question 1.** The fixed channels (refresh,
   disk, audio, sprite — F-AG2's 4+3+4+16) occupy ODD slots, which
   the R0356 parity rule already denies the CPU unconditionally
   (F-AG3); R0395's class grid remains checked data whose consumers
   (slot-level requesters) arrive with their devices. The refresh
   slots' strobe duty and the 227/228 long-line identification
   (F-AG9) are recorded as the grid's semantics, not implemented —
   nothing observes a strobe address yet. What WILL change the
   arbiter is bitplane DMA (steals EVEN slots at >4 bpl — F-AG2's
   80-cycle allocation) and blitter/Copper competition: each arrives
   with its device, against this record's quotes.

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

## Consequences

- Reads of $DFF004/$DFF006 stop returning the placeholder and return
  the LIVE BEAM — any existing test probing those addresses for
  $0000 is a casualty (Gate 3 sweeps; none is known). $002/$096
  likewise for DMACON. H-M2's stance unchanged (documented addresses
  only).
- `am_chipset_t` gains `uint16_t dmacon;` (scalar — memcmp holds);
  `am_memory_t` gains the timing pointer (the five equality helpers
  compare memory field-by-field with pointers excluded — R0407's
  precedent covers it; `machine_wiring_is_sound` learns the new
  attach in all five).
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
