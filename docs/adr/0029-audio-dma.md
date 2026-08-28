# ADR-0029 — Audio DMA: the four-channel state machines

- **Status:** **Proposed** (2026-08-28). R0413, Gate 1 — the Paula
  phase's first release.
- **Ground truth:** R0413's research record F-AU1…F-AU12 (209-node
  union dispositioned; Figure 5-8 fetched as a GIF invisible to the
  text layer — A-iv fired and discharged — and transcribed arc by
  arc, with the one print ambiguity resolved on complementarity
  plus prose); the frozen grid's AUDIO region (R0395); R0407's
  interrupt backbone; R0412's engine precedents.

## Context

The audio channels are a THIRD engine class: not window-derived
(bitplane), not instruction-driven (Copper), not beam-positional
(sprites) — four independent per-channel state machines (Figure
5-8, one per channel, clocked at CCK) that RAISE REQUESTS, consume
one fixed odd slot per line each, and count period/length
internally. No audio output device exists in the reference model:
the observables are slots, storage reads, counters, interrupts, and
the attach dataflow (F-AU12).

## Decisions

1. **State (per channel ×4, in `am_chipset_t`):** software
   registers `aud_lc` u32 (LOCATION, 18-bit composing pair — NOT a
   pointer: never advanced), `aud_len` u16, `aud_per` u16,
   `aud_vol` u16 (raw store; bit 6 forces max — the 65-level
   encoding is Denise-. no: DAC-side, stored), `aud_dat` u16 (the
   holding latch, processor-writable); working state `aud_ptr` u32
   (the back-up location/working pointer), `aud_lencnt` u16,
   `aud_percnt` u16, `aud_state` u8 (**IDLE pinned = 0 — CC-23**,
   the CC-17/CC-19 pattern; enum IDLE/DMA_START(001)/
   FIRST_DISCARD(101)/OUT_HI(010)/OUT_LO(011) — the three unused
   states of the figure are not represented: they only transfer to
   idle, a documented non-representation, not a silent one),
   `aud_dr` u8 (request pending), `aud_intreq2` u8 (the pipelined
   interrupt flag, the figure's own signal). ADKCON: one u16
   (`adkcon`), reset 0; audio bits 0-7 LIVE (attach dataflow),
   disk bits 8-14 STORED-not-consumed (the disk release's — row).
   Plus `aud_outbuf` u16 (pbufld1/2's output buffer — the DAC-side
   sample pair, stored-not-consumed).
2. **The engine (`aud_tick`, in `am_chipset_tick` after
   `spr_tick`; ordering relative to bpl/cop/spr FREE — audio slots
   never intersect even slots, bitplane cells at $11-$17 are
   impossible (the DDF clamp $18 — R0412's corollary now protects
   audio BY THE SAME ARITHMETIC), stated per §16.4):** per channel,
   Figure 5-8's machine transcribed:
   - The state machine CLOCKS at CCK (percount in OUT_HI/OUT_LO
     each CCK; perfin = counter at 1).
   - `AUDxON` = DMACON DMAEN & AUDxEN (bits 3-0). `AUDxIP` = the
     channel's INTREQ bit (7+x) — read from the live register.
   - **The fetch:** a pending `aud_dr` is SERVED at the channel's
     own grid slot ($11+2x — I-10, the per-channel order, R0395's
     "channels 0-3 in order" reading, the audio analogue of I-9)
     IF AUDxON: `am_memory_storage_read16(aud_ptr)` → the AUDxDAT
     arrival event; `aud_ptr += 2` masked; `aud_dr := 0`. With
     `dmasen` (restart) pending: `aud_ptr := aud_lc` FIRST
     (AUDxDSR = AUDxDR · dmasen — the figure's NOTE). NULL storage:
     no fetch, request stays pending (bench posture).
   - Transitions per F-AU5's transcription, verbatim — including:
     000→001 on AUDxON [lencntrld, AUDxDR, dmasen, percntrld];
     001→101 on data arrival [AUDxIR — **the latch interrupt**,
     lencount if /lenfin] (the PIPELINING DISCARD: the word is
     consumed by no output — historically faithful); 101→010 on
     next arrival [volcntrld, percntrld, pbufld1, AUDxDR if
     napnav]; the main loop OUT_HI↔OUT_LO on perfin with the
     transcribed action sets (lencntrld/lencount/intreq2 on the
     word transition with AUDxON & data; AUDxIR on intreq2, i.e.
     block-done fires as the LAST word begins output — F-AU4);
     **continue = perfin · (AUDxON + /AUDxIP); exit to idle =
     perfin · /AUDxON · AUDxIP** (the resolved reading);
     the manual entry 000→010 on (AUDxDAT-write · /AUDxON ·
     /AUDxIP) [volcntrld, percntrld, pbufld1, AUDxIR] — direct
     mode drops out of the same machine, no special path (F-AU5).
   - **Attach (ADKCON bits 0-7, F-AU8):** a modulator channel's
     arriving data word is DELIVERED to the NEXT channel's
     volume latch (ATVOLx) / period latch (ATPERx) instead of its
     own output path — through the write path's own stores
     (register-observable); both-attached alternates volume then
     period; channel 3 modulates nothing (output disabled only).
     Request timing per the figure's own AUDxAP arcs (pbufld2 on
     010→011).
3. **Registers:** 24 audio selects + ADKCON + ADKCONR join the ONE
   decode table: AUDxLCH/LCL composing pairs (the BPLxPT shape);
   AUDxLEN/PER/VOL direct stores; **AUDxDAT's write is the
   machine's own event** (the manual-mode entry and the holding
   latch — the write path carries the semantics, the R0412
   precedent); ADKCON SET/CLR (the DMACON idiom), ADKCONR read.
4. **No arbiter, trace, bus or router change** — structural (odd
   slots; the delegation routes by offset).
5. **Timing simplification, disclosed — CC-22:** the source's
   "data comes back about 14 clock cycles later" (F-AU6) is
   APPROXIMATE and analog-pipelined; the model serves the request
   AT the channel's grid slot and delivers the word THE SAME CCK.
   Every inter-word interval the software can observe is governed
   by the period counter, not by the 14-clock skew; the skew's one
   observable (the exact CCK of the AUDxDAT-arrival transitions
   relative to the slot) is disclosed as compressed. Row: trigger
   = hardware evidence or a bus-trace-level source; owner = the
   milestone release flow.
6. **Deferred, named:** the DAC sample path (penhi byte selection,
   volume application, the output pins) — stored-not-consumed
   (`aud_outbuf`, `aud_vol`), consumed by the future bare-metal
   audio output work; **SRC-4** (web says channels 0-3 = R-L-L-R,
   the printed 1st edition L-R-R-L "identical [to] the real
   hardware") — recorded, no model impact until an output device
   exists, resolved by that release; the disk bits of ADKCON → the
   disk release; the <2-period resume indeterminacy (F-AU9) falls
   out of the machine's own state (no invented timer — a channel
   still in its main loop continues; one past it restarts).

## Alternatives rejected

- **(A) A simplified "block player"** (fetch per period directly,
  no state machine) — rejected: the figure IS the source's own
  presentation (the R0410 Alternative-E argument); the latch
  interrupt, the pipelining discard, direct mode and attach all
  fall out of the machine and would each need ad-hoc patches on a
  block player.
- **(B) Representing the three unused states** — rejected: they
  transfer to idle with no action; representing them adds dead
  states the enum would have to name; their absence is DOCUMENTED
  at the enum (this ADR), which is the No-Magic requirement.
- **(C) Serving requests per-line at a fixed internal point
  instead of at the grid slot** — rejected: the grid slot is
  frozen data (R0395) and the fetch's CCK is observable in the
  slot/storage stream; a floating fetch point would be a second
  spelling of the allocation.
- **(D) Modelling the 14-clock return skew** — rejected this
  release (CC-22): no primary source gives the exact per-state
  CCK placement; inventing one would violate §6.4. The disclosed
  compression keeps every software-visible interval correct.

## Consequences

- Blast radius: `am_chipset_t` (12 fields ×4 + adkcon), 26 decode
  rows, `aud_tick` + its call. The interrupt backbone is REUSED
  (bits 7-10 exist since R0407 — no INTENA/INTREQ change).
- The ELEVEN `machine_state_equal` memcmps cover the new state
  automatically. Casualty sweep: `test_agnus_skeleton`'s $FFFF/
  $83FF DMACON writes now also set AUDxEN — channels enter 001
  raising requests; with pointers/length zero they will FETCH from
  address 0 at their slots (unlike sprites, no line-0 suppression
  exists) — state churn AND storage reads; Gate 3 sweeps and
  reports; the interrupt bits those runs raise (AUD block-done)
  land in INTREQ, observable — the sweep must check the interrupt
  suites too.
- Rows at freeze: I-10 (per-channel slot order), CC-22 (the
  14-clock compression), CC-23 (IDLE = 0), SRC-4 (stereo sides),
  ADKCON disk bits stored-not-consumed, the DAC-path
  stored-not-consumed bundle.
- Gate 2: independent review before freeze; **the ADR-0008
  Exec-Architecture principle ratification is DUE at this Gate 2
  per the owed list — the handoff to Francesco must carry it.**
  Gate 3: Opus per rule 13 (a third engine class).

## Future implications

- The disk release reuses ADKCON (bits 8-14 already stored) and
  the request-driven fetch shape on the disk slots (H-M8's
  trigger fires there).
- Attach delivers INTO period/volume latches that the DAC path
  will later consume — the modulation dataflow is decided HERE;
  Denise-era audio output must not re-decide it.
- CC-22's compression is the audio analogue of H-M7's 3-CCK pin:
  any future bus-trace-level audio evidence reopens both together.
