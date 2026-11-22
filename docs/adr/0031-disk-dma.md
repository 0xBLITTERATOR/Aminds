# ADR-0031 — Disk DMA: the controller on the three fixed slots

> **RATIFIED Amendment A2 (R0476, ratified by Francesco 2026-09-21) governs the WORDSYNC transfer
> rule wherever the text below disagrees with it — Decision 3's "RESYNCS on
> every later match" and Decision 6's WORDSYNC framing in particular.**
>
> **RATIFIED Amendment A1 (R0464, revision 6, ratified by Francesco
> 2026-09-16) — the controller FIFO and the controller's own write
> serializer clock — at the end of this file.** It amends decisions 1–4 and
> 8, and changes CC-26 and M-11. Where the ratified text below and A1
> disagree, **A1 governs**; the text below is kept as the R0416 record and
> is annotated at A1's own Gate 5.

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

   *[R0565, ADR-0031 Amendment A3, RATIFIED 2026-11-22: `dsk_synced` is also cleared by a DSKLEN write that STARTS the transfer (bit 15 now and before), a start over a running transfer included (CC-42).]*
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

**Status:** **RATIFIED by Francesco, 2026-09-16 ("Ratifico A1 rev 6"),
revision 6.** Gate 2 attempt 5 (blind, Opus) returned PASS WITH CONDITIONS
and its conditions are applied; the reviewer required no re-review.

- **Why it is its own release.** It changes a validated machine behaviour
  (R0416), so it is a separate release under §28.3 and Francesco's
  2026-09-10 ruling.
- **Review history:** `releases/R0464_Disk_Controller_FIFO/docs/adr_history.md`
  (six revisions, five blind Gate 2 attempts, every disposition, and the
  session's own errors).
- **Annotated at Gate 5** (2026-09-16), neither changing a rule:
  - **A1.5's disarm-then-arm count.** It states ≈ 7.6×10⁴ cases where its
    own enumeration gives **152,064**; the Gate 1 specification carries the
    corrected figure and Gate 3 ran the full enumeration.
  - **Contiguity.** Where the paragraphs below say words are stored
    contiguously, that holds for any transfer not re-armed mid-way: a write
    re-armed while active usually leaves a gap before its new start (item 6
    and the Register row say so), and ADR-0061 D5.2 decides what the drive
    does with it.
- **Research.** `releases/R0464_Disk_Controller_FIFO/docs/research_gate0.md`
  (with supersession notes); `releases/R0462_Drive_And_Medium/docs/research_gate0.md:448-510`
  (addendum 2, the primary floor).
- **Evidence.**
  - `releases/R0464_Disk_Controller_FIFO/docs/sources/fifo_rules_emulators.txt`
    (sections 1–6).
  - **The sweep of revision 4's rules:** `docs/analysis/fifo_rule_sweep_rev4.c`
    and `docs/analysis/fifo_rule_sweep_rev4_result.txt`; the re-arm sweep of
    revision 5's clock rule, `docs/analysis/fifo_rule_sweep_rev5.c` and its
    result file. The revision 2–3 sweep (`fifo_rule_sweep.c`) is kept as the
    record.

### A1.1 — Why

**The loss.** The controller as ratified cannot carry a real drive's words.

- `am_chipset_disk_input` overwrites the one-word buffer
  (`src/machine/am_chipset.c:3155-3161`, CC-26).
- Words move only at hpos `$07`/`$09`/`$0B` (`:5506-5510`).
- The write engine loads a RAM word at every slot (`:5524-5526`).

At one word per 112 CCK (ADR-0060 S6, G2b), that loses **48.9 % of read
words and 65.5 % of write words**. A primary 2 µs cell gives ≈ 113.5 CCK;
the sweep covers 100–120 CCK. Decision 8 recorded the rate as *"drive-side
and unmodeled"*; the drive layer (R0462) now models the read rate, and this
amendment models the write rate.

**What the primary sources give** (addendum 2):

- Paula holds **at least two words**, with **flow control on Paula's side**.
- **The write rate is Paula's.** ADKCON bit 8, FAST: *"Value of 1 selects two
  microseconds per bit cell (usually MFM)"*
  (`releases/R0462_Drive_And_Medium/docs/sources/ahrm_disk_nodes.txt:433-435`).
- The external drive interface (node0110, node01AA) has no handshake line.
  Applying that to the internal drive is an inference (Register).
- Fat Agnus lists pin 18 *"DMAL Request audio/disk DMA I"* (node023E). That
  Paula drives it is an inference (Register).
- The disk has *"3 cycles for disk DMA"* per line (node012B).

**What the emulators give** (hypothesis grade, ADR-0027 A1.6(2)): a depth of
three, and most of the rules below. **No emulator runs this exact
combination.** The combination is justified by the sweep, not by either
emulator (A1.4).

### A1.2 — The decisions (decisions 1–4 and 8 amended; CC-26 and M-11 changed)

**1. State (amends decision 1).**

- **Retired:** `dsk_datpend`.
- **Added:**
  - a three-word FIFO `dsk_fifo[3]` and its count `dsk_fifo_n`;
  - a write-serializer start flag `dsk_wstarted`;
  - the serializer's clock `dsk_wser_cck` (0–111) and its running flag;
  - the presented word `dsk_wout` and its flag `dsk_wout_valid`;
  - two saturating `uint16_t` counters, `dsk_overflows` (C-F1) and
    `dsk_underruns` (C-F2), reset only at chipset reset.
- **Layout.** The ratified disk block already carries a padding byte
  (`dsk_datpend` at offset 380, `ser_per` at 382). Gate 3 fixes the order of
  the whole new disk block and asserts it with `offsetof` and
  `_Static_assert` beside the `sizeof(am_machine_t)` assertion
  (`src/hal/rpi4/main.c:150`).
- **Widened:** `dsk_lencnt` becomes `uint32_t` so that LENGTH 0 keeps its
  ratified meaning (item 5).
- **Reset:** every field has its own line (`:396-406`'s rule).

**2. `dsk_dat` is unchanged from the ratified behaviour.**

- It is set:
  - by an arriving word (M-6);
  - by a write slot's fetch (`:5524-5525`, as ratified);
  - by a CPU write to DSKDAT `$026` (`:2058`).
- The serializer's take does **not** touch it.
- **Same sites, same rule, and on read the same values.** In the write
  direction the values follow the new fetch cadence: a fetch is skipped when
  the FIFO is full or the length is spent, where ratified code fetched at
  every slot (`:5524-5526`). So `dsk_dat` leads the presented word by up to
  three words, and DSKDATR (CC-27) and WORDEQUAL (M-8) follow that time
  series during writes (Register).

**3. Arming and clearing.**

- **What "arms" means.** A DSKLEN write with bit 15 set, when the previous
  write's bit 15 was also set, *"starts the DMA"* (comment `:2015-2016`;
  code `:2038-2042`). This includes a re-arm while a transfer is active.
- **At every arming:** `dsk_fifo_n = 0` and `dsk_wstarted = 0`, and the
  counter is latched as today. Queued words are discarded.
- **At every bit-15-clear write** (the disarm, `:2043-2046`): the same
  clearing.
- **Not cleared at either:** `dsk_synced` (as ratified), and a word **already
  presented** by the serializer (`dsk_wout`, `dsk_wout_valid`, the clock). It
  is on the wire, and it finishes its period (item 6).

  *[R0565, ADR-0031 Amendment A3 (CC-42): the arming write still clears nothing new; the STARTING write (the second bit-15-set write) now clears `dsk_synced`.]*
- **The emulators.** vAmiga clears at every arm and disarm
  (`DiskControllerRegs.cpp:52-91`), except that a zero-length arm raises
  DSKBLK and returns before `clearFifo()` (`:66-67`).
  - **WinUAE clears on a write re-arm while active.** Its early return at
    `disk.cpp:4700` requires `DSKDMA_READ`. Control therefore reaches
    `:4705-4706` (`DISK_start`, which clears). The length-0 and length-1
    exits (`:4730-4733`, `:4736-4741`) come after that clear; otherwise, with
    the state now READ, control passes `:4742` to `:4746-4747` (`DISK_start`
    again).
  - **WinUAE dissents only on a read re-arm while active.** It keeps the
    state and updates only the length (`:4699-4704`).
- **The cost (changed behaviour).** A re-arm or disarm mid-transfer
  discards the queued words, which never reach RAM or the disk. That is at
  most 3 on a write; on a read, at most 3 at 100–111 CCK per word and 2 at
  112–120 CCK (the peak occupancies, A1.3). Most mid-transfer re-arms discard
  at least one.

**4. Read (amends decision 3).**

- **The serializer path is unchanged and ungated** (M-6). An arriving word
  sets DSKBYT/DATA, `dsk_dat`, WORDEQUAL and DSKSYN, and follows WORDSYNC's
  sync and resync rules as ratified.
- **Admission.** The word **also** enters the FIFO when all of these hold:
  `dsk_active`, read direction, DMACON DMAEN and DSKEN set, the ratified
  WORDSYNC `accepted` test (`:3147-3152`), and `dsk_lencnt > 0`.
  - If the FIFO has room, the word is pushed and `dsk_lencnt--`.
  - If the FIFO is full, `dsk_overflows++` (**C-F1**).
- **A read slot.** Under the same gate, a slot at `$07`/`$09`/`$0B` moves the
  oldest queued word to chip RAM, then `dsk_pt += 2` (masked). An empty FIFO
  leaves the slot open.
- **Completion.** When a slot empties the FIFO and `dsk_lencnt == 0`, the
  controller raises DSKBLK and clears `dsk_active` and `dsk_synced`.
- **The read rate is the drive's.** Words arrive only through
  `am_chipset_disk_input`, called by the drive layer (R0462). What a
  deselected, stopped or empty drive delivers is ADR-0061's to decide; the
  controller admits whatever arrives by the rules above.
- **Suspend (M-11, CHANGED).** While DMAEN or DSKEN is clear:
  - arrivals are **not admitted**, so they are lost;
  - queued words **stay**, and move when the bits return.

  Ratified M-11 kept the **last** arrival across a suspend
  (`tests/machine/test_disk_dma.c:1341-1344`). After A1, up to three words
  queued **before** the suspend survive, and nothing from during it.
- **A stale word after arming (changed).** Ratified
  `am_chipset_disk_input` marks any accepted word pending even while the
  controller is disarmed (`:3164-3166`), so that word moved to RAM at the
  first slot after arming. Under A1 a word is admitted only while armed.

**5. LENGTH 0 keeps its ratified meaning.**

- **Ratified:** decrement-then-test, *"a LENGTH of 0 wraps and runs 65,536
  words"* (`:5568-5571`; `am_chipset.h:1975-1979`).
- **Under A1:** `dsk_lencnt` is latched as **65,536** when LENGTH is 0, and as
  LENGTH otherwise, in both directions. The `> 0` tests then give exactly
  the ratified count.
- **The dissent.** Both emulators finish at once:
  - vAmiga raises DSKBLK immediately (`DiskControllerRegs.cpp:66-67`);
  - WinUAE finishes a length-0 arm immediately when `dma_enable` holds (`disk.cpp:4730-4733`), and `dma_enable` is 1 whenever WORDSYNC is clear (`:4511`); only with WORDSYNC set does a length-0 write arm return without starting (`:4735-4737`), leaving the state READ from `:4705`.
- **The ratified choice is itself unsourced.** LENGTH is a 14-bit field, and
  vAmiga counts with `& 0x3FFF`. The 16-bit wrap is the ratified reading
  (F-17's AUDxLEN arithmetic), kept under §6.5 because no source decides
  it.

**6. Write (amends decision 4).**

- **A write slot.** Under the gate, with `dsk_lencnt > 0` and room in the
  FIFO, the slot fetches a RAM word into the FIFO:
  - `dsk_dat` takes the word (item 2);
  - `dsk_pt += 2`;
  - `dsk_lencnt--`.
- **The serializer starts** when, after a fetch, the FIFO holds **three
  words**, or holds **every remaining word** (`dsk_lencnt == 0`, count > 0).
  - *Why:* arming falls anywhere in the slot window. A serializer started
    earlier underruns; the revision 2 sweep's variant that started at the
    first `$0B` slot holding a word gave 1,784 underruns at 112 CCK.
- **The serializer's clock is the controller's** (new in revision 4). A
  **serializer boundary** falls every **112 CCK**, inside `am_chipset_tick`'s
  disk step. **No drive call drives it.**
  - **When it starts** (revisions 5–6). The clock is started **only by a
    serializer start that finds it stopped**, with a boundary at that
    instant. A start that finds it **already running** (a write re-armed
    while active, or disarmed and re-armed while a word is still presented)
    **keeps its phase**, so a presented word always has its full period.
    Arming alone does not start it.
  - **When it continues.** Once started, it continues while a write is
    active (`dsk_active` and the write direction) or a word is presented,
    and stops otherwise. A write re-armed as a read therefore stops it once
    the presented word finishes.
  - **Order within `am_chipset_tick`:** the slot step precedes the boundary
    step, so a start made by a slot's fetch has its boundary in the same
    CCK. The oracle uses this order.
  - Gate 3 places the clock and the completion step outside `dsk_tick`'s
    gate and slot early returns (`am_chipset.c:5503-5513`), without adding
    a `dma_slot_taken` writer (item 8).
- **At each serializer boundary**, in this order:
  1. The presented word, if any, has finished: `dsk_wout_valid = 0`.
  2. **Completion.** If `dsk_active`, the write direction and `dsk_wstarted`
     hold, the FIFO is empty and `dsk_lencnt == 0`: the controller raises
     DSKBLK and clears `dsk_active` **and `dsk_synced`**, as ratified
     completion does in both directions (`:5598-5600`). The last word has
     finished shifting out.
  3. **Otherwise, the take.** Only when **all** of `dsk_active`, the write
     direction, the DMACON gate and `dsk_wstarted` hold:
     - if a word is queued, the oldest is taken: `dsk_wout` = it,
       `dsk_wout_valid = 1`;
     - if the FIFO is empty and `dsk_lencnt > 0`, nothing is presented and
       `dsk_underruns` increments (**C-F2**).

     When any of the four conditions fails, the boundary presents nothing
     and counts nothing.
- **Why completion is not gated by DMACON.** At that boundary no word is
  queued or left to fetch; the last presented word has already had its
  full period (Register).
- **`am_chipset_disk_output`** (amends decision 2's output side) becomes a
  **query**. Its ratified shape is kept except for `const`:
  `am_status_t am_chipset_disk_output(const am_chipset_t *chipset, uint16_t
  *out_word, int *out_present)` (ratified: `am_chipset.h:3420-3421`, with a
  non-const chipset). `*out_present` is 1 and `*out_word` the presented word while `dsk_wout_valid`; otherwise `*out_present` is 0 and `*out_word` is untouched, as ratified. The NULL and `initialized` checks stay. It changes nothing.
  - **Consequence for ADR-0023 D3:** DSKBLK is raised inside
    `am_chipset_tick`, like every other ratified DSKBLK, so no new IPL
    derivation point is added and no drive call mutates `intreq` or
    `dsk_active` (§16.3 unchanged). The ratified header contract's
    *"nothing is consumed"* stays true.
  - **Changed:** ratified `am_chipset_disk_output` presented a pending write
    word even after a disarm, with no `dsk_active` test (`:3214-3218`). Under
    A1 a disarm stops further takes; only the word already presented
    finishes its period.
- **`am_chipset_disk_write_state`** (new query, for the drive layer):
  `am_status_t am_chipset_disk_write_state(const am_chipset_t *chipset, int
  *out_writing, int *out_pending)`.
  - `writing` = (`dsk_active` and the write direction) or `dsk_wout_valid`;
  - `pending` = `writing`. Under these rules no write word can be queued
    while `writing` is 0: every arming and disarm clears the FIFO,
    completion needs it empty, and only a DSKLEN write changes the
    direction. The output is kept so the drive layer's writes-quiet
    predicate names what it relies on. Read words in the FIFO are never
    pending, so a read held by DMACON does not keep writes-quiet false.
  - **A write re-armed while active is not continuous on the disk.**
    `writing` stays 1, but the re-arm clears the FIFO and `dsk_wstarted`, so
    after the presented word finishes, one or more boundaries usually
    present nothing until the new start (Gate 2 attempt 5 measured this in
    about 94 % of re-arm phases). What the drive does with those boundaries
    is ADR-0061's; the positions they pass over keep their old content
    (Register).
- **Why a presented word lasts exactly one period.** The drive's word
  boundary also has a 112-CCK period (G2b), so exactly one drive boundary
  falls inside each presentation, whatever the phase and same-CCK order:
  every taken word is stored once, at contiguous positions, and before
  DSKBLK (the sweep, A1.3). Keeping the phase at a start is what preserves
  this across re-arms: re-phasing would cut a presented word short, and a
  drive boundary falling after the cut would never store it (Gate 2 attempt
  4 measured 40,770 lost words over 2.55 million write re-arms). The two
  periods must stay equal (Register): a drive at 110–111 CCK duplicates
  words, and one at 113–114 CCK drops them.
- **WORDSYNC does not gate writes**, as ratified.

**7. The rates (retires decision 8).** The three slots per line stay the
allocation. The **read** rate is the drive's cadence; the **write** rate is
the controller's serializer clock: ADKCON FAST's 2 µs cell
(`releases/R0462_Drive_And_Medium/docs/sources/ahrm_disk_nodes.txt:433-435`), quantised to 7 CCK per cell, 112 CCK per
word (G2b, ADR-0060 S6). ADKCON FAST = 0 (4 µs, GCR) is **not modelled**:
the serializer runs at 112 CCK per word whatever FAST holds (**C-F3**). The
FIFO decouples the slots from both rates.

**8. The blitter.**

- **ADR-0036 D6's rule is unchanged.** `dma_slot_taken` is set *"at the point
  where each actually performs its transfer"* (`0036:570-572`).
- **It gains one observable.** A write slot with a full FIFO, or with nothing
  left to fetch, is now open.
- **One set site.** `dsk_tick` sets `dma_slot_taken` at a **single** site,
  after either a read move or a write fetch. That keeps
  `tests/check_blitter_structure.sh` check (3)'s *exactly four* writers
  (`:139-155`), so ADR-0036 D11.7 is not amended.

**9. Bench posture.** With a NULL storage view, `dsk_tick` returns before any
transfer (`:5506-5513`) while admission stays live. The FIFO therefore fills
on a read, and `dsk_overflows` climbs; on a write nothing is fetched, so the serializer never starts and `writing` stays 1 for as long as the write is armed, which keeps ADR-0061's writes-quiet false in that posture. This is stated, not fixed: the bench posture exists
so tests can inspect the model without any memory transfer.

### A1.3 — Why these rules

**Gated admission (WinUAE) rather than vAmiga's ungated FIFO with
drop-oldest.**
- It keeps M-6's serializer path the only ungated one.
- It makes overflow impossible while idle.
- An ungated FIFO's contents are never CPU-visible. Neither emulator returns
  them on a CPU read of `$008`:
  - WinUAE has no `case 0x008` in its read switch (`custom.cpp:14567-14571`);
  - vAmiga routes the read (`Memory.cpp:2417-2418`) to `peekDSKDATR()`,
    which returns 0, *"DSKDAT is a strobe register that cannot be accessed
    by the CPU"* (`DiskControllerRegs.cpp:20-24`). That is also a vAmiga
    dissent against CC-27, which returns `dsk_dat` (Register).

**Live sampling per slot (vAmiga) rather than WinUAE's once-per-line
request.**
- It is decision 3's existing per-slot structure.
- It is lossless on read at every arming phase and word phase, in both
  same-CCK orders, on PAL and both NTSC line parities, at 100–120 CCK per
  word (`fifo_rule_sweep_rev4_result.txt`, section 1).
- Peak occupancy is **2** at 112–120 CCK and **3** at 100–111 CCK.
- WinUAE's snapshot is recorded as the dissent. Its requests
  (`custom.cpp:12526-12531`) are granted from `DMAL_FIRST_HPOS` 11
  (`:73`, `:12540-12542`), so a line's three disk requests are all granted
  within 4 CCK. That allocation loop runs only under
  `cpu_memory_cycle_exact` (`:12539`).

**The controller clocks its own write serializer** (revision 4).
- **Primary:** flow control is Paula's, the drive has no handshake line, and
  ADKCON FAST sets the bit cell (A1.1). *"Data is written only to selected
  drives"* (`releases/R0462_Drive_And_Medium/docs/sources/ahrm_disk_nodes.txt:552-554`)
  says where data lands, not that
  Paula waits for a drive. The ratified R0416 controller completes a write
  with no drive (`am_chipset.c:5568-5600`).
- **vAmiga:** its byte event is scheduled with or without a selected drive
  (`DiskControllerEvents.cpp:18-26`, `:46-47`), and `writeByte` writes to a
  drive only `if (drive)` (`DiskController.cpp:343-346`).
- **WinUAE agrees.** When no drive is accessing, it runs the write
  serializer in both branches: with some drive selected
  (`disk.cpp:4657-4663`) and with none selected (`:4665-4671`, *"no floppy
  selected and no DMA"*, `(selected | disabled) == 15`). `selected` is
  active-low with initial value 15 (`:107`), and `disk_doupdate_write`
  (`:3936`) stores only to selected drives with the motor on (`:3941-3949`)
  while still taking words and finishing (`:3962-4005`). *(Revision 4 cited
  only `:4656-4662` and recorded a WinUAE stall with every drive deselected;
  that was false, corrected after Gate 2 attempt 4, B-1.)*
- **Revision 3 made the drive's word boundary the take.** A write armed with
  DF0 deselected, stopped, empty or ejected then never completed (ADR-0061
  Gate 2 attempt 2, B-1). Rejected (A1.6).

**Serializer start at a full FIFO (or all remaining words).**
- This is the rule that makes the hybrid lossless on write.
- Its nearest emulator analogue is looser than a rule match. WinUAE starts
  its serializer at the **first** push (`fifo_filled`, `disk.cpp:3962`,
  `:5015`), and never meets an empty FIFO only because its line's requests
  are all granted within 4 CCK.
- It is graded as **this model's convention**, verified by the sweep, not as
  an emulator rule.

**What the revision 4 sweep checked** (`fifo_rule_sweep_rev4.c`; its model
is event-by-event, one CCK at a time):
- **Line models:** PAL (227-CCK lines) and NTSC (alternating 228/227, both
  parities).
- **Steady state:** every arming CCK over a line pair, every drive phase,
  100–120 CCK per word, length 12; reads in both same-CCK orders; writes in
  four orders of slot, serializer boundary and drive boundary.
- **Lengths 1–7** at every arming CCK and phase, at 100, 112 and 120 CCK.
- **What the write runs at P ≠ 112 show.** The sweep runs the serializer at
  the same period P as the drive (`fifo_rule_sweep_rev4.c:100`, `:133`), so
  its write results at P ≠ 112 model an equal-period serializer. They are
  **not** evidence for A1's fixed 112-CCK serializer (C-F3); the write
  evidence is the P = 112 runs. The read results at every P stand.
- **Write properties checked in every case:** zero underruns; every word
  taken in order; every word stored by the drive exactly once, at contiguous
  positions; exactly one DSKBLK; every taken word stored **before** DSKBLK.
- **Suspends** on PAL at 112 CCK: nine DMACON window durations from 1 to
  700 CCK, starting at each CCK across 460, arming at CCK 0, length 20,
  phase step 3.
- **Re-arms** (revision 5 sweep, PAL, 112 CCK): a write re-armed while
  active, and a disarm followed by a write arming up to 300 CCK later, each
  at sampled arming CCKs, offsets and drive phases, four orders, new
  lengths 1, 3 and 12; both clock readings, re-phase (A) and keep-phase (B).
  **Keep-phase (revision 5's rule): 3,502,992 re-arm and 6,208,896
  disarm-then-arm cases, zero lost, duplicated or reordered words, zero
  underruns, every DSKBLK after its last store.** Re-phase loses 32,822 and
  14,518 presented words respectively (`fifo_rule_sweep_rev5_result.txt`).
- **No drive at all:** DSKBLK fires for lengths 1–12 at every arming CCK.
- **Why lengths up to 12 stand for longer transfers.** The claim is not
  that the state is memoryless: after a slot window a write holds 3 words,
  but a read holds 0 or 1 combined with the arrival phase. The claim rests
  on the runs themselves, and on Gate 2 attempt 2's independent
  event-driven model, which ran revision 3's identical read and fetch rules
  over lengths 13,000 and 65,536 and 1.5 million irregular-cadence runs
  (`gate2_review_attempt2.md`). Revision 4 changes only the take's clock,
  which the steady-state runs cover at every phase.

**Write DSKBLK once the last word has finished shifting.**
- The last word is presented for its full period before DSKBLK, so the drive
  has stored it before software can react (the sweep's *stored before
  DSKBLK* check).
- vAmiga's own comment wants exactly that. It rejected its deferred-flush
  approach *"because the disk IRQ would be triggered before the last byte
  has been written"*, and flushed at the fetch instead
  (`DiskController.cpp:463-466`).
- **WinUAE dissents by one period:** its take (`disk.cpp:3974-3978`), drive
  store (`:3979-3991`) and `disk_dmafinished()` (`:3997-4005`) are one
  instant. **vAmiga
  dissents** with DSKBLK at the last fetch.
- node0031's *"when the DMA data is finished"* does not decide between them.

**The take is gated on DMACON (WinUAE `disk.cpp:3962`).** An ungated take
would drain the FIFO during a suspend.

**LENGTH 0 keeps the ratified 65,536-word wrap**, rather than the emulators'
immediate finish. This is §6.5: the ratified behaviour is not changed without
a source that decides it, and neither emulator cites one.

**Not imported:** WinUAE's rotation stall on a full FIFO, and vAmiga's head
that rotates only when writing. Both are emulator devices.

### A1.4 — Hypotheses and conventions

**Hypotheses.**

| id | statement | grade | confirmed by |
|---|---|---|---|
| **H-F1** | gated read admission | WinUAE; vAmiga dissents | A1.5; Kickstart 1.3 reading through R0462 with no lost word |
| **H-F2** | read length counted at admission; DSKBLK when the FIFO drains | both emulators' read DSKBLK instant | the same |
| **H-F3** | clear at every arming (including a re-arm while active) and at every disarm; a presented word finishes | vAmiga, and WinUAE for writes; **WinUAE dissents on a read re-arm while active** | hardware evidence |
| **H-F4** | live per-slot sampling | vAmiga; WinUAE dissents | A1.5 period sweep |
| **H-F5** | the write fetch is capped by the remaining length; the serializer starts at a full FIFO or all remaining words; the controller clocks it every 112 CCK; the take is gated on DMACON | WinUAE for the cap and the gate; vAmiga, WinUAE and the primary floor for the controller's clock; the start rule and the keep-phase rule are **this model's conventions** (A1.3) | A1.5; Kickstart 1.3 writing a track read back through R0462 |
| **H-F6** | write DSKBLK at the serializer boundary after the last take | this model's convention, following vAmiga's stated concern; WinUAE one period earlier; vAmiga at the last fetch | A1.5; a trackdisk write through R0462 |
| **depth 3** | three words | both emulators; primary floor 2 | the same |

**Conventions.**

| id | statement | grade | confirmed by |
|---|---|---|---|
| **C-F1** | read overflow: not admitted, counted | disclosure, **reachable only after a DMACON suspend that covers at least one disk slot while the transfer is active, at drive cadences of 76 CCK per word or slower** (Gate 2 attempt 3 checked 76–99 CCK). Without a suspend it fires only at 75 CCK or faster (Gate 2 attempt 2's model) | A1.5, with the rule model as oracle |
| **C-F2** | write underrun after the start: nothing presented, counted | disclosure, reachable under the same condition as C-F1 | A1.5, with the rule model as oracle |
| **C-F3** | ADKCON FAST = 0 not modelled: the serializer runs at 112 CCK per word | convention | software writing with FAST = 0 |
| **LENGTH 0** | 65,536 words, as ratified | ratified; both emulators dissent | hardware evidence |
| **M-11 (changed)** | during a suspend, arrivals are lost and queued words stay | this model's convention | software relying on suspend-resume without loss |

### A1.5 — Acceptance (Gate 3 defines; Gate 4 runs)

**The oracle.** Gate 3 moves an extended rule model into
`releases/R0464_Disk_Controller_FIFO/tests/host/` as test code, reporting
per case. The analysis sweep stays the record. The unit under test must
match the oracle case by case.

**The matrix, pre-declared against its budget** (Gate 2 attempts 3 and 4,
C-2). The unit runs at about 34.5 ns per CCK on the development host
(attempt 4's measurement of `am_bus_elapse`); a case costs its lead-in to
the arming CCK plus the transfer, about 1,000 CCK on average.
- **In `verify`**, within **60 s** on the development host, measured and
  recorded at Gate 3:
  - **PAL at 112 CCK per word:** every arming CCK over one line pair (454)
    and every word phase (112), for lengths 1–3 and 12, both same-CCK
    orders, both directions: about 8.1×10⁵ cases, ≈ 8×10⁸ CCK, ≈ 28 s;
    - **PAL at 100 and 120 CCK, and NTSC (both parities) at 100, 112 and 120
    CCK:** every seventh arming CCK and every seventh phase, same lengths
    and orders. **Writes run only at 112 CCK** (the serializer is fixed,
    C-F3; a bench drive at another period duplicates or drops words by
    design), so these configurations run reads at every listed period and
    writes on NTSC at 112: about 1.0×10⁵ cases, ≈ 4 s;
  - **lengths 4–7:** PAL at 112 CCK, every seventh arming CCK and phase:
    about 1.7×10⁴ cases, ≈ 0.6 s;
  - **re-arms**, counted against the revision 5 sweep's own sampled grid,
    taking every seventh of its values: the write re-armed while active,
    33 arming CCKs × 24 offsets × 16 drive phases × 3 new lengths × 2 orders
    ≈ 7.6×10⁴ cases × ≈ 1,900 CCK ≈ 5 s; the disarm then arm, 33 × 6 offsets
    × 8 gaps × 16 × 3 × 2 ≈ 7.6×10⁴ cases × ≈ 2,000 CCK ≈ 5 s;
  - **total ≈ 43 s** of the 60 s budget;
  - one machine per configuration, reused across cases by disarm and
    re-arm, with a full reset check at the start of each configuration.
- **If Gate 3's measurement is over budget**, cases move out of `verify`
  in this order, each move recorded: NTSC first, then PAL at 100 and 120
  CCK, then lengths 4–7. PAL at 112 CCK for lengths 1–3 and 12, and the
  re-arm scenarios, never leave `verify`.
- **In a dedicated target outside `verify`** (`test_disk_fifo_full`, run at
  Gate 4): every period from 100 to 120 CCK, both line models, every arming
  CCK and phase.
- **LENGTH 0 and a full track** each run once, at 112 CCK on PAL, in both
  directions.

- **Read:**
  - with and without WORDSYNC;
  - resync mid-read;
  - re-arming without `$4000`;
  - LENGTH 0 counting 65,536 words.

  Every admitted word reaches RAM in order, peak occupancy is ≤ 3,
  `dsk_overflows` = 0, and DSKBLK fires at the slot that moves the last word.
- **Write:**
  - the lengths above, and a full track;
  - **a write with no drive call at all**: DSKBLK fires, at the serializer
    boundary after the last take;
  - a bench drive sampling `am_chipset_disk_output` every 112 CCK at every
    phase: every word stored once, contiguous, before DSKBLK;
  - `am_chipset_disk_write_state`'s `writing` and `pending` at every stage
    (armed before the start, running, last word presented, after DSKBLK).

  `dsk_underruns` = 0 in every unsuspended case.
- **Suspend (read and write):** DMACON windows across the slot grid. For
  each window the oracle predicts whether each counter is > 0.
- **Arming during a suspend.**
- **Serializer unchanged:** DSKBYT, WORDEQUAL and DSKSYN behave identically
  with the FIFO full, empty and idle (M-6). `dsk_dat` follows item 2's rule.
- **Blitter:** a write slot with a full FIFO is open, and check (3) still
  counts four writers.
- **Re-arm and disarm:** a write re-arm while active, a direction change,
  and a disarm, each discarding queued words while a presented word finishes
  its period; a start that finds the clock running keeps its phase (no
  presented word lost); a write re-armed as a read stops the clock after the
  presented word; `writing` stays 1 across a write re-arm.
- **Completion side effects:** `dsk_synced` is clear after a write's
  completion; the IPL is derived inside the tick as for every DSKBLK.
- **The changed behaviours:** a word accepted while disarmed is not moved
  after arming (item 4); no take after a disarm (item 6).
- **State:** every new field resets; a two-machine `memcmp`; counter
  saturation.

**R0416's `tests/machine/test_disk_dma.c`** is re-derived **by behaviour**:
- group 3 (`:820`), read timing;
- group 6 (`:1070`), write DMA, whose harness drains the output at every
  fetch (`:381-393`) and must follow the serializer's clock;
- group 9 (`:1274`), whose resume assertion (`:1341-1344`) changes with M-11.

Every changed assertion is listed with its reason.

**Gate 3** also asserts `sizeof(am_machine_t)` at its sites, dispositions
every source reference to `dsk_datpend`, and rewrites the header contract of
`am_chipset_disk_output`.

**Integration.** Kickstart 1.3 reading and writing through R0462 (ADR-0061)
is the second confirmation. It is serialised after this release.

### A1.6 — Alternatives considered (§7.5)

- **Keep the one-word buffer and pace the drive.** Rejected: the interface
  has no handshake, and a surface moves with time.
- **Drive-side flow control.** Rejected on the same ground.
- **The drive's word boundary takes the word** (revision 3). Rejected: a
  write armed without a selected, spinning, loaded drive never completes,
  against the primary floor, the ratified controller and vAmiga.
- **Re-phasing the clock at every start.** Rejected: a start that finds a
  word presented cuts it short, and the drive can miss it (Gate 2 attempt
  4's model; the revision 5 sweep's reading A).
- **vAmiga's rules in full.** Rejected:
  - an ungated FIFO with drop-oldest;
  - DSKBLK at the fetch, which its own comment distrusts;
  - a head that rotates only when writing.
- **WinUAE's rules in full**, including the once-per-line snapshot and the
  rotation stall. Rejected: the stall is an emulator device, and the snapshot
  would replace decision 3's per-slot structure with no sourced gain.
- **Serializer start at the first fetch, or at the first `$0B`.** Rejected:
  the sweep shows underruns.
- **DSKBLK at the last take (WinUAE).** Rejected: DSKBLK would precede the
  drive's store of the last word by up to 112 CCK, so a program acting at
  once could lose it.
- **LENGTH 0 finishing at once, as both emulators do.** Rejected under §6.5;
  recorded as a dissent.
- **Depth 2, the primary floor.** Rejected on margin: at 111 CCK per word the
  read peak is 3.
- **Modelling ADKCON FAST = 0 as 224 CCK per word.** Not taken: the drive's
  period is fixed at 112 (G2b), so every word would be stored twice; GCR
  writing is outside the reference machine's use (C-F3).
- **WinUAE's DSKLEN = 1 special case, and WinUAE master's "last word may not
  come in" race.** Rejected. Decision 5's reasoning stands.

### A1.7 — Register

| item | class | owner | trigger |
|---|---|---|---|
| H-F1, H-F2, H-F5, H-F6, depth 3 | hypotheses | R0464, then Platform Input | a lost or stale word in A1.5 or in R0462's Kickstart runs; hardware evidence |
| H-F3: clear on every re-arm while active (WinUAE dissents on a read re-arm only) | hypothesis | Platform Input | software that re-arms a read mid-transfer and expects its queued words; hardware evidence |
| H-F4: live per-slot sampling (WinUAE's once-per-line dissents) | hypothesis | Platform Input | hardware evidence of DMAL request timing |
| The serializer start rule | convention (this model's) | Platform Input | a write failure traced to the start instant; hardware evidence |
| The controller clocks the write serializer whatever the drive does (vAmiga, WinUAE and the primary floor agree) | hypothesis | Platform Input | hardware evidence of a write stalling without a selected drive |
| The clock keeps its phase when a start finds it running, and runs only while a write is active or a word is presented | convention (this model's) | Platform Input | a write failure traced to a re-arm; hardware evidence |
| `pending` equals `writing` under these rules; read words are never pending | decision | R0464 / R0462 | a guest write lost while a read was queued |
| A write re-armed while active usually leaves boundaries that present nothing before the new start; the disk positions they pass keep their old content | disclosure | R0462 | a guest re-arm mid-track losing a sector |
| Write DSKBLK one period after the last take (WinUAE at the take; vAmiga at the fetch) | convention with dissents | Platform Input | a trackdisk write failure traced to the DSKBLK instant; hardware evidence |
| Completion not gated by DMACON | convention | Platform Input | software suspending disk DMA during a write's last word and expecting DSKBLK to wait |
| The serializer period equals the drive's word period (both 112 CCK) | invariant | R0464 / R0462 | any change to either figure |
| C-F1 `dsk_overflows`, C-F2 `dsk_underruns` | disclosures | Platform Input | a counter > 0 on any run without a DMACON suspend covering a disk slot, at 76 CCK per word or slower |
| C-F3: ADKCON FAST = 0 not modelled | convention | Platform Input | software writing with FAST = 0 |
| No handshake on the internal drive, and Paula as DMAL's driver | inferences | Platform Input | evidence of an internal-drive handshake, or of DMAL driven by another chip |
| M-11 changed | convention | Platform Input | software relying on suspend-resume without loss |
| LENGTH 0 = 65,536 (both emulators dissent) | ratified behaviour kept | Platform Input | hardware evidence |
| Same-CCK ordering of the drive call against the tick | covered by A1.5 (both orders) | R0464 Gate 3 | a test that depends on one order |
| The 112-CCK margin: read peak 2 at ≥ 112, 3 at 100–111 | measured margin | Platform Input | a drive cadence below 100 CCK per word |
| ADR-0036 D6 observable: write slots open when full or finished | consequence | Platform Input | a blitter timing difference during disk writes |
| Bench posture with NULL storage: read counters climb; an armed write keeps `writing` = 1 | disclosure | R0464 Gate 3 | a bench test reading the counters or writes-quiet |
| The rule set's grade: every rule has emulator or primary grade, but no emulator runs the combination (the start rule and the DSKBLK instant are this model's) | grade disclosure | Platform Input | a disk failure traced to the combination; hardware evidence |
| A word accepted while disarmed is no longer moved after arming | changed behaviour | Platform Input | software relying on a pre-arming word reaching RAM |
| No take after a disarm (the presented word finishes) | changed behaviour | Platform Input | a drive layer or test expecting further words after `$4000` |
| A re-arm or disarm discards up to 3 queued words | changed behaviour | Platform Input | software re-arming mid-transfer and losing data |
| `dsk_dat` in the write direction follows the fetch cadence (leads the presented word by up to 3) | changed observable | Platform Input | software reading DSKDATR or WORDEQUAL during a write |
| vAmiga's CPU read of `$008` returns 0 (dissent against CC-27) | recorded dissent, no change | Platform Input | hardware evidence |
| Disk block layout asserted with `offsetof`/`_Static_assert` | owed | R0464 Gate 3 | Gate 3 |
| The A1.5 `verify` budget (60 s) and the dedicated full-matrix target | owed | R0464 Gate 3 | a measured run over budget |

### A1.8 — What Francesco is asked to ratify

1. **A three-word FIFO replaces the one-word buffer** (A1.2 items 1–4, 6).
   - *Why:* without it about half of a real drive's words are lost.
   - *Alternatives:* keep the buffer and pace the drive (the interface has no
     handshake); drive-side flow control (the same objection); depth 2 (no
     margin below 112 CCK).
   - *Cost:* R0416's test groups 3, 6 and 9 are re-derived; `am_chipset_t`
     grows; the depth and rules stay hypotheses until Kickstart reads and
     writes through R0462.
2. **The controller clocks its own write serializer; the drive only stores
   what is presented.**
   - *Why:* flow control and the bit cell are Paula's, so a write must
     complete whether or not DF0 is selected, spinning or loaded.
   - *Alternatives:* the drive's word boundary as the take (revision 3: a
     write can hang); re-phasing the clock at every start (a presented word
     can be lost at a re-arm).
   - *Cost:* four new fields (`dsk_wser_cck`, its running flag, `dsk_wout`,
     `dsk_wout_valid`); the drive's word period and the serializer's must
     stay equal.
3. **The serializer start rule and the DMACON-gated take.**
   - *Why:* they make the write path lossless in every phase and order.
   - *Alternatives:* WinUAE's once-per-line fetch requests (replaces decision
     3's per-slot structure); starting at the first fetch or the first `$0B`
     (both underrun).
   - *Cost:* the start rule is this model's own convention, run by neither
     emulator.
4. **Write DSKBLK one serializer period after the last take.**
   - *Why:* the last word is on the disk before software learns the write is
     done.
   - *Alternatives:* at the take (WinUAE); at the last fetch (vAmiga).
   - *Cost:* DSKBLK comes 112 CCK (about 32 µs) later than in WinUAE.
5. **C-F1 and C-F2 as disclosures**, reachable only after a DMACON suspend
   covering a disk slot while active, at 76 CCK per word or slower.
   - *Why:* keeping every word across such a suspend would need storage no
     source describes.
   - *Alternatives:* a deeper FIFO (unsourced); stalling the drive (the
     surface moves with time).
   - *Cost:* a program that suspends disk DMA mid-transfer can lose words.
     Only overflows and underruns are counted; arrivals lost during the
     suspend itself (item 4) and write boundaries that present nothing while
     the gate is shut are not.
6. **M-11's change and the stale-word change.**
   - *Why:* admission is gated on arming and DMACON, which is what keeps M-6
     the only ungated path.
   - *Alternatives:* keep the last arrival across a suspend, or a word
     accepted while disarmed, through a second ungated register (a hidden
     data path).
   - *Cost:* the last arrival during a suspend is no longer kept, and a
     pre-arming word no longer reaches RAM.
7. **LENGTH 0 kept at 65,536 words**, against both emulators' immediate
   finish.
   - *Why:* §6.5; no source decides it, and it is the ratified behaviour.
   - *Alternative:* finish at once, as both emulators do.
   - *Cost:* software expecting an immediate finish gets 65,536 words
     (131,072 bytes) of DMA from DSKPT.
8. **Clear on every re-arm while active**, against WinUAE's length-only
   update on a read re-arm.
   - *Why:* it matches the ratified arming, which re-latches the counter, and
     both emulators' write re-arm.
   - *Alternative:* WinUAE's read behaviour (keep the queue, update the
     length).
   - *Cost:* up to 3 queued words discarded per mid-transfer re-arm or
     disarm.
9. **The observable changes during writes.** Disk write slots are open to
   the blitter when the FIFO is full or finished (ADR-0036 D6), and
   DSKDATR/WORDEQUAL follow the fetch cadence.
   - *Why:* both follow from flow control.
   - *Alternatives:*
     - (a) set `dsk_dat` at the serializer's take instead of the fetch. It
       keeps flow control, but changes ratified CC-27/M-8 sites that nothing
       requires changing (§6.5), and the take is not a register event.
     - (b) mark a disk write slot taken whenever a write is armed with the
       gate open, even without a fetch. It keeps flow control and the
       blitter's old view, but amends ADR-0036 D6's *"actually performs its
       transfer"* rule with a phantom transfer.
   - *Cost:* blitter timing during disk writes differs from the one-word
     model.
10. **C-F3: ADKCON FAST = 0 is not modelled.**
    - *Why:* the drive's period is fixed at 112 CCK, and the reference
      machine writes MFM.
    - *Alternative:* a 224-CCK serializer for FAST = 0 (words stored twice).
    - *Cost:* GCR-rate writes behave as MFM-rate writes.

---

## Amendment A2 (R0476) — the WORDSYNC gate opens ONCE; a later sync mark is data

> **RATIFIED by Francesco, 2026-09-21**, after a blind independent Gate 2
> review. It corrects a ratified interpretation, which is §6.3 and was never a
> session's to apply unilaterally.
>
> *The drafting history — what the first attempt got wrong and how the review
> found it — lives in
> `releases/R0476_Disk_Sync_Transfer_Rule/docs/adr_history.md`, not here. The
> ratified text states the decision, not the road to it.*

### A2.1 — Why

R0416 read node0195's three clauses and transcribed them into **one** rule:

> with WORDSYNC set, a word equal to DSKSYNC is a SYNC MARKER and is **never
> transferred**, and a word that is not a marker is transferred only once a
> marker has been seen.

**The node does not say that.** Read in full, for the first time in this
project, against the AHRM itself (ADCD 2.1 rendering, admitted by Francesco as
Authorized Technical Ground Truth on 2026-09-21):

> The DSKSYNC register is used to synchronize the input stream. This is highly
> useful when reading disks. If the WORDSYNC bit is enabled in ADKCON, **no data
> is transferred until** a word is found in the input stream that matches the
> word in the DSKSYNC register. On read, **DMA will start with the following
> word** from the disk. During disk read DMA, the controller **will resync**
> every time the word match is found. Typically the DSKSYNC will be set to the
> magic MFM sync mark value, $4489.

Clauses one and two both describe **the start** of the transfer. Clause three,
the only one about later matches, says **resync** — word-framing alignment. The
node nowhere says a matching word is not transferred. R0416's rule extends
clause two's start-behaviour to every subsequent match, and the transcription's
own words, in `include/aminds/am_chipset.h`, admit the collapse: *"transcribed into ONE rule… That single rule
reproduces all three of the source's clauses."*

**Three sources refute the extension, in the order they should be weighed.**

**(1) RKM Devices, Appendix C — trackdisk's OWN method, naming the sync byte:**

> The Amiga does a **full track read** … **The data buffer is examined** to
> determine where the first sector of data begins … It can then **search past
> the gap for the next sync byte** and, having found it, can block move the rest
> of the disk data.

Software searches **the DMA buffer** for the **sync byte**. Under the old rule
there is none in it to find, at any offset. This needs no interpretation.

**(2) AHRM node018C, the controller's headline claim:** *"It can DMA an **entire
track of raw MFM data** into memory in a single disk revolution."* Stripped marks
are not *raw* MFM; and with 22 marks per revolution withheld while the length
counter never counts them, a fixed-LENGTH whole-track read cannot complete inside
one revolution. The old rule contradicts this twice.

**(3) node0192, DSKLEN — strong corroboration, by inference:**

> The **recommended method** of reading from the disk is to **read an entire
> track into a buffer and then search for the sector(s) that you want**. Using
> the DSKSYNC register (described below) will guarantee **word alignment** of
> the data. With this process you need to read from the disk only once for the
> entire track.

A search of that buffer finds sector headers **by** their $4489 marks — **RKM
Devices Appendix C** (`Devices_Manual_guide/node015B`; **not** AHRM node015B,
which is collision detection — a different manual with its own node numbering)
puts two of them at words 2-3 of every sector. A
controller that withheld every match would leave clause three doing work the
manual assigns to word alignment.

**Strictly, (3) supports A2 by inference rather than closing it**: "search for
the sector(s) you want" could mean searching for the header info longword, which
the old rule still permits. (1) and (2) are what close it.

**And it was observed before it was read.** Capricorn One (Cydonia) reads a whole
raw track under WORDSYNC, then scans its buffer for $4489, skipping a run of them
to reach the header — node0192's method exactly. Under the old rule it scanned
for ever. That is the R-DEMO1 hang, and it is the class of hang that would afflict
**every custom trackloader**, which is essentially every demo and game of the era.
**Our Kickstart was immune for a MEASURED reason.** Not because trackdisk reads
a sector at a time — RKM Devices Appendix C above says the opposite of real
trackdisk — but because R0462's Gate 4 host run records *"ADKCON reads `$1100` all run —
**WORDSYNC (bit 10) is never set**"*, so Kickstart 1.3 on this path never enters
the amended branch at all. That is why the defect survived a booting machine.

### A2.2 — The decision (Decision 6's WORDSYNC rule, amended)

1. **The gate is `dsk_synced`, and while it is 0 no word is transferred** —
   node0195 clause one.
   **ITS LIFETIME IS NOT "per arming".** `dsk_synced` is deliberately NOT cleared at arming
   (`am_chipset.c:2085-2093`, its own comment); it clears only at a bit-15-clear
   DSKLEN write and at completion, and it is set at EVERY match — even with
   WORDSYNC clear, even while disarmed, the input path being ungated by design.
   **ADR-0061's register already carries this as S-1**: *"`dsk_synced` is set at
   idle sync matches and kept at arming, so … a WORDSYNC read can start at
   once."* A2 promotes `dsk_synced` from a status flag to **the gate**, so S-1's
   consequence grows with it: a gate left open by an idle match means a WORDSYNC
   read can begin un-framed, and the buffer then carries none of the alignment
   node0192 attributes to DSKSYNC. Rowed as **A2-R4**.

   *[R0565, ADR-0031 Amendment A3 (CC-42): still true of the arming write; A3 adds the starting write, which clears it, so no match seen before the start opens the gate.]*
2. **The word that opens the gate is not itself transferred**, because
   "DMA will start with the following word from the disk" — clause two.
   In the model this is not a special case: `dsk_synced` is still 0 when the
   opening word is tested, and is set afterwards.
3. **Once open, every word is transferred, a further match included.** A later
   match still fires DSKSYN and still sets `dsk_synced` (which is already 1),
   and it enters the FIFO like any other word.
4. **"Resync" is word-framing alignment and is a NO-OP in this model**, which
   delivers whole words from a synthesised track and has no bit-level shifter
   to realign. Recorded as such rather than silently omitted: a model that
   later gains a bit-level serializer must implement it there.
5. **WORDSYNC clear is unchanged**: nothing is discarded at all.
6. **DSKSYN in INTREQ is unchanged**: set on every match, independent of
   WORDSYNC — node0195's own last sentence, and already correct.

### A2.3 — What changes, in one line of code

`am_chipset_disk_input`'s acceptance test loses one term:

```c
-        accepted = (!matched && chipset->dsk_synced != 0u);
+        accepted = (chipset->dsk_synced != 0u);
```

Nothing else in `src/` changes. `matched` is still computed and still drives
DSKSYN and `dsk_synced`.

### A2.4 — Two acceptance criteria were asserting the old rule

Found by sweeping for the rule rather than by remembering where it lived:
`test_disk_dma.c`'s `test_group4_wordsync` and `test_disk_fifo.c`'s admission
test both asserted that a mid-stream $4489 is withheld. **Both are inverted
here, and the inversion is stated in the assertion text** so the change cannot
be read later as a test being relaxed to fit code.

This is the honest cost of the amendment and it is stated plainly: an incorrect
interpretation had been frozen as an acceptance criterion in two places, which
is exactly what acceptance criteria are for and exactly why changing one must be
visible.

**A third place carried it too:** `include/aminds/am_chipset.h`, the public
contract for the function being amended, which is repaired to the rule in force.

**And a gap rather than a wrong assertion:** no test anywhere exercised a
**WORDSYNC-ON** read through the R0462 drive layer — `test_disk_drive.c` writes
ADKCON with bit 15 clear, which is a CLEAR, so every drive-level read ran with
the gate wide open. `group_d_read_wordsync` closes it: a whole-track read with
the gate in play, asserting that the first transferred word is itself a `$4489`
(the second of the pair) and that every later mark reaches RAM. Three of its
assertions fail under the repealed rule, verified by mutation.

### A2.5 — Alternatives rejected (§7.5)

- **(A) Leave the rule and treat the demo as unsupported** — rejected. The
  primary source, not the demo, is what refutes it; and node0192 calls the
  broken method *recommended*.
- **(B) Withhold only the first match of each sector's PAIR** — rejected as
  invention: nothing in the corpus distinguishes the first of a pair from the
  second, and it would make the model depend on Amiga sector layout inside a
  register-level controller.
- **(C) Make it configurable** — rejected under No Magic (§7.2): a switch
  between a sourced rule and an unsourced one is a hidden compatibility hack.

### A2.6 — Register

| id | item | class | owner / trigger |
|---|---|---|---|
| **A2-R1** | "Resync" is implemented as a no-op because this model has no bit-level shifter; word framing cannot drift here | disclosed limit | Historical Validation; trigger: a bit-level disk serializer, or software that depends on recovering from a framing slip |
| **A2-R2** | The fix is verified on the HOST against one demo and the full suite. **No bare-metal capture exists yet**, and whether the demo renders correctly is Francesco's to judge on the board | evidence limit | Francesco; trigger: a board sitting with a demo diskette |
| **A2-R4** | **The gate's lifetime is not "per arming".** `dsk_synced` survives arming and is set at every match, including idle ones while disarmed — ADR-0061 **S-1**. Promoting it to the gate enlarges S-1's consequence: a WORDSYNC read can begin un-framed, carrying none of the alignment node0192 attributes to DSKSYNC | disclosed limit, inherited and now larger | Historical Validation; trigger: software whose first sector after a WORDSYNC read is mis-framed, or a bit-level serializer |
| **A2-O1** | **Length and DSKBLK timing CHANGE, and it is a win.** Sync words now consume LENGTH, so a WORDSYNC read of N words consumes exactly N arrivals where it previously consumed N plus the number of matches. DSKBLK therefore fires earlier in the stream and at a different rotational position — **which is what lets a fixed-length raw-track read fit one revolution, as node018C requires** | changed observable | recorded, no action |
| **A2-O2** | **ADR-0036 D6 slot observable.** A read slot is taken only when the FIFO holds a word, so disk read slots are now taken at matches too: blitter and Copper slot availability during a WORDSYNC read changes. A1.2 item 8 recorded the symmetric write-side observable; this is its read-side twin | changed observable | Historical Validation; trigger: a timing divergence measured during WORDSYNC reads |
| **A2-O3** | **C-F1/C-F2 reachability re-affirmed, not assumed.** Admission now runs at the full arrival rate under WORDSYNC, which is what A1's sweep model already assumed, so A1.7's conditions stand unchanged | re-affirmation | none |
| **A2-O4** | **DSKBYTR, WORDEQUAL, `dsk_dat` and DSKSYN are UNCHANGED.** Every arriving word still loads the data register and still sets DSKBYT, matched or not; M-6 is untouched; DSKSYN still fires on every match independent of WORDSYNC | explicitly unchanged | none — stated because every reader will ask |
| **A2-R3** | `AM_KS_DISK_IMAGE` is hardcoded to `Wb13_1.adf`, so any other diskette must be renamed, and there is no disk change — a multi-disk demo cannot be given disk 2 | gap, not this release's | Historical Validation; trigger: a demo or game that asks for a second diskette |

### A2.7 — What Francesco is asked to ratify

That node0195's third clause is **word-framing alignment and not a re-closing of
the gate**, so that under WORDSYNC the transfer begins with the word after the
first match and thereafter carries every word, sync marks included — and that
the two acceptance criteria which asserted the opposite are corrected rather
than preserved.

## Amendment A3 (R0565) — the DSKLEN write that starts the transfer closes the WORDSYNC gate (bug A, *Pang*; convention CC-42)

**Status: IMPLEMENTED and FROZEN 2026-11-22 (R0565)**, by his choice, as received, *"a: congela e unisci (Recommended)"* (without a further boot; merged to `main`; the Frozen Reference corrected by `reference/corrections/R0565_games_corrections.patch`, tag `frozen-reference-r0565`; the shipped image `kernel8-r0565-shipped.img`; `releases/R0565_Games_Corrections/docs/gate5_freeze.txt`); no text of A3 changes at the freeze. **RATIFIED 2026-11-22** by his advance words, as received, *"ok ratifico a priori tutto quello che avrai da richiedermi al punto 2"*, within his Q1-Q11, and by his answers of 2026-11-22 to the five points outside them, as received (`releases/R0565_Games_Corrections/docs/gate0/risposte.md`). The ratified text is `releases/R0565_Games_Corrections/docs/gate1/adr_0031_a3.md` at commit `242f8c21` (the Gate 2 rework of attempts 1 and 2; the first ratified text is `eb8c6adf`), reproduced below with its headings demoted one level and nothing else changed. Appended at R0565's Gate 3 (2026-11-22, Opus 5.5). **Paths:** in this text `docs/...` and `specs/...` are under `releases/R0565_Games_Corrections/` unless they name `docs/adr/`.

**Status: RATIFIED 2026-11-22 by his advance words (risposte.md); text at commit 242f8c21 (unchanged by Gate 2 attempt 2; restamped with the release's texts).** It is unchanged by the Gate 2 rework of attempt 1 (`docs/gate2/blind_review_1.md` has no finding on A; `docs/gate2/response_1.md`); the first ratified text is `eb8c6adf`, and the commit is restamped with the release's texts. Model: Opus 5.5.

- **Release:** R0565 *The games*, a Reference-correcting release (Manifest §28.5, §31.4; `reference/README.md`, "The procedure"; ADR-0023 Amendment A1, base plus patch).
- **His answers, as received (2026-11-22, `docs/gate0/risposte.md`):** Q7 within the bundled answer *"a: tutte raccomandate (Recommended)"*. As asked (`docs/gate0/domande.md`, Q7): *"a) la scrittura di DSKLEN che AVVIA il DMA chiude il cancello WORDSYNC (forma di WinUAE)."*
- **Letter, checked:** `grep -n "^## Amendment" docs/adr/0031-disk-dma.md` lists A1 (`:397`) and A2 (`:1079`), so this is **A3**. **CC-42** is the next free convention number (the highest in `docs/adr/`, the state files, `src/` and `reference/` is CC-41, R0563; no branch carries CC-42; re-checked at ratification).

### A3.1 - Why

*Pang*'s loader writes DSKLEN $4000 (disarm), waits about 92 ms with the motor running, then arms and starts a WORDSYNC read (Gate 0, `docs/gate0/t1_titles.md`; the survey's findings 4.1). In the model `dsk_synced` is set at every sync match, whether the controller is armed or not (`reference/src/machine/am_chipset.c:3457-3476`, new machine `src/machine/am_chipset.c:3481-3500`). It is cleared by a disarming write and at completion, and deliberately NOT by the arming or the starting write (Ref `:2185-2191`, new `:2202-2208`: "inventing a clear for it would answer a question no source asks"). A sync mark that passes under the head during the wait therefore opens the gate before the transfer starts. The first word transferred is mid-sector, the track's last sector runs off the buffer, and the checksum fails.

ADR-0031 A2 (R0476) made `dsk_synced` **the gate** ("the WORDSYNC gate opens ONCE; a later sync mark is data", `docs/adr/0031-disk-dma.md:1165-1192`). That leaves open when the gate is closed again. node0195's sentence below answers it.

### A3.2 - The decision (Decision 6's WORDSYNC rule, A2's text, amended by one clause)

> **A DSKLEN write that starts the transfer - bit 15 set in this write and in the previous one (node0192, step 4), including one written while a transfer is already running - clears `dsk_synced`.** With ADKCON WORDSYNC set, no word is admitted until a match seen **after** that write; the matching word itself is not admitted (A2's rule, unchanged); every later mark is data (A2, unchanged). A match seen while the controller is disarmed or only armed opens nothing that survives the start.

Unchanged, and stated so that they are tested:
- **DSKSYN in INTREQ** is set at every match, independent of WORDSYNC, of arming and of DMACON (node0195, F-DK4; Ref `:3457-3477`).
- **`dsk_synced` still survives a DMACON suspend** inside a running transfer (ADR-0031 D3 / M-11, the header text at `reference/include/aminds/am_chipset.h:2040-2045`). Only a starting write, a disarming write or completion clears it.
- **The arming write** (bit 15 set, previous bit 15 clear) clears nothing new. Arming alone does not start the DMA (node0192 step 3), and the start that follows clears the gate.
- **WORDSYNC clear:** nothing changes, because `dsk_synced` is not read.

### A3.3 - Sources and weighing

**[established] Primary (AHRM):**
- node0195 (DSKSYNC): *"If the WORDSYNC bit is enabled in ADKCON, no data is transferred until a word is found in the input stream that matches the word in the DSKSYNC register. On read, DMA will start with the following word from the disk."*
- node0194 (ADKCON bit 10): *"WORDSYNC Value of 1 enables synchronizing and starting of DMA on disk read of a word."* (quoted in the node's own case; Gate 0 capitalised "STARTING OF DMA" without marking it, `docs/gate1/citation_check.md` A3.)
- node0192 (DSKLEN): *"the DMAEN bit in the DSKLEN register must be turned on twice in order to actually enable the disk DMA hardware ... 4. Write this value again into the DSKLEN register. This actually starts the DMA."*

**[inferred] The reading.** The match that "starts" the DMA (node0194, node0195) belongs to a DMA that has been started (node0192 step 4). No node says that a match seen before the start is remembered. What the nodes do say next to that silence (GATE0_RESEARCH_PROTOCOL A-v) is that one memory of a match does exist: the INTREQ flag, set by any match and independent of WORDSYNC (node0195). That is the interrupt flag, not the gate.

**[hypothesis grade] Cross-check** (pinned commits; `docs/gate0/evidence/emulator_reading.txt`). WinUAE 975a167c, `disk.cpp:4699-4706` and `:4511-4517`: DISK_start re-arms `dma_enable = (adkcon & 0x400) ? 0 : 1` at every start, and `:4181-4206` sets it only while DMA is on. vAmiga 7ae95310, `DiskControllerRegs.cpp:35-106`: the start write enters WAIT, and `DiskController.cpp:318` leaves WAIT only on a match seen in WAIT. These are two independent state machines and they agree. They corroborate the reading; they decide nothing (B-i).

**The shape** (CC-42, Q7 a). Two shapes are equal for every sequence that passes through a disarming write:
- (A2-shape) the starting write clears the gate;
- (A1-shape, Gate 0's experiment) the gate latches only while `dsk_active`.

They differ only for a start written over a running transfer (bit 15 again while active). There the A2-shape re-arms the wait, as WinUAE's DISK_start does. His Q7 a chose the A2-shape.

### A3.4 - Convention

| id | convention | trigger |
|---|---|---|
| **CC-42** | A DSKLEN write with bit 15 set while the previous write's bit 15 was set clears `dsk_synced`, **also when a transfer is already running** (the restart re-arms the WORDSYNC wait); no source states the restart case | hardware evidence of a WORDSYNC read restarted over a running transfer |

### A3.5 - What changes, and the texts annotated

- **Code (both trees, one statement):** in `am_chipset_custom_write`'s DSKLEN start branch, `chipset->dsk_synced = 0u;` immediately after `chipset->dsk_active = 1u;` (Ref `:2197`, new `:2214`).
- **Comments annotated in both trees, not rewritten:**
  - the "`dsk_synced` CLEARS WITH `dsk_active` AND ONLY WITH IT ... deliberately NOT cleared on the arming write" block (Ref `:2185-2191`, new `:2202-2208`);
  - "NOT CLEARED HERE: `dsk_synced` (ratified, below)" (Ref `:2223`);
  - the word-feed comment (Ref `:3457-3460`, new `:3481-3484`);
  - the `dsk_synced` header text (`include/aminds/am_chipset.h` and `reference/include/aminds/am_chipset.h:2040-2045`): "cleared WITH dsk_active and at no other time" gains "and by a starting DSKLEN write (ADR-0031 A3, CC-42)".
- **ADR-0031 annotated in place:**
  - `:108` (D1's `dsk_synced` sentence);
  - `:506` (A1's "Not cleared at either: `dsk_synced` (as ratified)");
  - `:1169` (A2's "deliberately NOT cleared at arming"). It stays true for the arming write, and A3 adds the starting write.
- **State:** none new. `dsk_synced` exists.

### A3.6 - Acceptance (Gate 3 defines and runs; Gate 4 reads)

1. *Pang* reaches the city map and plays on the host, with the machine against the corrected Reference at epsilon = 0 (Gate 0 proved it with the A1-shape scratch; Gate 3 re-proves it with this shape).
2. Host tests (spec section A): T-A1, a sync passes while disarmed, then arm and start, and the first admitted word is the one after the first post-start match; T-A2, a sync passes after the arming write and before the start, same expectation; T-A3, a start written over a running transfer re-arms the wait (CC-42); T-A4, DSKSYN in INTREQ is set by the pre-start match (unchanged); T-A5, a DMACON suspend and resume keeps the gate open (unchanged); T-A6, WORDSYNC clear admits from the first word after the start (unchanged).
3. The acceptance set is regenerated and compared (Gate 0 t3: **0 F lines differ under A** on all five titles).

### A3.7 - Alternatives

- **The A1-shape** (latch only while active): equal for every observed sequence. Not chosen, by his Q7 a; its restart reading (keep the gate) is the recorded alternative to CC-42.
- **Keep today's rule:** rejected. *Pang* cannot load, and node0195's "DMA will start with the following word" is false for the first word.

### A3.8 - Register

- R-DM-GAMES gains "A corrected (R0565)".
- **CC-42** is rowed at the freeze, verbatim.

### A3.9 - What his advance words ratify

His words, as received (2026-11-22, `docs/gate0/risposte.md`, "Advance ratification"): *"ok ratifico a priori tutto quello che avrai da richiedermi al punto 2"*. Within their bounds they ratify the following.

This text, with CC-42 (his Q7 a) and its trigger. Nothing in it lies outside his Q1-Q11 decisions.
