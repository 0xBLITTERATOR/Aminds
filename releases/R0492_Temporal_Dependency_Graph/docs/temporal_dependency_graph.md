# The unified temporal dependency graph — CPU, memory, chipset, HAL, platform

**DTP Research Release F (R0492), revision 7 — 2026-09-23** (the review
history, `docs/gate2_blind_review.md`: revision 1 failed on 7 blocking
findings — two distances reversed against R0487, F-D1 quoted without its
scope, the disk and serial edges missing, the register file's class
flattened; revision 2 on 2 — F-D1's scope missing from §2.3's mirror, the
ADF load named as a chip-RAM writer; revision 3 on 1 — §0 had given
Denise's conditional edge the blitter's boundary and shape; revision 4 on
2 — B3's inward edges forgotten in §5 after B9 was added, the grant's
writers and readers misstated against R0485 §3; revision 5 on 1 — a
citation range for R0490's matrix fields two lines wide where the fields
span nine; revision 6 PASS WITH CONDITIONS, applied here as revision 7).** Model in
force this session: Fable (read from the session, not assumed; a research
release runs on the main session under the Gate Model Policy — recorded
per rule 14). Evidence classes as the brief defines them: **[M]**
measured (run and environment named), **[D]** derived from the source at
the line cited, **[I]** inferred, **[E]** estimated, **[H]** hypothesis;
**[C]** a constant read from the code. No `src/` change; no instrument of
its own; no board step. Every figure below is a frozen release's figure,
cited to its file and line; this release adds no measurement, only the
graph that the five before it did not draw — the brief's §10, over the
whole machine at once.

Reads: R0485 (§3 the thirteen-stage order, §4 the observation table
`:181–197` — its last three rows the HAL stages, the loop and the status line, §5 the mechanisms table `:231–246`, E1–E5 `:496–522`), R0486
(P1–P4 `:96–114`, S1–S4 `:124–156`, I1–I4 `:165–172`, T1–T3 `:185–219`,
Q-B1/Q-B2 `:262–290`), R0487 (§3, §4, §5.0–5.3 `:220–283`, §8's §9 table
`:434–448` and classification `:452–466`), R0490 (§3.1–3.11, the flush
sets `:574–695`, `:759–770`, `:780–784`, `:833–837`, F-D1–F-D7 `:916–965`,
§5 `:991–1025`), R0491 (§0, §1's eleven boundaries and classification,
§2, §3.1–3.8, §4.1–4.4, §5); the brief §9–§11; the execution document
Sec. 6, 6.1, 10 as R0491 §4.3 read them, Sec. 7/18.2 as its §3.8, Sec.
21.1 as its §4.1–4.2, Sec. 13 as its §4.4. A citation pass was made before review
(DTP-3, DTP-6, DTP-9): every line below re-read at HEAD, and every
sentence of this document grepped for its mirrors in the release document
and the state file before each commit.

## 0. The result in one paragraph

The graph has **one clock, one bus, one register file and one chip RAM at
its centre**, and every participant's edges to that centre are per clock
or per slot — that is what A–D found, one participant at a time, and it
is what the graph shows when the participants are drawn together: the
**immediate causal edges** are the grant (R0487 5.0–5.1: distance zero
one way, one clock the other), the register paths (R0490 §3.11: zero,
same clock), the IPL (§3.10: the next instruction boundary), the Copper's
writes (§3.3: zero to one clock), the sprites' words (§3.4: the clock),
the beam race (F-D2: 8 clocks at its measured minimum) and the CIAs' E
cycle (§3.9: 5 clocks) — and, across all of §2.1's rows, the limiting
factor is **historical** in every case but two — the atomic instruction handler that collapses the CPU's
internal time is Aminds's and removes work rather than adding an edge,
and the bring-up stage's COLOR00 write (B9) is execution, before any
guest runs. The **deferrable edges** with SPARSE observers are three — the ones a
run-granular form could exploit — with three coarser ones beside them
(the CIAs' E cycle, input to the field, the drive to the card) and three
Class B participants R0490 declined on mass (the CIAs — `:861`, "nothing
worth 0.7 points" — the disk, the serial port):
[the figures in this paragraph are R0490's, M, host]
Denise's pixel pipeline to the line (R0446/ADR-0054, shipped; the run's
bound Aminds-architectural, ADR-0037 D5), the blitter's per-slot work to
its eight-item flush set (R0490 §3.5, Class B on the evidence — its data
coupling TO THE DISPLAY ≥ 36,756 clocks on the demo, F-D1; its CPU-side
input coupling 2,897 at the demo's minimum — 4-plane — R0490 `:504`), and Paula audio's per-slot
work to the 64-clock sample and its seven-item flush set (§3.6, Class B,
under twenty flush events a frame). **No parallelizable deferrable edge
exists today**: each of the three deferrable edges has a same-core form
that is exact by construction and no cross-core form whose join can be
placed before its earliest observer, because the platform runs one core
(R0491 §4.1) and the join latency is unmeasured (F-D7 [H]; DTP-7). The
**conditionally parallelizable edges** are the same three plus one the
machine does not own — the presentation sinks' work, serialised into the
colour clock by the HAL (R0491 §3.8) — the blitter's and audio's conditional on the SMP Bring-Up release and
on the compute-or-adopt shape the execution document's Sec. 6.1 forces
(R0491 §4.3), the presentation work's on the SMP release alone, Denise's
on a band- or field-granular Display Representation (ADR-0037 D5, a
machine-model decision); their limiting factor **execution** for the
platform, **unresolved** for the join, **Aminds-architectural** for
Denise's representation. The **non-parallelizable edges** are everything else — the CPU
(R0487 §8: Class A on the historical constraints alone), Agnus's grid,
the Copper, the sprites, the interrupts, the register paths (R0490 §5) —
**historical** for the ordering that forbids separation in every case,
with four notes R0490 classes otherwise: the register file as one
structure (architectural, `:907–909`), the IPL's two derivation points
(architectural, `:880–881`), and the sprites' and bitplane's
parallelizability verdicts (execution — R0490's "nothing worth it" class,
`:366–367`; `:452`, `:409`). The work unit the dependency structure
derives (brief §9's closing instruction) is therefore not a frame, a
line, an instruction or a clock taken because it is convenient (brief
§9's closing rule) but **the run between two observations of a sparse
observer**: a Denise line-run, a blitter run, an audio
sample-run — and for everything else the clock itself.

## 1. Nodes

Drawn as the brief's §10 asks: producers, consumers, state, the four
kinds of point (observation, invalidation, synchronisation, publication),
and temporal ordering — carried by §2's distance column and by R0485 §3's
ratified thirteen-stage order inside the clock.
Each node names the release that established it.

### 1.1 State (what edges carry)

| state | writers | readers | grain of visibility | source |
|---|---|---|---|---|
| **the clock** (`timing.cck`, `vpos`, `hpos`) | `enter_one_cck` only (R0485 E1) | every participant, every clock | one colour clock | R0485 `:496` |
| **the bus grant** (which participant owns this clock's slot: `dma_slot_taken`, `bpl_claimed`, `cop_claimed`, `blt_claimed`) | the claiming stages — a (the clear), d (audio), e (disk), h (bitplane), i (Copper), j (sprites), l (blitter) — R0485 §3 `:142–153` | the CPU's grant test; the Copper's and the sprites' `bpl_claimed` tests (`:150–151`); `blt_tick`, `dma_slot_taken`'s only reader (`:142`) | the clock | R0485 §3; R0487 5.0 |
| **chip RAM** (512 KB) | the CPU (at its grant), the blitter's D, the disk; the HAL only before a guest runs — the synthetic guest images' loads (`guest.c:139`, `:365`, `:480`, `:600`) and B9's R0438 stage (its Copper list at $2800 and sine words at $2000, `main.c:2859–2860`, `:2868–2869`) | the CPU, bitplane, sprite, Copper, blitter A/B/C, audio, disk DMA | the clock of the grant | R0485 E2; R0490 F-D1 |
| **the custom register file** | the CPU, the Copper, sprite DMA and audio DMA through `am_chipset_custom_write` (R0490 `:890–891`, `:898–900`: AUDxDAT 553/295/494 a frame, sprite words 78/76), the blitter's own (BLTxPT, BBUSY/BZERO), the HAL's bring-up stage (COLOR00, B9) | the CPU, the Copper's WAIT/SKIP, every participant's next tick | the same clock | R0490 §3.11; R0491 B9 |
| **the CIAs' state** | the CPU (E-synchronised), the input models' seams (per field, B3), the timers | the CPU, the IPL derivation | the E cycle (5 CCK) | R0490 §3.9; R0491 §3.5 |
| **the IPL** | `derive_ipl` at ADR-0023 D3's two derivation points — the tick's tail (stage m) and the end of any INTENA/INTREQ write — with the drive's DSKSYN path a further caller of the second (R0490 `:869–873`) | the CPU at the instruction boundary | the next boundary | R0485 `:154`, `:187`; R0490 §3.10 |
| **the Denise pipeline** (run + landing log, R0446) | Denise's input writes, the flush | CLXDAT reads; the line publication | a line (I1) | R0486 S2, I1 |
| **the blitter's pending run** (the model's, if deferred) | the slot stream | the flush set's readers | per flush event | R0490 §3.5 |
| **the audio mix** | the per-slot work | the 64-clock sample | 64 CCK | R0490 §3.6 |
| **the Display Representation line** | Denise at `hpos == 0` | the display sink (B1) | the line | ADR-0037 D5; R0491 B1 |
| **the output queue** (ring + DMA segments, 2,304 pairs) | the sink (B2) | the DMA engine → PWM | ≈ 41.6 ms of OUTPUT slack | R0491 §3.3 |
| **the framebuffer** (two halves) | the sink's stores | the GPU's scan-out at the flip | a field (a pair under LACE) | R0491 B3; ADR-0052 D2 |
| **the input models' queues** | B4/B8 (platform data) | the field tick (B3) | the field | R0491 §3.5 |
| **the diskette medium + shadow** | the drive model (tracks), the HAL (load) | the write-through at a stop point | a field, then the card's time | R0491 §4.4; ADR-0059 A2 |

### 1.2 Producers and consumers (participants)

The machine's: the CPU; Agnus (grid, arbitration, beam counters);
bitplane DMA; the Copper; sprite DMA; the blitter; Paula audio, disk,
serial; the two CIAs; the interrupt derivation; Denise's pipeline. The
platform's (R0491's eleven boundaries): the display sink B1/B1′, the audio
sink B2, the field hook B3, the throttle-wait producer B3′, the drain B4,
the step's reads B5, the status line B6, the stop points B7, the wait hook
B8, the bring-up stages B9. The platform's agents beyond Core 0: the GPU's
scan-out and the audio DMA engine and PWM — and no others: the SD card is
a device Core 0 polls through the wait hook (B8), with no DMA
(`am_sd_rpi4.c:959`) and no shared memory of its own, and the PL011's FIFO
is fed by Core 0 (R0491 §4.4: no second agent on the console path); cores 1–3 parked (`boot.S:24–32`).

### 1.3 The four kinds of point

- **Observation points** — R0485 §4's table (`:181–197`), with its
  instruments-only row (`:194`, `am_chipset_denise_sync`, outside the
  shipped image — R0485 E3 `:512–514`) set aside: a
  CPU register read (its own bus cycle, after that clock's tick); a CPU
  memory read (chip RAM as of the grant clock's tick); the instruction
  boundary (the IPL); a CIA read (the E cycle); the Copper's WAIT/SKIP
  (its clock); the DMA engines (their slots); the display sink (`hpos ==
  0`); the audio sink (every 64 CCK); the storage (once per field at a
  stop point); plus the table's own last three rows — the bring-up stages (`:195`,
  B9), the loop's per-step reads (`:196`, B5) and the status line (`:197`,
  B6) — the latter two read-only observers that flush
  nothing (struct reads, not `am_chipset_custom_read` — R0491 §3.7).
- **Invalidation points** — the flush sets: Denise's five flush sites (an input write, the landing-log's
  overflow — R0486 I2 — a CLXDAT read, the line boundary, and
  `am_chipset_denise_sync` for tests and instruments only; R0485 `:163–165`), the blitter's eight (R0490 `:574–695`),
  audio's seven (`:759–770`), the disk's at least nine (`:780–784`), the
  serial's five (`:833–837`); and the two machine-wide ones: chipset
  reset (item 8 / item 6; reachable from the HAL through B3's /KBRST,
  R0491 §3.1) and the storage's stop (machine time stops; nothing pending
  is invalidated, ADR-0059 D3).
- **Synchronisation points** — inside the machine, the clock itself (every
  participant ticks in the ratified thirteen-stage order, R0485 E2); across
  the HAL, the field (the flip's clean and mailbox round-trip, B3), the
  status line's health mailbox round-trip (B6, bounded only by R0447's
  flip proxy), the segment hand-off (B4), the stop points (B7); none is a
  lock — one core
  (R0491 §4.4).
- **Publication points** — the line (`hpos == 0`, B1), the sample (64
  CCK, B2), the field's flip (B3; a pair under LACE), the storage commit
  (B7); inside the machine, every register write and RAM write is its own
  publication at its clock — the CPU's per bus cycle (R0487 §9 row 12,
  `:446`: "writes are already atomic per bus cycle"), a DMA engine's at
  its slot (R0485 §3; R0490 §3.11).

## 2. Edges, in the brief's five categories

Each edge: producer → consumer, the state it carries, its distance (the
worst-case slack between production and the earliest observation), and
the limiting factor — historical / Aminds-architectural / HAL-execution /
unresolved — with the release that established it.

### 2.1 Immediate causal edges (the result must exist before the next relevant event)

| edge | carries | distance | limiting factor | source |
|---|---|---|---|---|
| Agnus arbitration → every participant | the grant | zero: decided at its own clock | **historical** (one bus, slot-level arbitration, AHRM F-6 as ADR-0013 D3 carries it) | R0487 5.0–5.1, §8 `:434–448`; R0490 §3.1 |
| the blitter's claim and its three denials → the CPU's grant (the slot stream) | the slot | zero: decided at its clock — coupled to the CPU clock by clock for three quarters of the heavy frame [M, host] | **historical** (ADR-0036 D5–D7; BLTPRI) | R0490 `:539–549`, `:551–554` ("that part is Class A and stays") |
| CPU → register file (write) | a word | **one clock**: every participant reads it at the next clock's stage | **historical** | R0487 5.1 `:216`, §9 rows 4–5 `:438–439` |
| CPU → chip RAM (write) | a word | **one clock**: the next DMA slot that reads it | **historical** | R0487 5.1 `:217` |
| chip RAM / register file → CPU (read) | a word | **zero**: the value as of the grant clock's own tick, which precedes the transfer | **historical** | R0485 §4 `:185–186`; R0487 5.1 `:214` |
| Copper → register file | MOVE | zero to one clock; consumed within the clock | **historical** (the Copper writes the register the beam is at) | R0490 §3.3 `:424–431`, F-D5 |
| Copper WAIT/SKIP ← beam, ← BBUSY | a condition | its own clock for the beam (R0485 `:189`); one clock for BBUSY through the BFD gate (R0490 `:495`, `:520`) | **historical** | R0490 §3.3, D8 |
| sprite DMA → Denise | a sprite word | the clock | **historical** | R0490 §3.4 `:448–452` |
| bitplane DMA → Denise | the claim (the slot) | zero for the claim; the data goes to Denise's run (a deferrable edge, 2.2) | **historical** for the claim | R0490 §3.2 `:402–409` |
| blitter D write → bitplane fetch (the beam race) | a word in chip RAM | **8 clocks** at the measured minimum (KS boot), 14 events in 1,000 frames; ≥ 36,756 clocks blitter ↔ display on the heavy demo [M, host] | **historical** (the software races the beam) | R0490 F-D2 `:922`, F-D1 |
| CIA ↔ CPU | CIA registers | the E cycle, 5 CCK | **historical** (ADR-0022/0024) | R0490 §3.9 `:851`; R0485 `:243` |
| INTREQ/INTENA → IPL → CPU | the level | the next instruction boundary | **historical** (sampled between instructions; the sample point's exact place H-7) | R0490 §3.10 `:875`; R0487 §8 |
| Paula audio → AUDxIR | the interrupt | one clock | **historical** | R0490 §3.6 `:748` |
| Paula disk → DSKSYN/DSKBLK, the transfer | words, flags | one clock for the interrupt; the DMA slot for RAM; 112 clocks between words | **historical** | R0490 §3.7 `:806–807` |
| Paula serial → TBE/RBF | flags | one clock for the interrupt, the bit interval for data | **historical** | R0490 §3.8 `:827` |
| CPU internal time → the boundary | the whole instruction's time | charged at the boundary | **Aminds-architectural** — a structure that REMOVES CPU-internal work rather than adding an edge (ADR-0013 D3) | R0487 §8 `:461` |
| the bring-up stages → COLOR00, → chip RAM, → COP1LC/AUD0, → the clock (B9) | R0436's COLOR00 write per line; R0438's Copper list and sample words in chip RAM (`main.c:2859–2860`, `:2868–2869`) with its Copper and Paula arming through the real decode (`:2861–2866`, `:2871–2883` — the DMACON enable at `:2881–2883`); the clock advance | the clock — before any guest runs | **execution** (bring-up instrumentation) | R0491 B9 |

### 2.2 Deferrable edges (the result may wait for a later observation without changing behaviour)

| edge | carries | deferrable to | invalidated by | limiting factor on the DEFERRAL's extent (and, where R0490 declined the participant, its cost verdict) | source |
|---|---|---|---|---|---|
| Denise inputs → the pixel pipeline → CLXDAT / the line | pixels | the line boundary (I1) or the next input write / CLXDAT read | R0486 P1's flush-on-input; the landing log's overflow (I2); a CLXDAT read; the line | **Aminds-architectural**: the bound is ADR-0037 D5's per-line publication (`0037:467, 500–508`), not the HAL's (R0491 §3.2); the EXISTENCE of the slack historical (S2, S4) | R0486 Q-B1 `:262`; R0446/ADR-0054 D1 shipped |
| the slot stream → the blitter's per-slot work → D words, BZERO | A/B/C fetches, minterm, fill, D writes | the earliest of the eight flush events; the end instant follows from the slot stream alone with no input moving (F-D4) | the eight items `:574–695` (RAM read of pending D, foreign write into A/B/C/D, DMACONR until BZERO 0, the end, a register write while busy, the DMA gate, self-overlap, reset) | **historical** for the flush set's members (BZERO, DMACONR, the shared bus); **Aminds-architectural** for the deferral itself (the slot-stream / work split is the model's, R0490 `:551–560`) | R0490 §3.5, F-D3, F-D4; Class B `:709` |
| the slot grid → audio's per-slot work → the sample | fetch, volume, mix | the 64-clock sample boundary | the seven items `:759–770` (an AUDx write, INTREQR/INTENAR read, DMACON/ADKCON audio bits, a CPU read of AUDxPT/AUDxDAT, a foreign write into a pending fetch, reset, the AUDxIR instant) | **Aminds-architectural** for the 64-clock grain (ADR-0046 D2; DTP-8 — R0490 `:788–790` called it historical, decided against); **historical** for the AUDxIR instant | R0490 §3.6 `:748–785`, F-D6 |
| the CIAs' timers → the CIA state | counts | R0490 §3.9's untested sketch: a run of E ticks is a subtraction, with three events that must land on their own clock (a timer underflow and its cascade, a TOD alarm, the keyboard handshake's edges) — Class B, "nothing worth 0.7 points" | those three events | **historical** for the events; declined on mass (execution) | R0490 §3.9 `:854–864`; R0485 `:243` |
| the disk's transfer work | words into RAM at the slot, DSKBLK/DSKSYN | between words (112 clocks) with a flush set of at least nine (`:780–784`) — Class B in kind, declined: "the mass is the idle test, which is a scheduling question (R0485 E3's coarse exits), not a parallelism one" | the nine items | **historical** for the set; declined on mass (execution) | R0490 §3.7 `:806–816` |
| the serial shift register | bits at the bit clock | the bit interval, with a five-item flush set (`:833–837`) — Class B on the inventory's fields, not exercised by the five windows | the five items | **historical**; declined on mass (execution) | R0490 §3.8 `:827–841` |
| input bytes → the models' queues → the seams (B4/B8 → B3) | keystrokes, mouse deltas, switches | the field (19,967 µs) | the field tick | **Aminds-architectural**: the keyboard's per-field visibility is a coarsening of ADR-0034 D2's scanline rule (R0470 I-KB2); the pointing family's field cadence ratified (A1 item 9) | R0491 §3.5 |
| the drive model → the medium → the card (B7) | changed sectors | one field after a commit (ADR-0059 A2) | nothing — machine time stops for the write | **Aminds-architectural** for the cadence, **execution** for the stop's duration | R0491 §3.6 |

### 2.3 Parallelizable deferrable edges (deferrable AND independent enough to run concurrently)

**No MACHINE edge established** — the platform's presentation work is
what R0491 §3.8 calls "a Class C form for the PLATFORM's work" — in this
graph's terms a CONDITIONALLY parallelizable edge (2.4's fourth row,
the brief's Class D), because it too waits on the SMP release; "Class C"
there describes its independence, not its readiness. For
a machine edge to belong here it must be deferrable
(2.2) and its result joinable before its earliest observer from another
core. The three sparse-observer deferrable edges each fail the second test
today for the same two reasons: (i) the platform runs one core — cores
1–3 park in `wfe` with no release address (`boot.S:24–32`; R0491 §4.1);
(ii) the join latency against the smallest measured margin — 8 clocks for the blitter (F-D2; ≈ 2.26 µs at `:728–729`), 64 clocks ≈ 18 µs for audio (R0490
`:748–749`), one line ≈ 64 µs for Denise (I1) — has never been measured on
this platform (F-D7 [H]; R0487 5.3's [E] of tens to a hundred ns each way;
DTP-7). The category stays empty **not because the data forbids it** (F-D1:
the blitter's data coupling TO THE DISPLAY is ≥ 36,756 clocks on the
demo, its CPU-side input coupling 2,897 at the demo's minimum (4-plane; 1,224 on KS boot), R0490 `:504`;
audio's cross-participant RAW/WAR are absent in every measured window) **but
because the second condition is unmeasured and the first is unmet** — the
limiting factor is **execution** (the one-core platform) and **unresolved**
(the join). R0490 §5 said the same in its words: "Nothing is established
as C or D."

### 2.4 Conditionally parallelizable edges (parallelizable only after a new boundary or representation)

| edge | the new boundary it needs | the shape it must take | the observer that bounds it | limiting factor | source |
|---|---|---|---|---|---|
| the blitter's per-slot work, off Core 0 | an SMP Bring-Up release (a released core, a vector table, a coherency protocol — exec doc Sec. 21.1, 13) | **compute-or-adopt**: Core 0 adopts the worker's D words if present at the flush clock, otherwise computes the run itself (Sec. 6.1's "Core 0 never waits for a worker") — never cheaper than the same-core B form in the worst case, a hand-off in every case | the flush set's earliest member; worst measured 8 clocks | **execution** (the platform) + **unresolved** (the join); its standing under Sec. 10's scanline boundary open | R0491 §4.3; R0490 §3.5 `:704–731` |
| audio's per-slot work, off Core 0 | the same release | the same shape; the ≈ 41 ms OUTPUT slack behind B2 lets a late producer deposit a pair without a machine-visible effect, but gives the model no production slack at the sample (R0491 §3.3) | the 64-clock sample; the seven flush items | **execution** + **unresolved** | R0491 §3.3; R0490 §3.6 |
| Denise's run beyond the line | a band- or field-granular Display Representation (a change to ADR-0037 D5 — a machine-model decision, not the HAL's) — and, for any cross-core form of the longer run, the SMP release like the rows above | unknown until designed; R0486 T3: real software fragments the line rarely (≥ 305 of 312 lines one whole run on the demo) | CLXDAT reads (rare); the publication itself | **Aminds-architectural** (the representation) + **execution** (the platform) + **unresolved** (the join), for its cross-core form | R0491 §3.2; R0486 T3 `:205–218`, Q-B1 |
| the sinks' presentation work, off Core 0 (not a machine participant) | the SMP release; the exec doc's Sec. 7 / 18.2 Core 1 presentation pipeline | a Class C form for the PLATFORM's work — the machine's ownership untouched by where its lines are drawn | none in the machine: nothing reads what the sinks produce | **execution** (one core does both today; the 6 + 3 + 3 points of R0491 §2 its measured cost on the busy guest [M, board], a lower bound of ≈ 8.3–9.1 % of speed on the real workload [I]) | R0491 §3.8, §0 |

### 2.5 Non-parallelizable edges (ordering or causality prevents useful separation)

Every edge of 2.1 except B9's (execution, bring-up only), and the
participants that consist of them: **the CPU**
(R0487 §8: distance zero, slack zero, the grant decided at its clock;
"run the CPU on one core and the chipset on another" fails on distance
and density, "decode ahead" on ADR-0035's staleness, "execute ahead and
roll back" on the 68000's visible intermediate state); **Agnus's grid and
arbitration** ("it IS time", R0490 §3.1); **the blitter's slot stream**
(its claim and denials, Class A, R0490 `:551–554` — the half of the
blitter that stays on the main timeline under any deferral); **the Copper** (one Copper, one
beam, writes consumed within the clock — F-D5); **the sprites** (an event
Denise consumes in the clock); **the interrupts** (one IPL); **the
register paths** (the register file is shared state with no latency —
"an Aminds-architectural rendering of a historical same-clock
visibility", R0490 §3.11 `:907–909`); **bitplane's claim** (the slot).
The ORDERING that forbids separation is **historical** in every case;
four of R0490's own notes class a rendering otherwise — the register
file as one structure (**architectural**, `:909`), the IPL's two
derivation points (**architectural**, `:880–881`), the sprites' and
bitplane's parallelizability verdicts (**execution**, R0490's "nothing
worth it" class `:366–367`; `:452`, `:409`) — and the
CPU's internal time collapsed to the boundary is Aminds-architectural and
removes work rather than creating an edge. No edge in this category is
limited by the HAL (R0491 §5: the HAL preserves every ownership and
limits none); the two execution notes are cost verdicts, not limits.

## 3. The brief's §9 questions, consolidated for the candidate subsystems

*(Column sources: Denise — R0446/ADR-0054 and R0486 §3, §5; the blitter —
R0490 §3.5; audio — R0490 §3.6; the CPU — R0487 §8, abbreviated. Classes:
every cell is [D] from its column's source unless marked; row 13's figures are [M, host] where R0490 measured
them and [D] where a decision bounds them.)*

R0487 answered them for the CPU (`:434–448`); R0490 supplied the
per-participant fields of the brief's subsystem matrix (§3, `:354`,
`:367–375`: owner, inputs, outputs, observation, slack, density,
deferrability, parallelizability, synchronisation, risk, class), from
which rows 1–9 and 13 of the blitter's and audio's columns are derived
(rows 10–12 are this release's reading of those fields against P1–P3,
tagged where they are inferences); R0491 answered row 14 for all. Here they
are laid side by side for the three deferrable edges — the only rows the
graph can put anything but "the clock" in — with the CPU as the control.

| §9 | Denise (R0446 shipped) | the blitter's per-slot work | Paula audio's per-slot work | the CPU (control) |
|---|---|---|---|---|
| 1 input event | a Denise-input register write; the beam's clock | the slot the arbitration grants | the audio slot; the period countdown | every grant clock; the IPL |
| 2 consumes | registers only — no chip RAM (S1) | the live registers, read at every word (R0490 `:465–466`) and unchanged during the run by flush item 5 (`:704–706`) + the A/B/C words at their slots + its own earlier D writes + the obtained-slot sequence (`:704–708`) | AUDx registers, chip RAM at the pointer | registers; memory at the grant clock (open set); the IPL; the grant |
| 3 produces | pixels; CLXDAT | D words; BZERO; the end instant | the mixed sample; AUDxIR; the pointer | writes; register state; time |
| 4 first observed | a CLXDAT read; the line's publication | a RAM read of the D range (8 clocks at the measured minimum); a DMACONR read (BZERO); the end | the sample at 64 CCK; AUDxIR at one clock; the pointer at a CPU read | the next colour clock |
| 5 earliest deadline | the next input write / CLXDAT read / `hpos == 0` | the earliest flush event | the sample boundary | the next colour clock |
| 6 safe work before it | the whole run's pixels | the whole run's per-slot work, given the slot stream | the fetch, volume, mix | none beyond what is already collapsed into the handler |
| 7 invalidates | any input write | the eight items | the seven items | any DMA write to a word it will read; any register change; any claim that moves a grant |
| 8 forces observation | CLXDAT; the line | RAM read of D; DMACONR; the end; a register write while busy | the sample; the interrupt; a pointer read | every bus cycle |
| 9 forces synchronisation | the line (I1) | the flush events; reset | the sample; reset | every bus cycle (grant + value), every CPU write (distance 1) |
| 10 an immutable history? | yes — the landing log (R0446) [D] | yes — registers + words at slots + slot sequence, frozen at hand-off (R0490 `:704–708`; P1 for its exactness, P3 for the run-granular form) [D] | yes in kind — the fetched words and the register values at their slots would be the history; R0490 §3.6 names the flush set, not a log [I] | no [D] |
| 11 a deterministic function of it? | yes (P1) | yes, with no input moving (F-D4); the flush restores it when one does | yes | of the whole machine's history only |
| 12 atomic publication? | the line | the flush (materialise to the reader's/writer's clock, not beyond) | the sample | per bus cycle already |
| 13 worst-case slack | one line (bounded by I1) | **8 clocks** measured minimum (KS boot, blitter → bitplane); ≥ 36,756 to the display on the heavy demo, 2,897 from the CPU on 4-plane (`:504`) | **64 clocks** | **zero** |
| 14 the HAL preserves it? | preserved; the line ceiling is the model's | preserved; no HAL boundary in the flush set bar the /KBRST reset | preserved bar the /KBRST reset (flush item 6, R0491 §3.3); ≈ 41 ms OUTPUT slack behind the sample, no production slack | preserved (R0491 §3.4: B5 and B6 its only HAL contacts bar the reset); R0487's own answer, "nothing to preserve" |

The work unit each row derives (brief §9's last instruction): for Denise
the **line-run** (bounded by a decision, not by the machine); for the
blitter **the run between two flush events** (bounded by the software's
own reads — on the demo, the DMACONR poll, F-D3); for audio **the
sample-run** (64 clocks, bounded by a decision — ADR-0046 D2); for the
CPU **the clock**. None of the four is "frame, scanline, instruction or
CCK merely because it is convenient": the first three follow from the
observers, the fourth from the grant.

## 4. Worst-case slack, per candidate (brief §11's first three items)

The costs — execution, communication, synchronisation, waiting,
serialisation, memory, HAL — are Release G's; this section fixes the slack
each cost will be set against, worst case, with its class.

| candidate | earliest possible start | latest valid completion | available slack, worst case | class |
|---|---|---|---|---|
| Denise line-run | the line's first input write (or `hpos == 0`) | the earliest of: the next input write, a CLXDAT read, the next `hpos == 0` | one line's deferrable extent, 226 CCK (R0486 `:217`: the `hpos == 0` clock is never deferred) ≈ 64 µs — **less** when an input write lands mid-line (2.0–7.1 a frame on the demo, 106 on the Kickstart screen; R0486 §4 `:229–231`) | [M, host] for the fragmentation (R0486 §4), [D] for the bound |
| blitter run | BLTSIZE | the earliest flush event | **8 CCK ≈ 2.26 µs** at the measured minimum (a line-mode dot ahead of the beam on KS boot, F-D2); the DMACONR poll ten times a blit on the demo, 843–891 of 896–939 busy reads finding BZERO already 0 (F-D3) | [M, host] |
| audio sample-run | the slot's fetch | the 64-clock boundary | **64 CCK ≈ 18 µs** | [D] |
| the presentation work (platform) | the line's publication / the sample | nothing in the machine — the field's flip for the picture, the output queue's depth for the sound | one field ≈ 20 ms (the flip); ≈ 41.6 ms (the queue, C-AD1) | [D] |
| the CPU | — | — | **zero** | [D] |

Two facts bound every row from outside the machine: the join latency is
unmeasured (F-D7 [H]) and unmeasurable without a `src/` change to the boot
path (R0491 §4.2; DTP-7), and Amdahl's ceiling on any CPU-side lever is
≤ 10.5 % of host time on the demo (R0487 §8, E5) — so [I] the slack most worth a cost model in G is the blitter's (the one
machine participant whose run is bounded by the software's own reads)
and the presentation work's (the one candidate touching no machine
ownership); audio's and Denise's are costed too, against decision-bounded
slack.

## 5. Where the platform sits in the graph

R0491's eleven boundaries are the graph's platform-side nodes; the
machine's edges to them are publications in §1.3's sense (a finished
line, a mixed sample), coarse deferrals in 2.2's (the field, the stop
point), or read-only observations that flush nothing (B5, B6 — R0491 §3.7)
— **no platform node sits on any immediate causal edge between two
machine participants**. The two places the platform's presence is
visible in the machine's own timing are the ones R0491 disclosed under
the brief's §8 E: the keyboard's per-field visibility (an
Aminds-architectural coarsening) and the sinks' work inside the colour
clock (execution — a cost, not a reordering). The graph's one cross-core
edge is the join of 2.4, and it has no measured weight; the SMP Bring-Up
release owns the measurement (DTP-7). Everything else the platform does
— the throttle wait, the wait hook, the status line's reads, the stop
points — runs with machine time stopped or reads without flushing, and
appears in the graph as nodes with no edge into a machine participant's
ownership; two platform nodes carry an edge INTO a machine participant: B3, while a
guest runs (the input models' seams into the CIAs and the ports, /KBRST's
machine reset, DSKCHANGE — R0491 `:205`, `:232–239`, §3.1), and B9, before
any guest runs (R0436's COLOR00 write per line; R0438's chip-RAM words and
its Copper/Paula arming; the clock itself).

## 6. What this establishes, and what it does not

Establishes [D, from A–E's [M]/[D]]: the graph's centre (one clock, one
bus, one register file, one chip RAM) and the per-clock or per-slot
character of every participant's edge to it; the three deferrable edges
and their bounds (Denise's line by decision, the blitter's run by the
software's reads, audio's sample by decision); the empty C category and
the two reasons it is empty (one core; the join unmeasured); the four
conditionally parallelizable edges and the boundary each needs; the
non-parallelizable set, its forbidding ordering historical in every case (four notes classed otherwise by R0490); the derived work
unit, "the run between two observations of a sparse observer". Carries
DTP-8's corrected class (the 64-clock cadence Aminds-architectural) into
the graph at 2.2 — DTP-8's owner item discharged.

Does not establish: any cost (G); any join latency (H, conditional on
the SMP release); whether the compute-or-adopt shape is worth its
hand-off on the demo's blit shapes (G, against F-D3's DMACONR frontier);
whether Sec. 10's scanline boundary admits the flush clock as a crossing
(the execution document's authors, I); a band- or field-granular Display
Representation's value (G); anything about software outside R0490's five
windows.

Hands to **G** (the candidates: the three deferrable edges' same-core B
forms, already shipped for Denise; the four conditional edges' cost
against the slack of §4, worst case; the presentation work as the one
Class C candidate that touches no machine ownership), **H** (the join:
an [E] from the architecture, a measurement conditional on the SMP
release; the adversarial cases R0490 named — self-overlap, a mid-blit
register write, the DMA gate closing, the beam race — as the determinism
obligations of the blitter's edge), and **I** (the decision: the graph
says the machine's parallelism, if any, is in one participant's
per-slot work under a shape that never beats the same-core form in the
worst case, and in the platform's own presentation work; whether V0.2
opens the SMP Bring-Up release for either is Francesco's).
