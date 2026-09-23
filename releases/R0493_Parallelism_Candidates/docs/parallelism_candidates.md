# The parallelism candidates — classes A–E on the evidence, with the cost each would pay

**DTP Research Release G (R0493), revision 1 — 2026-09-23.** Model in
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
`:916–965`), R0487 (§5.3 `:274–283`, §8 `:428–478`, E5), R0486 (§2, §4,
T3), R0485 (§6 `:264–300`, E5 `:522`), the brief §11, §13, §14, §15, §16,
§17 G; `PLATFORM_INPUT_MILESTONE_STATE.md:205–206` (R-PERF1/R-PERF2);
`docs/research/2026-09-21_performance_evaluation.md` §0–§1 (the board's
demo phases and the audio knock-out bound, pre-R0481). A citation pass
was made before review (DTP-3, DTP-6, DTP-9), each repair grepped in the
analysis, the release document and the state file.

## 0. The result in one paragraph

**One Class C candidate exists on the platform, one Class D candidate in
the machine, and nothing else survives the cost test.** Of F's three
sparse-observer deferrable edges: Denise's is the shipped same-core form,
whose measured gain came not from deferral — deferral alone COST 1.4 % on
the host (R0486 §2) — but from the quiet-run skip and the fill that a
known run extent allowed; the blitter's per-slot work has no such skip
(every word is real work), so its same-core deferral is **Class B in
kind with no proven same-core gain** (R0486 §2's finding transfers: a
history built and not exploited costs, R0490 `:713–716` gives the mass —
≈ 11.6 host points — not the gain), while its **cross-core form is Class
D with a computed bound that is NOT small**: on the heavy phase a blit is
≈ 192 D words over ≈ 28.7 busy steps (R0490 `:610`), 99.08 blits a frame
(`:319`), ≈ 0.96 µs of host time each for the per-slot work (11.6 % of 823
ms per 1,000 frames, R0485 `:302`) ≈ 5 µs on the board [I], against a blit
that lasts hundreds of microseconds of Amiga time and an earliest
observer ≈ 20 µs in (the first DMACONR read, F-D3) — a worker handed the
frozen run at BLTSIZE has two orders of magnitude more time than it needs
before any flush, and the ≈ 200 hand-offs a frame cost ≈ 0.1 % of the
frame at R0487 5.3's [E] round trip; the bound is therefore ≈ 11 host
points removed from Core 0, minus the flush set's tests [I], conditional
on the SMP Bring-Up release, on a measured join (F-D7 [H]) and on the
compute-or-adopt shape (R0491 §4.3), and with two counterexamples H must
bound — the beam race's 8 clocks ≈ 2.26 µs against the worker's wake-up
from `wfe`, and the 4-plane phase's 3,255 CPU→blitter RAW writes a frame
(R0490 `:504`), each a re-hand-off of the frozen run (≈ 1.6–3.3 % of the
frame at the estimate). Audio's per-slot work is **Class B** with ≈ 1.3
host points of deferrable mass (R0490 §3.6) — too small for any boundary
to pay for (E across cores). The **one Class C** is the platform's
presentation work — the draw's 6, the audio sink's 3 and the governor's 3
of R0491 §2 (12 of 135 capacity points on the busy guest [M, board]; a
lower bound of ≈ 8.3–9.1 % of the real workload's speed [I]) — touching no
machine ownership, with ≈ 20 ms (the flip) and ≈ 41 ms (the output queue)
of slack against hand-offs that already exist as memory writes, and
conditional on the SMP release alone. Of the brief's seven forms, four are
ruled out by F's graph, one is shipped (conservative deferral, where a
skip exists), one is the platform's Class C (one auxiliary worker, for
presentation), and the temporal pipeline is the blitter's D form
(freeze → compute → adopt). **The maximum useful deterministic
parallelism the Amiga temporal model permits, on this evidence, is one
presentation worker (C) and one blitter worker (D, conditional on H's two
bounds); the rest of the machine stays on one core.**

## 1. The cost model (brief §11, §14), and what it can and cannot be fed

The brief's speedup is

    useful / (useful + synchronisation + communication + waiting
              + serialisation + cache/memory + execution-boundary overhead)

evaluated worst case, and the question is whether the useful work a
candidate moves off Core 0 exceeds what keeping the boundary costs, on
the Raspberry Pi 4. The terms this repository can feed:

| term | what exists | class |
|---|---|---|
| useful work per candidate | host profile shares (R0485 §6: Denise 27.3 %, blitter 14.3 % — of which per-slot ≈ 11.6, audio 9.4 — of which deferrable ≈ 1.3, bitplane 11.2, CPU ≤ 10.5, tick + IPL 8.8, `enter_one_cck` 7.4); board capacity points for the platform's work (R0491 §2: 6 / 3 / 3 of 135) | [M, host] / [M, board] |
| the board's speed on the real workload | 1.15–1.26× unpaced with both sinks (R-PERF1, pre-R0483); the demo's heaviest phase 0.87× at R-PERF1's sitting, ≈ 1.0× after R0484 [E, host projection through the ≈ 5.2 proxy — R0485 6.2]; ratio 98–101 at t = 185–210 s on the 2026-09-22 sitting (`capture3_demo.txt:3`) | [M, board] / [E] |
| synchronisation + communication (the join) | **unmeasured** — F-D7 [H]; R0487 5.3's [E]: an A72 cross-core hand-off of the order of tens to a hundred nanoseconds each way | [E] |
| waiting | zero by construction under Sec. 6.1 (Core 0 never waits; compute-or-adopt falls back) — the cost moves into "serialisation": the same-core path taken when the worker is late | [D] |
| serialisation | the same-core B form's cost when adopted late: the full per-slot work, plus the hand-off already paid | [D] |
| cache / memory | the four A72 cores share L2 and DRAM with the VideoCore (R0491 §4.4); the board is L1-resident on Core 0 (`ipc_x100` 190–204, misses rounding to zero); a worker's inputs and outputs cross L2 — cost unmeasured, owner the SMP release's coherency protocol (Sec. 13) | [M, board] for the residency; the crossing [E] |
| execution-boundary overhead | the flush set's implementation cost — the address test against the pending D range on every foreign RAM access (F-D2: a strided rectangle or a bounding box), the DMACONR test, the register-write test — **unmeasured**; R0486 §2 measured the analogous per-clock bookkeeping for Denise at 1.4 % `busy_real` on the host | [M, host] for the analogue; the blitter's [E] |

Two terms are therefore estimates and one is a hypothesis; the brief's
own rule (§11: "never present an estimate as a measurement") governs
every speedup figure below — each is a BOUND under stated assumptions,
tagged [I] or [E], never [M].

## 2. The candidates, one by one

### 2.1 The blitter's per-slot work

**The figures, all from R0490 and R0485 [M, host] unless tagged.** Heavy
phase: 99.08 blits a frame (`:319`), 1,015 DMACONR reads a frame ≈ 10.2 a
blit (`:509`), 843–891 of 896–939 busy reads finding BZERO already 0
(F-D3); blits of ≈ 192 D words over ≈ 28.7 busy steps (`:610`), all with
BLTDMOD ≠ 0 and width and height above 1 (F-D2); the blitter's per-slot
symbols 11.3–11.6 of its 14.3 host points (`:713–716`); 823 ms of host
time per 1,000 frames after R0484 (R0485 `:302`). Derived [I]: per-slot
work ≈ 0.116 × 823 ms / 99,084 blits ≈ **0.96 µs of host time per blit**,
≈ 5 µs on the board through the ≈ 5.2 proxy; a blit of 192 D words with
A/B/C/D slots spans several hundred colour clocks ≈ 100–250 µs of Amiga
time [I from the word count; the slot count per blit is not printed —
R0490 §5: "the slot stream's own count (the instrument sees accesses, not
IDLE slots)"]; the first DMACONR read lands ≈ 1/10 of the way in [I from
10.2 reads a blit spread over it].

**Same-core, run-granular (Class B in kind; gain unproven).** R0490 §3.5
establishes exactness under the eight-item flush set and the end instant
from the slot stream alone (F-D4). What it does NOT establish is a
same-core gain, and R0486 §2 says why none should be assumed: deferral
alone cost 1.4 % `busy_real` on the host for Denise; the gain came from
the quiet-run skip and the fill, which need identical periods — the
blitter has none (every word is a minterm on real data; the fill is
inline in `blt_area_word`, R0490 §5 `:1006–1007`). A same-core blitter
history would be built and paid for with nothing to skip. **Class B,
recorded; not a design candidate on the same core.**

**Cross-core (Class D).** The shape is R0491 §4.3's compute-or-adopt: at
BLTSIZE Core 0 freezes the run's inputs (the live registers, unchanged
during the run by item 5; the A/B/C words at their slots; the obtained-
slot sequence — R0490 `:704–708`), a worker computes the D words and
BZERO, Core 0 adopts them at each flush clock if present and computes
the remainder itself if not. Worst-case terms:

- **useful work** ≈ 5 µs (board) per blit ≈ 11.6 host points on the heavy
  phase removed from Core 0 [I] — the whole per-slot mass, because the
  worker's result is complete long before any flush: the earliest
  observer is the first DMACONR read ≈ 20 µs in (1/10 of ≈ 200 µs) and the
  worker needs ≈ 5 µs [I];
- **communication** ≈ two transfers per blit at R0487 5.3's [E] tens to a
  hundred nanoseconds each way — ≈ 200 hand-offs a frame ≈ 20–40 µs of a
  20 ms frame ≈ 0.1–0.2 % [E];
- **waiting**: none (Sec. 6.1); **serialisation**: the same-core path on a
  late worker — which the timing above makes rare [I], and which is the
  case H must bound;
- **execution-boundary overhead**: the flush set's tests — the address
  test on every foreign chip-RAM access against a strided rectangle or a
  bounding box (F-D2), the DMACONR test, the register-write test — cost
  unmeasured [E]; the Denise analogue was 1.4 % (R0486 `:54–55`);
- **cache/memory**: the run's inputs (≤ 192 × 3 source words + registers)
  and outputs (192 D words) cross L2 once each per blit [D from the
  counts; cost E].

Speedup bound on the heavy phase [I]: Core 0's time falls by ≈ 11.6 host
points minus the tests (≈ 1–2 points by the Denise analogue) minus the
hand-offs (≈ 0.2) — **≈ 9–10 host points, ≈ 10 % of the phase**, where the
board holds ≈ 0.98–1.0× (`capture3_demo.txt:3`; R0485 6.2 [E]). That is
the margin benchmark 1 lacks on this demo.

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
2. **Item-2 density on the 4-plane phase.** R0490 `:504`: cpu → blt RAW
   3,255 a frame with a minimum distance of 2,897 clocks — the CPU fills a
   buffer the blitter copies. Each such write into a pending source range
   materialises the run to the writer's clock and invalidates the frozen
   snapshot beyond it: a re-hand-off. 3,255 × 0.1–0.2 µs ≈ 0.3–0.65 ms of a
   20 ms frame ≈ **1.6–3.3 %** [E] against a blitter share on 4-plane the
   profile does not give (R0485 §6 is the heavy phase). The 2,897-clock
   minimum ≈ 0.8 ms of slack per event means each re-hand-off has time;
   what it costs is the count.

**Class: D** — a new boundary (the SMP release), a new representation
(the frozen run and its adopt), and two bounds H must supply. Not E: the
cost model finds a credible ≈ 10 % of the heavy phase, and the
counterexamples are quantifiable, not fatal on their face.

### 2.2 Paula audio's per-slot work

**Same-core (Class B).** R0490 §3.6: exact under the seven-item flush set,
deferrable to the 64-clock sample; useful work ≈ 1.3 host points (9.4
total, 8.1 the per-clock countdown R0481 already made cheap, which stays)
[M, host]. Gain bounded above by ≈ 1.3 points minus the tests — below the
ladder's ±1-point resolution on the board [I]. **Not worth a design**;
recorded as B because the ownership exists.

**Cross-core (Class E).** The useful work per sample-run — 1.3 points /
1,106.6 samples a frame — is ≈ 0.02 µs of host time per sample [I],
below any hand-off estimate; the ≈ 41 ms of OUTPUT slack behind B2 (R0491
§3.3) would let a producer be late, but the machine's mix must exist at
the sample clock (no production slack), so the worker would have to be a
whole-sample-run-ahead pipeline with the seven flush items as its
invalidations — the flush rate ≈ 9.5–16 a frame on the demo (R0490
`:768–770`) is low, but the work is too small to pay any boundary.
**Rejected (E)** on the performance analysis, not on determinism.

### 2.3 Denise beyond the line

**Same-core, per line: shipped (Class B, measured).** R0446/ADR-0054 D1:
the pending run and landing log, the frontier moving 314 times a frame on
the demo, 418 on the Kickstart screen (R0486 §4). Nothing further to gain
on the same core inside the line; the line's own fragmentation on real
software is small (T3: ≥ 305 of 312 lines one whole run on the demo).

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

### 2.4 The platform's presentation work (the one Class C)

R0491 §3.8: the display sink's stores (1,280 a window line), the audio
sink's tap and the governor's flip and clean run synchronously inside the
colour clock or after the step, on the same core, and nothing in the
machine reads what they produce. Useful work: **6 + 3 + 3 = 12 of 135
capacity points on the busy guest [M, board, R0467's ladder]**, a lower
bound of ≈ 8.3–9.1 % of the real workload's speed and ≈ 33–41 % of its
headroom above real time [I, R0491 §0]. Slack: one field ≈ 20 ms for the
picture (the flip), ≈ 41.6 ms for the sound (the output queue, C-AD1) — six
and four orders of magnitude above any hand-off estimate. Communication:
the line is already a memory write (the Display Representation, ADR-0037
D5) and the sample already a ring entry; a Core 1 presentation pipeline
(the execution document's Sec. 7, 18.2) would read them where they are.
Synchronisation: the field boundary (the flip) and the queue's fill — both
already the governor's. Cache/memory: the framebuffer's stores move off
Core 0's L1 onto Core 1's; the Display Representation crosses L2 once per
line (640 × 4 bytes) — 1,280 stores a line at Core 1 instead of Core 0
[D]. Determinism: **untouched by construction** — the machine's state is
not read by the worker at any clock it could change; the picture and the
sound are the same bytes, drawn later (Sec. 6.1's "a worker that misses
its deadline degrades OUTPUT; it must be structurally impossible for it to
degrade history" is satisfied trivially: history never depends on it).
Speedup bound: up to 12 points of 135 on the busy guest, ≈ 10 of ≈ 125 on
the real workload — the whole HAL share the ladder isolates — minus Core
1's read of the Representation and the field's hand-off [I]; on the
demo's heaviest phase, where the board holds ≈ 0.98–1.0×, that is the
difference between holding real time with margin and not.

**Class C** — the ownership is the platform's, the independence total,
the slack enormous, the condition one: the SMP Bring-Up release (a
released core, a vector table, the coherency protocol — execution
document Sec. 21.1, 13), which is outside this track's exclusions and is
Francesco's to open. **Strongest counterexample, for H:** the flip's
clean (ADR-0052 A1.1) — if Core 1 draws, Core 1 must clean and flip, and
the governor's field deadline (ADR-0052 D1) must be kept by Core 0
against Core 1's completion without Core 0 waiting: the presentation
worker that misses a field presents the previous one (Sec. 6.1's
degrade-output rule) — a visible frame drop on a slow field, which
ADR-0058 A2's interlace rule (the flip per field pair) makes a two-field
event under LACE. H owes the bound on that drop rate against the ladder's
figures.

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
| 1. conservative temporal deferral | the same-core B forms: Denise's shipped and measured (R0446 — the gain from the skip and the fill, not the deferral, R0486 §2); the blitter's has nothing to skip (2.1); audio's too small (2.2) | **the form the evidence supports where a skip exists** — already the project's method (R0485 §5's thirteen mechanisms) |
| 2. one auxiliary worker | for the platform: the presentation worker, Class C (2.4); for a machine participant: the blitter's compute-or-adopt D form (2.1), ≈ 10 % of the heavy phase at the estimate, conditional on H | **one worker for presentation (C); one for the blitter (D)** — the two forms with a credible path to a measurable gain on the board |
| 3. temporal pipeline | the blitter's D form IS this shape (freeze → compute → adopt, one run ahead); audio's version fails the cost test (2.2) | the blitter's, under form 2; audio's not recommended |
| 4. CPU / chipset domain separation | R0487 §5: distance zero one way and one clock the other, exercised at every grant (≥ 26.8 % of the heavy phase's clocks); fails on distance and density | **ruled out — historical** |
| 5. limited multi-domain execution | every chipset participant's edges to the centre are per clock or per slot (R0492 §2.1); no domain has a boundary coarser than a run between observations, and only three participants have that | ruled out beyond form 2 |
| 6. CPU-internal decomposition | R0487 §6: the atomic instruction handler collapsed the CPU's internal time; nothing left to decompose without re-creating it | **ruled out — Aminds-architectural by design, historical in what it renders** |
| 7. broader deterministic multicore | "do not optimise for using all four cores" (§16); the graph offers one worker's worth of independent work outside the machine and none inside | ruled out on the evidence |

## 4. What this establishes, and what it does not

Establishes [D from A–F's [M]/[D], with the bounds [I]/[E] as tagged]:
the class of every candidate — Denise B (shipped) and D beyond the line
(a representation question, not recommended); the blitter's per-slot work
B in kind on the same core with no proven gain (R0486 §2) and **D across
cores** (≈ 10 % of the heavy phase at the estimate; two bounds for H); audio B (too small) and E across cores; the presentation work
**C** (the one Class C, conditional on the SMP release alone); everything
else A or declined. The seven forms: one shipped, two recommended (one presentation
worker, C; one blitter worker, D), four ruled out or not recommended. The answer to
§14's question — *does the temporal model provide enough independent
useful work for parallel execution to beat the cost of the boundary on
the Raspberry Pi 4?* — is **yes for the platform's own work (C, conditional on the SMP release
alone) and conditionally yes for one machine participant, the blitter (D,
conditional on the SMP release, a measured join and H's two bounds); no
for everything else.**

Does not establish: any measured join latency (H, conditional on the SMP
release); the flush set's implementation cost for the blitter (a host
measurement H or a design release can make); the per-line flush's cost
for Denise (same); the presentation worker's frame-drop bound (H); the
performance of any form on the board.

Hands to **H** (the adversarial pass on the two candidates — the blitter's
D form against the eight flush items, the beam race's wake-up bound,
4-plane's item-2 density, self-overlap, a mid-blit register write, the
gate closing; the presentation worker against the field deadline and the
interlace pair — and the determinism argument of brief §12 for each), and
**I** (the decision: the research's answer is one presentation worker
(C) and one blitter worker (D); both need the SMP Bring-Up release, which
is Francesco's to open for V0.2, and the blitter's needs H's bounds and a
measured join first).
