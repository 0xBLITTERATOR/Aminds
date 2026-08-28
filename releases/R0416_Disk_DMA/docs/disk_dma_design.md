# Disk DMA — Design Document (R0416, Gate 1)

**Status:** design for ADR-0031 revision 3. ADR-0031's decisions
and the spec's S-values are the binding spellings; this design
carries the state table, the register map delta and the acceptance
shape (m-15: rev 1's restate-nothing sentence retired).

## 1. State (every reset line explicit; all zero)

| field | type | note |
|---|---|---|
| `dsk_pt` | uint32 | composing $020/$022, `AM_CHIPSET_BPL_PT_MASK` |
| `dsk_len` | uint16 | raw last DSKLEN write (DMAEN 15 / WRITE 14 / LENGTH 13-0) |
| `dsk_sync`, `dsk_dat` | uint16 | DSKSYNC; the data buffer |
| `dsk_lencnt` | uint16 | working length, latched at arming |
| `dsk_active`, `dsk_synced` | uint8 | the interlock's product (M-4 merged rev 1's twin) / WORDSYNC state |
| `dsk_byt`, `dsk_bytdata` | uint8 | DSKBYT (cleared on DSKBYTR read) + DATA byte |

## 2. Register decode delta (7 rows + one consumption)

DSKPTH $020 / DSKPTL $022 (composing); DSKLEN $024 (write-path
arming per ADR D1/D6 — the interlock lives in the store, one
spelling for CPU and Copper); DSKDAT $026 (store); DSKSYNC $07E
(store); DSKBYTR $01A (the STROBE-SHAPED non-const read entry —
B-2, the R0411 COPJMP precedent; composition per D1 with SRC-7's
three-way DMAON); DSKDATR $008 (READ: `dsk_dat` — CC-27 as
REWRITTEN at ADR rev 3: a modelled divergence from node0060's own
ER legend, rowed).
ADKCON.WORDSYNC consumed; MSBSYNC/FAST/PRECOMP/MFMPREC stay
stored (rows).

## 3. The engine

`dsk_tick` beside `aud_tick`, before `derive_ipl` (ADR D7, m-19);
mechanisms per ADR D2-D4 (the boundary entries, CC-25, the read
engine with sync/resync and the independent DSKSYN, the write
engine, DSKBLK at lencnt 0). One word per fixed slot $07/$09/$0B.

## 4. Acceptance suites (Gate 3 shape) — new `tests/machine/test_disk_dma.c`

1. Registers: the 7 selects decode; composing pointer; DSKBYTR's
   live composition (DMAON's three-way AND asserted bit by bit);
   DSKDATR returns the buffer; W-only/R-only placeholders.
2. THE ARMING INTERLOCK (the manual's five steps, asserted
   literally): DMACON.DSKEN alone → nothing; one DSKLEN write
   with DMAEN → nothing; the second consecutive DMAEN write →
   active; any bit-15-clear write → disarmed AND stopped;
   $4000-off-value-value → starts (walked mechanically at attempt
   2 — the rule reproduces the manual step for step). **Re-arming
   as the mechanism behaves (B-10): after DSKBLK, dsk_len's bit 15
   is still set (step 5 is the program's), so ONE further bit-15
   write re-arms — asserted; AFTER the program's step-5 $4000,
   the full pair is needed again — also asserted.**
3. Read DMA end-to-end (bench stream): N words fed → N words in
   chip RAM at dsk_pt, one per fixed slot ($07/$09/$0B asserted
   against the grid), pointer +2N masked, DSKBLK (INTREQ bit 1)
   exactly at lencnt 0; absent-drive posture: armed but no feed →
   nothing forever, no interrupt.
4. WORDSYNC: unsynced words DISCARDED; transfer starts with the
   word FOLLOWING the $4489 match; DSKSYN (bit 12) fires on match
   with WORDSYNC OFF too (the independence, asserted); resync on
   every later match (a mid-stream second $4489 re-aligns).
5. DSKBYTR: DSKBYT set per fed word, cleared on read (the
   read-side effect through the const path — the CIA/COPJMP
   precedent); DATA = low byte (CC-25, asserted as the
   convention); WORDEQUAL true only WHILE matching.
6. Write DMA: RAM → the output boundary, word-exact, LENGTH
   words, DSKBLK at 0; WORDSYNC does not gate writes.
7. The two recorded bugs: asserted ABSENT from the model (the
   model transfers exactly LENGTH words AND always fires DSKBLK —
   the observable real hardware may withhold, M-14) with the rows
   cited — the disclosure test, so the divergence stays visible.
8. Interrupt levels: DSKBLK level 1, DSKSYN level 5 through the
   R0407 backbone (derived IPL asserted); ordering vs the audio
   engine free (disjoint bits — a combined run asserts both).
9. Determinism (two machines, one frame, all engines live); the
   casualty per B-5: the $DFF008 witness in test_agnus_skeleton
   MOVED to a still-unclaimed address with its label corrected
   (the old line was silent-rot: passing while false); DSKLEN
   writes verified zero, DMACON.DSKEN writes inert by the
   interlock; mid-transfer DMACON clears suspend-and-resume
   (B-3, asserted); the ungated input path (M-6, asserted:
   DSKBYT/DSKSYN fire with DMA off).

## 5. Accuracy classification (§17.6)

| mechanism | class | note |
|---|---|---|
| Slot cadence | cycle-accurate in machine time | one word per fixed slot, R0414 anchors |
| The interlock | behaviorally sourced (node0192's five steps) | the armed-once state |
| Sync/resync/DSKSYN | behaviorally sourced (node0195) | independence asserted |
| CC-25 word-granular feed + WORDEQUAL's stable rendering (M-8) | convention | row; trigger: the drive layer |
| SRC-7 (DMAON: ch.8 three-way vs App A two-way) | three-way modelled | row |
| CC-26 (input overrun: a word arriving before the buffered one moves OVERWRITES it — data loss, disclosed; M-5) | convention | row; trigger: the drive layer |
| CC-27 (DSKDATR: CPU reads return `dsk_dat`) | **modelled divergence from a sourced statement** — node0060's ER legend ("initiated by Agnus timing… Register used by DMA channel only"); the source does not state CPU-read behavior | row; trigger: hardware evidence |
| The two hardware bugs | recorded, not modeled | rows; EACH ON ITS OWN GROUND (M-14): bug 1 below word granularity, bug 2 nondeterministic; the observable: real hardware's DSKBLK may never fire, the model's always does |
| ADKCON MSBSYNC/FAST/PRECOMP/MFMPREC | stored-not-consumed | rows; drive-side |
