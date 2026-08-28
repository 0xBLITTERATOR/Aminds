# ADR-0031 — Disk DMA: the controller on the three fixed slots

- **Status:** **Proposed** (2026-08-28). R0416, Gate 1 — the Paula
  phase's second release.
- **Ground truth:** R0416's record F-DK1…F-DK8 (90-node union
  dispositioned; the ch. 8 figures in the source-complete cache);
  R0414's disk anchors $07/$09/$0B; R0413's ADKCON dowry; R0407's
  interrupt backbone.

## Context

The disk controller is the fixed grid's LAST unconsumed region's
client (disk $07-$0B — their first consumer, closing the loop
R0414 opened). It brings three genuinely new shapes: a
DOUBLE-WRITE ARMING interlock (no other register needs two writes
to act), a named DRIVE BOUNDARY (the controller reads/writes a
stream from a medium the model does not have), and an EARLY-READ
register (DSKDATR $008). No drive, no medium, no ADF layer exists
or is built here (F-DK7 — the deferred layer's trigger stays
intact); the drive boundary is DEFINED so that layer can plug in
later without re-deciding anything.

## Decisions

1. **State (in `am_chipset_t`):** `dsk_pt` u32 (composing 18-bit
   pair $020/$022 under `AM_CHIPSET_BPL_PT_MASK`), `dsk_len` u16
   (the raw last-written DSKLEN), `dsk_sync` u16 (DSKSYNC $07E),
   `dsk_dat` u16 (the data buffer — DSKDAT $026 W, DSKDATR $008
   R), `dsk_lencnt` u16 (the WORKING length, latched at arming),
   `dsk_armed` u8 (**the double-write state, F-DK2**: set when a
   DSKLEN write has bit 15 set AND the PREVIOUS DSKLEN write also
   had bit 15 set — the manual's own interlock; any bit-15-clear
   write disarms and stops), `dsk_active` u8, `dsk_synced` u8
   (WORDSYNC state), `dsk_byt` u8 + `dsk_bytdata` u8 (DSKBYTR's
   DSKBYT flag, cleared on read, and its DATA byte). All reset 0,
   every line explicit. DSKBYTR reads COMPOSE live: DSKBYT |
   DMAON (= dsk_len.15 & DMACON.DSKEN & DMACON.DMAEN — node0193's
   own AND) | DISKWRITE (= dsk_len.14) | WORDEQUAL (live compare)
   | DATA.
2. **THE DRIVE BOUNDARY, named once (F-DK7):**
   `am_chipset_disk_input(chipset, word)` — "the next word arrives
   from the selected drive". Today its only caller is the bench
   (the test-injectable stream); the future drive/ADF layer plugs
   into EXACTLY this entry — the interface is the deferred layer's
   contract, decided now so it is never re-decided. Absent-drive
   posture: no calls → read DMA waits indefinitely, DSKBYTR stays
   empty (faithful: no medium, no data). **CC-25 — the feed is
   WORD-granular** (the DMA quantum); DSKBYTR presents the last
   word's LOW byte in DATA. The manual describes byte-at-a-time
   arrival; modeling byte granularity would need a bit-clock the
   release does not have. Disclosed; trigger: the drive layer or
   byte-level evidence need; owner: the milestone release flow.
3. **The read engine:** each input word — DSKSYN (INTREQ bit 12,
   level 5) fires on DSKSYNC match INDEPENDENT of WORDSYNC
   (F-DK4, node0195's own sentence); with ADKCON.WORDSYNC and not
   yet synced, words are DISCARDED until the match, transfer
   starting with the FOLLOWING word; the controller RESYNCS on
   every later match during the read. Accepted words land in
   `dsk_dat` and are written to chip RAM at the channel's next
   fixed slot ($07/$09/$0B — one word per slot), `dsk_pt += 2`
   masked, `dsk_lencnt--`; **at 0: DSKBLK (INTREQ bit 1, level 1),
   active/armed cleared** (the program then writes $4000 per the
   manual's step 5 — the model does not do it for them).
4. **The write engine (F-DK8):** with dsk_len.14, RAM → `dsk_dat`
   at the channel's slots, delivered to the drive boundary's
   OUTPUT side (`am_chipset_disk_output` — bench-drainable, the
   symmetric entry); lencnt/DSKBLK as in D3. WORDSYNC does not
   gate writes.
5. **The two DOCUMENTED hardware bugs (F-DK5): RECORDED, NOT
   MODELED** — each would require inventing timing the sources do
   not give (WHICH bits, WHEN the lost word occurs — "may not come
   in"). Rows with hardware-evidence/drive-layer triggers. Under
   priority 1 this is disclosure, not repair-by-omission: the
   model transfers exactly LENGTH words; real hardware sometimes
   does not, and the divergence is on the record.
6. **Registers:** 7 selects join the ONE decode table (DSKPTH/PTL
   composing; DSKLEN with the arming semantics IN THE WRITE PATH
   — one spelling for CPU and Copper writers; DSKDAT store;
   DSKSYNC store; DSKBYTR and DSKDATR as READ selects — DSKDATR
   is App A's "ER" early-read dummy, modeled as a plain read of
   `dsk_dat`, its ER nature documented at the row). ADKCON's
   WORDSYNC becomes the first CONSUMED disk bit; MSBSYNC (GCR),
   FAST, PRECOMP 14-13, MFMPREC stay stored-not-consumed (rows —
   encoding/rate are drive-side).
7. **Engine placement:** `dsk_tick` BESIDE `aud_tick`, BEFORE the
   CIA/VERTB derive block (the D7-audio reasoning verbatim: it
   raises interrupts, its slots are odd and below the DDF clamp,
   it needs no other engine's claim; order between aud_tick and
   dsk_tick FREE — disjoint state, slots, and INTREQ bits —
   stated per §16.4). Register writes seen at N+1 (the standing
   contract shape).
8. **Deferred, named:** the INDEX interrupt (8520 FLAG — the CIA
   deferred list owns it); the drive-mechanics timing diagrams
   (node018E's own warning); the ADF/medium layer (trigger
   intact, now with a named socket: D2's boundary); GCR beyond
   the stored bits; CIABPRB drive select/step consumption (the
   ports are modeled CIA state already — their DRIVE meaning
   arrives with the drive layer).

## Alternatives rejected

- **(A) Build the drive/ADF layer now** — rejected: F-DK7; the
  DMA mechanics need a stream, not a filesystem; the layer's
  trigger ("first genuine need" for real disk images) points at
  the DiagROM/Historical-Boot era (R0415).
- **(B) Model the two hardware bugs** — rejected (D5): §6.4 —
  inventing their timing would be fabrication wearing fidelity's
  clothes.
- **(C) Byte-granular input** — rejected (CC-25): needs a bit
  clock; the word is the DMA quantum and every DMA observable is
  word-exact.
- **(D) Arming on a single DSKLEN write** — rejected: the manual's
  own five-step interlock is the mechanism (F-DK2), and the
  armed-once state is its model.

## Consequences

- Blast radius: `am_chipset_t` (9 scalars), 7 decode rows +
  ADKCON.WORDSYNC consumption, `dsk_tick` + call, the two
  boundary entries. NO arbiter/trace/bus/router change
  (structural: odd slots below the clamp).
- The TWELVE machine_state_equal memcmps cover the new state
  automatically; no existing suite writes DSKLEN with bit 15
  (verified at Gate 1: the casualty sweep for `$8010|$4000`-shaped
  DMACON writes is N/A — DMACON.DSKEN alone arms nothing without
  the DSKLEN interlock, WHICH IS THE INTERLOCK'S OWN POINT).
- Rows at freeze: CC-25, the two recorded bugs, the
  stored-not-consumed ADKCON bits, the INDEX deferral, the drive
  boundary as the ADF layer's contract.
- Gate 2: independent review before freeze. Gate 3: Opus per
  rule 13 (new engine + new arming pattern + the boundary).

## Future implications

- The drive/ADF layer implements D2's two entries and NOTHING
  else changes — the contract is this ADR's gift to that release.
- DiagROM's disktest.s becomes runnable against this controller
  once the serial release lands (R0415's slice ordering).
- The INDEX interrupt joins when CIA FLAG does; DSKBYTR's byte
  granularity revisits with the drive layer (CC-25's trigger).
