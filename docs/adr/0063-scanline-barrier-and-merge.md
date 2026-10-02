# ADR-0063 — The scanline barrier and the line loop: the bus process, its consumers, and the merge that remains

- **Status:** **PROPOSED, revision 11 (2026-10-02)** — Scanline Skeleton
  milestone, R0516 Gate 0, decision 1 of 7. **Written on Manifest v2.1 as
  proposed** (`Aminds_Development_Manifest_v2.1.md`,
  `docs/manifest_v2_1_covering_note.md`): one **bus process** — the 68000,
  the Copper, the Blitter, Agnus's slot arbitration, the audio and disk
  DMA engines, the drive, the serial port and the CIAs, colour clock by
  colour clock, the Frozen Reference's bus loop kept whole — with Denise, Paula's output, the HAL-side models' host-facing halves and presentation as line-granular processes. Revision 7 FAILED the seventh blind Gate 2 on four fixable
  points (`gate2_blind_review_7.md`: the drive is per-colour-clock in the
  Reference and belongs in the bus process; the line loop's control
  structure; leftover v2.0 sentences in the Manifest; four citations), all
  applied here. History:
  revisions 1–6 under v2.0 and the proposed Erratum E2 FAILED six blind
  Gate 2 reviews (`releases/R0516_Skeleton_Gate0/docs/gate2_blind_review_{1..6}.md`,
  each recorded verbatim with dispositions); the sixth found the
  68000–Blitter pair sound and the error model not; Francesco chose A2 and
  confirmed the restatement (2026-10-02). Erratum E1 (§17.3, ratified
  2026-10-02) stands and is applied here. Revision 8 FAILED the eighth (`gate2_blind_review_8.md`: the HAL-side models' machine-facing steps at the barrier; Paula's split in the Manifest; three citations), applied here. Revision 9 FAILED the ninth on two text fixes (`gate2_blind_review_9.md`: §15.6's ownership sentence, one citation) with the design judged sound and complete; applied here. Revision 10 PASSED the tenth blind Gate 2 WITH CONDITIONS (`gate2_blind_review_10.md`: seven, no blocking finding), applied here. **Before Francesco for ratification** (§6.3). Implements Manifest v2.1
  §17.2–17.3.
- **Scope:** the new machine in `src/machine`. The Frozen Reference
  (`reference/`) and its per-slot ADRs are not touched; its bus loop is
  **copied**, not rewritten, into the bus process.

## Context

The Reference advances one colour clock at a time. The 68000 drives it:
`am_machine_step` executes one whole instruction, and each of the
instruction's bus cycles enters the grant loop `am_bus_cpu_cycle`, which
advances the machine clock by clock — the timing, the engines (`aud, dsk,
ser, bpl, cop, spr, den, blt`), the drive's word boundary at its clock —
until the slot's owner admits the cycle; `am_bus_elapse` is the same
clock advance for a stopped CPU; a CIA-B port write reaches the drive's
pins at the write's clock and a CIA-A port read senses the drive's lines
live (R0462: the drive is a per-CCK participant of the loop); Denise's `den_tick` composes the pixel of that clock and
publishes the completed line through `am_chipset_display_line` (ADR-0037
D5, option (b): the last completed line, borrowed for one line time,
C3); the audio sink receives a sample at every 64th colour clock from the bus's tap.
Manifest v2.1 keeps that loop as **one process** and makes the **line**
the quantum across processes: the bus process publishes at the line's
end what Denise, Paula's output and the HAL-side models' host-facing halves consume, and a
**barrier** closes every line so that two runs are identical at every
barrier (§4.4). Six blind reviews showed why nothing finer than this is
decoupled: the 68000, the Copper and the Blitter observe one another at
the colour clock in every title of the acceptance set
(`releases/R0516_Skeleton_Gate0/docs/register_access_counts/`: *Capricorn One* polls the beam 664 times a field), and no line-start substitute for that observation has a sound
error bound.

## Decisions

### D1 — The line loop

`am_machine_line` advances the machine by one scanline (227 colour
clocks; ADR-0040's long/short-*frame* line counts kept — the PAL
reference machine has no 228-clock lines). **The 68000 is not cut at a clock**: the line loop calls `am_machine_step` — one step, which is one instruction, one interrupt entry, or one colour clock while `STOP`ped, as the Reference and its exporter do — until the beam has passed the line's last clock; **the barrier is the first step boundary at or after that point** (when one step spans k line ends — a nasty blit holding a CPU bus cycle for its whole length under C-BL1 can — the k barriers occur at that one boundary in line order, each record closing at its own clocks, the merges and hashes applied in line order), and the line record (D2) is **stamped per colour
clock**, so that Denise(N) takes exactly line N's entries whatever
instruction straddled the boundary. This is the exporter's own predicate
(`refexport.c` applies a script event before the first step that starts with `vpos ≥ line`, and skips one whose field has passed — reproduced literally, the SKIPPED-late rule included), so input lands at the same step boundary in both machines (§17.8). In order:

**(1) Line start.** At the barrier's step boundary the merge applies Denise's collision deltas, then the HAL-side models' machine-facing steps, then the due input events (D4); nothing else enters the bus process from outside. When one step spans k line ends, Denise composes lines N…N+k−2 at that boundary, between the k merges — a wait at the barrier, not inside a line.

**(2) The bus process runs the line** — the Reference's code, instruction
by instruction and clock by clock: the 68000 with its bus coupling
(ADR-0015 D4 as amended by R0506, R0425's prefetch), the Copper (ADR-0027, R0505's SKIP timing C-CP-A2), the Blitter and its nasty monitor
(ADR-0036 D5, D7-A2, C-BL1, C-BL19, C-BL22), the bitplane and sprite
fetches (ADR-0026, ADR-0028), the audio DMA request engine (ADR-0029,
its delivery ADR-0056), the disk DMA (ADR-0031 with its Amendments A1 (R0464) and A2 (R0476)), **the
drive** (ADR-0061: its word boundaries, index pulse, pin events and sense
bits at their clocks — R0462), the serial port (ADR-0032) and the CIAs
(ADR-0022; their E-synchronised access per ADR-0024's own decisions, the
autovectored acknowledge per its Amendment A1). **Two things
are removed from the loop and nothing is added:** `den_tick`'s pixel
composition, which moves to Denise's process (ADR-0066), and the audio
sink's per-sample call, which moves to Paula's output process
(ADR-0067). In their place the bus process **publishes** (D2): the
bitplane and sprite data words at the slots they were fetched, the
register writes Denise consumes with their positions, the audio output
stage's inputs at every 64th clock, its interrupt raises (for the hash,
not for a consumer — every interrupt source is inside), and its line-end
state. Every member sees every other at its
exact colour clock, as on the hardware: there is no estimate, no budget,
no debt, no plan.

**(3) Denise's line** (ADR-0066): from barrier N−1's publications Denise
composes line N−1 during line N — playfield, sprites, priorities,
collisions, exactly `den_tick`'s semantics (ADR-0037, ADR-0038, R0429)
over the published words and positioned writes instead of the live
registers — delivers the line to presentation, and publishes its
collision bits into barrier N.

**(4) Paula's output** (ADR-0067): the channel state machines — period
counters, byte selection, `AUDxIR`, their reading of `INTREQ`, `DMACON`
and `ADKCON` — **stay in the bus process**, because DMA requests and interrupts depend on them (§15.6: one owner, the bus process); what moves is
the output stage `am_chipset_audio_output`: at every 64th colour clock
the bus process publishes its inputs (the four channels' current output
sample and volume), and Paula's output performs the clamp, the sides, the
mix, the ADR-0045 A1 filter (whose state moves with it) and the sink's
sample — the Reference's arithmetic, one line behind. No sample differs
from the Reference's; only when it is computed.

**(5) The HAL-side models** (ADR-0068), in two halves. Their **machine-facing steps** — the keyboard model's tick (`am_kbd_model_tick`, which reads CIA-A's `SP` pin and serial phase, consumes the handshake latch and clocks bits in), the pointing model's field hook (which reads `JOYxDAT` through the register path and drives the joystick, pot and fire pins), `am_machine_disk_insert`/`_eject`, the serial far end's line input — **execute at the barrier's step boundary against the bus process's live state**, before it resumes, in the exporter's order: on the boundary that closes a field, the keyboard tick, then the pointing field hook, then the script events due. They are not one barrier behind: the Reference's exporter runs them at exactly that boundary (`refexport.c`), and a model working from published state would move every CIA-A `SP` interrupt by a line. Only their **host-facing halves** — USB/RP2040 decode up to the queued event, ADF file I/O, the serial far end's host buffer — are line-granular processes, gathering events for the next barrier from published state. **Where the split falls, precisely:** `am_kbd_post_event` and `am_kbd_post_reset` (the FIFO push and `try_present`, which clocks bits into CIA-A), the /KBRST machine reset and the board's disk change are machine-facing; `am_pointing_post` only accumulates model state and is host-facing, its events reaching the field hook as a snapshot taken at the barrier. On the board, live events take the script events' place in the merge, after the field-closing keyboard tick and pointing hook, followed by the reset and the disk change in that order. **This changes today's board image**, which calls `kbd_input_poll` from the 32-step drain so that a key reaches CIA-A mid-line: under v2.1 it reaches CIA-A at the line's barrier (at most one line later) and after the field's tick instead of before it; the HAL→model call becomes a queued event (a HAL boundary change, ADR-0068). **The drive is not among them**: it is a per-colour-clock participant of the Reference's loop and stays in the bus process (D1 (2)).

**(6) The barrier** (D4): the publications are collected, the merge that
remains is applied, the state is hashed (D5), and the next line starts.

### D2 — What the bus process publishes, and in what form

A **line record**, append-only during the line and read-only after the
barrier: **(a)** per slot that fetched for display, the slot's position
and the word — the plane-1 landings — each carrying all six `bpl_dat` words `den_load` reads, as the Reference's deferred-load record does — and the sprite loads, the `bpl`/`spr` engines' loads recorded at the clock they happen (R-SK1 fixes the field list); **(b)** every `am_chipset_custom_write` to a register of **ADR-0054 D1's whitelist** (the Denise-visible registers: colours, `BPLCON0–2`, `DIWSTRT/STOP`, `CLXCON`, the sprite position/control/data registers, `BPL1DAT`) **and, beyond it, direct `BPL2DAT–BPL6DAT` writes** — which the Reference need not flush on, because `den_load` reads them only at the `BPL1DAT` trigger, but which a separate Denise must receive — from any of its three writer classes — the CPU,
the Copper, sprite DMA — plus reset, with its colour clock and source;
**(c)** at every 64th colour clock the audio output stage's inputs (the four channels' output sample and volume, D1 (4)), and the reset — `am_chipset_reset` zeroes the filter state, on machine reset and on the `RESET` instruction — so that Paula's output resets its filter with the bus process; **(d)** the raises of the line
with their clocks; **(e)** the line-end state of the bus process (the hash state, defined here: every field of `am_timing_t` (`cck`, `hpos`, `vpos`, `frame`, `lace`, `lof`, `long_line` — it lives in `am_machine_t`, outside `am_bus_t`), `am_bus_t`, `am_cpu_t`, `am_chipset_t`, `am_drive_t`, `am_memory_t`'s overlay flag, the keyboard and pointing models' state (their machine-facing steps change future CIA writes) and the inserted medium's identity (its SHA on insert, a marker on eject) by value, **except** host pointers, the fields Denise's process owns (`den_*`, `spr_sr_*`, `spr_sr_left`, `spr_out`, the collision tables) and the fields Paula's output owns (`aud_flt_*`) — **plus the line's chip- and slow-RAM write stream and the medium's write stream** (the drive's track writes), which are the whole of what changed in memory and on the medium, since both are written **only** by the bus process; the hash (D5) covers the streams, not the megabyte, so no write buffering, no chip-RAM merge and no per-line memory scan exist). The record's format is fixed at Gate 1 of the
first implementing release from `am_display_line_t`'s and the engines'
existing fields; it generalises Denise's pending run and landing log (ADR-0054 D1), which the DTP research mapped as Denise's one-line slack (R0492 `temporal_dependency_graph.md`, the row "the Denise pipeline (run + landing log)"; R0499 `architecture_decision.md` Q7); R0493 §2.3 classed a cross-core Denise as D and did not recommend it under the cycle-exact contract — under v2.1 it is the machine's own boundary. ADR-0054's F-DD1 is the fact that makes the record sufficient:
`CLXDAT` is the one CPU-readable output of the Denise pipeline, and
nothing outside `den_*` reads Denise's state. `JOY0DAT`/`JOY1DAT`,
`JOYTEST` and `POTxDAT` are bus-process state (ADR-0033), so no read-back
lag arises there.

### D3 — Ownership: one writer of the machine's state

Chip RAM, slow RAM, the custom register file, the CIAs, the drive and its medium, and the interrupt state are **owned by the bus process**; disk-image I/O reads the medium for write-back at a barrier, from the published medium write stream; no other process writes
them within a line. The other processes own their line buffers and publish **inputs**: Denise its per-line collision deltas; the HAL-side models' host-facing halves the events they gathered (the machine-facing steps run in the bus process's context at the barrier, D1 (5)); Paula's output nothing the machine reads (`ADKCONR`,
`POTGOR`, `JOYxDAT` are the bus process's). v2.0's per-writer write logs and views (revisions
1–6) are therefore gone: they existed to merge three chip-RAM writers,
and there is one.

### D4 — The barrier and the merge that remains

**(a)** Every process publishes its record (D2) and its line-end state.
**(b)** The merge applies, in this order, at the barrier's step boundary (D1): **Denise's collision bits for line N−1 into `CLXDAT`** at barrier N — the **bits produced in that line** (a per-line delta, never her accumulated register, which would undo a partial clear: `den_collide` ORs), each bit carrying the clock of its last production in the line; **the merge drops a bit whose last production precedes a reset** carried in line N−1's or line N's record (`am_chipset_reset` zeroes `clxdat` on machine reset, on the `RESET` instruction and on the board's /KBRST), so a reset clears pending bits as in the Reference; the surviving bits are ORed into the register under Erratum E1's rule: a `CLXDAT` read the
bus process performed in line N (a positioned read inside the bus
process) cleared only the bits it returned, so bits Denise publishes
afterwards survive to the next read; **the HAL-side models' machine-facing steps** (D1 (5)) against the bus process's live state, in the exporter's order; **the input script's events** due at this point (keyboard, mouse, joystick, disk insert/eject), with the exporter's own predicate. **(c)** §17.3 orders these after the bus process's own line (already in the hardware's internal order) and among themselves as Denise, then the HAL-side models' steps; Denise's bits and the models' steps touch disjoint state — except the board's /KBRST machine reset, which zeroes `CLXDAT`: Denise first, then the reset, is the Reference's order, and a reset executed at the barrier is stamped at the head of the next line's record for Denise and Paula's output — so, that case aside, their mutual order is immaterial and fixed only for the hash. **(d)** The result is the image of this barrier. The merge is a deterministic function of the publications and of the bus process's state at the barrier.

### D5 — What a process may observe within the line; determinism checked

§17.3's four: published state; its own writes; closed-form durations;
the positioned publications of processes scheduled before it (the bus
process → Denise, pipelined). The code states each process's inputs as
the records it may read; a debug build asserts no other read. **No
cross-core wait exists inside a line.** Every release of this milestone
runs the acceptance set twice and compares the barrier hashes — over the state D2 (e) defines (the line's chip- and slow-RAM write stream, the medium's write stream and the named scalar state) and Denise's and the host-facing halves' publications — of every line; a
difference is a blocking defect. The board hashes the same state against
the host run of the same build (§17.8).

### D6 — The Oracle's event traces: none are emitted

The exporter emits **no `F` and no `A` events** for this machine: it
states no estimated position (Manifest v2.1 §17.3), so the Oracle
compares every row exactly, the audio stream exactly, and progress
exactly (ε = 0, ADR-0065 D5). The event grammar of R0513–R0515 stays
defined for a future machine that reintroduces an estimate; the
symmetric-span, audio-bound and A_0 amendments proposed in revisions 4–6
are **withdrawn as unnecessary** and recorded here so they are not
re-derived.

## Alternatives

- **A barrier per frame** — rejected by the Manifest's own argument
  (Copper and raster effects need the line).
- **Independent Copper, CPU and Blitter processes with positioned
  estimates** (Manifest v2.0; revisions 1–3) — withdrawn after three
  blind reviews: no sound error bound for the nasty-off share, and a
  CPU observing the Copper's effects one line late.
- **The 68000–Blitter pair with the Copper, audio and disk outside
  it** (Erratum E2; revisions 4–6) — the pair sound (sixth review), the
  error model not: the CPU's displacement accumulates without a
  decidable reset and the Oracle's tolerance becomes empty on *Capricorn
  One*. Francesco chose A2.
- **The drive among the line-granular processes** (revision 7, and the
  restatement Francesco confirmed) — withdrawn by the seventh review's V1:
  the drive is a per-colour-clock participant of the Reference's loop
  (word boundaries, pin events, sense bits); outside it, a motor or step
  seen a line late would shift the word stream, `DSKSYNC`/`DSKBLK` and
  the index interrupt, and ε would not be zero on three titles that load
  throughout. Reported to Francesco as the one change to his reading.
- **Denise inside the bus process too** (ε = 0 including `CLXDAT`) —
  offered to Francesco and declined: Denise is the largest movable share
  of the line (27 % of the host profile) and no acceptance title reads
  `CLXDAT`; the latency is disclosed instead.
- **Per-writer write logs and a chip-RAM merge** (revisions 1–6) —
  unnecessary with one writer; dropped.

## Consequences

- The new machine's spine is the Reference's instruction step and grant
  loop wrapped in a line loop on step boundaries (D1); `den_tick`'s composition and the audio sink become processes
  fed by the line record. R0516's sizing is restated in its release
  document: the rewrite is the two detachments and the barrier, not the
  spine.
- Per-line cost added: the line record's appends (one per display fetch,
  per Denise-visible register write, per audio word) and the barrier's
  hash; measured at the first implementing release against
  `golden/*/profile_host.txt`.
- `tests/check_bus_discipline.sh` and the slot and arbitration suites apply
  to the new machine's bus process as they do to the Reference; the suites
  that observe Denise's output or the audio sink through the loop are
  re-homed to the processes that now produce them, at Gate 1 of the first
  implementing release; the Denise structure check gains the process
  boundary.

## Residuals and decisions for Francesco

- **R-SK1** The line record's exact field list, fixed at Gate 1 from
  ADR-0054 D1's whitelist and `am_chipset.c`'s `den_*` readers, node by
  node against the AHRM register summary.
- **R-SK2** `CLXDAT` late by up to one line and a step — a collision at clock c of line N enters the register at barrier N+1; a read in the window c..barrier misses it and the first read after the barrier returns it (§17.6's exact residual); disclosed; trigger to revisit — a title outside the acceptance set that reads it inside the window (between the collision and the barrier that follows the next line's end) (then collisions move into the bus process under
  an amendment).
- **R-SK7** ADR-0066 (Denise's process — which publishes per-line collision deltas with each bit's last-production clock, D4 (b), and the reset rule of D4 (c)), ADR-0067 (Paula's output — the output stage with its reset, D2 (c)), ADR-0068 (the HAL-side models' two halves, D1 (5)), ADR-0069 (the exporter and the hash — the field boundary keyed on the bus process's beam wrap, not on Denise's late `on_frame`; lines and samples in stamp order; the last line's samples drained at a run's end) do not exist yet; their Gate 2 rechecks D1 (3)–(5) and D2 against their own decisions.
- **Decision for Francesco:** ratify D1–D6 together with Manifest v2.1.
