# Audio DMA — Design Document (R0413, Gate 1)

**Status:** design for ADR-0029 **revision 4** (rev 1 FAILED Gate 2
on four blockers — report archived beside this file). Ground truth:
F-AU1…F-AU15 + R0414's ratified anchors. **The BINDING arc spelling
is ADR-0029 D2's table** (the F-6 repair, completed at rev 3 —
attempt 2's M-1 found the delegation clause still alive at rev 2);
this design cites the table and restates nothing.

## 1. State (per channel ×4; every reset line explicit; all reset 0)

| field | type | note |
|---|---|---|
| `aud_lc` | uint32 | LOCATION (18-bit mask, composing H/L) — never advanced |
| `aud_len`, `aud_per`, `aud_vol` | uint16 | software registers, raw stores |
| `aud_dat` | uint16 | the holding latch (DMA-written and CPU-writable) |
| `aud_ptr` | uint32 | working pointer (back-up location) |
| `aud_lencnt`, `aud_percnt` | uint16 | working counters |
| `aud_state` | uint8 | **the figure's sq2-0 CODES (F-11): IDLE=0 (CC-23), DMA_START=1, OUT_HI=2, OUT_LO=3, FIRST_DISCARD=5**; codes 4/6/7 unreachable |
| `aud_dr`, `aud_dmasen`, `aud_intreq2` | uint8 | the figure's own signals as scalars (dmasen a FIELD — ADR Alt E) |
| `aud_outbuf` | uint16 | pbufld target — stored-not-consumed (DAC path deferred) |

Plus `adkcon` uint16 (reset 0; SET/CLR write idiom; ADKCONR reads it).

## 2. Register decode delta (26 rows in the ONE table)

Per channel x at $0A0+16x: AUDxLCH/LCL (composing pair, 18-bit),
AUDxLEN, AUDxPER, AUDxVOL (direct stores), AUDxDAT (store + THE
MACHINE EVENT: manual entry 000→010 if /AUDxON·/AUDxIP; holding
latch reload otherwise). ADKCON $09E (SET/CLR), ADKCONR $010
(read → adkcon). All others W-only (reads → placeholder).

## 3. The engine (`aud_tick`, BEFORE the CIA/VERTB derive block — ADR D7: AUDxIR derived the same CCK; AUDxIP sees CPU/Copper INTREQ writes at N+1; ADR-0023 D3 survives unamended)

Per channel, per CCK, Figure 5-8 verbatim (**ADR-0029 D2's table is
the specification** — the arcs, causes and actions are not
restated here, one spelling; m-7/m-14):
- percount in OUT_HI/OUT_LO every CCK; perfin at value 1; percntrld
  from `aud_per` at the transcribed reload points.
- AUDxON = DMAEN & AUDxENx; AUDxIP = INTREQ bit (7+x) live;
  AUDxIR → the existing INTREQ set path (derive tail reused).
- **Fetch service:** at the channel's own slot (**$0D+2x** —
  R0414's transcription; I-10 discharged), a pending `aud_dr` with
  AUDxON: restart first if `aud_dmasen` (ptr := lc masked under
  `AM_CHIPSET_BPL_PT_MASK`), then storage_read16(ptr) → the
  DATA-ARRIVAL event, ptr += 2 masked. **D9's SERVICE RULE
  (attempt 4's M-15): a fetch served while the machine is in state
  001 — the state AT THE MOMENT OF SERVICE, before any
  arrival-driven transition of the same CCK (M-10's pin) —
  RE-RAISES `aud_dr` immediately (the Agnus pipeline); in every
  other state, requests come only from the arcs.** NULL storage:
  request stays pending.
- Transitions, causes and actions: **ADR-0029 D2's table,
  verbatim** — including F-1's corrected manual-mode word
  interrupt (AUDxIR if napnav·/AUDxON) and F-2's literal exit
  (perfin·/(AUDxON + /AUDxIP), one De Morgan step).
- **Attach (ADR D4 — the F-5 instants):** delivery at the
  MODULATOR'S PERIOD TIMEOUT — pbufld1 (011→010) for volume,
  pbufld2 (010→011) for period — into channel x+1's back-up
  latches through the decode table's own stores; alternation per
  the arcs; channel 3 disabled-only. Model-state observable
  (AUDxVOL/PER are W-only to the program).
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
   request → fetch at the channel's OWN slot (asserted against the
   engine's own fetch CCKs: $0D for ch0 … $13 for ch3 — B-4) → the
   LATCH INTERRUPT (INTREQ bit 7+x) fires on the FIRST arrival —
   the keep-one-step-ahead idiom asserted: rewriting LC/LEN after
   the interrupt does not disturb the running block.
3. The pipelining discard and D9's cadence (as RE-DERIVED at rev
   4 under SRC-6, confirmed by two independent simulators; the
   attempt-4 one archived as `../docs/evidence/sim4.py`, m-15): first pass fetches exactly N words A…A+2(N−1) then
   A at the restart; W1 discarded (its length count included; the
   101→010 arrival's decrement per SRC-6); first pass outputs
   words 2…N; **lenfin + the RESTART request at W(N)'s boundary —
   as the last word starts output (node00F2's sentence, its true
   referent); AUDxIR one word period LATER, at the boundary where
   the last word has been USED (node0013/node016B/the intreq2
   pipeline)**. (The binding implementation spec is written at the
   ADR's acceptance, per the R0411/R0412 precedent — ADR D2/D9 are
   its sources.)
4. The main loop: period countdown at CCK rate (447-period worked
   example); OUT_HI/OUT_LO alternation; lencount per ARRIVAL
   (SRC-6); block wrap (ptr := lc at the restart fetch, lencntrld)
   with **AUDxIR at the boundary AFTER the last word's — the
   intreq2 pipeline's own instant (B-6)**; the manual's 16-word
   sine table (node00DA) end-to-end — a SEPARATE vector from
   sinewave.asm (F-16).
5. Block chaining (node00E4): rewrite LC/LEN after the latch
   interrupt → the NEXT restart fetch reads the new location (the
   old block completes its pass first — the cadence's own timing,
   asserted); no rewrite → repeat.
6. Enable/disable (the F-10 repair): 001/101 exit on /ON; **the
   main loop does NOT exit on /ON alone — the exit arc requires
   perfin·/AUDxON·AUDxIP**, so a disabled channel whose interrupt
   was already cleared STAYS in the loop (outputting its buffer)
   and re-enable does NOT restart it; with IP pending it exits at
   the next word boundary and re-enable restarts from the top.
   Both cases asserted. The derivation of node00E1's "<2 sampling
   periods it may stay on", WRITTEN DOWN: the exit can only occur
   at a word boundary = two sampling periods — the machine's own
   granularity, no timer invented.
7. Direct (non-DMA) mode: AUDxDAT write with /ON·/IP enters
   OUT_HI; per-WORD interrupts (011→010 with napnav·/ON — ADR D2's
   table, B-3's repair); not-cleared-in-time → IDLE (the literal exit); the
   last value persists (outbuf unchanged — stored).
8. Attach: ATVOL0 — channel 0's words land in channel 1's
   `aud_vol` at channel 0's pbufld1 instants — **all three sites:
   011→010 steady, 101→010 and 000→010 entries (M-9)**; ATPER0 →
   `aud_per` at pbufld2 (010→011); both → alternation (Table
   5-4); ATPER3/ATVOL3 → output disabled; lengths independent.
   **SRC-5's observable, asserted (M-11): in attach-period DMA
   mode (AUDxAP·AUDxON) AUDxIR fires on EVERY 010→011 — one
   interrupt per word period, not per block — the literal print's
   own consequence.**
9. Determinism (two machines, one frame, all engines); the
   casualty, NAMED (F-15): `test_agnus_skeleton:848`'s
   `INTREQR == VERTB` exact assertion BREAKS (AUD bits latch) —
   repaired minimally in the R0411 park style or by expectation
   update, decided at Gate 3 and reported;
   `test_sprite_dma:2000`'s guard comment amended (its predicate
   survives). The F-16 vectors kept SEPARATE: sinewave.asm
   end-to-end (LEN 4, PER 447, VOL $40, eight samples — the
   manual's own program) AND node00DA's 16-word table (a distinct
   vector at its own rate). F-17's zero-register behavior asserted
   (LEN=0 → 65,536-count wrap, tame). Audio slots never
   CPU/Copper-eligible AND never bitplane-claimable ($13 < $18 —
   R0414's invariant), both structural, asserted.

## 6. Accuracy classification (§17.6)

| mechanism | class | note |
|---|---|---|
| Slot cadence | cycle-accurate in machine time | one word/line/channel, the frozen grid |
| The state machine | behaviorally sourced (Figure 5-8 transcribed) | causes/actions verbatim; the exit resolved on two anchors |
| Period counting | cycle-accurate (CCK) | node00DD/00DE's own units |
| CC-22 (both readings recorded), CC-23 (IDLE=0, sq2-0 encoding) | conventions | rows at freeze |
| I-10 | **DISCHARGED at R0414** — transcription | closed |
| SRC-4 (stereo sides), DAC path, ADKCON disk bits | recorded/stored-not-consumed | owners: bare-metal audio output; the disk release |
