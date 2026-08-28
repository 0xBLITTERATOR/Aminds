# Audio DMA — Design Document (R0413, Gate 1)

**Status:** design for ADR-0029. Ground truth: F-AU1…F-AU12.

## 1. State (per channel ×4; every reset line explicit; all reset 0)

| field | type | note |
|---|---|---|
| `aud_lc` | uint32 | LOCATION (18-bit mask, composing H/L) — never advanced |
| `aud_len`, `aud_per`, `aud_vol` | uint16 | software registers, raw stores |
| `aud_dat` | uint16 | the holding latch (DMA-written and CPU-writable) |
| `aud_ptr` | uint32 | working pointer (back-up location) |
| `aud_lencnt`, `aud_percnt` | uint16 | working counters |
| `aud_state` | uint8 | **IDLE pinned = 0 (CC-23)**; IDLE/DMA_START/FIRST_DISCARD/OUT_HI/OUT_LO |
| `aud_dr`, `aud_dmasen`, `aud_intreq2` | uint8 | the figure's own signals as scalars |
| `aud_outbuf` | uint16 | pbufld target — stored-not-consumed (DAC path deferred) |

Plus `adkcon` uint16 (reset 0; SET/CLR write idiom; ADKCONR reads it).

## 2. Register decode delta (26 rows in the ONE table)

Per channel x at $0A0+16x: AUDxLCH/LCL (composing pair, 18-bit),
AUDxLEN, AUDxPER, AUDxVOL (direct stores), AUDxDAT (store + THE
MACHINE EVENT: manual entry 000→010 if /AUDxON·/AUDxIP; holding
latch reload otherwise). ADKCON $09E (SET/CLR), ADKCONR $010
(read → adkcon). All others W-only (reads → placeholder).

## 3. The engine (`aud_tick`, after `spr_tick`; ordering free and stated)

Per channel, per CCK, Figure 5-8 verbatim (F-AU5's transcription is
the specification — the arcs, causes and actions are not restated
here to keep ONE spelling; the record is normative):
- percount in OUT_HI/OUT_LO every CCK; perfin at value 1; percntrld
  from `aud_per` at the transcribed reload points.
- AUDxON = DMAEN & AUDxENx; AUDxIP = INTREQ bit (7+x) live;
  AUDxIR → the existing INTREQ set path (derive tail reused).
- **Fetch service:** at the channel's own slot ($11+2x, I-10), a
  pending `aud_dr` with AUDxON: restart first if `aud_dmasen`
  (ptr := lc masked), then storage_read16(ptr) → the DATA-ARRIVAL
  event, ptr += 2 masked. NULL storage: request stays pending.
- Data arrival drives 001→101 (latch interrupt AUDxIR — the
  back-up-copies-complete interrupt, F-AU3), 101→010, and the
  word-transition bookkeeping in the main loop (lencount/lencntrld/
  intreq2 per the arcs; AUDxIR fires as the LAST word begins
  output — block-done, F-AU4).
- **Main-loop word boundary (OUT_LO at perfin): continue on
  (AUDxON + /AUDxIP), exit to IDLE on (/AUDxON · AUDxIP)** — the
  resolved reading, two anchors.
- **Attach (F-AU8):** ATVOLx: the modulator's arriving word →
  channel x+1's `aud_vol` store; ATPERx: → `aud_per` store;
  both: alternate volume/period per arrival; channel 3: output
  disabled only. Delivered through the same stores the decode
  table uses — register-observable, one spelling.
- Direct mode: the manual entry arc — no special path.

## 4. Timing (CC-22)

Request raised per the arcs; served at the channel's slot; the word
delivered the same CCK (the ~14-clock analog skew disclosed as
compressed — every software-visible interval is period-governed).
Max cadence one word/line/channel (the grid); below-minimum periods
repeat the buffer (falls out of the machine — no clamp invented).

## 5. Acceptance suites (Gate 3 shape) — new `tests/machine/test_audio_dma.c`

1. Registers: 26 selects decode; composing LC pairs; ADKCON
   SET/CLR + ADKCONR readback; W-only placeholders; AUDxDAT
   CPU-write reaches the latch.
2. The DMA start sequence (F-AU3/00E5's a-d): enable → 001 →
   request → fetch at the channel's OWN slot (asserted: $11 for
   ch0 … $17 for ch3, against `am_chipset_slot_class`) → the
   LATCH INTERRUPT (INTREQ bit 7+x) fires on the FIRST arrival —
   the keep-one-step-ahead idiom asserted: rewriting LC/LEN after
   the interrupt does not disturb the running block.
3. The pipelining discard: the first word is fetched and consumed
   by no output (pointer cadence asserted: block of length N costs
   N+1 fetches on the first pass? — NO: derive the exact cadence
   from the machine in the spec, assert what it derives; the
   discard is the 001→101 word).
4. The main loop: period countdown at CCK rate (447-period worked
   example — node00DF's own number); OUT_HI/OUT_LO alternation;
   lencount per word; block wrap (ptr := lc, lencntrld) with
   AUDxIR as the last word BEGINS output (F-AU4's instant);
   the manual's 16-word sine table (node00DA) end-to-end.
5. Block chaining (node00E4): rewrite LC/LEN after the latch
   interrupt → next block plays the new data; no rewrite → repeat.
6. Enable/disable: mid-block disable → the machine's own exit
   paths (001/101 on /ON; the main loop completes its word);
   re-enable restarts from the top (000→001, lc re-latched);
   the <2-period resume falls out (F-AU9) — asserted as the
   machine's behavior, not a timer.
7. Direct (non-DMA) mode: AUDxDAT write with /ON·/IP enters
   OUT_HI; per-WORD interrupts (011→010 with /napnav·/ON per the
   arcs); not-cleared-in-time → IDLE (the resolved exit); the
   last value persists (outbuf unchanged — stored).
8. Attach: ATVOL0 — channel 0's words land in channel 1's
   `aud_vol` at channel 0's period cadence (register-observable);
   ATPER0 → `aud_per`; both → alternation (Table 5-4's own
   pattern); ATPER3/ATVOL3 → output disabled, nothing modulated;
   modulator/modulated lengths independent.
9. Determinism (two machines, one frame, active channels +
   display + Copper + sprites); the agnus_skeleton casualty sweep
   (AUDxEN now live: fetches from address 0 at the audio slots,
   interrupts raised — measured, reported, repaired minimally
   ONLY if a suite breaks); audio slots never CPU/Copper-eligible
   (structural, asserted).

## 6. Accuracy classification (§17.6)

| mechanism | class | note |
|---|---|---|
| Slot cadence | cycle-accurate in machine time | one word/line/channel, the frozen grid |
| The state machine | behaviorally sourced (Figure 5-8 transcribed) | causes/actions verbatim; the exit resolved on two anchors |
| Period counting | cycle-accurate (CCK) | node00DD/00DE's own units |
| CC-22 (14-clock compression), I-10 (channel slot order), CC-23 (IDLE=0) | conventions/interpretation | rows at freeze |
| SRC-4 (stereo sides), DAC path, ADKCON disk bits | recorded/stored-not-consumed | owners: bare-metal audio output; the disk release |
