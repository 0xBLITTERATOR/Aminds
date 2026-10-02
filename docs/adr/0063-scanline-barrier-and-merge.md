# ADR-0063 — The scanline barrier and the line loop: the bus process, its consumers, and the merge that remains

- **Status:** **PROPOSED, revision 7 (2026-10-02)** — Scanline Skeleton
  milestone, R0516 Gate 0, decision 1 of 7. **Written on Manifest v2.1 as
  proposed** (`Aminds_Development_Manifest_v2.1.md`,
  `docs/manifest_v2_1_covering_note.md`): one **bus process** — the 68000,
  the Copper, the Blitter, Agnus's slot arbitration, the audio and disk
  DMA engines, the serial port and the CIAs, colour clock by colour clock,
  the Frozen Reference's bus loop kept whole — with Denise, Paula's output,
  the peripherals and presentation as line-granular processes. History:
  revisions 1–6 under v2.0 and the proposed Erratum E2 FAILED six blind
  Gate 2 reviews (`releases/R0516_Skeleton_Gate0/docs/gate2_blind_review_{1..6}.md`,
  each recorded verbatim with dispositions); the sixth found the
  68000–Blitter pair sound and the error model not; Francesco chose A2 and
  confirmed the restatement (2026-10-02). Erratum E1 (§17.3, ratified
  2026-10-02) stands and is applied here. Awaiting a seventh blind Gate 2
  and Francesco's ratification (§6.3). Implements Manifest v2.1
  §17.2–17.3.
- **Scope:** the new machine in `src/machine`. The Frozen Reference
  (`reference/`) and its per-slot ADRs are not touched; its bus loop is
  **copied**, not rewritten, into the bus process.

## Context

The Reference advances one colour clock at a time: `am_bus_elapse`
enters a clock, ticks the timing, ticks the engines (`aud, dsk, ser, bpl,
cop, spr, den, blt`), then tests the CPU's pending bus cycle against the
slot's owner; Denise's `den_tick` composes the pixel of that clock and
publishes the completed line through `am_chipset_display_line` (ADR-0037
D5, option (b): the last completed line, borrowed for one line time,
C3); the audio sink receives each output sample as Paula produces it.
Manifest v2.1 keeps that loop as **one process** and makes the **line**
the quantum across processes: the bus process publishes at the line's
end what Denise, Paula's output and the peripherals consume, and a
**barrier** closes every line so that two runs are identical at every
barrier (§4.4). Six blind reviews showed why nothing finer than this is
decoupled: the 68000, the Copper and the Blitter observe one another at
the colour clock in every title of the acceptance set
(`docs/register_access_counts/`: *Capricorn One* polls the beam 664 times
a field), and no line-start substitute for that observation has a sound
error bound.

## Decisions

### D1 — The line loop

`am_machine_line` advances the machine by one scanline (227 colour
clocks; ADR-0040's long/short-*frame* line counts kept — the PAL
reference machine has no 228-clock lines). In order:

**(1) Line start.** The bus process takes the peripherals' inputs
published at the previous barrier (D4) and Denise's collision bits for
the line before last (D4, E1); nothing else enters it from outside.

**(2) The bus process runs the line** — `am_bus_elapse` for 227 clocks,
the Reference's code: the 68000 with its bus coupling (ADR-0015 D4 as
amended by R0506, R0425's prefetch), the Copper (ADR-0024, R0505), the
Blitter and its nasty monitor (ADR-0036 D5, D7-A2, C-BL1, C-BL19,
C-BL22), the bitplane and sprite fetches (ADR-0026, ADR-0028), the audio
DMA requests (ADR-0045's engine), the disk DMA (ADR-0061's drive and medium, R0463's engine), the
serial port and the CIAs (ADR-0022, ADR-0024 A1's ESYNC). **Two things
are removed from the loop and nothing is added:** `den_tick`'s pixel
composition, which moves to Denise's process (ADR-0066), and the audio
sink's per-sample call, which moves to Paula's output process
(ADR-0067). In their place the bus process **publishes** (D2): the
bitplane and sprite data words at the slots they were fetched, the
register writes Denise consumes with their positions, the audio DMA
words and the audio register writes with their positions, its interrupt
raises (for the hash, not for a consumer — every interrupt source is
inside), and its line-end state. Every member sees every other at its
exact colour clock, as on the hardware: there is no estimate, no budget,
no debt, no plan.

**(3) Denise's line** (ADR-0066): from barrier N−1's publications Denise
composes line N−1 during line N — playfield, sprites, priorities,
collisions, exactly `den_tick`'s semantics (ADR-0037, ADR-0038, R0429)
over the published words and positioned writes instead of the live
registers — delivers the line to presentation, and publishes its
collision bits into barrier N.

**(4) Paula's output** (ADR-0067): from the published audio words and
positioned writes, the four channels' samples, the mix, the filter
(ADR-0045 A1, always in circuit) and the sink's samples for the line —
the Reference's arithmetic, one line behind. No sample differs from the
Reference's; only when it is computed.

**(5) The peripherals** (ADR-0068): the drive mechanics (step, motor,
track, `/RDY`, index, from the CIA lines the bus process published), the
keyboard's serial bytes, the mouse and joystick counters' inputs, the
serial line's bytes, each from published state, each publishing its
inputs for the next line start — input applied at the barrier at scanline
grain in both machines (§17.8), as the Reference's exporter already does.

**(6) The barrier** (D4): the publications are collected, the merge that
remains is applied, the state is hashed (D5), and the next line starts.

### D2 — What the bus process publishes, and in what form

A **line record**, append-only during the line and read-only after the
barrier: **(a)** per slot that fetched for display, the slot's position
and the word (bitplane n, sprite n data/pos/ctl) — the `bpl`/`spr`
engines' loads, recorded at the clock they happen; **(b)** every write to
a register Denise reads (colours, `BPLCON0–2`, `DIWSTRT/STOP`, the sprite
registers the CPU or Copper write directly, `CLXCON`), with its colour
clock and source; **(c)** every write to an audio register and every
audio DMA word fetched, with position; **(d)** the raises of the line
with their clocks; **(e)** the line-end state of the bus process (the
complete `am_bus_t`, `am_chipset_t` minus Denise's buffers, `am_cpu_t`,
`am_memory_t`'s chip and slow RAM as they stand — chip RAM is owned and
written **only** by the bus process, so no write buffering and no
chip-RAM merge exist). The record's format is fixed at Gate 1 of the
first implementing release from `am_display_line_t`'s and the engines'
existing fields; it is the Denise worker's input the DTP research
described (R0493 `parallelism_candidates.md`), now the machine's own
boundary.

### D3 — Ownership: one writer of the machine's state

Chip RAM, slow RAM, the custom register file, the CIAs and the interrupt
state are **owned by the bus process**; no other process writes them
within a line. The other processes own their line buffers and publish
**inputs**: Denise its collision bits; the peripherals their line
signals; Paula's output nothing the machine reads (`ADKCONR`/`POTGOR` are
the bus process's). v2.0's per-writer write logs and views (revisions
1–6) are therefore gone: they existed to merge three chip-RAM writers,
and there is one.

### D4 — The barrier and the merge that remains

**(a)** Every process publishes its record (D2) and its line-end state.
**(b)** The merge applies, in this order and before the next line's first
clock: **Denise's collision bits for line N−1 into `CLXDAT`** at barrier
N — ORed into the register under Erratum E1's rule: a `CLXDAT` read the
bus process performed in line N (a positioned read inside the bus
process) cleared only the bits it returned, so bits Denise publishes
afterwards survive to the next read; **the peripherals' inputs** into the
CIA port lines, the serial receive shifter and the mouse/joystick
counters' step inputs; **the input script's events** due at this line
(keyboard, mouse, joystick, disk insert/eject), as the exporter applies
them in the Reference. **(c)** The tie-break of §17.3 orders these three
publications after the bus process's own line (which is already in the
hardware's internal order) and among themselves as Denise, then the
peripherals in the order drive, keyboard and mouse, serial. **(d)** The
result is the image of this barrier. The merge is a pure function of the
publications.

### D5 — What a process may observe within the line; determinism checked

§17.3's four: published state; its own writes; closed-form durations;
the positioned publications of processes scheduled before it (the bus
process → Denise, pipelined). The code states each process's inputs as
the records it may read; a debug build asserts no other read. **No
cross-core wait exists inside a line.** Every release of this milestone
runs the acceptance set twice and compares the barrier hashes (D2 (e)
plus Denise's and the peripherals' publications) of every line; a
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
- **Denise inside the bus process too** (ε = 0 including `CLXDAT`) —
  offered to Francesco and declined: Denise is the largest movable share
  of the line (27 % of the host profile) and no acceptance title reads
  `CLXDAT`; the latency is disclosed instead.
- **Per-writer write logs and a chip-RAM merge** (revisions 1–6) —
  unnecessary with one writer; dropped.

## Consequences

- The new machine's spine is the Reference's `am_bus_elapse` wrapped in a
  line loop; `den_tick`'s composition and the audio sink become processes
  fed by the line record. R0516's sizing is restated in its release
  document: the rewrite is the two detachments and the barrier, not the
  spine.
- Per-line cost added: the line record's appends (one per display fetch,
  per Denise-visible register write, per audio word) and the barrier's
  hash; measured at the first implementing release against
  `golden/*/profile_host.txt`.
- `tests/check_bus_discipline.sh` and the Denise structure checks apply
  to the new machine's bus process as they do to the Reference; the
  Denise check gains the process boundary.

## Residuals and decisions for Francesco

- **R-SK1** The line record's exact field list and the set of registers
  Denise reads, fixed at Gate 1 from `am_chipset.c`'s `den_*` readers,
  node by node against the AHRM register summary.
- **R-SK2** `CLXDAT` two lines late: disclosed in §17.6; trigger to
  revisit — a title outside the acceptance set that reads it within two
  lines of the collision (then collisions move into the bus process under
  an amendment).
- **R-SK7** ADR-0066 (Denise's process), ADR-0067 (Paula's output),
  ADR-0068 (the peripherals), ADR-0069 (the exporter and the hash) do not
  exist yet; their Gate 2 rechecks D1 (3)–(5) and D2 against their own
  decisions.
- **Decision for Francesco:** ratify D1–D6 together with Manifest v2.1.
