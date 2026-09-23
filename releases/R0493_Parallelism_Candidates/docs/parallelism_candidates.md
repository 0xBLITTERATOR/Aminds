# The parallelism candidates — classes A–E on the evidence, with the cost each would pay

**DTP Research Release G (R0493), revision 2 — 2026-09-23** (revision 1
failed its blind review on 6 blocking findings, `docs/gate2_blind_review.md`:
the host window is 250 frames, not 1,000 — the per-blit figure was 4× too
small; a blit has A and D slots only — its length was overstated 2×; the
item-2 counterexample's premise was refuted by the line it cited; the
presentation worker is Class D under ADR-0037's lifetime contract, not C).** Model in
force this session: Fable (read from the session, not assumed; a research
release runs on the main session under the Gate Model Policy — recorded
per rule 14). Evidence classes: **[M]** measured (run and environment
named), **[D]** derived at the line cited, **[I]** inferred, **[E]**
estimated, **[H]** hypothesis; **[C]** a constant read from the code. No
`src/` change, no instrument of its own, no board step: every figure is a
frozen release's, cited to its line; what this release adds is the cost
model of the brief's §11 and §14 applied to F's edges, the seven
architectural forms of §16 examined conceptually, and the class of each
candidate — A–E — with the strongest counterexample each must survive,
handed to H.

Reads: R0492 (the graph: §2.2–2.4, §3, §4, §6), R0491 (§0, §2, §3.3, §3.8,
§4.2–4.4), R0490 (§3.5 `:551–560`, `:704–731`; §3.6 `:741–795`; F-D1–F-D7
`:916–965`), R0487 (§5.3 `:274–283`, §7 `:242`, §8 `:428–478`), R0486 (§2, §4,
T3), R0485 (§6 `:264–304`, E4 `:515–521`, E5 `:522`), the brief §11, §13, §14, §15, §16,
§17 G; ADR-0037 C3 (`0037:491–498`), ADR-0048 (`0048:22–33`), ADR-0052
D1/A1.1, ADR-0058 A2; `PLATFORM_INPUT_MILESTONE_STATE.md:205–206`
(R-PERF1/R-PERF2); `R0484…/docs/gate0_profile.md:38` (the 250-frame
window);
`docs/research/2026-09-21_performance_evaluation.md` §0–§1 (the board's
demo phases and the audio knock-out bound, pre-R0481). A citation pass
was made before review (DTP-3, DTP-6, DTP-9), each repair grepped in the
analysis, the release document and the state file.

## 0. The result in one paragraph

**No Class C candidate exists — not in the machine model and not on the
platform — and two Class D candidates do, both conditional on the SMP
Bring-Up release and each on one more thing.** Of F's three
sparse-observer deferrable edges: Denise's is the shipped same-core form,
whose measured gain came not from deferral — deferral alone COST 1.4 % on
the host (R0486 §2) — but from the quiet-run skip and the fill that a
known run extent allowed; the blitter's per-slot work has no such skip
(every word is real work), so its same-core deferral is **Class B in kind
with no proven same-core gain**, while its **cross-core form is Class D
with a computed bound**: on the heavy phase a blit is ≈ 192 D words over
≈ 28.7 busy steps ≈ 382 clocks ≈ 108 µs of Amiga time (R0490 `:610`; R0487
`:242`'s 13.32 CCK a step), 99.08 a frame (`:319`), ≈ 3.9 µs of host time
each for the per-slot work (11.6 % of 823 ms per 250-frame window, R0485
`:302`; R0484 `:38`) ≈ 20 µs on the board [I], against a first observer —
the DMACONR read — ≈ 11 µs in (F-D3) that needs only BZERO, i.e. the run's
first words, and an end instant at ≈ 108 µs by which the whole run must
be landed: a worker handed the frozen run at BLTSIZE has ≈ 5× the time it
needs for the whole blit and ≈ 50× for what the first read needs; the
≈ 200 hand-offs a frame cost ≈ 0.1–0.2 % of the frame at R0487 5.3's [E]
round trip; the D-word landing stays on Core 0 (R0491 §4.3). The bound is
therefore **up to ≈ 11 host points less the landing and the flush set's
tests, ≈ 8–10 % of the heavy phase [I]**, conditional on the SMP release,
a measured join (F-D7 [H]) and H's bounds on two counterexamples — the
beam race's 8 clocks ≈ 2.26 µs against the worker's wake-up, and a foreign
write INTO a pending source range, whose rate R0490 did not record (the
measured 4-plane RAW stream lands ≥ 2,897 clocks ahead of a 382-clock
blit, i.e. before the run is armed). Audio's per-slot work is **Class B**
with ≤ 1.3 host points of deferrable mass [I] — too small for any boundary
(E across cores). The platform's presentation work is the **second Class
D**: the draw's 6, the audio sink's 3 and the governor's 3 of R0491 §2 (12
of 135 capacity points on the busy guest [M, board]; ≈ 8.3–9.1 % of the
real workload's speed as a lower bound [I]) touch no machine ownership,
but the Display Representation's pointers are BORROWED for one line —
64 µs — by ADR-0037's lifetime contract C3 (`0037:491–498`: "not an
inter-core work item: the queue that carries a line to a presentation
worker … must copy within the window this contract gives it"), so a Core 1
presentation pipeline needs a publication mechanism — §15's Class D by
definition — and must beat the one measured attempt to take the draw off
Core 0, ADR-0048's DMA line copy, which REGRESSED (+fb 115 against the
direct draw's 117/118, `0048:22–33`) on a synchronous per-line cache drain
a coherent core would not pay. Of the brief's seven forms, four are ruled
out by F's graph, one is shipped (conservative deferral, where a skip
exists), and "one auxiliary worker" is the shape of both D candidates.
**The maximum useful deterministic parallelism the Amiga temporal model
permits, on this evidence, is two conditional workers — one for the
platform's presentation, one for the blitter's per-slot work — neither an
implementation recommendation yet: each waits on the SMP release, and
each on a measurement this track cannot make.**

## 1. The cost model (brief §11, §14), and what it can and cannot be fed

The brief's speedup is

    useful / (useful + synchronisation + communication + waiting
              + serialisation + cache/memory + execution-boundary overhead)

evaluated worst case, and the question is whether the useful work a
candidate moves off Core 0 exceeds what keeping the boundary costs, on
the Raspberry Pi 4. The terms this repository can feed:

| term | what exists | class |
|---|---|---|
| useful work per candidate | host profile shares (R0485 §6: Denise 27.3 %, blitter 14.3 % — of which per-slot ≈ 11.6 [M for the symbols], audio 9.4 — of which deferrable ≤ 1.3 [I: 9.4 − `aud_tick`'s 8.1, which is "mostly" the countdown, R0490 `:756`, `:790–791`], bitplane 11.2, CPU ≤ 10.5, tick + IPL 8.8, `enter_one_cck` 7.4); 823 ms of host time per 250-frame window on the heavy phase (R0485 `:302`, R0484 `:38`); board capacity points for the platform's work (R0491 §2: 6 / 3 / 3 of 135) | [M, host] / [M, board] |
| the board's speed on the real workload | 1.15–1.26× unpaced with both sinks (R-PERF1, pre-R0483); the demo's heaviest phase 0.87× at R-PERF1's sitting, ≈ 1.0× after R0484 [E, host projection through the ≈ 5.2 proxy — R0485 6.2]; ratio 100, 98, 98, 98, 101, 106 at t = 185–210 s on the 2026-09-22 sitting (`capture3_demo.txt:3` — the 106 is the catch-up sprint R-PERF2 records) | [M, board] / [E] |
| synchronisation + communication (the join) | **unmeasured** — F-D7 [H]; R0487 5.3's [E]: an A72 cross-core hand-off of the order of tens to a hundred nanoseconds each way | [E] |
| waiting | zero by construction under Sec. 6.1 (Core 0 never waits; compute-or-adopt falls back) — the cost moves into "serialisation": the same-core path taken when the worker is late | [D] |
| serialisation | the same-core B form's cost when adopted late: the full per-slot work, plus the hand-off already paid | [D] |
| cache / memory | the four A72 cores share L2 and DRAM with the VideoCore (R0491 §4.4); the board is L1-resident on the R0375 stage (`ipc_x100` 190–204, misses rounding to zero — the transfer to the demo workload [I], R0491 §4.4); a worker's inputs and outputs cross L2 — cost unmeasured, owner the SMP release's coherency protocol (Sec. 13); the one measured attempt to move the draw off Core 0 by another agent (a DMA engine, ADR-0048) regressed on a synchronous per-line `dc cvac` drain and doubled DRAM traffic (`0048:22–33`) | [M, board] for the R0375 residency and ADR-0048's regression; the crossing [E] |
| execution-boundary overhead | the flush set's implementation cost — the address test against the pending D range on every foreign RAM access (F-D2: a strided rectangle or a bounding box), the DMACONR test, the register-write test — **unmeasured**; R0486 §2 measured the analogous per-clock bookkeeping for Denise at 1.4 % `busy_real` on the host | [M, host] for the analogue; the blitter's [E] |

Two terms are therefore estimates and one is a hypothesis; the brief's
own rule (§11: "never present an estimate as a measurement") governs
every speedup figure below — each is a BOUND under stated assumptions,
tagged [I] or [E], never [M].

## 2. The candidates, one by one

### 2.1 The blitter's per-slot work

**The figures, all from R0490, R0487 and R0485 [M, host] unless tagged.**
Heavy phase: 99.08 blits a frame (`:319`), 1,015 DMACONR reads a frame
≈ 10.2 a blit (`:509`), 843–891 of 896–939 busy reads finding BZERO already
0 (F-D3); blits of ≈ 192 D words over ≈ 28.7 busy steps (`:610`), set up
with BLTCON0, BLTAPTH/L, BLTDPTH/L and BLTSIZE only — A and D, no B or C
pointer written (`:319`) — all with BLTDMOD ≠ 0 and width and height above
1 (F-D2); the blitter's per-slot symbols 11.3–11.6 of its 14.3 host points
(`:713–716`); 13.32 clocks a step on this phase (R0487 `:242`); 823 ms of
host time per 250-frame window after R0484 (R0485 `:302`; the window
`R0484…/gate0_profile.md:38`). Derived [I]: a blit ≈ 28.7 × 13.32 ≈ **382
clocks ≈ 108 µs** of Amiga time (consistent with 192 words × 2 slots =
384); per-slot work ≈ 0.116 × 823 ms / (99.08 × 250) ≈ **3.9 µs of host
time per blit**, ≈ 20 µs on the board through the ≈ 5.2 proxy; the first
DMACONR read lands ≈ 1/10 of the way in ≈ **11 µs** [I from 10.2 reads a
blit spread over it]; the worker's throughput requirement ≈ 99 × 20 µs =
2 ms per 20 ms frame ≈ 10 % of one core.

**Same-core, run-granular (Class B in kind; gain unproven).** R0490 §3.5
establishes the eight-item flush set and the end instant from the slot
stream alone (F-D4) — and does NOT establish that a run-granular form is
exact under every blit shape (`:1007–1009`: the instrument for that is
R0484's per-step hash, "to be run when a design exists"). What it does NOT establish is a
same-core gain, and R0486 §2 says why none should be assumed: deferral
alone cost 1.4 % `busy_real` on the host for Denise; the gain came from
the quiet-run skip and the fill, which need identical periods — the
blitter has none (every word is a minterm on real data; the fill is
inline in `blt_area_word`, R0490 §5 `:1009–1011`). A same-core blitter
history would be built and paid for with nothing to skip. **Class B,
recorded; not a design candidate on the same core.**

**Cross-core (Class D).** The shape is R0491 §4.3's compute-or-adopt: at
BLTSIZE Core 0 freezes the run's inputs (the live registers, unchanged
during the run by item 5; the A/B/C words at their slots; the obtained-
slot sequence — R0490 `:704–708`), a worker computes the D words and
BZERO, Core 0 adopts them at each flush clock if present and computes
the remainder itself if not. Worst-case terms:

- **useful work** ≈ 20 µs (board) per blit of per-slot work ≈ 11.6 host
  points on the heavy phase, LESS the D-word landing, which Core 0 does at
  the flush (R0491 §4.3, "Core 0 landing them in chip RAM") — 192 stores a
  blit, part of `blt_area_word`'s 7.1 points, not isolated [E for the
  split]; the worker's result is complete before any flush needs the
  whole of it: the first observer, the DMACONR read at ≈ 11 µs, needs only
  BZERO — cleared by the first non-zero D word (R0490 D3 step 7, F-D3) —
  which the worker has within its first microsecond; the end instant at
  ≈ 108 µs needs the whole run, which the worker finishes at ≈ 20 µs plus
  the hand-off [I: an expected-case figure, see the worst case below];
- **communication** ≈ two transfers per blit at R0487 5.3's [E] tens to a
  hundred nanoseconds each way — ≈ 200 hand-offs a frame ≈ 20–40 µs of a
  20 ms frame ≈ 0.1–0.2 % [E];
- **waiting**: none (Sec. 6.1); **serialisation**: the same-core path on a
  late worker, plus the hand-off already paid — the WORST case, which the
  brief's §11 makes the governing one: if the worker is late at every
  flush, the D form is the B form plus 0.1–0.2 % (R0491 §4.3: "never
  cheaper than B in the worst case and pays a hand-off in every case").
  The expected-case bound below holds only as far as H bounds the late
  fraction;
- **execution-boundary overhead**: the flush set's tests — the address
  test on every foreign chip-RAM access against a strided rectangle or a
  bounding box (F-D2), the DMACONR test, the register-write test — cost
  unmeasured [E]; the Denise analogue was 1.4 % (R0486 `:54–55`);
- **cache/memory**: the run's inputs (≤ 192 A words + the registers) and
  outputs (192 D words) cross L2 once each per blit [D from the counts;
  cost E]; the A72 cores are coherent within the cluster, so no `dc cvac`
  of ADR-0048's kind is owed for a core-to-core hand-off [I — the
  execution document's Sec. 13 owns the protocol];
- **Sec. 10 of the execution document** (R0491 §4.3's open point): the D
  words are derived output crossing into the authoritative domain at the
  flush clock — a deterministic, clock-stamped machine boundary, but not
  Sec. 10's proposed scanline. G's reading: Sec. 10's rule is satisfied in
  KIND (a deterministic event boundary) and its scanline grain governs
  EXTERNAL events, which the D words are not; that reading is the
  execution document's ADR's to confirm (I).

Speedup bound on the heavy phase [I, expected case]: Core 0's time falls
by up to ≈ 11 host points minus the landing minus the tests (≈ 1–2 points
by the Denise analogue) minus the hand-offs (≈ 0.2) — **≈ 8–10 host points,
≈ 8–10 % of the phase**, where the board holds ≈ 0.98–1.0× with a catch-up
sprint to 106 (`capture3_demo.txt:3`: 100, 98, 98, 98, 101, 106; R0485
6.2 [E]). Worst case: a loss of ≈ 0.2 %. The expected case is the margin
benchmark 1 lacks on this demo; the worst case is what the design must
be shown not to be.

**Two counterexamples, for H (brief §13):**

1. **The beam race.** F-D2: a bitplane fetch reads a D word 8 clocks ≈ 2.26
   µs after the blitter wrote it (KS boot, line mode). Under item 1 the run
   is materialised to the reader's clock; for a worker that means the D
   word must be joined within 2.26 µs of ITS write clock — and for the
   first words of a blit, within 2.26 µs plus a few slots of the hand-off.
   The hand-off estimate fits; the worker's wake-up from `wfe` does not
   have an estimate (F-D7: "no measured figure for a core-to-core hand-off
   on this platform exists"). If the worker is asleep, Core 0 computes
   (compute-or-adopt) and the D form degrades to the same-core B form for
   that blit — correct, and a loss of the hand-off. The bound H owes is
   the fraction of blits whose first observer falls inside the wake-up.
2. **A foreign write INTO a pending source or D range (item 2) —
   unmeasured.** R0490 `:504` records cpu → blt RAW 3,255 a frame on
   4-plane with a MINIMUM distance of 2,897 clocks: every measured write
   lands ≥ 2,897 clocks before the blitter reads it — before a 382-clock
   blit is even armed — so none of those 3,255 is a write into a pending
   run, and no re-hand-off follows from them. What would force a
   re-hand-off (a write into a range the frozen run has not yet fetched,
   or into its D range) is exactly what R0490 §5 lists as not recorded
   (`:1013–1015`: "the rate of a foreign write INTO a pending blit's D
   range … not recorded by the instrument"). H owes the measurement — an
   instrument that stamps every chip-RAM write against the pending run's
   ranges while a blit is busy — before any re-hand-off rate can be put
   against the ≈ 0.1–0.2 µs [E] each would cost. Until then the density
   case is open, not bounded.

**Class: D** — a new boundary (the SMP release), a new representation
(the frozen run and its adopt), and two bounds H must supply. Not E: the
cost model finds a credible ≈ 8–10 % of the heavy phase in the expected
case, the worst case is a bounded small loss, and neither counterexample
is fatal on its face — one is a wake-up bound, the other an unmade
measurement. Not an implementation recommendation (brief §14): the path
to a measurable improvement runs through a release this track excludes
and a join this repository has never measured.

### 2.2 Paula audio's per-slot work

**Same-core (Class B).** R0490 §3.6: exact under the seven-item flush set,
deferrable to the 64-clock sample; useful work ≤ 1.3 host points (9.4
total [M, host], of which `aud_tick`'s 8.1 is "mostly" the per-clock
countdown R0481 made cheap — R0490 `:756`, `:790–791`: "M for the shares,
I for the split" — so 1.3 is an upper bound on the deferrable mass [I]).
Gain bounded above by ≈ 1.3 points minus the tests — below the
ladder's ±1-point resolution on the board [I]. **Not worth a design**;
recorded as B because the ownership exists.

**Cross-core (Class E).** The useful work per sample-run — ≤ 1.3 % of 3.29 ms
of host time a frame / 1,106.6 samples — is ≤ 0.039 µs of host time per
sample ≈ 0.2 µs on the board [I], of the same order as R0487 5.3's [E]
round trip; the ≈ 41 ms of OUTPUT slack behind B2 (R0491
§3.3) would let a producer be late, but the machine's mix must exist at
the sample clock (no production slack), so the worker would have to be a
whole-sample-run-ahead pipeline with the seven flush items as its
invalidations — the flush rate ≈ 9.5–16 a frame on the demo (R0490
`:768–770`) is low, but the work is too small to pay any boundary.
**Rejected (E)** on the performance analysis — the total mass, ≤ 1.3
points, is below the ladder's resolution whatever the per-sample ratio —
not on determinism.

### 2.3 Denise beyond the line

**Same-core, per line: shipped (Class B, measured).** R0446/ADR-0054 D1:
the pending run and landing log, the frontier moving 314 times a frame on
the demo, 418 on the Kickstart screen (R0486 §4). Nothing further to gain
on the same core inside the line; the line's own fragmentation on real
software is small (T3: at least 310 of 312 lines one whole run on the two-plane heavy
phase, 305 on four-plane — R0486 `:212`).

**Beyond the line (Class D).** A band- or field-granular Display
Representation would let the run span lines — an Aminds-architectural
change to ADR-0037 D5, not a HAL matter (R0491 §3.2). What it would buy:
the per-line flush and publication (the line boundary's own cost —
R0486 `:54–55`'s 1.4 % is the per-clock bookkeeping, not the flush; the
flush's cost per line is not isolated in the record) minus a larger
state and a coarser publication that ADR-0037 D5's Gate 2 already weighed
against a frame ("state size, frame-rate coupling", `0037:500–508`). The
useful work does not grow with the run's length — Denise's per-clock
pipeline is the same per pixel however the run is bounded — so the gain
is the per-line overhead alone, unmeasured, and the D form's cross-core
half inherits every objection of 2.1 with a smaller mass per unit of
slack. **Class D on the representation; not recommended** — the
measurement that would justify it (the per-line flush's cost) is cheap to
make on the host and should precede any design; recorded for I as a
machine-model option, not a parallelism one.

### 2.4 The platform's presentation work (Class D)

R0491 §3.8: the display sink's stores (1,280 a window line), the audio
sink's tap and the governor's flip and clean run synchronously inside the
colour clock or after the step, on the same core, and nothing in the
machine reads what they produce. Useful work: **6 + 3 + 3 = 12 of 135
capacity points on the busy guest [M, board, R0467's ladder]**, a lower
bound of ≈ 8.3–9.1 % of the real workload's speed and ≈ 33–41 % of its
headroom above real time [I, R0491 §0] — of which what can MOVE is less
than 12: the audio sink's tap is the machine's synchronous call (B2) and
stays, its producer (the segment refill) can move; the governor's
deadline arithmetic and throttle wait hold Amiga time and stay on Core 0,
its flip round-trip and clean can move; the draw's 6 can move whole [D;
the split unquantified].

**Slack** — corrected against ADR-0037's lifetime contract C3
(`0037:491–498`, mirrored at `am_chipset.h:2853–2859`): the Display
Representation's pointers are BORROWED and valid only until the machine's
next line boundary, **64 µs**; a consumer holding them across it reads a
buffer being rewritten; "the Display Representation is the machine's
STATE, not an inter-core work item: the queue that carries a line to a
presentation worker, its depth and its copy discipline belong to the
Platform Output ADR, which must copy within the window this contract
gives it." So the draw's slack is one line, not one field — the field
(≈ 20 ms) bounds the FLIP, the output queue (≈ 41.6 ms, C-AD1) bounds the
sound — and the candidate needs a **publication mechanism**: a line queue
into which Core 0 copies the Representation (≈ 3.6 KB a line: `units` ×
(2 + 1 + 1) bytes, `am_chipset.h:2861–2866`, 908 periods on a PAL line)
within 64 µs, or a Representation whose lifetime contract is changed.
That is §15's Class D by definition ("requires a new architectural
boundary, representation, or publication mechanism"), and it is where F
placed this edge (R0492 §2.4, its fourth row).

**Cost terms.** Communication: the copy into the queue — 3.6 KB a line at
Core 0 (Core 0 keeps a per-line cost, smaller than the 1,280 framebuffer
stores it sheds) [D]; Core 1 reads the queue from L2 and does the 1,280
stores and the clean. Synchronisation: the queue's depth and the flip's
field boundary — the governor's already. Cache/memory: **the one measured
precedent is a regression** — ADR-0048's R0440 DMA line copy (`0048:22–33`)
moved the framebuffer write off Core 0 to a DMA engine and read +fb 115
against the direct draw's 117/118: "the DMA line-copy did not remove the
display cost; it added to it", attributed (analysis, not measured) to a
synchronous per-line `dc cvac` drain of a DRAM-backed staging buffer and
the doubled DRAM traffic. A Core 1 reader differs in the one respect that
matters — the A72 cores are coherent within the cluster, so no drain is
owed for a core-to-core queue [I] — but the DRAM traffic term stands (the
framebuffer is written once either way; the queue adds 3.6 KB a line of
L2 traffic), and the regression is the strongest counterexample this
candidate must beat on the board, not the field deadline. Determinism:
untouched by construction — the worker reads a copy, never the machine's
state, and the picture and the sound are the same bytes drawn later;
Sec. 6.1's degrade-output rule is met trivially.

**Speedup bound** [I]: up to the movable part of 12 points of 135 on the
busy guest (≈ 10 of ≈ 125 on the real workload) minus Core 0's queue copy
minus the queue's L2 traffic — an expected case of a few points to ≈ 9;
worst case, ADR-0048's shape: a net loss of 2–3 points. **Class D**, with
a credible path (a coherent core instead of a DMA engine, a copy discipline
inside 64 µs) and a measured precedent against it; conditional on the SMP
Bring-Up release and on the Platform Output ADR that C3 already names as
the owner of the queue. **Counterexamples for H:** ADR-0048's regression,
re-derived for a core reader; and the flip's clean under ADR-0052 A1.1 and
the interlace pair (ADR-0058 A2) — a presentation worker that misses a
field presents the previous one (Sec. 6.1), a two-field event under LACE;
H owes both bounds.

### 2.5 The rest (Class A, restated)

The CPU (R0487 §8), Agnus's grid and arbitration, the blitter's slot
stream, the Copper, the sprites, the interrupts, the register paths, the
bitplane claim: immediate causal on the historical constraints; no
candidate. The disk, the serial port and the CIAs: Class B in kind,
declined on mass by R0490 (§3.7–3.9). Input: the keyboard's per-field
visibility is a Platform Input matter (R0491 §3.5), not a parallelism one.

## 3. The seven forms of the brief's §16, examined

| form | what the graph says | verdict |
|---|---|---|
| 1. conservative temporal deferral | the same-core B forms: Denise's shipped and measured (R0446 — the gain from the skip and the fill, not the deferral, R0486 §2); the blitter's has nothing to skip (2.1); audio's too small (2.2) | **the form the evidence supports where a skip exists** — already the project's method (R0485 E4: of the thirteen mechanisms three defer, six skip, two reorder, two are events) |
| 2. one auxiliary worker | for the platform: the presentation worker (2.4, D — a line queue under C3, ADR-0048's regression to beat); for a machine participant: the blitter's compute-or-adopt form (2.1, D — ≈ 8–10 % of the heavy phase in the expected case, H's two bounds) | **the shape of both D candidates** — the only form with a credible path to a measurable gain on the board, and neither yet a recommendation |
| 3. temporal pipeline | the blitter's D form IS this shape (freeze → compute → adopt, one run ahead); audio's version fails the cost test (2.2) | the blitter's, under form 2; audio's not recommended |
| 4. CPU / chipset domain separation | R0487 §5: distance zero one way and one clock the other, exercised at one grant per 6.11 clocks on the heavy phase (`:242`), with ≥ 26.8 % of the phase's clocks stolen by Agnus claimants while a CPU access is pending (`:456`); fails on distance and density | **ruled out — historical** |
| 5. limited multi-domain execution | every chipset participant's edges to the centre are per clock or per slot (R0492 §2.1); no domain has a boundary coarser than a run between observations, and only three participants have that | ruled out beyond form 2 |
| 6. CPU-internal decomposition | R0487 §6: the atomic instruction handler collapsed the CPU's internal time; nothing left to decompose without re-creating it | **ruled out — Aminds-architectural by design, historical in what it renders** |
| 7. broader deterministic multicore | "do not optimise for using all four cores" (§16); the graph offers one worker's worth of independent work outside the machine and none inside | ruled out on the evidence |

## 4. What this establishes, and what it does not

Establishes [D from A–F's [M]/[D], with the bounds [I]/[E] as tagged]:
the class of every candidate — Denise B (shipped) and D beyond the line
(a representation question, not recommended); the blitter's per-slot work
B in kind on the same core with no proven gain (R0486 §2) and **D across
cores** (≈ 10 % of the heavy phase at the estimate; two bounds for H); audio B (too small) and E across cores; the presentation work
**D** (a line queue under ADR-0037 C3; ADR-0048's regression to beat;
conditional on the SMP release and the Platform Output ADR); everything
else A or declined. The seven forms: one shipped, one the shape of both D candidates (one
auxiliary worker — for presentation, for the blitter), five ruled out or
not recommended. The answer to
§14's question — *does the temporal model provide enough independent
useful work for parallel execution to beat the cost of the boundary on
the Raspberry Pi 4?* — is **conditionally yes, twice — for the platform's presentation work (D:
the SMP release, a line queue under C3, ADR-0048's regression beaten) and
for one machine participant, the blitter (D: the SMP release, a measured
join, H's two bounds) — and no for everything else; no candidate is an
implementation recommendation on this evidence.**

Does not establish: any measured join latency (H, conditional on the SMP
release); the flush set's implementation cost for the blitter (a host
measurement H or a design release can make); the per-line flush's cost
for Denise (same); the presentation worker's frame-drop bound (H); the
performance of any form on the board.

Hands to **H** (the adversarial pass on the two D candidates — the
blitter's against the eight flush items, the beam race's wake-up bound,
the unmeasured rate of a write into a pending range (an instrument to
build), self-overlap, a mid-blit register write, the gate closing; the
presentation worker against ADR-0048's regression re-derived for a core
reader, C3's 64 µs copy window, the flip's clean and the interlace pair —
and the determinism argument of brief §12 for each), and **I** (the
decision: the research's answer is two conditional workers, neither a
recommendation yet; both need the SMP Bring-Up release, Francesco's to
open for V0.2; the presentation worker needs the Platform Output ADR C3
names; the blitter's needs H's bounds and a measured join).
