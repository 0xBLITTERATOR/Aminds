# R0516 — the Scanline Skeleton, Gate 0: sizing the rewrite, naming the decisions

**OPENED 2026-10-01 at Gate 0.** The Roadmap asks this milestone's Gate 0
to *"size it honestly rather than calling it a removal"*. This record does
that from the Reference's own tree (`reference/`, commit `8aa205e5`) and
names the architectural decisions the rewrite needs before any code —
each an ADR with a blind Gate 2 and Francesco's ratification (§6.3).

## What the Reference's spine is, measured

| part | lines | what it does per colour clock |
|---|---|---|
| `am_bus.c` | 1,101 | the grant loop: `am_bus_cpu_cycle` (every CPU chip access, denied clock by clock), `am_bus_elapse` (the per-CCK order: timing tick, every engine's tick, then the CPU's test) |
| `am_chipset.c` | 10,674 | **eight per-CCK engines**: `bpl_tick`, `cop_tick`, `spr_tick`, `aud_tick`, `dsk_tick`, `ser_tick`, `blt_tick`, `den_tick`, in the AHRM priority order, plus the slot classes and claims they share |
| `am_cpu.c` | 56,046 | the 68000: **619 call sites** touch the bus (`am_bus_cpu_cycle` and the memory accessors), each a clock-exact bus cycle that waits on the arbiter |
| `am_memory.c`, `am_cia.c`, `am_drive.c`, `am_timing.c`, `am_machine.c`, the input models | 5,248 | the storage sextet, the two CIAs on the E clock, the drive, the beam counters, composition |

What the scanline model keeps unchanged: every engine's **semantics** —
what a register does, what a fetch loads, the Copper's instruction set, the
Blitter's datapath, Denise's composition, Paula's channels, the 68000's
instruction semantics and its own instruction timing. What it replaces is
**when** each runs and **how** they see each other: the per-CCK
interleaving becomes a line loop; the arbiter's per-slot denial becomes a
per-line budget; the engines' per-CCK claims become per-line plans; the
CPU's clock-exact bus cycles become budget charges with an estimated
position; cross-component effects become positioned, buffered writes merged
at the barrier.

**Honest size.** The CPU's 619 bus-coupled sites do not each change — they
call through a handful of accessors, and it is the accessors that change
from *wait for the arbiter* to *charge the budget and position the write*;
but the accessors' contract (ADR-0015's timed path) is woven through the
instruction timing (the prefetch model, R0425) and must be re-derived, not
re-typed. The chipset's eight engines each lose their per-CCK tick and
gain a per-line step from published state, with their output positioned:
the Copper's step is a *list walk to the line's WAITs* (exact positions),
the display fetch and Denise a *line composition from positioned writes*,
the Blitter a *per-line plan from its budget share*, Paula *the line's
samples from period and position*, the disk and the serial *their line*,
the sprites *their line's fetches from the plan*. The barrier is new code.
The order of magnitude: the spine (`am_bus.c`, the engines' tick halves,
the CPU accessors) is on the order of **5–8 thousand lines rewritten** and
the barrier and budget **2–3 thousand new**, against 73 thousand kept —
not a removal, a transplant of the spine with every organ kept alive.

## The decisions, each an ADR before its code

1. **The line loop and the barrier** — the merge, its tie-break (position;
   then Copper, CPU, Blitter, Paula, disk, CIAs, serial; then program
   order), per-writer chip-RAM write buffers, the published image, the
   Denise one-line-behind pipeline and where its collision publications
   land (§17.3). The determinism check (§4.4) is this ADR's acceptance.
2. **The per-line budget** (§18.3) — the fixed channels' slots from display
   mode and DMA state (exactly, from the Reference's own slot classes,
   which are kept), the Copper's and Blitter's line-start plans, the
   68000's chip-bus opportunities, and the nasty-on/off per-line rule
   computed from line-start state.
3. **The 68000's line time, estimated position and debt** (§20.3) — the
   instruction timing kept; the position of each write as a deterministic
   function of budget consumed; debt carried across the line; **ε derived
   here** and handed to the Oracle.
4. **The Copper at exact positions** — the list walk, WAIT/SKIP at exact
   colour clocks, MOVEs positioned, blits it starts at its position, its
   interrupts positioned.
5. **The Blitter's start and plan** — the provisional barrier start
   (ratified provisional; the measured number is **2 starts per scanline
   peak, 101–102 per frame**, `docs/research/blit_start_rate/`), the
   per-line plan, completion as a closed-form position, the one cross-core
   wait on its data, chip-RAM results positioned.
6. **Positioned interrupts and the CPU's view** — raises as positioned
   events merged with acknowledges, the CPU's immediate view of its own
   writes, VHPOSR/VPOSR as the estimated position.
7. **The event traces for the Oracle** — `F field line bound` for every
   display-reaching estimated write and blit completion, `A field line` for
   audio-register writes; the exporter of the new machine emits them.

Decisions 1–3 are the skeleton proper and come first, as one release
sequence with *Workbench 1.3* as the running proof; 4–7 follow, each
measured by the Oracle. The acceptance set's other two titles are reported
at every release and required at the Independent Components milestone.

## Gate 2 record for ADR-0063 / 0064 / 0065 (decisions 1–3)

| attempt | date | ADR revision | verdict | report |
|---|---|---|---|---|
| 1 | 2026-10-02 | 1 | FAIL — 8 blocking, all accepted; Erratum E1 to §17.3 proposed and ratified (i) the same day | `docs/gate2_blind_review_1.md` |
| 2 | 2026-10-02 | 2 | FAIL — 4 blocking (BL1–BL4), 8 conditions, minors; all accepted | `docs/gate2_blind_review_2.md` |
| 3 | 2026-10-02 | 3 | FAIL — 3 blocking (X1 ε derivation, X2 E2's figures, X3 double booking), 8 conditions K1–K8, 6 minors; 20 of 27 prior findings met; all accepted; the reviewer's slot simulation kept as `docs/gate2_attempt3_reviewer_slot_sim.py` | `docs/gate2_blind_review_3.md` |
| 4 | 2026-10-02 | 4 (commits 2ac0b5fe, 89be95d6) | FAIL — 3 blocking (Y1 the previous-line *count* is censored by its own supply and can starve the CPU; Y2 ε's figures, units and missing terms; Y3 resync points not exact), 7 conditions L1–L7, 5 minors; 10 of 15 prior findings met, 4 partially, 1 not; all accepted; the author re-ran the sweep (`docs/gate2_rev5_*.py`) | `docs/gate2_blind_review_4.md` |
| 5 | 2026-10-02 | 5 (dbb81a9b) | FAIL — 3 blocking (Z1 the entry state is not line-start state and the mechanism drifts in closed loop, its figures withdrawn; Z2 ε still unsound; Z3 resyncs not exact), 6 conditions M1–M6, 8 minors; 11 of 19 attempt-4 findings met, 8 partially. **No revision 6 of the same mechanism: the structural choice goes to Francesco** (`docs/decision_cpu_blitter_one_process.md`) | `docs/gate2_blind_review_5.md` |
| 6 | 2026-10-02 | 6 — on **Erratum E2 as proposed** (Francesco chose A) | FAIL — **the pair is sound** ("should not be revised again"); 7 blocking: E2 incomplete (W1, replacement texts given), the Copper's BFD view (W2), ε not an upper bound and empty on the acceptance set (W3–W6), a log cited that does not exist (W7, corrected at once); 8 conditions, 9 minors. **Second choice to Francesco:** `docs/decision_bus_process.md` (A2 the bus process, ε = 0; A1 the pair with the loose Oracle), with the measured register-access counts of the three titles (`docs/register_access_counts/`) | `docs/gate2_blind_review_6.md` |
| 7 | 2026-10-02 | 7 — on **Manifest v2.1 as proposed** (Francesco chose A2 and confirmed the restatement) | FAIL — structure confirmed (Denise's lag exact, Paula's output publishes nothing, the Oracle works at ε = 0); 4 blocking, all fixable and applied the same day: the drive belongs in the bus process (V1 — one change to Francesco's confirmed reading, reported), the line loop on instruction boundaries with the exporter's input predicate (V2), leftover v2.0 sentences in the Manifest (V3), four citations (V4); 7 conditions, 5 minors | `docs/gate2_blind_review_7.md` |
| 8 | 2026-10-02 | 8 — Manifest v2.1 and Roadmap v2.1 revised accordingly | FAIL — structure holds (the line loop deterministic, the drive inside, Paula's inputs exactly the four samples and volumes, Denise's record complete); 3 blocking, all fixable and applied: the HAL-side models' machine-facing steps execute at the barrier against live bus state (U1 — one more narrowing of the confirmed reading, reported), Paula's split missing from the Manifest and Roadmap (U2), three citations (U3); 7 conditions, 5 minors | `docs/gate2_blind_review_8.md` |
| 9 | 2026-10-02 | 9 | FAIL — **"the design is sound and complete"**; 2 blocking text fixes (§15.6's ownership sentence left behind; the R0493 citation), 7 conditions (where the HAL split falls and the board change it implies; the hash state completed; step boundary everywhere; the exact `CLXDAT` residual; the k-barrier wait), 5 minors; all applied | `docs/gate2_blind_review_9.md` |
| 10 | 2026-10-02 | 10 | **PASS WITH CONDITIONS** — no blocking finding; every attempt-9 finding met; 7 conditions (five leftover phrases, the hash list in D5, a reset between a collision and its barrier — fixed by stamping each delta bit with its last-production clock and dropping bits older than a reset), 7 minors; all applied as revision 11 | `docs/gate2_blind_review_10.md` |

Revision 5 in one paragraph: the nasty-off virtual 68000 replays the
previous line's **gap sequence** closed-loop through the Reference's
monitor (no count limit, the cap on exhaustion — the supply cannot censor
it; author-checked exact under constant demand, no lock-in); ε is **one
dimensionless number per stage**, derived in lines of CPU progress from
six terms with worst cases taken from the full sweep in both directions,
accumulated as B(n) = 1 + Σ terms since the last resync, frozen per title
from the Reference's per-slot trace; resyncs reset to a one-line residual
under decidable mask and arrival conditions; `DSKBYTR` and the racing-blit
range are closed forms; Erratum E2 is restated with eight items and the
sweep's figures.

## Restated under Manifest v2.1 (2026-10-02; the sixth review's N7)

Francesco chose A2: **one bus process** — the 68000, the Copper, the
Blitter, Agnus's arbitration, the audio and disk DMA engines, the drive, the serial
port and the CIAs, the Reference's instruction step and grant loop kept whole — and
Denise, Paula's output, the HAL-side models' host-facing halves and presentation as line-granular processes. The sizing above was made under v2.0 and is superseded: the
spine is **not** rewritten; `den_tick`'s composition and the audio sink
are detached into processes fed by a per-line record, and a barrier with a
hash closes every line. The seven decisions become: **1** the line loop,
the line record, the merge that remains and the hash (ADR-0063); **2** the
bus process, the Reference's arbitration kept as code (ADR-0064); **3**
the 68000 unchanged, what it observes across the barrier, ε = 0
(ADR-0065); **4** Denise's process (ADR-0066); **5** Paula's output
(ADR-0067); **6** the HAL-side models and input at the barrier (ADR-0068);
**7** the exporter and the determinism hash (ADR-0069). The ε apparatus,
the Oracle amendments and the slot simulations of revisions 1–6 are
history, kept in `docs/`.

## Gate 5 — FROZEN 2026-10-02

Francesco ratified the package the same evening (*"ok ratifico pacchetto
v2.1"*): Manifest v2.1, Roadmap v2.1, ADR-0063/0064/0065 at revision 11.
The ADRs' texts were cleaned of their Gate 2 history at ratification
(`docs/adr_history.md` keeps it, with the ten reports). This release carried
no code; its verify is the Reference's standing one. Decisions 4–7
(ADR-0066 Denise's process, ADR-0067 Paula's output, ADR-0068 the HAL-side
models' two halves, ADR-0069 the exporter and the hash) are drafted by the
implementing releases that need them, in the order the Roadmap's Skeleton
text gives: the line loop and the barrier first (R0517), then Denise, then
Paula's output, then the models and the exporter.
