# The HAL and the execution boundary — what the platform layer does to the temporal ownership the machine model has

**DTP Research Release E (R0491), revision 1 — 2026-09-23.** Model in
force this session: Fable (read from the session, not assumed; a research
release runs on the main session under the Gate Model Policy — recorded
per rule 14). Evidence classes as the brief defines them: **[M]** measured
(run named, environment named), **[D]** derived from the source at the line
cited, **[I]** inferred from evidence, **[E]** estimated, **[H]** hypothesis;
**[C]** a constant read from the code at the cited line (R0485's class, kept
where its rows are quoted). No `src/` change; nothing was run on the board
for this release — every board figure is a committed capture of an earlier
sitting, cited by file and line.

Reads: R0485 (E1–E5, §3, §5, §7.15–7.17), R0486 (P1–P5, B1), R0487 (Class
A for the 68000), R0490 (D1–D3, the flush sets, F-D7 [H]); ADR-0044,
ADR-0046/0056 (audio), ADR-0052 (the governor), ADR-0059 (storage),
ADR-0034 (input); `Aminds_Bare-Metal_Multi-Core_Exec_v1.4.md` (the proposed
execution architecture, not an ADR: Sec. 5, 6, 10, 11, 13, 14, 21.1);
`src/hal/rpi4/{guest.c, main.c, am_fb_rpi4.c, am_audio_rpi4.c, uart0.c,
boot.S}` at the lines cited. A citation pass was made over this revision
before review (DTP-3, DTP-6): every line below was re-read at HEAD.

The brief's question for this release (§8) is not "what can we parallelise
in the HAL" but **"does the HAL and execution architecture preserve or
obstruct temporal ownership that already exists in the machine model?"** —
answered constraint by constraint, each classified historical /
Aminds-architectural / execution (§8 G, "this distinction is mandatory").

## 0. The result in one paragraph

The HAL touches the machine at **four cadences and nothing finer**: the
line (the display sink), 64 colour clocks (the audio sample), the field (the
governor's flip, the input delivery, the storage write-through) and the
step (the loop's own reads and the FIFO drain) — R0485 E3's coarse exits,
confirmed here at the code and costed on the board: on the busy guest the
whole platform layer costs **12 of 135 capacity points, ≈ 8.9 % — the draw
6, the audio 3, the governor 3** [M, board, R0467's capture]. It **preserves**
every ownership the machine model has: the blitter's Class B run (R0490 D2)
crosses no HAL boundary — its flush set is machine-internal — and the audio
engine's Class B run ends at the 64-clock sample the HAL already consumes;
it **enables** the audio one (the ring and the DMA engine absorb the
sample's timing by ≈ 41 ms, ADR-0056); it **limits** one: Denise's deferral
(R0446) flushes at the HAL's line boundary 312 times a frame, and on the
demo that is nearly every flush there is (R0486: 314 a frame, mean run 224.6
clocks — a line), so the per-line sink is the ceiling on Denise's run
length — an **Aminds-architectural** constraint (ADR-0044 D5's line-granular
sink), not a historical one, and not an execution one; and it **obscures**
nothing. The execution reality bounds every Class C/D form the same way:
**one core runs Aminds** — cores 1–3 are parked in `wfe` with no release
address, no vector tables, DAIF masked, no interrupt controller
(`boot.S:24–31`; the execution document's own Sec. 21.1) — so the
cross-core join latency R0490's F-D7 leaves as [H] **cannot be measured on
this platform until an SMP Bring-Up release exists**, which is a `src/`
release with Francesco's trigger (Sec. 21.1), outside this track's
exclusions. Release H's measurement is therefore conditional on that
release, and every C/D class stays a hypothesis until it is taken. No
constraint found here is an artificial serialisation the historical machine
does not require (§8 E) — with one candidate documented separately in §4.

## 1. The boundaries, as they are [D, C]

The shipped Kickstart image runs `guest_run_kickstart` (`guest.c`), one
loop on Core 0, one `am_machine_step` per iteration. What crosses the
HAL boundary, at what cadence, and where:

| # | boundary | cadence | site | what crosses | direction |
|---|---|---|---|---|---|
| B1 | the display line | once per published line, 312 a frame | `am_bus` → `sink->on_line` → `fb_on_line` (`am_fb_rpi4.c:566` ff.) | the finished Display-Representation line (colour, code, presence per period) → 640 (or 1,280) framebuffer stores | machine → platform |
| B2 | the audio sample | every 64 clocks, 1,106.6 a frame (70,824 / 64) | `enter_one_cck`'s scheduled compare (`am_bus.h:558`, `timing->cck % 64 == 0`) → the audio sink → the ring (`am_audio_rpi4.c`) | one stereo pair | machine → platform |
| B3 | the field | once per frame (312 or 313 lines) | `guest.c:850–854` (`on_field`) → `ks_field` (`main.c:2181`) → `gov_field_paced` → `gov_present_and_track` | the flip and the clean (per present — per pair under LACE, R0488), the elastic controller's sample and step, the LEAD, then the input poll (`kbd_input_poll`, the keyboard and pointing models), the storage write-through at a stop point (`ks_write_through`, ADR-0059 D3/A2) | both ways: the flip and the storage go out; input and the resample step come in |
| B4 | the step | every `am_machine_step` — heavy 5,318 a frame, KS screen 67,611 a frame (R0490 §2.1's `steps`) | `guest.c:826–918` | the loop reads `cpu.pc` (`:826`, consumed on the failure path), `timing.cck` before and after the step, `timing.frame` (`:850`), CIA-A's LED pin (`:915`, sampled per step because the ROM's 15-clock pulse on it would escape a sparser sampler — R0485 §5's row); every 32nd step (`DRAIN_EVERY`, `guest.c:345`) it drains the PWM FIFO from the ring (`drain`) | reads only; the drain moves platform data, not machine data |
| B5 | the status line | every 5 s of machine time (`KS_STATUS_CCK`, `guest.c:737`) | `guest.c:930` ff. → `ks_on_status` (`main.c`) | ≈ 380 characters into the UART's transmit ring — since R0483 a copy, not a wait (`uart0.c:83–100`: a print used to spin 32.8 ms with no colour clock advancing) | platform only |
| B6 | the stop points | on the storage's schedule (ADR-0059 D3, A2: when the guest's data needs it) | `ks_write_through` | card I/O with machine time stopped; the governor re-primes after (`gov_prime`, `main.c:1003`) | platform only; machine time does not advance |

Nothing crosses at a finer grain. In particular **no HAL boundary sits at
the colour clock** (E3), and no HAL code runs inside `am_chipset_tick`: the
machine model calls out only through the two sinks and the trace hook, and
the trace hook is off in the shipped image (`am_bus.h:269`).

**The three-way classification of the boundaries' grain:**

- B1's grain, the line, is **Aminds-architectural**: ADR-0044 D5 chose a
  per-line sink because the Display Representation is per line (ADR-0037
  D5); the historical machine has no line-sized publication — Denise emits
  a pixel stream — and nothing in the Amiga requires it.
- B2's grain, 64 clocks, is **Aminds-architectural** (ADR-0046's sample
  cadence, 3,546,895 / 64 = 55,420 Hz ≈ the PWM rate); Paula's own output is
  per period per channel, historical, and the 64-clock sample is the
  platform's rendering of it.
- B3's grain, the field, is **historical for the flip's unit** (the field is
  the picture's unit; ADR-0052 D2, R0488) and **Aminds-architectural for
  input and storage** (input is delivered per field by convention, R0485
  7.15 — the keyboard's own clocking is historical, ADR-0034 D3; storage's
  write-through is the platform's persistence, not the drive's).
- B4's reads are **execution**: the loop's own bookkeeping, no machine
  semantics.
- B5 and B6 are **execution**: diagnostics and persistence.

## 2. What each boundary costs [M, board; D for the split]

The R-PO stage's ladder is the measurement, taken on the board with the
drive tick live and a diskette in DF0 (R0467's "after" capture,
`releases/R0467_Drive_Tick_Cost/docs/evidence/uart_rtf3_after.txt:188–230`,
2026-09-16; capacity points are the busy guest's speed × 100, `none` = the
machine with no sink attached; `throttled = 0x0` throughout, `none` flat at
135 four times):

| configuration | capacity | delta | what it buys |
|---|---|---|---|
| `none` | 135 | — | the machine alone |
| `+hook` (a sink that copies nothing) | 135 | 0 | B1's call, no stores: the boundary's own cost is nil |
| `+fb` (the shipped sink) | 129 | **−6** | B1's stores: 1,280 a line, the LUT lookups, the clamp |
| `+fb+audio` | 126 | **−3** | B2 and B4's drain: the ring, the resampler |
| `+pacing(capacity)` | 123 | **−3** | B3: the governor's deadline arithmetic, the flip round-trip, the clean (≈ 150 µs a field, ADR-0052 A1.3(ii)), the controller — "governor overhead = 0.03×" on the capture's own line |
| `paced(throttle ON)` | 100 | — | real time held |

So the platform layer is **12 of 135 points ≈ 8.9 % of the busy guest's
speed**, and its three parts are of one size: the draw, the audio, the
governor. The rest — 135 → 100 — is the throttle wait, the idle the
governor spends holding Amiga time (R0485 §6's "decouple machine time from
wall time"), not a cost. [M, board.] The corresponding host figures do not
exist: the HAL does not run on the host (R0485 §6's profile is the model's
alone), which is the one place this release cannot use the host proxy.

Two further costs are measured and bounded by earlier releases and stand as
their rows say: the status line, which cost the machine 32.8 ms of stopped
time per print until R0483 made the print a copy into a ring (`uart0.c:
83–100`, the demo's five-second audio gap — R0483's own finding) and now
costs the characters' copy only; and the storage stop points, whose stops
are measured per commit (`wt_max_stop_us`, `wt_first_stop_us`: 156–218 ms
for the first three commits after boot, 2.7 ms after, R0482's sitting of
2026-09-22, `PLATFORM_INPUT_MILESTONE_STATE.md`) and during which machine
time does not advance by design (ADR-0059 D3).

## 3. Does the HAL preserve, enable, limit or obscure the machine model's temporal ownership?

Taken against what A–D established, participant by participant.

### 3.1 The blitter's per-slot run (R0490 D2, Class B) — PRESERVED

The blitter's eight flush events are all inside the machine: chip-RAM
reads and writes against the pending ranges, the DMACONR read, the end
instant, register writes, the DMA gate, self-overlap, reset. **None of them
is a HAL boundary.** B1 consumes Denise's lines, not the blitter's RAM; B3's
flip presents the framebuffer, not chip RAM; B4's reads touch the CPU's PC
and a CIA pin. A run-granular blitter therefore needs nothing from the HAL
and is obstructed by nothing in it — the HAL neither sees the run nor
lengthens or shortens it. *(Historical constraints bind the run — BZERO,
the slot stream; the deferral is Aminds-architectural; the HAL contributes
no constraint.)* [D]

### 3.2 Denise's run (R0446, Class B in force) — LIMITED, by the line

R0486 measured the frontier: 314 flushes a frame on the demo (mean run
224.6 clocks) and 418 on the Workbench screen, of which the line boundary
is 312 in both and the input writes 0–106 (R0486 §2, `R0486/tools/
flush_counters.patch`'s counters: `line_boundary=312.0`, `input_write=106.0`
on KS, `clxdat_read=0`, `overflow=0`). **On the demo essentially every
Denise flush is the HAL's line boundary** (`am_chipset.c:10294`, ADR-0054
D1's case: the line is published, so the run must be materialised). The
constraint is **Aminds-architectural**: the sink is per line because ADR-0044
D5 and ADR-0037 D5 made the Display Representation per line; the Amiga
publishes no line — a band-granular or field-granular publication would be
equally faithful to what the tube received, and Denise's run could then
span lines when nothing else flushes it (on the demo's heavy phase the
Copper writes four registers a frame, R0490 §2.3). What that would be worth
is bounded by R0486's own measurement: the deferral's per-run overhead is a
same-core loss of 1.4 % `busy_real` (R0486 B1, "the deferral alone"), and
the fill's gain, three quarters of R0446's +4.75 %, is per period, not per
run — longer runs would recover part of the 1.4 %, not more [E, from R0486's
two figures]. The brief forbids redesigning the HAL here (§8 E); this is
the one boundary documented separately as a candidate artificial
serialisation the historical machine does not require, with its value
bounded small. Denise's other flushes — a register write, a CLXDAT read —
are historical (the machine's own observers).

### 3.3 Paula audio's run (R0490 §3.6, Class B) — ENABLED

The audio engine's Class B run ends at the sample, and the sample is B2:
the HAL takes one pair every 64 clocks into a 4,096-pair ring
(`AM_AUDIO_RPI4_RING_CAP`, `am_audio_rpi4.h:55`) with a target fill of
2,304 (`:78`, ≈ 41.6 ms, ADR-0056 C-AD1) drained by a DMA engine into the
PWM FIFO (R0454, ADR-0056 D4) and paced by the elastic resampler (R0447,
ADR-0052 D3). **The HAL therefore absorbs the sample's timing by ≈ 41 ms:**
a sample produced up to one boundary late is inaudible and the pitch is
unchanged, which is exactly the slack a deferred audio run would spend. The
64-clock grain is Aminds-architectural; the ring's depth is a Platform
Output convention (C-AD1); Paula's per-period output is historical and is
not what crosses. The audio path is the one place the HAL *adds* slack to a
participant's ownership rather than consuming it. [D, with the sizes as C]

### 3.4 The 68000 (R0487, Class A) — PRESERVED, and B4 is its only HAL contact

The CPU's boundary is the instruction (R0487 §3); the HAL reads its PC per
step (B4) and never writes it. The governor's throttle wait between fields
(B3) idles the whole machine, CPU included, which holds Amiga time and
changes no instruction's timing (ADR-0052 D1: time fidelity is the machine's,
the wait is outside it). Nothing here touches the CPU's Class A. [D]

### 3.5 Input (R0485 7.15) — a field of latency, by convention

Input arrives per field (B3: `kbd_input_poll` in `ks_field`), so a key or a
mouse movement becomes machine-visible at the next field boundary — up to
20 ms after the platform received it. **Aminds-architectural** (a
convention, R0485 7.15), not historical (the keyboard's serial handshake
clocks its own bits, ADR-0034 D3, and the mouse's counters are read by the
CPU whenever it likes) and not execution (the UART could be drained per
line at the loop's own cost — the execution architecture's Sec. 10 proposes
the scanline as the visibility rule for exactly this reason). Preserved as
it is; noted as the one boundary whose grain is coarser than the machine's
own observer.

### 3.6 Storage (ADR-0059) — machine time stops; nothing temporal crosses

The write-through runs at a stop point with machine time not advancing
(ADR-0059 D3), so no machine ownership is involved: it is an execution
matter — the card's latency is paid in wall time, the governor re-primes
(`gov_prime`), and the audio ring rides it out when the stop is under its
depth (R0482's 2.7 ms commits do; the first commits' 156–218 ms do not —
R-PERF2/the D8 windows record the consequence). [M, board, R0482's sitting]

### 3.7 The Copper, the sprites, the interrupts, the register paths (Class A) — untouched

None crosses a HAL boundary. [D]

## 4. The execution environment, and what it does to Class C/D

### 4.1 What runs where [C, D]

`boot.S:25–31`: every core but 0 parks in `wfe` with no release address; no
core has `VBAR_EL1` set; DAIF is masked from boot; no interrupt controller
is configured (the execution architecture's Sec. 21.1 lists these as the
facts the SMP Bring-Up release must change). **Aminds runs on one core.**
The three parked cores are an execution resource that exists and is unused;
they are not a boundary the machine model can cross today.

### 4.2 The join latency [H], and where it can be measured

R0490's F-D7 left every Class C/D form a hypothesis on one unmeasured
number: the latency of handing a run to another core and joining its result
before the observer's clock — the smallest measured margin being the beam
race's 8 clocks ≈ 2.26 µs, and R0487 §5.3's [E] for an A72 cross-core
hand-off 40–200 ns a round trip. **That number cannot be measured on this
platform as it stands:** a measurement needs a second core running code,
which needs the core released, a stack, a vector table and a coherency
setting — the SMP Bring-Up release's scope (Sec. 21.1), a `src/` release
triggered by Francesco. Release H can therefore state the bound's ORDER from
the architecture (an [E], as R0487 did) but not measure it; the measurement
is a Gate 4 item of the SMP Bring-Up release, if and when it opens. This is
an **execution** constraint, stated as such: the historical and Aminds
models permit the D form (R0490 §3.5's flush set is complete under P1), the
platform's present configuration does not run it.

### 4.3 The authority rule and the shape a Class D run would have to take [D]

The execution architecture's Sec. 6 forbids a worker from advancing machine
state: it receives an Immutable Work Description and returns Derived
Output; Core 0 commits. A deferred blitter run on a worker fits that shape
only if it is written as one: the run's inputs frozen at hand-off (R0486
P1's capture — the registers, the source words, the obtained-slot
sequence), the worker computing the D words, and **Core 0 landing them in
chip RAM at the flush clock** — the join. The worker never writes chip RAM.
Under that shape the run is derived work in Sec. 6's sense, and Sec. 10's
deterministic event boundary is respected because the commit is Core 0's
and clock-stamped. The same holds for audio (the mix into the sample). This
is the design G must cost and H must prove; it is recorded here so that F's
graph carries the join as an edge with a known owner. **Aminds-architectural
constraint** (Sec. 6, proposed, not ratified), compatible with the D form.

### 4.4 Shared state, synchronisation, memory (brief §8 A–D, F) — as they stand [D, C]

- **Shared state today:** one `am_machine_t` (1,310,928 bytes at R0398,
  Sec. 6's own figure), owned by Core 0, read by the sinks on Core 0;
  the framebuffer (640 × 512 × 4 × 2 halves, the GPU's scan-out reads it —
  the one consumer on another agent, coherent by the explicit clean at each
  present, ADR-0052 A1.1); the audio ring (4,096 pairs, Core 0 writes, the
  DMA engine reads — coherent by the segment discipline of R0454); the UART
  transmit ring (Core 0 writes, the PL011 drains). No CPU-to-CPU shared
  state exists.
- **Synchronisation points today:** the flip's clean and mailbox round-trip
  (B3), the ring's segment hand-off (B2/B4), the storage stop (B6) —
  each measured, none a lock: there is one core. The governor's throttle
  wait is polling by design (ADR-0052 D1) and is the idle that holds time.
- **Memory behaviour:** the host is L1-bound (ipc 1.90, zero L1 misses,
  R0485 §6's proxy evidence); the board proxy ≈ 5.2. The four A72 cores
  share the L2 and the DRAM controller, and the VideoCore shares DRAM with
  all of them (the execution document, `:1819–1823`); a Class D form would
  put the run's inputs and outputs on that shared path with a coherency
  protocol Sec. 13 assigns to the SMP release — cost unmeasured, owner
  named; the L2's size is not stated in this repository and is not stated
  here.
- **Core-local resources:** each core has its own L1 (the host proxy's
  zero L1 misses are a per-core property) and pipeline; L2 and DRAM are
  shared (`:1819–1823`); the GPU and the DMA engines are further agents on
  the same DRAM. A worker's run would compete for the L2/DRAM the display's
  scan-out and the audio DMA already use — Sec. 23's interference
  measurement (the execution document) exists for that.

None of this is measured for a multi-core form because none runs; it is
listed so that F and G do not invent it.

## 5. What this establishes, and what it does not

Establishes [D, C]: the six HAL boundaries and their cadences at the code;
their three-way classification (line and sample Aminds-architectural; the
field historical for the flip, architectural for input and storage; step,
status and stop points execution). Establishes [M, board]: the platform
layer's cost on the busy guest, 12 of 135 capacity points, split 6/3/3
(R0467's ladder). Establishes [D from R0486 M]: the HAL's line boundary is
the ceiling of Denise's run length — the one candidate artificial
serialisation, Aminds-architectural, its value bounded ≤ the deferral's own
1.4 % overhead. Establishes [D]: the blitter's Class B run crosses no HAL
boundary; the audio's is enabled by the ring; the CPU's Class A is
untouched. Establishes [C]: one core runs Aminds; the join latency cannot be
measured until an SMP Bring-Up release exists — Release H's measurement is
conditional on it.

Does not establish: any board figure of its own (all cited from earlier
captures); the cost of the D form's join or its coherency protocol
(unmeasurable today); whether a band-granular display publication would
pay (bounded, not measured); the input latency's actual distribution on the
board (the per-field convention is its ceiling).

Hands to **F** (the graph: the six boundaries are its platform-side nodes,
the join of §4.3 its one cross-core edge, owner named), **G** (the
candidates: the same-core B forms need nothing from the HAL; the D forms
need the SMP release first), **H** (the join latency: an [E] from the
architecture now, a Gate 4 measurement of the SMP release later) and **I**
(the decision: whether V0.2 opens the SMP Bring-Up release — Francesco's).
