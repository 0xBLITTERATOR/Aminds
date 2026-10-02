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

## What this Gate 0 asks of Francesco

**One choice, A or B — `docs/decision_cpu_blitter_one_process.md`.** Five
blind Gate 2 attempts failed on the same mechanism (the nasty-off slot
split from line-start state). A: the 68000 and the Blitter become one
process inside the line, replaying the Reference's grant loop — exact,
blit start mid-line, ε per event only; costs one independent component
and a Manifest amendment (Erratum E2, replacing the one drafted). B: keep
the Blitter independent and charge the analytic bounds on every nasty-off
blit line. The author recommends A. Revision 6 of the three ADRs follows
the choice.
earlier, for other files: the closure of the Frozen Reference and
Perceptual Oracle milestones, both complete on their acceptance and open
only on his items.
