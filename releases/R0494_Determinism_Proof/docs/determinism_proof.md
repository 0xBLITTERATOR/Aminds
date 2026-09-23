# The determinism and synchronisation proof — the two supported candidates against the adversarial cases

**DTP Research Release H (R0494), revision 1 — 2026-09-23.** Model in
force this session: Fable (read from the session, not assumed; a research
release runs on the main session under the Gate Model Policy — recorded
per rule 14). Evidence classes: **[M]** measured (run and environment
named), **[D]** derived at the line cited, **[I]** inferred, **[E]**
estimated, **[H]** hypothesis; **[C]** a constant read from the code. No
`src/` change, no instrument of its own, no board step. This release
argues; it does not measure. Where the brief's §12 asks for a proof, what
follows is a proof ABOUT THE MODEL from the properties A–G established
(R0486 P1–P4, R0490's flush sets, R0491 §4.3's shape), with every step
that would need a measurement named as such and the instrument that would
make it described — not built (§5 of the track state: no `src/` under the
track; the two instruments named are `tools/research/` work, itself
Release I's to schedule or decline).

Reads: R0493 (§2.1, §2.4, §4 — the two candidates and their conditions;
the counterexamples handed here), R0492 (§2.2–2.4, §3), R0491 (§3.3, §3.8,
§4.2–4.4; the execution document Sec. 6, 6.1, 10, 13 as it read them),
R0490 (§3.5 — the eight-item flush set `:574–695` in full; F-D2 `:922–935`;
F-D3 `:937–946`; F-D4 `:948–956`; F-D7 `:965–989`; `:503–508`, `:556–560`,
`:585`, `:610`), R0487 (§5.3 `:274–283`), R0486 (P1–P4 `:96–120`, S1–S4),
ADR-0036 D2 (the fresh pipeline at restart), ADR-0037 C3 (`0037:491–498`),
ADR-0048 (`:22–33`), ADR-0052 D1/D2/A1.1 (`0052:371–380`), ADR-0058 A2
(the flip per field pair under LACE), `src/machine/am_chipset.c` at the
lines R0490 cites (`:6775–6796`, `:6934–6938`, `:6946–6956`, `:7252–7254`,
`:7339–7349`, `:865–883`), `src/machine/am_machine.c:163`, `:504`,
`src/machine/am_memory.c:886–903`, `src/hal/rpi4/am_fb_rpi4.c` (the flip
and clean), `boot.S:24–32`; the brief §12, §13, §17 H. A citation pass
was made before review (DTP-3, DTP-6, DTP-9).

## 0. The result in one paragraph

**Both candidates survive the adversarial pass on determinism; neither
survives it on cost without a measurement this track cannot make — and
the two measurements are named.** For the blitter's cross-core form the
reference semantics is the serial model's run under R0490's eight flush
items, and the D form under compute-or-adopt is exactly equivalent to it
BY CONSTRUCTION provided three invariants hold: (I1) the worker's inputs
are the frozen snapshot R0490 `:704–708` names and nothing else; (I2) at
every flush clock Core 0 lands, in chip RAM, the same words the serial
run would have landed by that clock — the worker's prefix if delivered,
Core 0's own computation of that prefix if not — and never a word beyond
it; (I3) the worker never writes machine state. Under I1–I3 every one of
the brief's §12 concerns reduces to the serial model's own behaviour at a
flush clock, which R0490 already showed exact (items 1–8), and the
fourteen §13 cases either fall into a flush item (nine of them), are
excluded by I3 (two), or are cost cases (three: the join, the wake-up,
false sharing) — none breaks equivalence, three bound the gain. The
**synchronisation requirement** is therefore: one hand-off at BLTSIZE,
one join (adopt or compute) at each flush clock, no lock, no wait (Sec.
6.1), the frozen snapshot immutable until the run ends — and its
quantity on the heavy phase is ≈ 99 hand-offs and ≈ 195 + 99 + (0 measured)
joins a frame (items 3, 4, 5 — F-D3's ≤ 195, the end instant per blit,
the measured 0.00 register writes), at a per-join cost this repository
has never measured (F-D7 [H]; R0487 5.3's [E] 40–200 ns). For the
presentation worker the reference semantics is ADR-0037 C3's line and
ADR-0052 A1.1's flip: determinism of the MACHINE is untouched by
construction (nothing in the machine reads what the worker produces —
R0491 §3.3, §3.8), and the proof reduces to two platform properties — the
line copied inside its 64 µs lifetime, the flip presenting only a fully
cleaned half — both already the shipped conventions' obligations, met
today on one core and to be met by a queue and a per-half clean on two.
What H cannot do is bound the two candidates' losses: the blitter's
late-worker fraction (the wake-up from `wfe` against ≈ 1.7 µs at the
mean grant cadence — no floor in the record) and the presentation
worker's frame-drop rate (a field missed under ADR-0048's cost shape) —
both need a released second core, i.e. the SMP Bring-Up release; the
one measurement H can specify without it is the write-into-pending-range
rate (an instrument on the host, `tools/research/`), and it is specified
in §3.4.

## 1. Reference semantics (brief §12: "define the serial model as the reference")

**For the blitter.** The serial model executes the blitter's per-slot work
at the slot the arbitration grants (R0485 §3 stage l; R0490 §3.5): at each
obtained slot one of {A fetch, B fetch, C fetch, D write} happens in the
sequence `blt_build_sequence` builds from the live registers (`:6690–6732`,
R0490 `:465–466`), the area pipeline latching the computed word one slot
before its D write (`:6934–6938`, `:7252–7254`), the pointers advancing
with the latch (`:6946–6956`). Every observer of the blitter sees, at its
own clock, exactly the words the slots up to that clock have written and
the flags (BBUSY, BZERO) as the slots up to that clock have left them.
R0490 §3.5 showed that a SAME-CORE deferred run — the per-slot work
computed later, at the first of eight flush events, from a history of
the obtained slots — is exact under those eight items (its argument
`:574–695`; F-D4 for the end instant). **That same-core deferred run is
H's reference semantics for the cross-core form**: the D form is exact
if and only if it lands the same words at the same flush clocks as the
same-core deferred run would, because the same-core deferred run is
exact against the serial model.

**For the presentation worker.** The reference semantics is the shipped
one-core image's: the Display Representation line published at `hpos ==
0` (ADR-0037 D5), copied into the framebuffer by `fb_on_line` within the
line's lifetime (C3: 64 µs), the flip at the field presenting a half
cleaned before the post (ADR-0052 A1.1), the flip once per field pair
under LACE (ADR-0058 A2), the audio sample tapped at every 64th clock
into the ring (ADR-0046 D2) and drained into the DMA chain's segments
(B4/B8). The machine's history does not depend on any of it: no machine
participant reads the framebuffer, the ring or the queue (R0491 §3.3,
§3.8; R0492 §2.4). The proof obligation for the worker is therefore not
"the machine behaves identically" — it does, trivially, because the
worker reads copies and writes platform memory — but "the picture and
the sound are the same bytes at the same presentations", which is a
platform property with two clauses (§2.2).

## 2. The proof, candidate by candidate

### 2.1 The blitter's cross-core form under compute-or-adopt

**The construction** (R0491 §4.3; R0493 §2.1). At BLTSIZE (or at the
flush that ends the previous segment of the same blit), Core 0 freezes
the run's inputs — the registers as they stand (R0490 item 5 guarantees
they do not change during the run without a flush), the slot COUNT per
word the registers imply (`:556–557`), the A/B/C source words at the
addresses the pointers will visit, the run's own earlier D writes (item
7) — and hands the snapshot to the worker. The worker computes the D
words and the BZERO outcome for the whole remaining run, into private
memory. At each flush clock (items 1–8), Core 0 needs the run's words up
to that clock landed in chip RAM: if the worker has delivered a prefix
covering that clock, Core 0 copies it in (ADOPT); if not, Core 0
computes the prefix itself from the same frozen snapshot (COMPUTE) and
lands it. The worker never touches chip RAM, the register file or the
clock (I3). Between flushes nothing in the machine can observe the
difference between landed-now and landed-later, because R0490's eight
items ARE the set of observers (P2 applied to the blitter, R0490
`:574–695`).

**Three invariants, and why each holds.**

- **I1 — the snapshot is complete and immutable.** Complete: R0490 `:704–708`
  lists the per-slot work's inputs as exactly {registers unchanged by item
  5, source words at their slots captured or flushed by item 2, the run's
  own earlier writes by item 7, the obtained-slot sequence}; the first
  three are in the snapshot, and the fourth matters only to WHEN a word
  lands, not WHAT it is, when no input moves (F-D4) — the D words are a
  function of the registers and the source words alone. Immutable: any
  change to an input IS a flush item (5 for the registers, 2 for a source
  word, 8 for reset), so by the time an input changes Core 0 has landed
  the prefix up to that clock and re-snapshots for the remainder [D].
- **I2 — the prefix landed at a flush clock is exactly the serial model's.**
  ADOPT: the worker's words are a deterministic function of the snapshot
  (P1's premise, established for the blitter by R0490 §3.5: the per-slot
  work is a pure function of the listed inputs); Core 0's COMPUTE of the
  same prefix from the same snapshot yields the same words — so adopt and
  compute are interchangeable word for word, and the choice between them
  is invisible to the machine [D]. The prefix's EXTENT — up to the flush
  clock and not beyond — is the same rule the same-core deferred run
  obeys (items 1 and 2: "to the reader's/writer's clock and not beyond"),
  and the same latched-word suppression applies at a restart or reset
  (items 5 and 8: the one word in the area pipeline never reaches RAM;
  the pointers stand) — Core 0 applies it when landing, whichever source
  the words came from [D].
- **I3 — the worker writes no machine state.** By construction: its output
  is a private buffer Core 0 reads. The execution document's Sec. 6
  ("They must not independently advance machine time", `:662`) and Sec.
  6.1 ("Core 0 never waits for a worker", `:713–720`) are both met — the
  worker advances nothing, and Core 0's fallback is COMPUTE, never a wait
  [D].

**The brief's §12 list, item by item, under I1–I3:**

| §12 concern | where it lands | verdict |
|---|---|---|
| event ordering | every observable event of the blitter (a D word visible, BZERO/BBUSY changing, BLIT raised) happens at a flush clock or at the slot stream's own clock (BBUSY, the end instant — item 4, F-D4); the ordering among them is the serial model's because Core 0 lands prefixes in flush-clock order | preserved [D] |
| register visibility | BBUSY and BZERO: BBUSY is the slot stream's (Core 0's, per clock); BZERO is landed at the first DMACONR read of a blit (item 3) from the prefix up to that read — the same value the serial model shows, because the prefix's words ARE the serial model's words up to that clock | preserved [D] |
| memory visibility | a D word is in chip RAM by the clock of any read of it (item 1: materialised to the reader's clock) and no earlier than the serial model would have written it MATTERS only to a reader — and every reader is item 1; a word landed EARLY than its serial clock is invisible unless read, and a read is item 1 (a word landed early could be overwritten by a foreign write that the serial model would have applied BEFORE the blitter's — item 2's destination half — which is why the prefix extent is "not beyond") | preserved under items 1–2 [D] |
| bus ordering | the slot stream (claims, denials, BLTPRI) stays on Core 0 per clock (R0490 `:551–554`, Class A); no bus cycle moves | preserved [D] |
| interrupts | BLIT (INTREQ bit 6) is raised at the end instant, which is the slot stream's (F-D4) — Core 0's clock; item 4 lands the whole run before presenting it | preserved [D] |
| exceptions | none originate in the blitter; a CPU exception during a blit changes no blitter input except through a register write (item 5) | n/a [D] |
| DMA | the disk's, audio's, bitplane's and sprites' reads and writes of chip RAM are item 1 / item 2 events against the pending ranges — the address test is the flush trigger (F-D2's strided rectangle or bounding box) | preserved under the address test [D] |
| same-cycle interactions | a read and the blitter's write in the same colour clock: the serial model orders them by the thirteen-stage order (R0485 §3); item 1's "to the reader's clock" lands the prefix INCLUDING that clock's D slot if it precedes the read in the stage order — Core 0 knows the order because it runs the clock | preserved [D] |
| read-after-write | item 1 (foreign reader of D), item 7 (self) | preserved [D] |
| write-after-write | item 2's destination half: a foreign write into the pending D range — the serial model's order is blitter-then-foreign if the D slot precedes the write; the D form lands the prefix to the writer's clock, so the foreign write lands after, as in the serial model | preserved [D]; its RATE unmeasured (§3.4) |
| read-modify-write | the CPU's RMW on a word in the pending D range is a read (item 1) then a write (item 2's destination half) — two flushes, both exact | preserved [D] |
| self-modifying code | the CPU executing from a region the blitter writes: the instruction fetch is a read (item 1) — the CPU fetches what the serial model would have had in RAM by that clock | preserved [D] |
| CPU/chipset races | the beam race (F-D2, blitter → bitplane at 8 clocks) is item 1; the DMACONR poll race (F-D3) is item 3 | preserved [D]; cost §3.1 |
| observable intermediate state | the one-word destination pipeline at a restart or reset (items 5, 8): the latched word never reaches RAM, the pointers stand — Core 0 applies the same suppression when landing | preserved [D] |

**Where the argument is a proof and where it is not.** I1–I3 and the
table are derived from R0490's flush-set argument, which is itself a
[D]-class argument about the model — not a test. R0490 §5 `:1007–1009`
says what would test it: "whether a run-granular blitter's exactness
holds under every blit shape (the instrument for that is R0484's
per-step hash, to be run when a design exists)". The same instrument
tests the D form: a per-step hash of the machine state under the D form
against the serial model, over the five R0490 windows and the adversarial
cases below. It is a design release's Gate 4, not this document's.

### 2.2 The presentation worker

**The construction** (R0493 §2.4; the execution document's Sec. 7, 18.2
as R0491 read them). Core 0 publishes each Display Representation line at
`hpos == 0` and copies it into a queue slot within its 64 µs lifetime
(ADR-0037 C3 — the copy is Core 0's, ≈ 3.6 KB a line); Core 1 drains the
queue into the framebuffer's back half (the 1,280 stores a window line,
the LUT), cleans that half (ADR-0052 A1.1's rule, keyed on the parity it
presents) and posts the flip at the field boundary Core 0 signals; the
audio sink's tap stays Core 0's (B2, synchronous in the clock), its
segment producer moves to Core 1 (B4's `audio_drain_cb`), the ring being
the hand-off already. The governor's deadline arithmetic and throttle
wait stay on Core 0 (they hold Amiga time — ADR-0052 D1).

**Determinism of the machine: untouched by construction.** The worker
reads the queue (copies), the ring (copies) and writes the framebuffer
and the DMA segments — none of which any machine participant reads
(R0491 §3.3: the mixed pair "is no machine register"; §3.8: "nothing in
the machine reads what the sinks produce"). Every §12 concern is
therefore vacuous for the machine's history [D]. What remains is the
PLATFORM's own determinism — the same bytes presented at the same
presentations — with two clauses:

- **The line clause.** C3's contract: the pointers are valid until the
  next line boundary. Core 0's copy into the queue must complete inside
  that window; it does today (the shipped `fb_on_line` finishes its
  1,280 stores inside the line — B1 costs 6 points, not a stall), and a
  3.6 KB copy is less work than the 1,280 stores it replaces on Core 0.
  The queue's depth bounds how far Core 1 may lag: with N slots, Core 1
  may be up to N lines behind before Core 0 must either stall (never —
  Sec. 6.1) or drop a line (degrade output). A dropped line is a visible
  artefact; the depth is the design parameter and the field (312 lines)
  its natural upper bound. [D]
- **The flip clause.** A1.1: the flip presents only what is in RAM — the
  clean of the presented half precedes the post. On two cores the clean
  is Core 1's (it wrote the half) and the flip's post must follow Core 1's
  clean of THAT half: a per-half completion flag Core 1 sets after its
  `dsb`, which Core 0 reads at the field boundary. If Core 1 has not
  finished the half when Core 0 reaches the field boundary, Core 0 does
  not wait (Sec. 6.1) — it presents the previous half again (a dropped
  field), a two-field event under LACE (ADR-0058 A2's pair). [D]

The presentation worker is therefore deterministic for the machine and
deterministic for the picture UP TO the drop rate — the fraction of
fields Core 1 misses — which is the cost bound H owes and cannot give
(§3.5).

## 3. The adversarial cases (brief §13), and what survives

Each of the brief's fourteen named cases, applied to both candidates,
with the strongest counterexample this record can build for each and
the verdict.

### 3.1 The blitter — the nine cases that are flush items

| §13 case | the strongest instance in the record | flush item | survives? |
|---|---|---|---|
| maximum dependency density | the heavy phase's DMACONR poll: 1,015 reads a frame, 10.2 a blit, up to 195 of them flushing (F-D3) — every ≈ 41 clocks inside a busy blit (R0493 §2.1) | 3 | yes: each flush lands the prefix to that read; a worker already ahead makes each adopt a copy of ≤ 1/10 of a blit; a late worker makes it a compute — exactness either way [D]; cost: ≤ 195 joins a frame |
| immediate register feedback | a BLTSIZE write while busy (restart) — 0.00 measured on all five windows (item 5's rate) | 5 | yes: materialise to the restart clock, suppress the latched word, pointers stand — the same rule as the same-core run [D]; the worker's remaining output is discarded, a new snapshot taken |
| back-to-back observable accesses | the KS boot's tight poll, ≈ 23 DMACONR reads a blit (R0490 `:513–515`), and the two-transitions-in-one-step case (BZERO set and cleared inside one step, 48.0 a frame on heavy, `:600–614`) | 3 | yes: two reads in one step are two flushes at two clocks; the prefix rule is per clock, not per step [D] |
| interrupts arriving at the boundary | BLIT raised at the end instant while the CPU is mid-instruction; the handler's first read of the result | 4 | yes: item 4 lands the whole run BEFORE BLIT is presented; the handler reads landed words [D] |
| DMA contention | the beam race: a bitplane fetch of a D word 8 clocks after its write (F-D2, KS boot line mode, 14 events in 1,000 frames) | 1 | yes for exactness: the fetch is item 1, the prefix landed to its clock; the WORKER's contribution here is nil (the word is needed 2.26 µs after its serial write clock — Core 0 computes it if the worker has not, §3.2) [D] |
| memory ownership changes | a BLTxPT write mid-blit (a register write while busy) | 5 | yes (as immediate register feedback) [D] |
| same-cycle CPU/chipset interactions | a CPU read of a D word in the same colour clock as its D slot | 1 | yes: the stage order decides; Core 0 runs the clock and lands the prefix including or excluding that slot accordingly [D] |
| repeated observation of supposedly deferred state | the DMACONR poll again — R0490's own worry ("a deferred blitter cannot know that BZERO has cleared without having done the per-slot work that clears it") | 3 | yes: after the first flush finds BZERO 0 the remaining reads of that blit observe BBUSY only (the slot stream's) — 843–891 of 896–939 busy reads on heavy (F-D3) [D] |
| pathological short temporal windows | a blit of one word, read immediately: the run IS its first flush | 1/3/4 | yes: compute-or-adopt degenerates to compute; a hand-off was paid for nothing — a cost case, exact [D] |

### 3.2 The blitter — the two cases I3 excludes

| §13 case | why it cannot arise | verdict |
|---|---|---|
| worst-case branch paths | the worker has no branch that affects the machine: it computes from the snapshot and writes private memory; Core 0's COMPUTE fallback is the same code path the same-core run would take | excluded by I3 [D] |
| self-modifying code (as a worker hazard) | the worker executes no guest code; the guest's self-modification is a CPU write into chip RAM, item 2 or an ordinary write | excluded by I3 [D]; the guest-side case is §12's row above |

### 3.3 The blitter — the three cost cases

| §13 case | the bound, and what it needs | verdict |
|---|---|---|
| insufficient temporal slack / cross-core communication overhead | the first flushing observer at one grant interval after BLTSIZE (≈ 1.7 µs at the MEAN cadence, R0487 `:242`; no floor in the record) against the hand-off (40–200 ns [E] each way) plus the worker's wake-up from `wfe` (**no figure in the record**, F-D7) plus one word (≈ 0.1 µs board [E]) — if the worker is late Core 0 computes: exact, and the hand-off is lost | exactness survives; the LATE FRACTION is the bound G asked for and H cannot give: it needs a released core (§4) |
| HAL-induced synchronisation | none: the D form adds no HAL boundary (the flush set is machine-internal bar the /KBRST reset, item 8 — R0491 §3.1); Sec. 6.1 forbids the wait | survives [D] |
| cache/coherency effects, false sharing | the snapshot (≤ 192 A words + registers) and the result (192 D words) cross L2 once each per blit; the A72 cluster is coherent, so no maintenance is owed for a core-to-core buffer [I]; false sharing arises only if the result buffer shares a cache line with state Core 0 writes per clock — a layout rule for the design (64-byte alignment of the hand-off buffers) [D] | survives on layout; cost unmeasured [E] |

### 3.4 The blitter — the one measurement H can specify without a second core

**A foreign write INTO a pending range (item 2, both halves).** R0490's
instrument recorded RAW and WAR pairs by last-writer/last-reader per
word, never "was the blitter's run pending at this write" (`:1013–1015`).
The instrument H specifies: at each BLTSIZE, record the run's A/B/C source
spans and D span (F-D2: strided rectangles for area mode from the
pointers, modulos, width and height; a bounding box for line mode); at
each chip-RAM write by any participant other than the blitter while
`blt_busy` is set, test the address against the pending spans and count
by (writer, span, offset from BLTSIZE in clocks); print per window the
count per frame and the minimum offset. Host-side, in `tools/research/`,
on the five R0490 windows. What it answers: item 2's rate — the number of
re-hand-offs a frame the D form pays — which R0493 §2.1 left as
"unmeasured on heavy (below the RAW table's threshold), unbounded on
4-plane". Until it runs, the density case stays open, not failed.

### 3.5 The presentation worker — the cases

| §13 case | instance | verdict |
|---|---|---|
| maximum dependency density | the Kickstart screen's 418 Denise flushes a frame (R0486 §4) — irrelevant: the worker consumes finished lines, 312 a frame whatever Denise did inside them | survives [D] |
| immediate register feedback / back-to-back accesses / interrupts / same-cycle / repeated observation / self-modifying code / branch paths | none reach the worker: it reads copies of finished lines and samples | vacuous [D] |
| DMA contention | the audio DMA engine and the GPU's scan-out read DRAM the worker writes; ADR-0048's regression is the measured warning for a DMA-engine copy path (+fb 115 vs 117/118), attributed (not measured) to a synchronous drain and DRAM traffic — a core reader owes no drain (coherent cluster) but the DRAM term stands | survives for exactness; the cost is the design's to beat, ADR-0048 the bar [M for the regression, E for the transfer] |
| memory ownership changes | the line's lifetime: C3's 64 µs — Core 0's copy into the queue must complete inside it; the shipped `fb_on_line` already does more inside it | survives [D] |
| pathological short temporal windows | LACE: the flip per field pair (ADR-0058 A2) — a missed half costs two fields, not one | survives for exactness; doubles the drop's visibility [D] |
| insufficient temporal slack | a field is ≈ 20 ms and the queue can hold a field; Core 1's work per field ≈ 6 + part of 3 + part of 3 points of Core 0's ≈ 125 — ≈ 1–2 ms of a 20 ms field [I] | survives; the drop RATE needs a released core (§4) |
| HAL-induced synchronisation | the per-half completion flag (Core 1 → Core 0) and the queue's head/tail — two words, no lock, no wait on Core 0 | survives [D] |
| cache/coherency, false sharing | the queue slots and the flag on their own cache lines; the framebuffer halves are already the GPU's and cleaned per half (A1.1) — the clean moves to Core 1 with the writes | survives on layout [D] |
| cross-core communication overhead | one flag write per field, one queue slot per line (3.6 KB) — the queue copy is the cost, on Core 0, replacing the 1,280 stores | survives; the net on Core 0 is the design's measurement |

## 4. The synchronisation requirement, quantified

| candidate | hand-offs | joins | waits | locks | shared state | what is unmeasured |
|---|---|---|---|---|---|---|
| the blitter's D form | one per BLTSIZE (≈ 99 a frame on heavy) plus one per re-snapshot (items 2, 5 — item 5 measured 0.00; item 2's rate unmeasured, §3.4) | one per flush clock: ≤ 195 (item 3) + 99 (item 4) + item 1's D-range reads (F-D2: 14 in 1,000 frames on KS boot; ≥ 36,756 clocks away on heavy — effectively the end instant) a frame | none (Sec. 6.1: compute on a late worker) | none | the snapshot buffer (write-once by Core 0, read by the worker), the result buffer (write-once by the worker, read by Core 0), one "delivered up to word N" counter | the per-join cost (F-D7 [H]; R0487 5.3's [E] 40–200 ns); the worker's wake-up from `wfe` (no figure); item 2's rate (§3.4); the late fraction |
| the presentation worker | one queue slot per published window line (256 a field), one flag per field | none on the machine's side; Core 0 reads the flag at the field boundary | none (a missed half is a dropped field, not a wait) | none | the line queue (N × 3.6 KB), the per-half flag, the ring (already) | the drop rate under load; the net Core 0 saving after the queue copy (ADR-0048's bar) |

**What both need that this track cannot supply.** A second core released
from `boot.S:24–32`'s park loop — the SMP Bring-Up release (execution
document Sec. 21.1, Francesco's trigger, outside the track's exclusions).
With it, the two bounds are one board sitting each: the blitter's late
fraction (count adopts vs computes per flush over the demo's three
phases) and the presentation worker's drop rate (count presented-previous
per 1,000 fields on Workbench and the demo). Without it, H's proof stands
as a proof about the model and the bounds stand as unmade.

## 5. What this establishes, and what it does not

Establishes [D]: the reference semantics for each candidate (the
same-core deferred run under R0490's eight items; the shipped one-core
presentation under C3 and A1.1); the three invariants under which the
blitter's D form is equivalent to it word for word and clock for clock;
the §12 list discharged item by item under those invariants; the §13
cases sorted — nine flush items, two excluded by construction, three cost
cases for the blitter; vacuous, two platform clauses and three cost cases
for the presentation worker; the synchronisation requirement of each in
kind and, where the record allows, in number. Establishes [I]: the
presentation worker's per-field work ≈ 1–2 ms of a 20 ms field.

Does not establish: any measured join, wake-up, late fraction or drop
rate (all need a released core); item 2's rate (the instrument is
specified in §3.4, not built); the exactness of the D form under every
blit shape by test (R0484's per-step hash, a design release's Gate 4);
the net saving on Core 0 of the presentation worker after its queue copy
(ADR-0048's regression is the measured bar it must clear).

Hands to **I** (the decision): the research's answer is unchanged from G
— two conditional workers, neither an implementation recommendation —
and H adds that neither fails on determinism: the blitter's D form is
exact by construction under I1–I3, and the presentation worker cannot
touch the machine's history at all. What stands between each and a
recommendation is a measurement that needs the SMP Bring-Up release,
plus, for the blitter, item 2's rate (a host instrument) and the design
release's per-step-hash test. Whether V0.2 opens the SMP Bring-Up release
to make those measurements possible is Francesco's; the research has no
further argument to make without them.
