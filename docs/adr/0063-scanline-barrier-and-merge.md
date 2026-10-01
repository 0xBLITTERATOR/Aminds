# ADR-0063 — The scanline barrier and the merge: the line loop that replaces the colour-clock spine

- **Status:** **PROPOSED 2026-10-01** (Scanline Skeleton milestone, R0516
  Gate 0, decision 1 of 7). **Blind Gate 2 attempt 1 (2026-10-01): FAIL** — eight blocking
  findings, all accepted, recorded with their dispositions in
  `releases/R0516_Skeleton_Gate0/docs/gate2_blind_review_1.md`; revision 2
  follows, after Francesco's erratum on §17.3 (finding B7). Then a second
  blind Gate 2 and his ratification (Manifest §6.3). Implements Manifest v2.0 §17.2–17.3, which
  he ratified on 2026-09-29; this ADR decides *how*, not *whether*.
- **Scope:** the new machine in `src/machine`. The Frozen Reference
  (`reference/`, ADR-0015/0016/0036 and the other per-slot decisions,
  Reference-only by R0502) is not touched and not amended.

## Context

The Reference advances one colour clock at a time: `am_bus_elapse` enters a
clock, ticks the timing, runs eight engines in the AHRM's priority order
(`bpl, cop, spr, aud, dsk, ser, blt, den`), then tests the CPU's pending
bus cycle against the slot's owner (`am_bus_cpu_cycle`). Every
cross-component effect is immediate because everything shares the clock.
Manifest §17.3 replaces this with a **line** as the quantum and a
**barrier** at its end as the only synchronisation point; within the line
each component works from the state published at the previous barrier,
with a stated schedule (Copper → CPU → Denise one behind; Paula, disk,
CIAs, serial beside them; the Blitter from its line-start plan). This ADR
fixes the data structures and the order of the barrier so that two runs
are identical at every barrier (§4.4) and the Oracle (R0513–R0515) can
read the result.

## Decisions

### D1 — The line loop

`am_machine_step` becomes `am_machine_line`: one call advances the machine
by exactly one scanline (227 colour clocks of position; the long/short-line
and 312/313-line rules of ADR-0040 kept as *position* arithmetic in
`am_timing`). Inside, in this order and no other: **(1)** line start —
every component receives the published image (D3); **(2)** the Copper's
line (ADR-0066, to come): a list walk from its published PC to the line's
last position, every MOVE emitted as a positioned write, every WAIT/SKIP
resolved at an exact colour clock, every blit it starts emitted as a
positioned `BLTSIZE`; **(3)** the fixed DMA plan of the line (ADR-0064):
which slots display fetch, sprites, audio, disk and refresh take, computed
from published state **and** the Copper's positioned writes of this line
to `BPLCON0`, `DDFSTRT/STOP`, `BPLxPT`, modulos and `DMACON` — the Copper's
writes are exact and the display honours them (§17.3); **(4)** the CPU's
line (ADR-0065): instructions executed against its budget, each chip
access charged, each write positioned, until the budget is spent or the
line's time is up; **(5)** the Blitter's line share from its plan; **(6)**
Paula's samples, the disk's and the serial port's line, the CIAs on the E
clock inside the CPU's process; **(7)** the barrier (D4); **(8)** Denise
composes line N−1 from the image at barrier N−1 plus line N−1's positioned
writes, publishes it to the display sink and its collision state into
barrier N's merge *ahead of* line N's events. The fixed display fetch of
line N is part of (3)+(8): fetch addresses come from the plan, data from
the published image of barrier N−1 plus the Copper's and CPU's positioned
chip-RAM writes of line N ordered by position (§17.3's "display and sprite
fetch for line N read the published image of barrier N−1 plus line N's
positioned writes").

### D2 — Positioned events

Every effect that crosses components inside a line is an **event**:
`{position (0..226, or the line's last position for barrier-time events),
source rank, sequence number within source, kind, payload}`. Kinds:
register write (address, value, width), chip-RAM write (address, value,
width), interrupt raise (bit), interrupt acknowledge (bit — a CPU write to
`INTREQ` with the clear sense), state-changing read (`CLXDAT`'s
read-to-clear, `JOYxDAT`'s… — enumerated at Gate 1), DMA-state change.
Each source appends to its own buffer in program order; **no source reads
another's buffer within the line** except as §17.3 allows: the CPU reads
the Copper's events of this line (schedule), Denise reads both one line
behind, the plan reads the Copper's register writes.

### D3 — The published image and the per-writer buffers

Chip RAM is **one array plus per-writer write logs**. Within a line a
writer reads chip RAM through a view that is the published array
overlaid with **its own** log of the line (and, for the CPU, the Copper's
positioned writes at or before the read's own estimated position — the
schedule's visibility); it never sees another writer's unmerged writes.
At the barrier the logs are merged into the array in D4's order. The
register file is handled the same way: a per-component register image
plus positioned register writes. The cost (§4.4's stated cost): one
overlay lookup per chip read for the writers that write — the CPU and the
Blitter; the Copper reads only its list, which it does not write.

### D4 — The barrier and the merge

At the line's end: **(a)** every component publishes its event buffer
and its line-end state; **(b)** the events of all sources are merged in
one order: **by position; at equal position by source rank — Copper,
CPU, Blitter, Paula, disk, CIAs, serial; within one source by sequence
number** (§17.3's tie-break, verbatim); Denise's publications for the
previous line are merged **first**, before any event of this line; **(c)**
the merged sequence is applied to the array and the register file in that
order — a CPU write and a Blitter result to the same word resolve by
position, the later wins; a raise and an acknowledge of the same interrupt
resolve by position, so an acknowledge after a raise clears it and a raise
after an acknowledge stands; **(d)** the result is the published image of
this barrier, and the next line starts from it. The merge is a pure
function of the buffers, so it is deterministic by construction; the
barrier's state is **hashable**, and the determinism check of this
milestone hashes it every line.

### D5 — What a component may observe within the line

Exactly §17.3's four: published state; its own writes; closed-form
durations; the positioned events of sources scheduled before it. The
code expresses this as *which buffers a component's view includes*, and
a debug build asserts that no other buffer is read. The named cross-core
wait — the CPU reading a blit's output or `BLTZERO` at or after the
blit's completion position — is, on one core, a sequencing rule: the
Blitter's line share runs *before* such a CPU read is served (the CPU's
line is suspended at that read, the Blitter's share up to the completion
position is executed, the read resumes); the wait becomes a real wait
only on cores (SMP Substrate milestone).

### D6 — The event traces for the Oracle

The exporter of this machine emits, per field, `F field line bound` for
every CPU write that reaches the display within the line (a positioned
register write to Denise's or the display fetch's registers, or a
chip-RAM write into a fetched plane) and for every blit completion that
does, with `bound` = ADR-0065's ε-derived line error; and `A field line`
for every CPU write to an audio register. Denise's one-line-behind
composition means a CPU write positioned on line N lands on the display
at line N — one line behind the Reference's at most when the estimate is
off by a line: that is the "±1 scanline" the Oracle admits.

### D7 — Determinism is checked, not assumed

Every release of this milestone runs the acceptance set twice and compares
the barrier hashes of every line; a difference is a blocking defect. The
host and the board hash the same state (§17.8's board comparison is
against the host run of the same build).

## Alternatives

- **A barrier per frame.** Rejected by the Manifest's own argument: the
  Copper's and the raster effects of the acceptance set need the line.
- **Immediate cross-component visibility within the line** (a shared
  register file written in place). Rejected: it reintroduces the
  interleaving the model removes, and makes the order of in-line effects
  depend on the host's scheduling once components leave one core; the
  schedule and the positioned events are what keep the result identical on
  one core and on four.
- **A single write log rather than per-writer logs.** Rejected: a writer
  would see others' unmerged writes, which §17.3 forbids, and the merge's
  tie-break would have to be applied at write time, serialising the
  writers.
- **Denise in line** (composing line N during line N). Rejected: it would
  need the CPU's positioned writes of line N before the CPU's line has
  run; one line behind is the Manifest's choice and ADR-0037 D5's
  publication boundary already exists for it.

## Consequences

- The eight engines' `*_tick` functions and `am_bus_cpu_cycle`'s denial
  loop are retired from the new machine; their semantics move into
  per-line steps (ADR-0064 to 0067). `am_bus.c`'s grant loop goes.
- Memory doubles its write path: array + log; chip reads by writers take
  the overlay. Measured at Gate 4 of the first implementing release and
  reported against the Reference's host profile (`golden/*/profile_host.txt`).
- The Oracle's inputs exist from the first release: rows, audio, traces.
- `tests/check_bus_discipline.sh` and the Denise structure checks, written
  for the Reference's per-clock spine, are re-scoped to `reference/` or
  re-derived for the new spine at Gate 1 of the first implementing
  release — never weakened silently.

## Residuals and decisions for Francesco

- **R-SK1** The enumerated kinds of state-changing reads (D2) are
  completed at Gate 1 from the AHRM's register list; any register whose
  read has a side effect and is missed would break the merge's promise
  — the Gate 1 list is checked against node by node.
- **R-SK2** The CPU's visibility of the Copper's chip-RAM writes within
  the line (the Copper writes only registers; a Copper `MOVE` to a
  chip-RAM-backed register does not exist) — confirmed at Gate 1; if a
  path exists, it is positioned like the rest.
- **Decision for Francesco:** ratify D1–D7 as the barrier's architecture,
  or send the tie-break or the one-line-behind choice back; both are the
  Manifest's words, so a change there is a Manifest change first.
