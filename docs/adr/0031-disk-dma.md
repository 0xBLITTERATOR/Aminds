# ADR-0031 — Disk DMA: the controller on the three fixed slots

- **Status:** **Proposed, revision 2** (2026-08-28). Revision 1
  FAILED Gate 2 on five blockers (report archived): the decisive
  one, B-1, is STRUCTURAL — the chipset's threaded storage view is
  const by ADR-0026 D4's explicit decision, and this release's read
  engine is the model's FIRST memory-WRITING DMA channel. **B-1 was
  RESOLVED by Francesco in writing (option (A), fold): D9 below —
  the non-const threading, ADR-0026 D4 amended in place.** Rev 2 applies everything else: B-2 (DSKBYTR's
  strobe-shaped read-effect entry), B-3 (the DMACON gate), B-5's
  claims, M-1…M-8 and the minors. R0416, the Paula phase's second
  release.
- **Ground truth:** R0416's record F-DK1…F-DK8 (90-node union
  dispositioned; the ch. 8 figures in the source-complete cache);
  R0414's disk anchors $07/$09/$0B; R0413's ADKCON dowry; R0407's
  interrupt backbone.

## Context

The disk controller is the fixed grid's last unconsumed DMA
CHANNEL region's client (disk $07-$0B — their first consumer;
REFRESH remains clientless with CC-24's slot unplaced, m-2). It brings three genuinely new shapes: a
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
   `dsk_active` u8 (**the double-write interlock's product, F-DK2 —
   attempt 1's M-4 merged rev 1's `dsk_armed`/`dsk_active`, whose
   lifetimes were identical**: set when a DSKLEN write has bit 15
   set AND the previous write's bit 15 — which is exactly
   `dsk_len` bit 15 tested BEFORE the new value is stored, so no
   separate memory field exists — was also set; any bit-15-clear
   write clears it and stops the transfer), `dsk_synced` u8
   (WORDSYNC state — a DIFFERENT lifetime: set at the sync match,
   cleared with active), `dsk_byt` u8 + `dsk_bytdata` u8 (DSKBYTR's
   DSKBYT flag, cleared on read, and its DATA byte). All reset 0,
   every line explicit. DSKBYTR reads COMPOSE live: DSKBYT |
   DMAON | DISKWRITE (= dsk_len.14) | WORDEQUAL | DATA. **SRC-7
   (attempt 1's M-1): the two USED sources DISAGREE on DMAON** —
   node0193 (ch. 8, Table 8-7): "the DMAEN bit in DSKLEN, and the
   DSKEN & DMAEN bits in DMACON" (three-way); node0030 (App A):
   "Mirror of bit 15 (DMAEN) in DSKLEN, ANDed with Bit09 (DMAEN)
   in DMACON" (two-way, DSKEN omitted). **The three-way wins**:
   the chapter's dedicated table, whose "All the various DMA bits
   must be true" is a positive completeness statement, over an
   appendix's compressed gloss. Row; trigger: hardware evidence;
   owner: the milestone release flow. **WORDEQUAL's rendering
   (M-8, folded into CC-25's row): true iff the LAST FED WORD
   equals DSKSYNC — stable between feeds where hardware is
   deliberately brief ("as little as two microseconds",
   node0193): guest code could poll it reliably against the model
   and fail on hardware; disclosed.**
2. **THE DRIVE BOUNDARY, named once (F-DK7):**
   `am_chipset_disk_input(chipset, word)` — "the next word arrives
   from the selected drive". Today its only caller is the bench
   (the test-injectable stream) — and a necessary caller IS a real
   caller: the read engine is entirely input-driven, so without
   this entry the release's own acceptance suite cannot exist
   (which is why this is NOT ADR-0008's rejected speculation).
   **The contract claim rev 1 made here is DELETED (attempt 1's
   M-3): a real ADF layer will need drive selection, motor, track,
   index, write protection — two word-shaped entries cannot carry
   them and WILL be extended; §4.6 forbids promising otherwise.
   These entries are this release's test-injection seam, no
   more.** The nearest in-house alternative, considered (§7.5): a
   passive input FIELD in the CIA `port_x_input` shape — rejected
   because a word's ARRIVAL is an event that must drive DSKBYT,
   WORDEQUAL and DSKSYN, which a passive field cannot without a
   polling step. Absent-drive
   posture: no calls → read DMA waits indefinitely, DSKBYTR stays
   empty (faithful: no medium, no data). **CC-25 — the feed is
   WORD-granular** (the DMA quantum); DSKBYTR presents the last
   word's LOW byte in DATA. The manual describes byte-at-a-time
   arrival; modeling byte granularity would need a bit-clock the
   release does not have. Disclosed; trigger: the drive layer or
   byte-level evidence need; owner: the milestone release flow.
3. **The read engine.** Run condition (attempt 1's B-3, the
   R0413-spec shape): the TRANSFER acts only while
   `dsk_active && (dmacon & (DMAEN|DSKEN)) == (DMAEN|DSKEN)` — a
   mid-transfer clear of either DMACON bit SUSPENDS transfers
   (words stop moving to RAM; state holds; re-setting the bits
   resumes — node0193's DMAON is a live three-way AND and the
   composed bit tracks it). **The INPUT path is NOT gated by
   arming or DMACON (M-6, sourced):** any arriving word sets
   DSKBYT/DATA, updates WORDEQUAL, and fires DSKSYN on match —
   node0193's own stated use ("may be used to synchronize the
   processor to the disk rotation BEFORE issuing a read or write
   under DMA control") and node0195's independence sentence.
   **THE WRITE PATH — D9, decided per Francesco's option (A)
   (2026-08-28, in writing: "Approvo l'opzione (A). Procedete con
   l'amendment a D4 dentro R0416"):** the threaded storage view
   becomes NON-CONST (`struct am_memory *storage`) through
   `am_chipset_tick` and the four public bus entries — a DECLARED
   cross-module API change, ADR-0026 D4 amended in place. The
   read-only property becomes a stated DISCIPLINE: every engine
   except this release's write sites still only reads, and the
   bus-discipline check's storage-sextet rule keeps the one
   spelling. **Re-entrancy, re-argued from scratch (not
   inherited):** `am_memory_storage_write16` is a pure byte store
   into `chip[]` — it consults no decode, raises no derive,
   re-enters no chipset path — its only caller among participants
   is `dsk_tick`, and the masked pointer (`AM_CHIPSET_BPL_PT_MASK`,
   bits 18:1) resolves inside 512 KB chip RAM INFALLIBLY, so the
   write cannot fail and needs no status plumbing. Each input
   word — DSKSYN (INTREQ bit 12,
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
   MODELED — with each bug's OWN reason (attempt 1's M-2; rev 1's
   shared reason misstated the source, which DOES say which bits):
   bug 1 (the last three bits written are lost) is fully specified
   and deterministic but sits BELOW the model's granularity —
   CC-25's boundary is word-granular, and no bit-level stream
   exists to drop three bits from; bug 2 (the last read word "may
   not come in") is NONDETERMINISTIC — always-happens would be
   fabrication, randomly would break Reproducibility and the
   twelve determinism memcmps. The disclosure's OBSERVABLE, named:
   on real hardware a lost final word means the length counter
   never reaches zero and DSKBLK NEVER FIRES (software needs a
   timeout); the model always fires it.** Rows with
   hardware-evidence/drive-layer triggers. Under
   priority 1 this is disclosure, not repair-by-omission: the
   model transfers exactly LENGTH words; real hardware sometimes
   does not, and the divergence is on the record.
6. **Registers:** 7 selects join the ONE decode table (DSKPTH/PTL
   composing; DSKLEN with the arming semantics IN THE WRITE PATH
   — one spelling for CPU and Copper writers; DSKDAT store;
   DSKSYNC store; **DSKBYTR: the STROBE-SHAPED read-effect route
   (attempt 1's B-2 — the R0411 COPJMP precedent): a dedicated
   non-const chipset entry called from memory's const read path
   (`memory->chipset` is non-const, nothing laundered),
   `am_chipset_custom_read`'s const contract intact; NAMED AS NEW
   SURFACE — the first register with both a readable value and a
   read side effect (a strobe has no value)**; DSKDATR as a plain
   READ select of `dsk_dat` — **CC-27 (M-7): an unsourced
   convention, not a settled fact — "ER"/"early read" appears in
   exactly one node with no legend anywhere; row, trigger:
   hardware evidence or a source defining ER; owner: the milestone
   release flow**. ADKCON's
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
8. **The rate, bounded not modeled (m-8):** the grid's three
   slots per line BOUND the transfer rate; the physical MFM rate
   (ADKCON.FAST's 2 µs/bit-cell ≈ 32 µs/word against a 63.5 µs
   line) is drive-side and unmodeled — three-per-line is an
   allocation ceiling, never a fidelity claim.
9. **Deferred, named:** the INDEX interrupt (8520 FLAG — the CIA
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

- Blast radius: `am_chipset_t` (NINE scalars — M-4's merge),
  7 decode rows + ADKCON.WORDSYNC consumption, `dsk_tick` + call,
  the two boundary entries, DSKBYTR's non-const read entry —
  **plus D9's write path (B-1 RESOLVED, Francesco's option (A)):
  the non-const threading through `am_chipset_tick` and the four
  bus entries — a declared cross-module API change; ADR-0026 D4
  amended in place; rev 1's "no bus change of any kind" shape
  retired**. No arbiter or trace change (structural: odd slots
  below the clamp).
- The TWELVE machine_state_equal memcmps cover the new state
  automatically. **The casualty claim, RESTATED over READS of all
  seven new selects (attempt 1's B-5 — the DSKLEN-write sweep was
  too narrow): ONE casualty exists — `test_agnus_skeleton.c:1077`
  uses $DFF008 as the "unclaimed window" witness (mislabeled
  "DSKPTH's low word"; $008 is DSKDATR), and once R0416 claims it
  the assertion KEEPS PASSING while its claim goes false (silent
  rot). Gate 3 moves the witness to a still-unclaimed address and
  corrects the label — this release establishes $008's identity,
  so the correction belongs here.** DSKLEN writes: zero existing
  hits (verified), so every existing DMACON.DSKEN write stays
  inert by the interlock.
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
