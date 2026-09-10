# ADR-0031 — Disk DMA: the controller on the three fixed slots

> **AMENDED IN PLACE by ADR-0036 (R0426, 2026-09-03) — Decision 9's "one
> licensed storage writer" becomes TWO, both in the same translation
> unit.** The blitter's destination writes are the second
> `am_memory_storage_write16` caller in `src/machine/`, and they live in
> `am_chipset.c` beside the disk channel's. `tests/check_bus_discipline.sh`
> check (4) sweeps by TRANSLATION UNIT and exempts `am_chipset.c` by name,
> so **its logic is unchanged**; only its PASS message and this channel's
> own "the only call" comment were reworded at R0426's Gate 3. One
> consequence is recorded here so a later maintenance release finds it in
> a comment rather than in a failing check: keeping the blitter inside
> `am_chipset.c` is now LOAD-BEARING, because a split into an
> `am_blitter.c` would trip check (4). D9's read-only-by-discipline
> residual is otherwise untouched.


- **Status:** **RATIFIED by Francesco, in writing, 2026-08-28**
  ("ratifico ADR-0031") — together with its in-place amendments to
  ADR-0026 D4, ADR-0015 D2(b) and ADR-0022's Consequences.
  Previously: Accepted subject to ratification (2026-08-28,
  revision 4 + the attempt-4 condition pass). Attempt 3
  FAILED revision 3 on B-11 (the cascade is FOURTEEN signatures —
  minimal-closure compilation; attempt 2's "seven" was its own
  miscount), B-12 (the design's two CC-27 copies un-repaired) and
  B-13 (the Consequences bullet and the ADR-0026 note carrying
  retracted claims), with M-18…M-22 and m-17…m-20 — all applied as
  revision 4; attempt 4 returned PASS WITH CONDITIONS (four
  one-liners, applied; its B-14 found the last "SEVEN" surviving
  ACROSS A LINE BREAK, invisible to line-based grep — the guide
  gains A-iv-ter). Revision 2
  resolved B-1 per Francesco's option (A); attempt 2 then FAILED it
  on the fold's ACCOUNTING (report archived): B-6 the de-const
  cascade is FOURTEEN signatures (attempt 3's minimal-closure proof;
  attempt 2's own 'seven' was a miscount, inherited then corrected;
  and the fold is
  behaviour-neutral on the minimal fourteen-signature set —
  verify 26,908/0, attempt 3's own build); B-7 the const contract's amendment surface is wider
  (ADR-0015 D2(b), ADR-0022's restatement, the am_memory.h block);
  B-8 CC-27's "unsourced" premise was FALSE — node0060 defines
  "ER", missed by a silently-failing grep (the guide gains
  A-iv-bis); B-9 the witness address pinned; B-10 the re-arming
  assertion reworded to the mechanism. Revision 1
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
REFRESH remains clientless with CC-24's slot unplaced, m-2). It brings FIVE genuinely new shapes (attempt 1 §2 corrected the
rev-1 count of three): a DOUBLE-WRITE ARMING interlock; a named
DRIVE BOUNDARY; an EARLY-READ register (DSKDATR $008 — and since
rev 3 the class is SOURCED: node0060's own legend, B-8 below);
**the model's FIRST memory-WRITING DMA channel (D9)**; and **the
first register with both a readable value and a read side effect
(DSKBYTR, D6)**. No drive, no medium, no ADF layer exists
*[ADR-0055 (R0449), RATIFIED 2026-09-10: the reference machine now has its internal drive DF0 PRESENT and EMPTY — it answers the CIA-A sense lines (CHNG* low when selected); no medium and no ADF layer exist, as here.]*
or is built here (F-DK7 — the deferred layer's trigger stays
intact); the drive boundary is DEFINED so that layer can plug in
later without re-deciding anything.

## Decisions

1. **State (in `am_chipset_t`), TEN scalars — the tenth amended in
   at Gate 4 (the R0413 `aud_datpend` precedent, same shape one
   release later):** `dsk_datpend` u8 — "the buffer holds a word
   the transfer has not moved yet" — structurally required by D3's
   own text (without it one arrival would be written at every slot
   of the line, and CC-26's "a word arriving BEFORE the buffered
   one moves" has no before); none of the nine can carry it
   (`dsk_dat` has no sentinel value; `dsk_byt` is DSKBYTR's flag,
   which a program's own read clears — using it would make a
   DSKBYTR read silently drop a DMA word, a coupling no source
   states). Plus: `dsk_pt` u32 (composing 18-bit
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
   empty (faithful: no medium, no data) *[ADR-0055 (R0449), RATIFIED 2026-09-10: this posture STANDS unchanged — it is exactly what a present, empty drive delivers under ADR-0055 D1.]*. **CC-25 — the feed is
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
   becomes NON-CONST (`struct am_memory *`) — **FOURTEEN signatures,
   enumerated (attempt 3's B-11, the minimal-closure compilation —
   seven build rounds; rev 2 declared five, rev 3 seven, both
   short): `am_chipset_tick`; `am_bus_cpu_cycle`; `am_bus_settle`;
   `am_bus_elapse`; `am_bus_instruction_boundary`; the `am_bus.c`
   statics `enter_one_cck` and `settle_debt`; the `am_memory.c`
   static `bus_cycle`; the PUBLIC `am_memory_read8/16/32`; the
   PUBLIC `am_cpu_reset`; `resolve_conditional_branch`;
   `resolve_dbcc`. FOUR public headers change (`am_bus.h` ×4,
   `am_chipset.h`, `am_memory.h` ×3, `am_cpu.h`). The settle/
   elapse/instruction_boundary trio's CALLERS are unaffected (the
   call sites already hold non-const memory) but their SIGNATURES
   change — rev 3's "cost nothing" is retired.** **R0103's
   conclusion is RETIRED BY
   NAME:** its CMakeLists note — "`am_cpu_reset`,
   `resolve_conditional_branch`, and `resolve_dbcc` correctly
   remain `const am_memory_t *` — they genuinely only read
   Memory" — becomes false: after D9 those paths can, through
   arbitration, cause a DMA write to chip RAM. The fold is
   BEHAVIOUR-NEUTRAL on the MINIMAL fourteen-signature set (m-22 —
   the evidence for the patch actually specified): attempt 3 built
   it and `verify` reported 26,908/0; attempt 2's wholesale
   de-const had shown the same on 133/133 binaries. **The amendment surface,
   complete (B-7):** ADR-0026 D4 (amended in place at rev 2);
   **ADR-0015 D2 obligation (b)** — its decision text
   "`const am_memory_t *` promises the storage is not modified" —
   amended in place by this release; **ADR-0022's Consequences
   restatement** re-restated (device windows may carry documented
   read side effects; the STORAGE promise now holds by DISCIPLINE:
   after R0416 a timed read call CAN modify storage, and the
   contract survives only because no caller may hold a const view
   any more); the `am_memory.h:61-82` contract block rewritten;
   the `am_memory.c:735-737` and `:228` comments corrected. The
   read-only DISCIPLINE is a numbered residual (rows list) and is
   GUARDED MECHANICALLY: Gate 3 adds `check_bus_discipline.sh`
   check (4) — `am_memory_storage_write*` permitted in
   `am_chipset.c` alone (M-12's one-grep guard, built not
   promised). **Re-entrancy, re-argued precisely (M-13):**
   `am_memory_storage_write16` decodes through `resolve_cycle`,
   which is bus-blind, chipset-blind and overlay-blind (ADR-0016
   U10) — WHICH IS WHY it cannot re-enter: no chipset dispatch,
   no derive, no CIA. Its only participant caller is `dsk_tick`;
   the masked pointer (`AM_CHIPSET_BPL_PT_MASK`, bits 18:1)
   resolves inside 512 KB chip RAM infallibly; the NULL view is
   the bench posture and the `!initialized` return is unreachable
   from a composed machine (m-11 — ADR-0026 D4's read-side
   argument restated for the writer). **The NEW VISIBILITY,
   declared (M-13's second half):** `am_memory_read16` runs
   `bus_cycle` BEFORE `path_word_read`, so a disk write granted
   inside the cycle is VISIBLE to the outer CPU access of the
   same address — new (the const view made nested mutation
   impossible), defensible (the DMA slot precedes the granted
   cycle on hardware), stated rather than discovered. Per input
   word, the engine acts as follows — DSKSYN (INTREQ bit 12,
   level 5) fires on DSKSYNC match INDEPENDENT of WORDSYNC
   (F-DK4, node0195's own sentence); with ADKCON.WORDSYNC and not
   yet synced, words are DISCARDED until the match, transfer
   starting with the FOLLOWING word; the controller RESYNCS on
   every later match during the read. Accepted words land in
   `dsk_dat` and are written to chip RAM at the channel's next
   fixed slot ($07/$09/$0B — one word per slot), `dsk_pt += 2`
   masked, `dsk_lencnt--`; **at 0: DSKBLK (INTREQ bit 1, level 1),
   active/synced cleared** (M-11's spelling repair — rev 2's
   "armed" survived the M-4 merge here). **Suspend's DATA
   semantics, decided (M-11):** the input path stays live during a
   DMACON suspend (it is ungated by design), so arriving words
   still load `dsk_dat`, still fire DSKSYN, and OVERWRITE per
   CC-26 — words arriving while suspended and not transferred are
   LOST, a data-loss disclosure on the record; `dsk_synced`
   SURVIVES suspend (it clears with `dsk_active`, which suspend
   does not touch) — a resumed transfer continues mid-stream
   without re-syncing, a stated choice no source makes (part of
   CC-26's row). At COMPLETION (lencnt 0), the program performs
   the manual's step 5 ($4000) — the model does not do it for
   them (m-17: this clause
   belongs to completion, not suspend).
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
   read side effect (a strobe has no value)** *(**annotated by R0429
   (ADR-0039 D2), 2026-09-04: the READ_EFFECT class this decision
   created has a SECOND MEMBER — CLXDAT $00E, "This address reads (and
   clears) the collision detection register" (node0026). DSKBYTR is
   still the FIRST register in the model with both, and still the
   table's first READ_EFFECT row; what changed is that the class it
   created took a second member with no new mechanism, no change to
   `am_memory.c`'s class-driven dispatch and no widening of any const
   contract — which is the argument for having made it a class rather
   than a special case*)*; DSKDATR as a plain
   READ select of `dsk_dat` — **CC-27, REWRITTEN at rev 3 (attempt
   2's B-8: the "unsourced" premise was FALSE — node0060, a node
   this release's own record marks USED, carries the legend
   verbatim: "ER — Early read. This is a DMA data transfer to RAM,
   from either the disk or the blitter. RAM timing requires data
   to be on the bus earlier than microprocessor read cycles. These
   transfers are therefore initiated by Agnus timing, rather than
   a read address on the destination address bus", with the `&`
   code "Register used by DMA channel only" and a SECOND class
   member, BLTDDAT $000, the blitter release's). So CC-27 is a
   MODELLED DIVERGENCE FROM A SOURCED STATEMENT, argued: the
   source says the address exists FOR Agnus's DMA timing and is
   DMA-only; it does not state what a CPU read returns; the model
   returns `dsk_dat` (deterministic, the buffer the address names)
   rather than inventing bus noise. Row; trigger: hardware
   evidence of a CPU read of $008; owner: the milestone release
   flow.** The miss's CAUSE is recorded in the guide (A-iv-bis:
   this shell's grep silently fails ISO-8859 content matches;
   `LC_ALL=C /bin/grep -a` from now on). ADKCON's
   WORDSYNC becomes the first CONSUMED disk bit; MSBSYNC (GCR),
   FAST, PRECOMP 14-13, MFMPREC stay stored-not-consumed (rows —
   encoding/rate are drive-side).
7. **Engine placement:** `dsk_tick` beside `aud_tick`, before
   `derive_ipl` (M-15's precise spelling — the CIA/VERTB streams
   run above, the PORTS/EXTER edge block below; the D7-audio
   reasoning: it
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
   arrives with the drive layer). *[ADR-0055 (R0449), RATIFIED 2026-09-10: PARTIALLY DISCHARGED — the SELECT bits' meaning for the sense lines (SEL0* gates DF0's answer on CIA-A PA2–PA5); step, side and motor stay deferred to the drive layer.]*

## Alternatives rejected

- **(A) Build the drive/ADF layer now** — rejected: F-DK7; the
  DMA mechanics need a stream, not a filesystem; the layer's
  trigger ("first genuine need" for real disk images) points at
  the DiagROM/Historical-Boot era (R0415).
- **(B) Model the two hardware bugs** — rejected (D5, each on its
  OWN ground): bug 1 below the model's granularity (CC-25's
  word-level boundary — nothing is invented, nothing can be
  dropped); bug 2 nondeterministic (modelling would break
  Reproducibility or fabricate an always-happens).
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
  the non-const threading — the FOURTEEN-signature cascade D9
  enumerates, across four TUs and four public headers; ADR-0026
  D4, ADR-0015 D2(b) and ADR-0022's restatement amended in place;
  rev 1's "no bus change of any kind" shape retired**. No arbiter or trace change (structural: odd slots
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
- Rows at freeze (M-10, rebuilt): CC-25 (+M-8's WORDEQUAL
  rendering), CC-26 (overrun overwrites; suspend loss; synced
  survival — owner: the milestone release flow; trigger: the
  drive layer or hardware evidence), CC-27 (as rewritten, B-8),
  SRC-7 (DMAON three-way), the two recorded bugs (each with its
  own reason and the DSKBLK-never-fires observable), the
  stored-not-consumed ADKCON bits, the INDEX deferral, **the second rot-prone witness NAMED for the
  Denise release (m-20: `test_agnus_skeleton`'s $DFF180/COLOR00
  "unclaimed" probe will rot when the colour registers land —
  R0416 establishes the permanent-witness convention, Denise
  applies it)**, **the
  read-only-by-discipline residual (M-12): guarded by
  check_bus_discipline check (4) from Gate 3 on; owner: the
  milestone release flow; trigger: any second storage-writing
  participant (the blitter) re-argues D9**.
- Gate 2: independent review before freeze. Gate 3: Opus per
  rule 13 (new engine + new arming pattern + the boundary).

## Future implications

- The drive/ADF layer will EXTEND D2's entries (selection, motor,
  track, index — M-3's honest accounting); the entries are this
  release's test seam, nothing more.
- DiagROM's disktest.s becomes runnable against this controller
  once the serial release lands (R0415's slice ordering).
- The INDEX interrupt joins when CIA FLAG does; DSKBYTR's byte
  granularity revisits with the drive layer (CC-25's trigger).
