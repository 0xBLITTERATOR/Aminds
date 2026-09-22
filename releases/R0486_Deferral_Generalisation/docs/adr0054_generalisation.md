# R0486 — What ADR-0054 demonstrated, and what of it is Denise's

**Research artifact (Roadmap §6) recorded as a release (Manifest §28).** The
brief's §5: reconstruct precisely what made the Denise deferral possible, then
separate what it *demonstrated* from what is *Denise-specific*, what belongs
to *the implementation*, and what may be *intrinsic to the Amiga temporal
model*. Evidence classes as in R0485 ([M] [D] [I] [E] [H]). Sources: `docs/adr/0054-…md` (D1–D6), R0446's
`docs/research_gate0.md` (F-DD1…F-DD8), `docs/gate4_result.md` (the one
within-run decomposition), `docs/gate4_amendment_a1_result.md`,
`tests/host/amendment_a1_timing_raw.txt`, `docs/gate5_reading.md`;
`research/Denise_Cost/findings.md` at `65aea0a6` (the research branch's own
session, §9–§10); R0439's release document; R0485
(`temporal_model_inventory.md`, E1–E5, Q-B1, Q-B2); and one measurement made
for this release (§4). **Revision 8 — FROZEN. Seven blind review attempts
(`gate2_blind_review.md`: 2 B / 9 C / 3 M; 3 B / 9 C / 6 M; 1 B / 7 C / 4 M;
3 B / 6 C / 5 M; 1 B / 2 C / 2 M; 1 B / 2 C / 4 M; then PASS WITH CONDITIONS,
0 B / 2 C / 3 M — all verified and applied).** Every repository citation
below was read at its source before review (DTP-3). **The AHRM node0060 rows
were read directly** from the admitted ADCD 2.1 rendering (the session's
local copy of the corpus, `ahrm_full/node0060.html`; revision 4 wrongly said
the corpus was not on this machine): `JOY0DAT *00A R D`, `JOY1DAT *00C R D`,
`CLXDAT *00E R D`, `POT0DAT *012 R P(E)`, `POT1DAT *014 R P(E)`, `POTGOR *016
R P`, `POTGO *034 W P`, `JOYTEST *036 W D`, `DENISEID ~07C R D(E)`; the
seven controller-port rows are also what R0418's
`research_ports_ground_truth.md:110–114,175–177` records (114 for the `*`,
"not writable by the Copper", which all seven carry) (CLXDAT and DENISEID are
not that record's subject).

---

## 1. The reconstruction — the brief's §5 list, one answer each

| the brief asks | the answer, with its source |
|---|---|
| **what Denise consumed** | its own pipeline state (six serialisers, six histories, the output latch, `den_hold`, the converters); the registers BPLCON0/1/2, DIWSTRT/STOP, COLOR00–31, CLXCON, SPR0POS…SPR7DATB; the plane-1 landing's six words from `bpl_dat`; and `(hpos, vpos)` — *nothing else from `timing`* (F-DD2; D1's signature narrowing) [D] |
| **what Denise produced** | per period: one colour, one planar code, one presence byte into the line being built (published per line, ADR-0037 D5); `den_hold`; CLXDAT bits (ADR-0039 D3); the two quiescence flags (ADR-0042 D1) [D] |
| **which inputs could change** | every register above, by three writers — the CPU, a Copper MOVE, sprite DMA — **all through `am_chipset_custom_write`**; the landing, by `bpl_tick`; reset. A comment-stripped writer sweep over every tracked source found no other writer in `src/` (F-DD2, 10 custom-write sites + reset) [D] |
| **which observations required completed work** | exactly two in the machine: **a CLXDAT read** (the one CPU-readable pipeline output, F-DD1, AHRM node0060's direction column) and **the published line** at `hpos == 0` (ADR-0037 D5); plus `am_chipset_denise_sync` for instruments (D4) [D] |
| **how pending history was represented** | a **contiguous span inside one line** — `den_defer_hpos0`, `den_defer_n`, `den_defer_vpos` — plus a **landing log** of (index, six words) pairs, capacity 64 (a line carries at most 49 landings, F-DD2/D1) [D] |
| **where the temporal frontier existed** | at the last appended clock: every clock before it is *complete in the machine* (all other participants have run it) and *not yet computed in Denise*; the frontier never crosses `hpos == 0` (check 17) [D] |
| **what caused a flush** | five sites: (1) a write to a Denise input, whoever writes; (2) landing-log overflow; (3) a CLXDAT read; (4) the line boundary; (5) sync (D1) [D] |
| **why the deferred result remained observably correct** | `den_tick` is a function of its own state, the inputs above and `(hpos, vpos)`; **no input changes between a deferred clock and its replay, because every input write flushes first** and the one non-flushing input is logged *in its place*; reset drops the run and zeroes what the dropped clocks would have written (F-DD3, D1) [D] — proved by four full-struct cross-instance memcmps, 24 goldens, and a trace oracle over 2,000,000 steps per guest (D5) [M, host] |
| **what work was collapsed into a run** | only the **quiet** stretches — both flags set, no landing inside: every period is the same period (COLOR00, code 0, present 0, `den_hold` = COLOR00, an idempotent collision OR) (D2). **Two collapses, measured separately:** the predicate tested once per run with the emit still per period (the D3 form) measured **+1.05 %** busy_real on the host (`gate4_result.md` §2, wall-time convention); **the emit itself collapsed into one fill** (`den_emit_run`, D3 Amendment A1) took the shipped form to **+4.63 %** (speed convention; 4.43 % wall-time; `gate4_amendment_a1_result.md:125–138`; the criterion's +4.77 % is the same amendment form — variant V13, `den_emit_run` with indexed stores, `den_flush` 1,688 B — in the last job of `amendment_a1_timing_raw.txt`, lines 40–43, where the prototype read +4.49 %; the 9-round shipped reading's samples are in `gate4_amendment_a1_timing_raw.txt`). **Deferral alone collapsed nothing** — see §2 [M, host] |
| **what work remained immediately causal** | the `hpos == 0` tick (publishes the line); the flush at every input write and CLXDAT read; the landing's log write; the append itself; the same-clock order `bpl_tick` < `cop_tick` < `spr_tick` < Denise's slot (D1's coupling (a); coupling (b) is `hpos0 + k` with the run never crossing `hpos 0`, check 17) [D] |
| **what synchronisation was avoided** | in the multicore sense, **none**: everything runs on the same core inside the machine's step (R0485 E4). What was avoided is *work*: the per-clock `den_tick` call on every clock, and the per-period body on quiet clocks. A cost model, F-DD7: per clock one branch and an increment; per input write a select predicate; per landing 12 bytes; per flush the replay loop [D] |
| **what performance was actually measured** | host, `MEASURED ON QEMU/M1`, `-O3 -flto`, interleaved: prototype busy_real **+7.0 %** (wall-time convention; +7.55 % speed, 7.55× → 8.12×), busy +8.1 %, rulez +43 %; the shipped form **+4.63 %** busy_real (ratified re-based criterion; A1 result); **board**: spike median `wall_ms` 28,141.0 vs base 29,681.5 = **94.81 %, 5.19 % faster** (D5's ≤ 96.5 % bar), busy+output **119 → 125** on the busy_real guest (`gate5_reading.md`) [M] |
| **which earlier hypotheses were falsified** | (a) **R0439**: skip the out-of-window work per clock — exact, but on the A72 `den:window` 194.0 → 218.2 cyc/CCK and the whole run **~5 % slower**: the per-clock predicate taxed every in-window period (R0439 §Gate 5; F-DD5) [M, board]; (b) **deferral with whole-line batches, no quiet run**: **−1.4 % / −2.3 %** (busy_real / busy) — "the per-period body costs the same wherever it runs" (F-DD4) [M, host]; (c) the engine-profile comparator as the A72 instrument: a bias D5 calls "hard to bound", put at 0.5–1.4 % in the spike's favour by solving three board-measured contributions for a common ≈ 388 cyc/CCK budget; replaced by profile-free images and wall time (F-DD8, D5) [E, from board figures] |

## 2. The finding that reorders the whole question — deferral by itself has NEGATIVE value on the same core

The brief's title word is *deferral*. The record says something sharper
[the figures M, host, from F-DD4/F-DD7 and `gate4_result.md`; the reading D]:

> Moving Denise's per-clock work later, without changing what is computed,
> **cost** 1.4 % (busy_real) and 2.3 % (busy) on the host: the pending-run bookkeeping is paid on
> every clock and the replay does the same per-period body. The gain came
> from what knowing a run's *extent in advance* allowed. **One decomposition
> is measured within a single run** (`gate4_result.md` §2, busy_real, wall-time
> convention, base 4.9555 s): the D3 form — per-run predicate, per-period emit
> — **+1.05 %**; the diagnostic arm with the fill swapped in **+4.75 %**; so
> **the fill is 3.70 points of the 4.75** in that run (A1 "Why": *"essentially
> the whole gap"*). The step from deferral alone (−1.4 %, the research
> branch's own session, base 5.033 s, `findings.md` §9) to the D3 form's
> +1.05 % is a comparison **across two sessions and two trees** [I]; the
> research branch never measured a per-run predicate without the fill — its
> §10 form emitted the run as one loop and read +7.0 % wall-time (7.55× →
> 8.12×, +7.55 % speed). The shipped form's own reading is **+4.63 % speed /
> 4.43 % wall-time** (9 rounds, `gate4_amendment_a1_result.md:125–138`).

So ADR-0054 is two mechanisms with two different values:

- **D1, the deferral**: an *enabler* with a small negative same-core cost. Its
  product is a **history** — a contiguous, immutable (between flushes) span of
  clocks whose inputs are all known.
- **D2, the quiet run, in its A1 form**: a *skip over a run* whose per-period
  emit is a *fill* — the two together are where the host gain came from
  (F-DD4; A1), and within one run the fill is three quarters of it. The
  board's +5.19 % is a net of D1, D2 and the fill — no A72 reading ever
  separated them (both arms in F-DD8 and D5 are base vs spike); that the
  decomposition transfers is [I]. D2 needs D1 only to know where the run
  ends; the fill needs D2's identical periods.

For the track's hypothesis this is the central fact. **A history that is
immutable between flushes is the shape of object a worker on another core
would consume [H — no such worker exists in the record].** D1 built that
object and paid for it; on the same core the only
way to earn the price back was D2. On another core the price would be
earned back — if at all — by *concurrency*, and D2 would still apply there.
Whether the concurrency pays is Releases G–H; that the object exists, and
what it costs to maintain, is measured.

## 3. The four-way separation the brief demands

### 3.1 Properties DEMONSTRATED by ADR-0054 (general in form) [D]

- **P1 — Exactness by flush-or-log-on-input.** A participant whose per-clock
  work is a pure function of (its own state, a closed input set, the clock)
  can be replayed later, bit-exactly, if every change to an input either
  **flushes** the pending work first or is **logged in its place in the
  history** and replayed there (D1 does the second for the plane-1 landing —
  the trick a DMA-fed input would need), and the clock's order among
  participants is reconstructible. This is a theorem about the model, proved for Denise by
  construction and oracles; nothing in the proof names a pixel.
- **P2 — Observation sites are the frontier.** The set of instants at which a
  result must exist is the set of *reads* of that participant's outputs, not
  the set of clocks that compute them. For Denise that set was two-and-a-half
  (CLXDAT, the line, sync).
- **P3 — A history with a known extent enables run-granular work.** The
  per-clock predicate lost on the A72 (R0439, isolated: `den:window` 194.0 →
  218.2) and the per-run package won there (R0446, 94.81 %); that the
  difference is the predicate's granularity is an inference across two
  packages [I], demonstrated only on the host (F-DD5); the effect is about
  *how often a test is paid*, not about Denise.
- **P4 — Reset must drop the history exactly**, and the reset's zeroing of
  what dropped clocks would have written is what makes the drop equivalent.
- **P5 — The determinism proof can be run as an instrument**: per-sample
  state hashes against the per-clock engine over millions of steps of the
  frozen synthetic guests (D5's trace goldens). R0481 and R0484 extended the
  same idea to real software (Kickstart, the demo) with a per-step hash —
  that extension is theirs, not ADR-0054's.

### 3.2 Properties SPECIFIC TO DENISE (why P1–P3 were cheap for it) [D]

- **S1 — Denise reads no chip RAM.** Every one of its inputs arrives through
  the register write path or the landing (F-DD2). That is why "flush at every
  input change" could be stated as one predicate on a register select
  (`den_input_select`) and one log. Every DMA engine in R0485 §7 reads chip
  RAM — whose writers are the CPU, the blitter and the disk, at any clock.
  For them, "an input changed" is not a register event; it is a memory
  write, which the model does not trap. (Q-B2, first half: **no DMA engine has Denise's one-door input structure**;
  the register-only participants are listed in §5.)
- **S2 — Denise's pixel PIPELINE has one CPU-readable output.** CLXDAT
  (F-DD1, which scopes it so and names the exception: JOY0DAT/JOY1DAT/JOYTEST
  sit in Denise's column of node0060 and the two DAT registers are
  CPU-readable, `am_chipset.h:505–520`, `am_chipset.c:1184–1196` — but their
  model lives outside the pipeline and reads nothing `den_tick` writes; a
  mouse-reading program polls them every frame without touching the pending
  run. F-DD1's phrase "JOYxDAT/POTx" is loose: the POT registers are
  **Paula's** in node0060 and in the same header, `am_chipset.h:516–519`).
  Paula raises
  interrupts every period-length; the blitter exposes BBUSY every clock and
  writes RAM the CPU reads; the copper writes registers everyone reads. Their
  observation sets are dense in the clock grid (R0485 §7: the blitter's BBUSY
  one clock, the copper's writes zero to one clock, Paula's interrupts one
  clock — its *sample* alone has 64 CCK, T1). (Q-B1 answered: **the slack is
  a property of the observation set — "no in-machine observer of the
  pipeline but CLXDAT" — which Denise has
  because of the Amiga's architecture (S4); its SIZE, the line, is Aminds'
  choice, ADR-0037 D5 — see §5.**)
- **S3 — Denise has a large quiet fraction with provably identical periods.**
  Border and blank: 37–42 % of a busy guest's clocks, 100 % of an idle
  display's (ADR-0054 Context); on the demo 28 % (two planes; `DIWSTRT=$2281`
  `DIWSTOP=$36C1`, R0484 `gate0_profile.md` §2) to 79.1 % (four planes; no
  window figure recorded) of replayed clocks (§4). D2 exists because the
  periods are *identical*, not merely deferrable.
- **S4 — The historical chip's pixel pipeline is an output stage.** The real
  Denise takes a register bus and BPLxDAT in and emits video out; the
  pipeline's only path back into the machine is CLXDAT. The chip also houses
  the mouse/joystick counters (JOYxDAT, JOYTEST), CPU-readable and
  independent of the pipeline. S1 and S2 are the pipeline's architecture
  reflected in the model.

### 3.3 Properties of THE IMPLEMENTATION (could be otherwise) [D from ADR-0054 D1/D6; I3 and I4 also read at `am_chipset.c:10298–10304` and `:1390–1394`]

- **I1** the run bounded to one line (a `hpos == 0` flush) — chosen so
  `hpos0 + k` reconstructs each clock and the display hook reads what it
  read before; a two-line run would be exact too, at the cost of a different
  publication rule;
- **I2** the landing log's capacity 64 and its overflow-flush;
- **I3** the append being the `else` of the boundary branch, pinned by a
  structural check;
- **I4** the flush's placement *before* the write inside
  `am_chipset_custom_write` — any earlier point in the write path would do;
- **I5** `+840` bytes in `am_chipset_t`; the profile instrument's fourth
  class; `am_chipset_denise_sync` as the instruments' door;
- **I6 — the run fill** (`den_emit_run`, A1): n identical periods written by
  one loop instead of n `den_emit` calls. It is licensed by D2's identical
  periods (an S3 fact) but it is an implementation form — the D3 form was
  exact too and **3.70 host points slower in the same run** (`gate4_result.md`
  §2: +1.05 % against the fill arm's +4.75 %; the A1 record calls the D3
  form's spread +0.43…+1.39 %, "four points below"). **The single largest
  measured lever in the record is this implementation choice, not the
  deferral.**

### 3.4 Properties POTENTIALLY INTRINSIC to the Amiga temporal model [H → D for D-release]

- **T1 [H].** The Amiga's custom chips form a mostly one-directional flow —
  Agnus (time, DMA) → Denise (pixels) → monitor; Agnus → Paula (samples) →
  speaker — with **sparse back-channels**: CLXDAT; the audio interrupts and
  DMA requests; the disk's DSKSYN/DSKBLK; the serial's TBE/RBF. Where a
  chip's back-channel is sparse and its forward output leaves the machine,
  P2 says its frontier is sparse. Denise is the extreme case (one
  back-channel, read rarely). **Paula's audio is the candidate for the same
  shape** — its forward output (the sample) has a 64-CCK deadline in the
  model — *but* its back-channels (AUDxIR, the DMA request) are clock-exact
  and its input includes chip RAM (S1 fails). That tension is Release D's
  first object.
- **T2 [H].** The write path being one of the two universal couplings (R0485
  E2; the other is chip RAM) is
  historical: the custom chips *are* register-mapped on one bus. So a
  flush-on-register-write rule is *historically* the right shape for any
  chip whose inputs are registers; what breaks it is DMA-fed input, which is
  also historical. The line between "register-fed" and "memory-fed"
  participants is therefore a line the real machine draws.
- **T3 [H].** The line as Denise's natural unit is historical (the beam). §4
  cannot test the unit itself — every run is bounded to a line by construction
  (I1, check 17), so no workload could show a longer natural unit; what §4
  measures is how little real software *fragments* the line: on the demo a
  Denise-input write flushes
  a run 2.0 times per frame in the two-plane phase and 7.1 in the four-plane
  phase (and reaches the flush site exactly that often — the call counter
  agrees), so **at least 310 and 305 of 312 lines per frame are one whole run**
  (a lower bound: the instrument does not report whether two flushes share a
  line); the Kickstart screen is the counter-shape, 106 input-write flushes
  per frame and a mean run of 168.7 (§4) (the
  99.6 % in §4's table is a different, workload-independent figure — 226 of
  227 clocks are deferred because the `hpos == 0` clock never is). Whether Paula has a natural unit of its own (the DMA slot? the
  period?) is for D.

## 4. One measurement made for this release — how often the frontier moves [M, host]

Research instrument (a copy of `am_chipset.c` in the session's scratch
directory with counters at the five flush sites, and the harness
`run_flush.c`; preserved in this release's `tools/` as a patch and the
harness; not applied to the tree, because this release changes no `src/`). Kickstart 1.3, the demo, host build `-O2`:

| workload | non-empty flushes (runs) / frame | by site (per frame); in brackets the CALLS to the site, empty runs included | clocks replayed | quiet clocks | mean run | max run |
|---|---|---|---|---|---|---|
| Capricorn One, heaviest phase (frames 9250–10250; `bplcon0=$2000`, two planes lores, R0484 `gate0_profile.md` §2) | **314.0** | input write **2.0** [2.0], overflow 0 [0], CLXDAT read 0 [**0**], line boundary **312.0** [312.0], sync 0 [0] | 99.6 % of all CCK | 28.0 % of replayed | **224.6** | 226 |
| Capricorn One, four-plane phase (frames 7000–9000 — the last eight of the twelve consecutive 250-frame windows, 6000–9000, that print `bplcon0=$4000` in `run_guest_perf`'s output; an eight-window sample chosen by the session to match the size of R0484's "`$4000` phase (8 windows)", whose record names no frame range; an earlier revision measured 7250–9250, which blends one two-plane window: 78.5 %, 6.9, 221.2) | 319.0 | input write 7.1 [7.1], line boundary 311.9 [312.0], others 0 [0] | 99.6 % | 79.1 % | 221.1 | 226 |
| Kickstart 1.3 with `Wb13_1.adf`, frames 1500–2500 (`bplcon0=$A302` — hires, two planes — recorded at frame 1178 by R0476 D10 and called Kickstart's own screen by R0484's `hash_equivalence.md`; the instrument prints no BPLCON0, so the label for THESE frames is [I]) | **418.0** | input write **106.0** [106.0], line boundary 312.0 [312.0], others 0 [0] | 99.6 % | 35.7 % | **168.7** | 226 |
| the same diskette, frames 3500–4500 — the identical 418.0 / 106.0 / 168.7 are the evidence the screen is unchanged; no record names it for these frames [I] | 418.0 | input write 106.0 [106.0, re-measured at attempt 4], line boundary 312.0 [312.0], others 0 [0] | 99.6 % | 39.1 % | 168.7 | 226 |

**What it says [D from the numbers]:**

- On the demo **the frontier moves once per line and almost never
  otherwise**: the copper does not touch Denise's registers per line here, and
  **no CLXDAT read reached the flush site at all** — a second counter placed
  outside the non-empty guard (`g_fl_calls`, revision 2 of the instrument)
  printed 0.0 per frame on both demo phases and on the Kickstart screen; at
  one decimal that bounds the rate below 0.05 per frame (< 50 calls in
  1,000 frames). The run is the line, less the `hpos == 0` clock.
- **Denise's history object is therefore a line's worth of clocks, 314 times
  a field on this workload** [D from the numbers] — which would be the
  rendezvous count of a worker consuming it at these boundaries, ≈ 15,700 per
  second, each carrying ≤ 226 clocks of work [H — the worker is
  hypothetical; the line boundary is ADR-0037 D5's, §5].
- The **quiet share** is 28 % in the two-plane phase and 79.1 % in the
  four-plane phase (the instrument records no window figure, so the cause is
  not attributed here); the *non-quiet* share is the part a worker would
  actually compute.
- The Kickstart screen is the other shape: **106 input-write flushes per
  frame, and 106.0 calls to the site** — every write found a pending run (the
  instrument does not distinguish the writer; a copper list or sprite DMA are
  the candidates [I]) — cutting the mean run to 168.7 clocks, still three
  quarters of a line. R0485 §7.7's prediction of short runs
  under sprite DMA is not yet tested on a workload known to carry a live
  pointer; that is a gap D or G must close with the writer identified.

## 5. Answers to R0485's two questions, and what they hand to C and D

**Q-B1 — is Denise's slack Denise's? [D]** Two things must be kept apart.
Its **existence** is historical: the pipeline's only in-machine observer is
CLXDAT (S2, S4), so between two CLXDAT reads nothing in the machine can tell
when the pixels were computed. Its **size** is an Aminds decision: the real
Denise's video exit is continuous, and the *per-line* publication that bounds
the run is **ADR-0037 D5, option (b), decided at Gate 2** ("why a line and not
a frame": state size, frame-rate coupling; `0037:467, 500–508`) — the same
fact §3.3 lists as I1. A different ratified publication boundary would give
the same historical slack a different size. Any participant with that
*observation set* — the existence half — would have the slack. R0485 §7
shows none does: every other *chip participant* has at least one output
observed at a one-clock or same-clock deadline (interrupts, BBUSY, register
writes, RAM), even where another of its outputs is coarser — the CIAs' E
cycle (5 CCK), Paula's sample (64 CCK); Paula-disk's input arrives every 112
CCK but its DSKSYN/DSKBLK deadline is one clock (§7.11). Of
R0485 §7's remaining entries: the memory system and bus (§7.2) are the
chip-RAM path itself, the many-writer door S1 is about, with a next-clock
deadline; the IPL (§7.14, next instruction boundary) and input (§7.15, per
field) are not pipelines with work to defer; the register
paths (§7.16) are the coupling itself, zero deadline; and **the output paths
(§7.17) are the machine's exits — the line, the sample, the field — not a
participant that computes**: their coarse deadlines are the very slack
Denise's and Paula's forward outputs inherit, already counted under S2/S4
and T1. **The slack's existence
is historical (the chip's role) and unique among the participants; its
line-sized unit is ADR-0037 D5's, and any later boundary analysis carries
that unit as a ratified choice, not as a property of the Amiga.** [D]

**Q-B2 — who else has a one-door input? [D]** Nobody among the engines: all read
chip RAM (S1). The participants that read **no chip RAM** are Denise
and — partly — the CIAs (registers, pins, the E clock), the serial port
(SERDAT/SERPER, the line), the interrupt derivation (INTREQ/INTENA), the
beam counters (their own state, LACE), the slot grid and claims (§7.4:
registers and `hpos`) and input (§7.15: host packets, neither registers nor
RAM); the interrupt derivation and the beam counters fail S2 outright — the beam counters are read by every
participant at the same clock (R0485 §7.3) and the IPL is what the CPU
samples at every instruction boundary (§7.14). **For a memory-fed participant, P1's "flush at
every input change" would require trapping writes to the memory range the
participant will read** — a mechanism the model does not have and the
historical machine does not need. That is a question about a new
representation, which the brief's §17 assigns to Release G (the
classification of §15's classes); it is handed to D and G unanswered here.

**Handed to Release C (the 68000) [D]:** P1's precondition — a closed input set
whose every change is an event the model sees — is *false* for the CPU as a
whole (it reads all of memory) and *true* for its register file; R0485
Consequence 1.6 (no CCK-granular internal time) is where C starts.

**Handed to Release D (the chipset) [D]:** for each of Paula-audio, Paula-disk,
serial, CIA, copper, blitter, bitplane and sprite DMA — test S1 (input door),
S2 (observation set), S3 (identical-period share) and T3 (natural unit)
against the code, and measure the frontier rate as §4 did for Denise.

## 6. What this release establishes

- **B1 [D; the host figures M, host; the cross-session step I; the +5.19 %
  M, board].** ADR-0054
  demonstrated five general properties (P1–P5); its host gain rests on one
  Denise-specific fact (S3) and, **within one measured run, three quarters of
  it is the run fill** (+1.05 % → +4.75 %, `gate4_result.md` §2), an
  implementation form (I6); the deferral alone was measured in the research
  session at a same-core loss (1.4 % busy_real, 2.3 % busy). The board's
  +5.19 % was never decomposed.
- **B2 [D].** Denise's deferrability rests on two facts of the Amiga's
  architecture — the pipeline reads no chip RAM (its inputs are registers and
  the logged plane-1 landing) and it has a single, rarely-read back-channel
  (CLXDAT) — and no other participant shares both. The slack's existence is
  historical; its line-sized unit is ADR-0037 D5's.
- **B3 [M, host].** On real software Denise's frontier moves once per line
  on the demo (~314 rendezvous per frame, mean run 224.6 clocks) and 418
  times per frame on the Kickstart screen (mean run 168.7): the history
  object is a line, or most of one.
- **B4 [D].** The question the track must now answer is not "can other
  participants be deferred *through Denise's one-door mechanism as written*"
  (no — S1/S2; whether Paula's audio has a shape of its own is T1, Release
  D's first object) but "**is there a
  representation under which a memory-fed participant's inputs become
  events**" (for G to classify), and "**does a line-sized history, published
  ~314 times a field — a size ADR-0037 D5 chose — pay for a core boundary on
  the A72**" (G–H).
