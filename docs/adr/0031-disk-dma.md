# ADR-0031 — Disk DMA: the controller on the three fixed slots

> **PROPOSED Amendment A1 (R0464, 2026-09-15) — the controller FIFO — at
> the end of this file.** It would amend decisions 1, 3, 4 and 8 and CC-26.
> **The ratified text below is unchanged until Francesco ratifies A1.**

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

## Amendment A1 (R0464) — the controller FIFO: Paula holds words between the serializer and the DMA slots

**Status:** **PROPOSED 2026-09-15. AWAITING GATE 2, then FRANCESCO.**

- **What it changes:** a validated machine behaviour (R0416). It is its own
  release under §28.3 and Francesco's 2026-09-10 ruling.
- **Where the research is:**
  - `releases/R0464_Disk_Controller_FIFO/docs/research_gate0.md` (hypotheses
    H-F1–H-F7 and their derivations);
  - `releases/R0462_Drive_And_Medium/docs/research_gate0.md:448-510`
    (addendum 2, the primary floor).
- **Evidence:** `releases/R0464_Disk_Controller_FIFO/docs/sources/fifo_rules_emulators.txt`
  and `releases/R0462_Drive_And_Medium/docs/sources/paula_disk_data_path_g5.txt`.

### A1.1 — Why

**The loss.** The controller as ratified cannot carry a real drive's words.

- `am_chipset_disk_input` overwrites the one-word buffer
  (`src/machine/am_chipset.c:3155-3161`, CC-26).
- Words move only at hpos `$07`/`$09`/`$0B` (`:5506-5510`).
- The write engine loads a RAM word at every slot (`:5518-5526`).
- At the admitted rate of one word per 112 CCK (ADR-0060 S6, G2b), a
  script of those rules loses **48.9 % of read words and 65.5 % of write
  words**.

Decision 8 recorded the rate as *"drive-side and unmodeled"*. The drive
layer (R0462) now models it.

**What the primary sources establish,** by arithmetic on primary statements
(addendum 2):

- Paula holds **at least two words**, and **flow control is Paula's**.
- The drive interface has no handshake line (node0110, node01AA).
- DMAL is Paula's request **input** to Agnus (node023E, pin 18).
- The disk gets *"3 cycles for disk DMA"* per line (node012B).

**What the emulators supply** (hypothesis grade, ADR-0027 A1.6(2)): the
depth of **three** and the rules below. They count as one hypothesis, not
two votes.

### A1.2 — The decisions (decisions 1, 3, 4 and 8 amended; CC-26 rewritten)

1. **State (amends decision 1).**
   - **Retired:** `dsk_datpend` (the tenth scalar).
   - **Added:** a three-word FIFO `dsk_fifo[3]`, its count `dsk_fifo_n`, a
     write-serializer start flag `dsk_wstarted`, and two disclosure
     counters, `dsk_overflows` (C-F1) and `dsk_underruns` (C-F2).
   - **Reset:** every field gets its own line in `am_chipset_reset`
     (`:396-406`'s rule).
   - **Unchanged:** `dsk_lencnt` still counts the words left **to move
     between RAM and the FIFO** (H-F2, H-F5).
   - **`dsk_dat` keeps being the last word the serializer completed** (read),
     or took (write) (H-F7). WORDEQUAL (M-8) and DSKDATR's read-back (CC-27)
     are therefore unchanged.

2. **Clearing.** Every DSKLEN write that arms or disarms clears
   `dsk_fifo_n` and `dsk_wstarted` (H-F3).

3. **Read (amends decision 3).**
   - **Serializer effects: unchanged and ungated** (M-6). An arriving word
     sets DSKBYT/DATA, updates `dsk_dat`, WORDEQUAL and DSKSYN, and applies
     WORDSYNC's sync and resync rules exactly as ratified.
   - **Admission (H-F1).** The word also enters the FIFO when all of these
     hold, and `dsk_lencnt` then decrements (H-F2):
     - `dsk_active`, read direction;
     - DMACON DMAEN and DSKEN set;
     - the word accepted under WORDSYNC as ratified;
     - `dsk_lencnt > 0`;
     - FIFO not full.
   - **Overflow.** A word meeting every condition except "not full" is not
     admitted, and increments `dsk_overflows` (**C-F1**).
   - **A read slot (H-F4).** At `$07`/`$09`/`$0B`, under the same gate, a
     non-empty FIFO moves its **oldest** word to chip RAM at `dsk_pt`, and
     `dsk_pt += 2` (masked). The slot sets `dma_slot_taken`. An empty FIFO
     does nothing, and leaves the slot open.
   - **Completion (H-F2).** When a slot empties the FIFO with
     `dsk_lencnt == 0`, it raises DSKBLK and clears `dsk_active` and
     `dsk_synced`.
   - **Suspend.** A word completing while DSKEN or DMAEN is clear is not
     admitted, and is lost (M-11's disclosure, restated for the FIFO). Queued
     words **stay**, and move when the bits are set again.

4. **Write (amends decision 4) (H-F5).**
   - **A write slot.** Under the gate, with `dsk_lencnt > 0` and a FIFO that
     is not full, it fetches a RAM word into the FIFO: `dsk_pt += 2`,
     `dsk_lencnt--`, `dsk_wstarted = 1`. It sets `dma_slot_taken`. Otherwise
     it does nothing, and leaves the slot open.
   - **`am_chipset_disk_output` (decision 2's output side),** called by the
     drive at each word boundary.
     - **Before `dsk_wstarted`:** it returns "no word", and the surface
       keeps its content.
     - **After the start, with a word queued:** it returns the oldest word,
       and `dsk_dat` takes that word.
     - **After the start, with the FIFO empty and `dsk_lencnt > 0`:** it
       returns "no word" and increments `dsk_underruns` (**C-F2**).
   - **Completion.** When a take empties the FIFO with `dsk_lencnt == 0`, it
     raises DSKBLK and clears `dsk_active`.
   - WORDSYNC still does not gate writes.

5. **The rate (decision 8 retired).**
   - The three slots per line stay the allocation.
   - The drive layer's cadence is the rate.
   - The FIFO decouples the two.

6. **The blitter (ADR-0036 D6, a consequence and not an amendment).**
   - `dma_slot_taken` is set only by a slot that transfers, which is D6's own
     wording.
   - A read slot with an empty FIFO was already open.
   - **A write slot with a full FIFO, or with nothing left to fetch, is now
     open too.** That is newly observable during disk writes.

### A1.3 — Why these rules, over the emulators' alternatives

- **Gated admission (WinUAE), not an ungated FIFO with drop-oldest
  (vAmiga).**
  - It keeps M-6 true without a second, data-carrying input path.
  - It makes idle and suspended overflow impossible by construction.
  - An ungated FIFO's contents are never CPU-observable under CC-27.
- **Live sampling per slot (vAmiga), not a snapshot once per line
  (WinUAE).**
  - It is decision 3's existing per-slot structure.
  - It is lossless at depth 3. Peak read occupancy is **2**: at most two
    words complete in the 223–224 CCK gap between `$0B` and the next `$07`.
  - WinUAE's snapshot is recorded as the dissent.
- **Write DSKBLK at the take of the last word (WinUAE), not at the last fetch
  (vAmiga).**
  - It is the later instant.
  - Under it, a program's step-5 `$4000` cannot cut the tail.
  - vAmiga's own comment doubts its immediate flush.
- **The serializer starts only after the first fetch (WinUAE `fifo_filled`).**
  - Arming falls at any phase of the 112-CCK word cadence, and the first
    fetch comes up to one line later.
  - Starting earlier would make every write begin with an underrun.
  - After the start, three fetch slots per line against at most two takes
    keep the minimum occupancy at 1.
- **Not imported:** WinUAE's rotation stall on a full FIFO, and vAmiga's
  head that rotates only while writing. Both are emulator devices. A
  surface moves with time, and node01AA gives the index *"once for each
  revolution of its motor"*.

### A1.4 — Hypotheses and conventions

| id | statement | grade | confirmed by |
|---|---|---|---|
| **H-F1** | gated read admission | emulator (WinUAE); vAmiga dissents | host bench (A1.5); Kickstart 1.3 reading a synthesised track through R0462 with no lost word |
| **H-F2** | read length at admission; DSKBLK when the FIFO drains | both emulators' read DSKBLK instant | the same |
| **H-F3** | clear at every arm and disarm | both emulators clear at arming | the same |
| **H-F4** | live per-slot sampling | vAmiga; WinUAE dissents | host bench peak = 2 |
| **H-F5** | write fetch capped; serializer starts after the first fetch; DSKBLK at the last take | WinUAE; vAmiga dissents on DSKBLK | host bench; Kickstart 1.3 writing a track read back through R0462 |
| **depth 3** | three words | both emulators; the primary floor is 2 | the same |
| **C-F1** | read overflow: not admitted, counted | convention, unreachable by A1.3's derivation | `dsk_overflows` = 0 in every A1.5 phase |
| **C-F2** | write underrun after the start: nothing returned, counted | convention, unreachable by A1.3's derivation | `dsk_underruns` = 0 in every A1.5 phase |

### A1.5 — Acceptance (Gate 3 defines; Gate 4 runs)

**Host tests.** The bench feeds words at **112 CCK per word**, with no drive
layer.

- **Read:**
  - arming at every hpos phase of a line;
  - with and without WORDSYNC;
  - resync mid-read;
  - DSKEN and DMAEN toggled mid-read;
  - re-arming without an intervening `$4000`.

  In every case: every admitted word reaches RAM in order, the peak
  occupancy is ≤ 2, `dsk_overflows` = 0, and DSKBLK fires at the slot that
  moves the last word.
- **Write:**
  - arming at every phase;
  - a DMACON suspend mid-write;
  - lengths 1, 2, 3 and a full track.

  In every case: the words are taken contiguously, with no underrun after
  the start, and DSKBLK fires at the last take.
- **Serializer unchanged:** DSKBYT, WORDEQUAL and DSKSYN behave identically
  with the FIFO full, empty, and the controller idle (M-6).
- **Blitter:** a write slot with a full FIFO is open (ADR-0036 D6).
- **R0416's `tests/machine/test_disk_dma.c`** is re-derived against A1.2.
  Each assertion that relied on `dsk_datpend` is dispositioned.
- **Gate 3 sweeps and dispositions:** `sizeof(am_machine_t)` asserted at its
  two sites, and every source reference to `dsk_datpend`.

**Integration.** Kickstart 1.3 reading and writing through R0462 (ADR-0061)
is the second confirmation. It is serialised after this release.

### A1.6 — Alternatives considered (§7.5)

- **Keep the one-word buffer and pace the drive.** Rejected: the interface
  has no handshake, and a surface moves with time.
- **Drive-side flow control.** Rejected on the same primary ground.
- **vAmiga's rules in full, or WinUAE's in full.** Rejected where A1.3 says
  why. Each is recorded as a dissent.
- **Depth 2, the primary floor.** Rejected: it is lossless only under live
  sampling at exact phases, and both emulators use 3.
- **Modelling WinUAE's DSKLEN = 1 special case or WinUAE master's
  last-word race.** Rejected. Decision 5's reasoning on documented bugs
  stands, and only hardware evidence reopens them.

### A1.7 — Register

| item | class | owner | trigger |
|---|---|---|---|
| H-F1, H-F2, H-F3, H-F5, depth 3 | hypotheses | R0464, then Platform Input | a lost or stale word in A1.5 or in R0462's Kickstart runs; hardware evidence of Paula's FIFO |
| H-F4, with WinUAE's once-per-line sampling as dissent | hypothesis | Platform Input | hardware evidence of DMAL request timing |
| Write DSKBLK instant, with vAmiga's at-fetch as dissent | hypothesis | Platform Input | a trackdisk write failure traced to it; hardware evidence |
| C-F1, `dsk_overflows` | convention | Platform Input | the counter > 0 on any run |
| C-F2, `dsk_underruns` | convention | Platform Input | the counter > 0 on any run |
| Words completing during a DMACON suspend are lost (M-11, restated) | disclosure | Platform Input | software relying on suspend-and-resume without loss |
| ADR-0036 D6: write slots open to the blitter when the FIFO is full | consequence | Platform Input | a blitter timing difference observed during disk writes |

### A1.8 — What Francesco is asked to ratify

1. **The change to a validated controller.**
   - *What:* a three-word FIFO replaces the one-word buffer, with the
     read and write rules of A1.2.
   - *Why:* without it, about half of a real drive's words are lost.
   - *Cost:* R0416's controller test is re-derived, `am_chipset_t` grows,
     and the depth and rules are hypotheses until Kickstart reads and writes
     through R0462.
2. **Gated admission over vAmiga's ungated FIFO.**
   - *Why:* it keeps the ratified M-6 serializer path the only ungated one.
   - *Cost:* none observable under CC-27.
3. **The write DSKBLK instant at the last take.**
   - *Why:* it is the later instant, and a program cannot cut the tail.
   - *Alternative:* vAmiga's at the last fetch.
4. **The blitter-visible consequence during disk writes** (A1.2 item 6).
