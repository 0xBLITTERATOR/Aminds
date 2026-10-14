# R0545 — Research findings: the bus process and the CIA

**Research (Roadmap §6): no Gates, no Freeze, may be discarded. No `src/`, ADR or Roadmap change; nothing committed.** Request and framing: `00_brief.md`. Date 2026-10-14. Model: Sonnet 5.5 (see the brief). Evidence: `evidence/` (index in §12); instruments and the release document: `releases/R0545_Bus_CIA_Research/`. Questions for Francesco in plain Italian: `q_domande.md`.

Evidence classes (the DTP track's): **MEASURED** (observed here, with the instrument named), **DERIVED** (arithmetic on measured figures, shown), **INFERRED** (my conclusion from them), **ESTIMATED** (a projection with its basis), **HYPOTHETICAL**. **[host]** is the research host (QEMU VM on Apple Silicon, gcc 14.2, `-O3`); **[board]** is a committed capture; **host shares are not board units** and no host figure is converted to a board figure except as a labelled estimate.

## 0. The short version

1. **What v2.1 grants.** A release may change *how* the bus process computes; it may not change *what* any guest, DMA channel or chip can observe, at the Reference's colour clock (§1). §4.4 makes colour-clock determinism *not* part of the contract and prescribes the proof of an internal reordering (the Oracle at ε = 0, and the per-cycle bus trace); §17.3 and §17.6 forbid any estimate among the bus process's own members. **"Line-granular" gives no approximation freedom inside the bus process.** It gives two structural things: the barrier is a natural catch-up point for state nobody observes between observations, and no other process can notice how the bus process is organised as long as its line record and barrier state are identical (§1.3). **Nothing recommended here needs a Manifest change** (§8). One *interpretation* is Francesco's to confirm: whether §17.2/§17.3's "colour clock by colour clock" describes what the bus process does or requires it to be *evaluated* that way (Q1).
2. **Where the bus process's time goes.** On the host the 68000 is **3.6–6.3 %** of it; **80–90 % is the per-colour-clock machinery** — grant loop and memory decode ≈ 25–30 %, the per-clock dispatch (tick glue, timing, slot classification) ≈ 14–16 %, **audio 15 %** on the two demos, bitplane DMA 8–10 %, the Blitter 8 % on the demos, **the CIA 5.6–8 % by the sampler (≈ 2 % on the board)** (§3.1). On the board (committed `[CK]` lines, *Capricorn One* heavy phase) core 0 runs **556 instructions per colour clock at IPC 1.57**, with branches 22.7 % of instructions, **546 mispredicts a line**, and ≈ 250 cache refills a line: **instruction-bound, not memory-bound** (§3.2).
3. **How the CIA is stepped.** Per **E-clock tick, every fifth colour clock**, by two calls; per colour clock only a `cck % 5` test and the two interrupt-line comparisons. What happens that anyone can see is rare: **0.02–0.18 %** of the E ticks need a synchronisation point (a register access or an enabled underflow) (§3.4).
4. **Candidates.** Twelve, all exact (§5). Two were prototyped and a third was tried and found nil: **a lazy (event-driven) CIA** and **a lazy audio countdown**, both gated, both bit-identical to the unchanged machine on the three titles at ε = 0 with the whole-machine per-line hash identical at 9.6 M barriers and the per-cycle bus trace identical, and both measured **−4.4 … −6.4 %** (CIA) and **−2.8 … −7.7 %** (audio; none on *Workbench*) of the whole serial run on the two demos on the host, stable across three code layouts and under `-flto` (§6). The CIA's gain is **not** the CIA's own work (§6.4) — which is ≈ 2 % on the board — so the host figure should not be carried to the board. A targeted differential test of the CIA caught six deliberately broken variants; the **audio prototype was wrong at first; the per-line hash caught it about 800 fields before the audio output showed it, and the rows never showed it in 2,500 fields** (§6.2).
5. **What it is worth.** On the board **[ESTIMATE]**: lazy CIA ≈ 1.3–1.9 k cycles of 80.5 k a line, lazy audio ≈ 5–8 k, together ≈ 8–12 % of core 0's line on the demos. **The governor holds the machine at `ratio` 100, so no title's `ratio` moves.** What it buys is margin against the bar (16.5 % today on the heaviest phase) and the "capacity above real time" that *State of the Art* is to measure (§7). It is needed by no acceptance criterion now.
6. **Recommendation** (§9). Not urgent. If Francesco wants the margin: **R-A, a lazy CIA, as the pilot** (ADR-0022 amendment, the differential harness, a K-image board A/B); then **R-B, the lazy audio countdown** (ADR-0041 amendment, with an audio differential harness first); then a fresh profile and at most one dispatch-hoisting release. Not worth doing: the 68000 interpreter, the Blitter loop, bitplane scheduling, PGO, `resolve_cycle` (shown nil), a stopped-CPU fast-forward. **Parking it is a defensible answer (Q3).**

## 1. What Manifest v2.1 grants a release that works inside the bus process, and what it withholds (RQ1)

Every sentence below is quoted from the file named and re-checked by
`evidence/verify_quotes.sh`.

### 1.1 What is granted

| # | where | text | what it lets a release do |
|---|---|---|---|
| G1 | Manifest §4.4 (`:733`) | "Determinism at the **colour-clock** level is **not required by this contract**: what it fixes is the published state at every barrier." | The *contract* is the published state at each barrier (§17.3). How the bus process arrives at it is not fixed by §4.4. |
| G2 | §4.4 (`:733`), the v2.1 parenthetical | "the bus process happens to execute the Frozen Reference's colour-clock loop inside the line, so its output is identical to the Reference's as a **measured property** … and not as a constraint of this section; a release that reorders the bus process's internal work must pass the Oracle exactly and should also compare the per-cycle bus trace (ADR-0064 D5)." | Internal reordering is **contemplated** and its proof is **prescribed**: the Oracle at ε = 0 (must), and the per-cycle bus trace (should). |
| G3 | the v2.1 revision entry (`:14`) | "may be reordered by a release the Oracle passes" | The same permission, in the ratification record. |
| G4 | §7.3 (`:1013`) and §4.5 | Performance is third, above maintainability, reproducibility-as-trade-off and convenience. | A release whose purpose is speed is a legitimate trade against *maintainability*, never against fidelity or scanline determinism. |
| G5 | §17.2 (`:1958`) | "Colour clocks remain the unit in which horizontal positions are expressed and the unit in which the bus process interleaves its own members; across processes nothing is interleaved below the line." | The *interleaving* of the bus process's members at colour-clock grain is the thing kept; nothing says each member must be *evaluated* each colour clock. |

### 1.2 What is withheld

| # | where | text | what it forbids |
|---|---|---|---|
| W1 | §17.3 (`:1972`), the rule on what a component may observe | "the **bus process** runs first and alone — its members … see one another at their exact colour clocks, as on the hardware, so no estimate exists among them" … "it reads its CIA timers exactly." | Every *observation* of one member by another (a CPU read of a CIA timer, the CIA's interrupt line reaching `INTREQ`, an audio DMA request, `BBUSY`, `VHPOSR`) must return the Reference's value **at the Reference's colour clock**. |
| W2 | §17.6 (`:2034`) | "Nothing else: the 68000's cycle position, the Copper, the Blitter, Agnus's arbitration, the audio and disk DMA, the drive, the serial port, the CIAs and the beam are the Reference's." | None of these members may be approximated: not in position, not in value. |
| W3 | §17.8 (`:2064`) | "Under v2.1 the machine's stated error bound is zero" | ε = 0: rows exact, audio exact, progress exact. There is no tolerance to spend. |
| W4 | §4.4 (`:742`) | "Scanline determinism is a constraint, not a priority that performance may trade against" | The published state at every barrier is a constraint; Performance (§7.3) ranks only *among trade-offs*. |
| W5 | §17.2 (`:1958`) | "Within a line the **bus process** executes the line colour clock by colour clock, as the Frozen Reference's bus loop does" | Read **literally**, a description of the execution, not of the result. This is the sentence a strict reader would set against *any* lazy or batched evaluation. It is the subject of the first question to Francesco (Q1). |

### 1.3 Where does "line-granular" already give freedom *inside* the bus process?

**Nowhere as a licence to approximate — and that is the precise answer.**

- **Line granularity governs the relations *between* processes**, not inside the bus
  process: Denise one line behind (and `CLXDAT` late by up to a line and a step, disclosed
  in §17.6), Paula's output one line behind, the HAL-side models' machine-facing steps at the
  barrier, input at the first step boundary at or after a line's start. Every effect *among*
  the bus process's own members is exact (W1, W2). So **v2.1 grants no approximation
  inside the bus process**, and none of the candidates below uses one.
- What the granularity **does** give is structural, and it is real:
  1. **The barrier is a natural catch-up point.** State that no member and no
     chip observes *between* two points need only be correct *at* the next observation.
     The observation points inside the line are enumerable: a 68000 access to the
     register, a deadline at which the state raises an interrupt or a DMA request, the
     Denise-visible records (positions fixed), the audio output tap every 64th colour
     clock, the drive's word boundary, and — at the line's end — the barrier hash. A
     component whose state changes by a pure countdown between such points may be evaluated
     **at those points** instead of every colour clock. That is a change of *how*; it
     returns the same value at every observation. Both prototypes in §6 are of this kind.
  2. **There is no cross-core wait inside a line** (§17.3, "No cross-core wait inside a
     line"; §13.5). The bus process may therefore be restructured freely — data layout, loop
     shape, evaluation order among its own members — without any other process noticing,
     *provided* its line record and its barrier state are bit-identical. The cores schedule
     (ADR-0080/0081) consumes exactly those two things.
  3. **Colour-clock determinism is not itself a contract** (G1). A release is therefore
     not bound to reproduce the Reference's *internal* sequence, only the observable one —
     but G2 says it must *prove* it, with the Oracle (must) and the per-cycle bus trace
     (should), and this research adds the whole-machine per-line hash (§6.1), which is
     stronger than the Oracle.
- **What does not follow:** that a state may be left stale "because the Oracle only samples
  rows and audio". The Oracle samples *output*; W1/W2 are about *every* observation. A
  stale CIA timer that no acceptance title reads would pass the Oracle and still violate
  §17.3's "it reads its CIA timers exactly". Every candidate here is therefore designed to
  be exact at **every** observation point, and verified against the stronger instrument.

## 2. How the colour-clock loop steps each component (the code, at `main` `6e8fe37f`)

All of this is read, not measured. Line numbers are `src/machine/` at that commit.

**One colour clock, `enter_one_cck`** (`am_bus.c:91`), reached from four paths: the grant loop inside a 68000 bus cycle (`:704`, "class 1"), the boundary catch-up `settle_debt` (`:314`, "class 2"), `am_bus_elapse` for a stopped CPU (`:808`, "class 0") and the failure-path settle. In order:

1. publish a `BPLCON0` interlace change to the clock (`:95`);
2. `am_timing_tick` (`:104`);
3. on the line wrap (`hpos == 0`): the field counter, and the Denise record is closed, handed over and the next one opened (`:107–120`);
4. **`am_chipset_tick`** (`:125`, below);
5. the drive, **scheduled** since R0467: one load and one equality compare per clock (`:171`, `am_drive_next_boundary_cck`);
6. on the wrap, deliver Paula's samples and Denise's rows (`:205–210`);
7. every 64th clock (`cck % 64`, `:284`) append the audio output stage's inputs to the open record.

**`am_chipset_tick`** (`am_chipset.c:7604–8087`), in executed order: clear `dma_slot_taken`; **the CIA block** (`:7668`: when `cck % 5 == 0`, `am_cia_e_tick` on CIA-A and on CIA-B); on the line wrap CIA-B's TOD tick, and on the frame wrap CIA-A's TOD tick and `VERTB` (`:7685–7695`); the pot/joystick counters; **`aud_tick`** (`:7870`); `dsk_tick` (`:7907`); `ser_tick` (`:7945`); the latch of each CIA's `/IRQ` into `INTREQ` `PORTS`/`EXTER` (`:7985–8001`, **every** clock, level-sensitive); `bpl_tick` (`:8022`); `cop_tick` (`:8042`); `spr_tick` (`:8072`); `blt_tick` (`:8080`); `derive_ipl` if anything changed (`:8084`).

**The 68000** is executed one instruction at a time by `am_machine_step` (`am_machine.c:614`, `am_cpu_execute_instruction`); each of its bus cycles asks the bus for a grant and the bus enters colour clocks until it has one (`am_bus_cpu_cycle`, `am_bus.c:546`); the remainder of an instruction's published time is charged at the boundary (`am_bus_instruction_boundary`, `:1109`). A stopped CPU costs one `am_bus_elapse(1)` — one colour clock — per `am_machine_step`.

**How the CIA is stepped.** *Not* per colour clock and *not* line-granular: **per E-clock tick, every fifth colour clock** (`AM_TIMING_E_PERIOD_CCK`, `am_timing.h:84`), by **two non-inlined calls** (`am_cia_e_tick(&cia_a)`, `am_cia_e_tick(&cia_b)`, `am_chipset.c:7680–7681`; separate translation unit on the host; the board image is `-O3 -flto`). Each call clears the two pulse flags and, for each of Timer A and Timer B that is running, decrements it or — at zero — raises the ICR bit, reloads and toggles (`am_cia.c:99–236`). Per **colour clock** the only CIA work is the `cck % 5` test and the two `irq_line` comparisons that latch `INTREQ` (`:7985–8001`). The TOD is ticked per line (CIA-B) and per frame (CIA-A). The CPU's own register accesses are E-synchronised (5–9 colour clocks, ADR-0024) and reach `am_cia_read`/`am_cia_write` through `am_memory.c`. **That is the whole of the CIA's per-clock structure**; nothing else reads a CIA timer at colour-clock grain.

## 3. Where the time goes (RQ2, RQ3)

### 3.1 Host: the bus process, by component — **[host]**, not board units

Method: §5 of the brief. The profile is of the **lean harness** (the board's posture: `am_machine_step`, sinks attached, presentation log started, no hashing) on *Capricorn One* (12,000 fields, 240 s), *State of the Art* (12,800 fields, 256 s) and *Workbench 1.3* (6,000 fields, 120 s), ROM and ADFs read in place; 4 kHz PC sampling, 169,736 / 232,613 / 93,201 samples. The serial schedule runs Denise on the same thread, so "the bus process" is what remains after taking out the Denise functions (`am_denise.c` and its header), Paula's output (`am_paula.c`) and the harness: **65.1 % / 50.4 % / 50.4 % of the run**.

Share **of the bus process** (the full table is `evidence/host_profile_bus_shares.txt`; line-level top lines `evidence/host_top_lines.txt`):

| component | Capricorn One | State of the Art | Workbench 1.3 |
|---|---:|---:|---:|
| bus: grant loop, arbitration, `enter_one_cck`, records | 15.6 | 16.1 | 17.9 |
| memory / bus path (`resolve_cycle`, `custom_reg_for_cycle`, timed reads) | 13.1 | 11.4 | 7.7 |
| **audio** (`aud_*`) | **15.0** | **15.3** | 1.2 |
| bitplane DMA (`bpl_*`) | 7.6 | 9.2 | 10.0 |
| chipset-tick glue (pot, IRQ latch, `derive_ipl`) | 8.8 | 8.0 | 9.2 |
| Blitter (`blt_*`) | 8.6 | 7.5 | 1.9 |
| **CIA** (the E block in `am_chipset_tick` + `am_cia.c`) | **5.6** | **6.7** | **8.0** |
| 68000 core | 4.8 | 3.6 | 6.3 |
| Copper (`cop_*`) | 3.9 | 4.4 | 4.6 |
| timing tick | 3.5 | 3.7 | 4.7 |
| slot classification | 3.4 | 2.6 | 0.3 |
| sprite DMA | 1.3 | 3.1 | 3.6 |
| disk DMA | 2.1 | 2.0 | 2.7 |
| machine step glue | 2.3 | 1.8 | **13.9** (a stopped CPU: one step per colour clock) |
| serial | 1.0 | 1.0 | 1.2 |
| the rest (records landing, drive, `ipl`, unresolved) | ~3 | ~3 | ~7 |

**Reading [INFERRED from the table]:**

- **The 68000 is not where the time goes** (3.6–6.3 % of the bus process). 80–90 % is the **per-colour-clock machinery**: grant loop, memory decode, the chipset-tick dispatch and the engines it calls. This is the same picture R0485 drew on the cycle-exact machine (§E5: "the 68000 side is at most 10.5 % of the host time, the per-clock chipset bookkeeping 87 %"), and it survives the move to the scanline machine because the bus process *is* that loop.
- **Audio is the largest single participant** on the two demos (15 % of the bus process) even after R0481's countdown fast path: the loop still visits four channels every colour clock. On *Workbench 1.3*, where the channels are quiet (`aud_quiet`), it is 1.2 %.
- **The CIA is 5.6–8 % of the bus process by the sampler**, of which 4.3–4.7 % (*Capricorn One*, *State of the Art*) sit on the one source line that calls `am_cia_e_tick` (`am_chipset.c:7680`) — see §3.3 for why the sampler's figure is an upper bound.
- **Workbench's idle machine is dominated by something else**: 13.9 % in per-step glue, because a stopped 68000 advances one colour clock per `am_machine_step`.

**Caveats, stated up front.** (1) Host shares are not board units; the board's A72 has a different mix of costs (the same host/board difference R0500 and R-PERF1 recorded: the board ran about 5× slower than this host with the same relative picture, `docs/research/2026-09-21_performance_evaluation.md` §0). (2) The host build has **no LTO**; the board is `-O3 -mcpu=cortex-a72 -flto`, where calls across files are inlined, so a "call overhead" that costs something here may cost nothing there. (3) PC sampling at `-O3` attributes by instruction address; skid and out-of-order overlap blur neighbouring lines. (4) Branch and cache behaviour **cannot be measured on this host** (`perf` absent, `perf_event_paranoid` = 3, a QEMU VM). The board's counters are used instead (§3.2).

### 3.2 Board: where core 0's cycles go — **[board, committed captures]**

R0537's `[LP]` classes split the line into the bus process's `Ī` and Denise's `D̄` (R0537 `gate4_board_sitting.md` §5): the bus line is **≈ 64,000–67,000 cycles** (`Ī`), corrected `B̄` **59.0 k** (*State of the Art*), **60.9 k** (*Capricorn One*), **52.4 k** (*Workbench 1.3*) pooled over the valid windows, and **75,521 at the heaviest phase** (*Capricorn One*, `t` = 195; R0544 Gate 0 §3.1). The `[LP]` classes do **not** split the bus process into components; that was never their job.

What *does* say something about the bus process's character is R0542 sitting (c)'s `[CK]` line, which carries core 0's six PMU events per class: `P` (Denise on core 1) and `S` (the in-image serial control). Read from the committed logs (`evidence/board_ck_table.txt`; `tests/target/sitting_c/c{1,2,3}-*.log`), *Capricorn One* heavy phase (`t` = 185–195 s, two boots agree to 0.1 %):

| per line, core 0 | `P` (bus + presentation + HAL, Denise on core 1) | `S` (serial control: bus + Denise) |
|---|---:|---:|
| cycles | **80,525–80,592** | 127,312–127,516 |
| instructions retired | **126,320–126,345** | 207,236–207,620 |
| IPC | **1.57** | 1.63 |
| predicted branches (share of instructions) | 28,730 (**22.7 %**) | 48,470 (23.4 %) |
| mispredicted branches | **546** (1.90 % of predicted) | 769 (1.59 %) |
| L1I refills / L1D refills | 89 / 158 | 101 / 206 |

*State of the Art* (`P`, `t` = 60–185 s): 67–73 k cycles and 114–118 k instructions a line, IPC 1.6–1.7, 0.3–0.5 k mispredicts a line (two windows, `t` = 60 s and `t` = 95 s, read 82.8 k and 85.8 k cycles with IPC 1.40 and 1.38; not explained here).

**Reading [INFERRED/ESTIMATED, as marked]:**

- **The bus process is instruction-bound, not memory-bound.** 126.3 k instructions a line is **556 instructions per colour clock** (227 clocks a line), at 355 cycles per clock. Cache refills are ≈ 250 a line (L1I + L1D) — even at 20 cycles each, un-overlapped, at most ≈ 5 k cycles (6 %) **[ESTIMATE; the latency is assumed]**, and in practice largely hidden. **Instruction count is the lever**: a change that removes work removes cycles in proportion, which is what makes the "removal, not deferral" rule of R0486 apply here.
- **Branches are 22.7 % of all instructions** and **546 a line mispredict** — about **8 k cycles (10 % of `P`) if a mispredict costs ~15 cycles [ESTIMATE; the penalty is assumed, not measured here]**. A per-colour-clock structure with data-dependent tests in every engine is exactly where that comes from; it is also why the loops that test *state that rarely changes* (a CIA timer, four audio channels, three idle DMA engines) are the natural targets.
- **IPC 1.57 on a 3-wide core** means the line is neither at the front end's limit nor stalled on memory: it is long dependent chains plus mispredicts.
- The window at `t` = 200 s (77.6 k cycles, 123.7 k instructions) and after `t` = 205 s (66.6 k, 114.0 k, IPC 1.71, 297 mispredicts) show the same machine in lighter phases: the cycle count follows the instruction count within a few per cent.

The older **per-engine board profile** (`research/Platform_Output_Cost/pmu_profile.md`, 2026-09-06/07, *synthetic busy guest*, before the scanline pivot, one engine per run) is the only board attribution by component that exists. It put **the CIA E-tick at 30.7 net cycles a call, 20 % of clocks, 1.83 % of that run** (`:355`) and the clocks with no E tick at 0.5 cycles (0.12 %, `:359`); **audio at 27.1 cycles a clock, 8.09 %** (`:351`) *before* R0481's fast path; **Copper waiting 3.5 cycles, 1.03 %** (`:356`). It cannot be applied to the current machine unchanged: the guest is not an acceptance title and the code has moved; it is evidence that **the quiet participants were already cheap on the board** (strictly idle engines summed to 6.01 % of that run, Denise's vertical-blank run being 3.75 of it — and Denise is no longer in the bus process).

### 3.3 The CIA's share — three readings that do not agree, and what that means

| reading | figure | class |
|---|---:|---|
| host PC sampler, the CIA's lines (E block + `am_cia.c`) | 5.6 / 6.7 / 8.0 % of the bus process | [host], an **upper bound** (skid onto the call line) |
| host A/B of **variant A** — skip the two calls when both timers are stopped and no pulse is pending (removes the call's work exactly, nothing else) | **+0.2 / −0.3 / −0.2 %** of the whole serial run (−0.9 … +0.2 % at two other layouts) | [host], measured, 4 repetitions: **at most about 1 %, at the layout noise** |
| board, September 2026 per-engine profile, synthetic busy guest | 1.83 % + 0.12 % ≈ **2 %** of that run (≈ 3.4 % of its non-Denise remainder) | [board, committed]; different guest and code |
| instruction count of the compiled paths with the board's flags (`aarch64-none-elf-gcc` 15.2, `-O3 -mcpu=cortex-a72`): `am_cia_e_tick` takes **~18 instructions** with both timers stopped (the function is 79 in all; a running timer adds its decrement or its underflow path); ×2 CIAs, plus the call and the `cck % 5` test | **≈ 9–13 instructions per colour clock = 1.6–2.3 % of 556** | [ESTIMATE] |

**What this means.** The honest reading is that **the CIA is ≈ 2 % of the bus process on the board** (range 1.5–3.4 %), that the host sampler's 5–8 % is inflated by skid, and — important for §6 — that **removing the work the CIA does when idle moves the host by at most about 1 %** (variant A, §6.4). Whatever else a lazy CIA gains on the host (§6.1) is therefore **not** "the CIA's work" and must not be carried to the board as a CIA figure.

### 3.4 How often does anything *observable* happen in the CIA? (RQ3) — **[host, counted]**

Counters inside the unchanged tick (`evidence/cia_event_statistics.txt`): per title, over the whole run.

| | Capricorn One | State of the Art | Workbench 1.3 |
|---|---:|---:|---:|
| E ticks (both CIAs) | 170.0 M (45.4 a line) | 181.3 M | 85.0 M |
| E ticks with **any** timer running | **2.1 %** | **82.0 %** (CIA-B Timer A, 81.8 %) | 23.0 % (CIA-A Timer B) |
| underflows whose ICR source is **enabled** | 5,517 (0.46 a field) | 12,891 (1.01 a field: ≈ 50 a second) | 2,413 (0.40 a field) |
| CPU accesses to CIA registers | 24.5 a field (mostly CIA-A reads) | 2.2 a field | 16.5 a field |
| **points at which a lazy CIA must be synchronised** (accesses + enabled underflows) against E ticks | **0.18 %** | **0.022 %** | **0.12 %** |

**The structure is as favourable as it could be**: in every title the CIA does something the rest of the machine can see **a few hundred to a few tens of thousands of times in minutes**, while the loop visits it 170–181 million times. *State of the Art* keeps one timer running 82 % of the time (it underflows about 50 times a second) so an "idle gate" gains nothing there; an event-driven CIA still reduces its evaluations by a factor of ≈ 4,500.

## 4. What the profile says to look at — a selection rule, not yet a ranking

A component is a good target for an *exact* optimisation when three things hold together, and the profile can say each: (i) it has a **meaningful share** of the bus process; (ii) its state evolves by a **pure countdown or scan between sparse events** — so it can be evaluated at the events and at the observations instead of every clock; (iii) the observations are **few and enumerable** — so the points at which it must be exact are a short list.

| component | (i) share of the bus process, host | (ii) pure countdown between events? | (iii) observations enumerable? | selected? |
|---|---:|---|---|---|
| audio channels | 15 % on the demos | yes: the period counter in `OUT_HI`/`OUT_LO` (R0481 already uses this) | yes: the arc at counter = 1, the DMA slot window, the writes, the barrier | **C2** |
| CIA timers | 5.6–8 % (sampler; ≈ 2 % on the board) | yes: Timer A/B decrement; the chain | yes: 4 register groups, the PB6/PB7 pins, the deadline, the barrier (§3.4: 0.02–0.18 % of the E ticks) | **C1** |
| Copper, sprites, disk, serial | 1–5 % each | partly (their quiet states are gated already) | yes | later, from a board profile (C5) |
| bitplane DMA | 7.6–10 % | no: position-driven, every fetch is a bus event | partly | no (C9) |
| Blitter | 7.5–8.6 % | no: every word is work | — | no (C8) |
| dispatch and grant loop | ≈ 30–32 % (+ memory path 8–13 %) | not a countdown: it is *arriving* at each clock | — | C4 (hoisting), from a fresh profile |
| 68000 core | 3.6–6.3 % | no | — | no (C7) |

The first two rows are the same idea applied twice, and **the CIA is the smaller and the simpler of the two**. That is the argument for doing it first, as the pilot of the pattern, even though audio is worth more.


## 5. The candidate catalogue (RQ4)

Gain classes: **[host]** measured on the host; **[board est.]** an estimate for the board with its basis stated; **[unmeasured]** a share without a gain. Every candidate below is **exact**: it changes how the bus process computes and nothing a guest, a DMA channel or a chip can observe (§1). Anything that is not exact is in §8.

| # | candidate | gain | ε = 0 risk | proof | ADR? | size (a release, repository style) |
|---|---|---|---|---|---|---|
| **C1** | **Lazy (event-driven) CIA timers** — P1 | [host] **−4.4 … −5.7 %** of the serial run (**−7 … −9 %** of the bus process) on the demos; [board est.] see §7 | **low–medium**: a late deadline or a missed sync point is a wrong interrupt time; the model is small, exhaustively differential-testable and its reference (`am_cia_e_tick`) is kept | differential test vs the stepping reference + mutants (done on the prototype); Oracle ε = 0 on 3 titles; whole-machine per-line hash; per-cycle bus trace | **yes**: an amendment to ADR-0022 (the CIA model; the E-clock stream) and a note on ADR-0013 — the form is ADR-0061 A1 (R0467, the drive scheduled) | ≈ 100 lines of code, a differential harness, a mutation runner, `check_hash_coverage` exclusions for the lazy fields |
| **C2** | **Lazy audio countdown** — P2 | [host] **−5.4 … −6.2 %** (*Capricorn One*), **−2.8 … −3.6 %** (*State of the Art*), none on *Workbench*; **−6 … −9 %** of the bus process on the demos | **medium**: more write sites (`AUDx`, `DMACON`, the DMA delivery), more states; **the prototype's first version was wrong and the per-line hash caught it** | the same four proofs **plus** an audio differential harness (random `AUDx`/`DMACON`/`ADKCON` programs vs the stepping reference), which the prototype does not have | **yes**: an amendment to ADR-0041 (the audio quiescence gate; R0481's fast path is its descendant) | ≈ 60 lines of code, a harness, a mutation runner |
| C3 | `resolve_cycle` as a decode — P3 | [host] **nil** (+1.2 … −0.9 %, in the layout noise) | none: exhaustive over 2²⁴ addresses | exhaustive equivalence | no | withdrawn: no gain to buy |
| C4 | The per-colour-clock dispatch: `enter_one_cck` + `am_timing_tick` + the tick's own glue + slot classification | [host share] **≈ 30–32 % of the bus process** (15.6–17.9 + 3.5–4.7 + 8–9.2 + 0.3–3.4; ≈ 46 % on *Workbench* with the machine-step glue); gain **unmeasured** — R0500 (`PLATFORM_INPUT_MILESTONE_STATE.md:105`) found it the largest block that "belongs to nobody" | low if it only hoists what is invariant over a line (the `lace` publication, the line length, the `cck % 5` and `cck % 64` tests); **medium** if it reorders stages (forbidden here) | whole-machine per-line hash, Oracle, trace | probably no (hoisting); yes if a stage order is touched | medium; needs its own fresh line-resolved profile first |
| C5 | Gates for the quiet participants — Copper (`cop_*` 3.9–4.6 %), sprites (1.3–3.6 %), disk (2.0–2.7 %), serial (1.0–1.2 %), drive | [host share] 8–12 % of the bus process **combined**; **[board, 2026-09] these were already cheap**: Copper waiting 3.5 cycles a clock (1.03 % of that run), sprites 0.2, disk/serial/blitter below resolution. **Expect ≤ 1–2 % of the bus process on the board** | low (the R0432–R0434 pattern, three times shipped) | per-participant re-arm test + mutant, hash, Oracle | yes, one per participant (ADR-0041/0042/0043's form) | small each; **not before a board profile says the share is real** |
| C6 | A stopped-CPU run (`STOP`): advance several colour clocks per step | [host] Workbench: 13.9 % of the bus process is per-step glue — but **Workbench is paced** (the Reference reads `ratio` 100 in 35 of 35 windows, R0540), so the gain buys capacity only; exactness needs a next-event scheduler over *all* members | high (it is E1, evaluated in 2026-09 and rejected from the board data: "A (strictly idle, summed) = 6.01 % of the real run") | — | yes | large; **not recommended** |
| C7 | 68000 interpreter (`am_cpu.c`) | [host share] 3.6–6.3 % of the bus process | low | MCL68/SingleStep + Oracle | no | **an Amdahl ceiling of that share**; not recommended |
| C8 | The Blitter's inner word loop | [host share] 7.5–8.6 % on the demos | low–medium | whole-machine hash, Oracle | no | no skip exists (R0493, quoted in the optimisation proposal §3 O-6: "every word is real work"); a code-quality lever; R0496's cadence change is recent; **not recommended now** |
| C9 | Bitplane DMA: a per-line fetch schedule instead of per-clock slot arithmetic | [host share] 7.6–10 % + slot classification 0.3–3.4 % | **medium–high**: a Copper write to `DDFSTRT`/`BPLCON0` mid-line must still take effect at its clock | whole-machine hash + a Copper-write differential | yes | large; R0493's class A ("historically constrained", quoted in `docs/research/optimisation_milestone_proposal.md` §2); **not recommended without C1/C2 having paid** |
| C10 | Compiler-level: PGO, alignment | PGO on the host was **4–6 % slower** (`research/PGO_Layout/findings.md`, 2026-09-08, busy guest); alignment is a lottery of up to 6.9 % (R0460) | none (byte-identical output) | build | R0460's policy stands | **not recommended**; if tried, on the board, not the host |
| C11 | Data layout / cache | [board] L1D+L1I refills ≈ 250 a line, ≤ 6 % if un-overlapped [ESTIMATE]: **not cache-bound** | none | — | no | **nothing to fix** |
| C12 | The `cck % 5` / `cck % 64` tests as phase counters | see §6.4 variant B | none | trivial | no | trivial |

### 5.1 C1 in detail — the lazy CIA

- **Expected gain.** Host, measured: §6.1. Board, **[ESTIMATE]**: the CIA's work is ≈ 9–13 instructions per colour clock of 556 (**1.6–2.3 %** of core 0's instructions on the *Capricorn One* heavy phase), plus whatever the `cck % 5` test and its branch cost on the A72 (§6.4). **A line of 80.5 k cycles would drop by roughly 1.3–1.9 k cycles if instructions map to cycles one for one**. This is what the release's own board A/B must measure; the K image's `[CK] P` and `S` lines (cycles and instructions a line, core 0) are the instrument and need no new one.
- **ε = 0 risk, and the ways to be wrong.** (1) a deadline later than the true underflow → an interrupt raised late; (2) a read of a counter, ICR or PB6/PB7 without a sync; (3) the pulse flags; (4) the reset (a CIA reset at any clock; `RESET` instruction; machine reset); (5) a reader of the CIA struct that bypasses the API — the barrier hash (must sync; it takes a `const` machine), `am_chipset_state_equal` (compares structs; the lazy fields must be excluded or synced), the HAL status prints (none read timers today); (6) `INTREQ`'s level-sensitive re-latch of `PORTS`/`EXTER` every clock (kept: the comparison of `irq_line` is untouched, only *when* `irq_line` rises is lazy, and it rises at the deadline tick). Each is covered by the differential test or named for the release's checklist.
- **Proof.** A differential test against `am_cia_e_tick` stepping (done), the Oracle on the three titles (done), the whole-machine per-line hash on the three titles (done), the per-cycle bus trace (§6.7), a mutation runner (six done).
- **Interaction with the cores schedule and the images (ADR-0080/0081).** The lazy state is in `am_chipset_t` and `am_cia_t`, **owned and touched by the bus process on core 0 only**; Denise's replay on core 1 reads the line record and nothing of it. The record is unchanged (the audio tap's inputs are the *output stage's* `aud_outsample`/`aud_vol`, not the countdown). The `[CK]`, `[LP]` and `pmu:` instruments are unaffected and **are the board A/B**. What does change: (a) **every image's bytes** (bus code), so R0541's `baseline_hashes.txt` and R0543's identity guards (`offbuild_identity.sh`, `check_smp_flip.sh`) are re-baselined by the release, as any bus-code change does; (b) the **board hash images** (H, W; `AMINDS_BOARD_HASH`, R0522) hash the machine at each barrier — that hash must sync the CIAs and flush the audio first, a few tens of cycles, in the hash image only; (c) `tests/check_hash_coverage.sh` demands that every field of `am_cia_t`/`am_chipset_t` be hashed or excluded **by name with a reason**: the lazy bookkeeping (`e_synced`, `next_ev`, the clock pointer, `cck_now`, the horizon) is representation, not machine state, and goes in the exclusion table — the *derived* values it stands for are hashed after a sync, which is exactly what the per-line comparison tested.
- **ADR.** Yes. ADR-0022 fixes the CIA model and its E-clock stream; ADR-0013 the master clock. An evaluation strategy that changes *when* the model's state is computed is architecture in this repository's terms (R0467 amended ADR-0061 for the drive; R0432 wrote ADR-0041 for audio). It would be an amendment, with a blind Gate 2.

### 5.2 C2 in detail — the lazy audio countdown

The same shape as C1 on a larger and more tangled state machine. Its value is larger (§6.2: on the demos audio is 15 % of the bus process, the biggest single participant) and its risk is higher: the prototype was **wrong at first** and the per-line hash found it. A real release would give the audio engine a differential harness before any code, and the amendment would be to ADR-0041 (R0481 shipped the countdown fast path without an ADR move, arguing in the code that it "changes NOTHING observable" and that this is "why no ADR moves"; a *deferred* count — state stale between points — is a different claim and should be ratified). Expected board effect **[ESTIMATE]**: the fast path costs ~10–12 instructions a channel; with four channels playing, 40–50 of 556 instructions a colour clock (7–9 %); the lazy form leaves a compare. The host (−9 % / −6 % of the bus process) is consistent with that order of magnitude.

### 5.3 What the dispatch (C4) would look like, and why it is not first

R0485 (§E5) and R0500 both found the per-clock plumbing the largest block that no participant owns; the profile here agrees (≈ 30 % of the bus process). A hoisting release would take the invariants out of the loop (the `lace` compare, `current_line_length`, the two modulo tests, the `derive_ipl` guard). **It is not first because it has no measured gain yet** — and because, after C1 and C2, the *shape* of what remains in `am_chipset_tick` changes, so a profile taken now would be stale. Its place in the order is third, from a fresh line-resolved profile.

## 6. The prototypes (RQ5)

Three prototypes and two attribution variants were built in the scratch copy (`/home/francesco/projects/r0545-scratch/`, a `git archive` of `main` at `6e8fe37f`, **deleted at the end of this research**); every one is behind its own `-D` so one tree builds the unchanged machine and each candidate. Their diff against `main` is `evidence/prototype.diff` (six files: `am_cia.c/.h`, `am_chipset.c/.h`, `am_memory.c`, `am_machine.c`; the scratch-only counters are under `R0545_STATS`). **None of this is a proposal for the code**: a release writes its own, in this repository's style, with its own ADR.

### 6.1 P1 — lazy (event-driven) CIA timers

**Design.** The CIA keeps `e_synced` (the E-tick index up to which its state is applied), `next_ev` (the E-tick index of the next underflow that can raise an *enabled* interrupt, or none) and a pointer to the chipset's mirror of the master clock. `am_cia_sync` brings the state up to `cck / 5`: it applies the pending E ticks in **runs** — a run of ticks with no underflow only decrements the counters that count E, which is one subtraction; the tick on which something underflows is executed by **`am_cia_e_tick` itself, the unchanged reference code**, so the underflow semantics (ICR, reload, toggle, one-shot stop, Timer B chained to Timer A, the one-E-period pulse) are not re-implemented. `sync` runs before **every** observation: `am_cia_read`, `am_cia_write`, `am_cia_port_b_pin` for PB6/PB7 (the pins a timer can drive) and the barrier hash; and at the **deadline** — the chipset compares `cck == cia_next_cck` once a colour clock (replacing `cck % 5` and the two calls) and syncs both CIAs when it holds, before the `INTREQ` latch of the same tick, exactly where the reference ticks. A deadline exists only for a source whose ICR bit is enabled (or for Timer A while Timer B is enabled and chained to it); with the mask clear a timer is left to run unobserved until the next access. A register write recomputes the deadline (`am_chipset_cia_resched`). A reset adopts the clock (nothing runs, so no ticks are owed).

**Size.** ≈ 100 lines of code in the prototype (`am_cia.c` ≈ 70, `am_chipset.c` ≈ 25, `am_memory.c` 3, `am_machine.c` 2, three fields), plus a 190-line differential test.

**Equivalence evidence [MEASURED, host]:**

1. **A targeted differential test** (`tools/test_cia_lazy.c`): the reference CIA (stepped by `am_cia_e_tick` at every fifth colour clock) and the lazy CIA (driven by sync and the deadline) run side by side over random programs of register accesses at random colour clocks (dense to one access per 10,000 clocks; latches of 0–6, 0–60 and 0–3,000; CRA/CRB modes covering run, one-shot, load, PBON, CNT, Timer-A-chain; ICR mask writes and reads; PB6/PB7 pin reads; resets at arbitrary clocks). It compares **(a) `irq_line` at every colour clock, with no sync in between** — the way the chipset reads it — **(b) every value read**, and **(c) the whole observable state after every access**. **400 seeds × 400,000 colour clocks, 5.05 M accesses, 1.24 M deadlines, `irq_line` asserted for 46.3 M clocks: PASS** (`evidence/cia_lazy_differential.txt`). **Six deliberately broken variants are all caught**: a deadline one E tick late, Timer-B-chain deadline never armed, Timer B's deadline late, a pure run that subtracts one too few, a deadline keyed on the wrong mask bit, and the "adopt" one tick ahead.
2. **The Oracle at ε = 0 on the three titles** (R0541's `oracle_cores.sh` form, serial schedule): *State of the Art* 12,800 fields, *Capricorn One* 12,000, *Workbench 1.3* 6,000 — manifest, rows, raw audio and the barrier stream **byte-identical to the unchanged machine's**, the F lines equal to `golden/<title>/manifest.txt`, `oracle frames` and `oracle audio` against the Frozen Reference **VERDICT PASS, 0 differing** (`evidence/oracle_lazy_cia.txt`).
3. **The whole-machine per-line hash**, `--barrier-groups` (CPU, chipset, **both CIAs**, drive, bus…): `oracle barriers` **PASS identical at 3,993,600 / 3,744,735 / 1,872,000 barriers**. This is stronger than the Oracle: it compares *every* state field at *every* line, including a timer no title ever reads.

**Gain [MEASURED, host], paired A/B (§6.5): −4.4 % to −5.7 % of the whole serial run on *Capricorn One* and *State of the Art* at three code layouts (−5.1 % and −6.4 % with `-flto`), −3.1 % to −7.6 % on *Workbench 1.3* (noisier). That is −7 to −9 % of the bus process.** Attribution variants (§6.4) show that **the work removed — the CIA's idle calls, the modulo — is not what the host gained**; the mechanism is not established.

### 6.2 P2 — lazy audio countdown

**Design.** R0481 already skips the arc for a channel in an output state whose period counter is not at 1; the loop still visits four channels every colour clock. P2 skips the loop itself: after each full evaluation, if every non-quiet channel is in an output state (`OUT_HI`/`OUT_LO`) with a non-zero counter, the chipset records the horizon `cck + min(percnt)` — the first colour clock at which any counter reaches 1 and an arc must run — and `aud_tick` returns at once for every colour clock before it that is outside the audio slot window (`hpos` $0D–$13, where `aud_service` can run). At the next evaluation the skipped decrements are applied in one subtraction. The stored counters are brought up to the clock before anything reads or changes them: a write to an `AUDx` register or to `DMACON` flushes and clears the horizon (writes made by the audio DMA's own delivery, inside the evaluation, do not), and the barrier hash flushes. Nothing else in `aud_tick` is touched; the evaluation that does run is the original code.

**Size.** ≈ 60 lines in `am_chipset.c` plus three fields.

**Equivalence evidence [MEASURED, host]:**

1. **The whole-machine per-line hash caught a real bug in the first version.** The first P2 left the horizon valid across a write to an `AUDx` register or to `DMACON`, so a channel woken by the write could miss its arc. `oracle barriers` against the unchanged machine reported **the first difference at barrier 305,464 (frame 979, vpos 16), group 3 (the chipset's audio fields)**; the raw audio first differed only at byte 7,994,401 (sample 1,998,600, about field 1,803, some 820 fields = 16 s of Amiga time later) and **the rows did not differ at all over the 2,500 fields** (`evidence/audio_first_version_bug.txt`, reproduced from the first version). The fix (clear the horizon on a write to an `AUDx` register or to `DMACON`) made the same 2,500 fields identical at 780,184 barriers. *This is the worth of the stronger instrument: it flagged the broken version some 16 s of Amiga time before the audio output differed, and the frame rule never flagged it.*
2. **The Oracle at ε = 0** on the three titles, with `oracle barriers` identical: *State of the Art* 3,993,600, *Capricorn One* 3,744,735, *Workbench 1.3* 1,872,000 barriers; rows, audio, manifest and barrier stream byte-identical; `oracle frames`/`oracle audio` PASS (`evidence/oracle_lazy_aud.txt`).
3. **P1 + P2 together** and **P1 + P2 + P3** pass the same checks on the three titles (`evidence/oracle_both.txt`, `evidence/oracle_all.txt`).
4. **What is *not* proved:** the three titles drive four channels, DMA on/off, period and volume writes, attach/period modulation to the extent they do; a real release owes a **differential harness for the audio engine** like P1's (random `AUDx`/`DMACON`/`ADKCON` programs against the stepping reference, `aud_percnt` and the output sample compared at every clock). P2's evidence here is *necessary* (three titles, every line) and not *sufficient*.

**Gain [MEASURED, host]:** **−5.4 % to −6.2 % on *Capricorn One*, −2.8 % to −3.6 % on *State of the Art*** (three layouts), none on *Workbench 1.3* (channels quiet; +0.6 % to −1.6 %, inside the layout noise). **−9 % and −6 % of the bus process.**

### 6.3 P3 — `resolve_cycle` as a decode

`resolve_cycle` (`am_memory.c:164`) scans a ten-row window table for every memory access; a ROM fetch walks all ten. P3 replaces the scan with a decision on the address's top byte for the four large windows, falling back to the scan for the small ones. **Equivalence is exhaustive**: `r0545_resolve_selftest` runs all 2²⁴ addresses (with a different upper byte at every address) against the original scan: **0 mismatches**, and three deliberately broken decodes report 262,144, 65,536 and 524,288 mismatches (`evidence/resolve_exhaustive.txt`, which also records a first mutant that was not a mutant); the end-state digests of the timing runs are identical. **Gain: none measurable** (+1.2 % … −0.9 %, in the layout noise; the sampler had put `resolve_cycle` at 3.3 % of the bus process). **A negative result, recorded:** the sampler's share of a function is not the gain of rewriting it; the cost sits in the access pattern, not in the scan.

### 6.4 Attribution: why the idle-call variant is nil and P1 is not

Two attribution variants separate "the work the CIA does" from "everything else P1 changes".

- Variant **A** (`R0545_CIA_IDLE`) skips the two `am_cia_e_tick` calls when both timers are stopped and no pulse is pending — *exactly* the work the CIA does when idle — and changes nothing else. It is bit-identical by inspection and measures **+0.2 / −0.3 / −0.2 %** at the default layout and **−0.8 … −0.5 %** (and −2.9 % on *Workbench* at one layout) at two others: **at most about 1 %**, below the layout noise. (It cannot help *State of the Art*, where a timer runs 82 % of the time.)
- Variant **B** (`R0545_CIA_PHASE`) keeps calling `am_cia_e_tick` every fifth clock but replaces the 64-bit `cck % 5` test by a precomputed compare: **+0.4 / −0.8 / −1.8 %** at the default layout, **+0.9 / +0.5 / +1.7 %** at alignment 64: **nil**.

So **P1's host gain (−4.4 … −5.7 %) is neither the CIA's calls nor the modulo.** It survives the three function alignments (§6.5) and survives **`-O3 -flto`** — the board's build (*Capricorn One* −5.1 %, *State of the Art* −6.4 %, *Workbench* −1.8 %, noisy; `evidence/prototype_timing.txt`) — so it is not a cross-file call effect either. **Its mechanism on this host is not established here.** A plausible class is the code generation of the very large `am_chipset_tick` once a call and its spills leave its hot path, but that is a hypothesis, not a finding. What follows for the recommendation: **the CIA's own work is ≈ 2 % of the bus process on the board (§3.3); anything above that on the host is an effect of this compiler and this core, and the board's K-image A/B is the only thing that can say whether it recurs on the A72.**

**An observation for the board, [INFERRED from a disassembly, not measured].** Compiled with the board's flags (`aarch64-none-elf-gcc` 15.2.1 `-O3 -mcpu=cortex-a72`, `evidence/board_flags_am_cia_e_tick.txt`), `am_cia_e_tick` begins `strb wzr,[x1,#19]` (Timer B's pulse flag) and shortly after `ldr x0,[x1,#16]`, an 8-byte load covering bytes 16–23, **including the byte just stored**. A load wider than a recent store it overlaps is the textbook case in which store-to-load forwarding is not possible and the load waits. Whether the Cortex-A72 stalls here, and for how long, is **not established in this research** (the source to read is the Cortex-A72 TRM, at the release's Gate 0, per `GATE0_RESEARCH_PROTOCOL`); the host's compile of the same function uses byte loads and has no such pair. It is recorded because it would explain a board cost larger than the instruction count suggests, and because the lazy CIA removes the pair from the per-clock path.

### 6.5 Method note: layout, and why every host figure here is paired and repeated

R0460 measured that **one build flag (`-falign-functions=64`) costs 6.90 %** and that "the mechanism is the **relative** placement of hot code". Every host figure above is therefore (a) an **interleaved A/B** of builds that differ only by the candidate, pinned to one CPU, 3–4 repetitions, sd ≤ 0.5 % except *Workbench*, whose sd reaches 2–3 %; (b) **repeated at three function alignments** (default, 16, 64); (c) accompanied by the **end-state digest** (CPU, chipset, both CIAs after sync, audio state, rows+audio when `-d`) which is identical to the unchanged machine's in every build. A change that moved by less than the alignment-to-alignment spread (P3, A, P2 on *Workbench*) is reported as **nil**, not as a small gain. The remaining gains (P1, P2) are stable across all three layouts to about one percentage point on the two demos.

### 6.6 What the prototypes do not establish

- **Board units.** Nothing here is a board figure. The host is a QEMU VM on Apple Silicon without LTO; the board is a Cortex-A72, `-O3 -flto`, instruction-bound at IPC 1.57. §7 converts with stated bases and labels the result [ESTIMATE].
- **The cores schedule.** The prototypes ran on the serial schedule (and one `refexport_cores` check, §6.7); the bus process runs on core 0 in both, so the logic is the same, but the *timing* effect on the replay wait counters is a board matter.
- **A sufficient proof for P2** (§6.2 item 4) **or for P1 beyond the differential model** (the model uses the real `am_cia.c`; a release adds the memory-path and drive-pin call sites to the harness).
- **Programs other than the three titles.** Every comparison above is over the acceptance set (and the differential model for the CIA); the prototypes were not run on *Bubble Bobble*, *Monkey Island* or the other ADFs on the host.

### 6.7 The per-cycle bus trace, and the cores schedule

- **The per-cycle bus trace** (§4.4: a release that reorders internal work "should also compare the per-cycle bus trace (ADR-0064 D5)"). The harness attaches `am_bus_trace_attach` with a 4,096-record buffer and folds every record (colour clock, address, waits, published *n*, kind, direction, width, class, `e_wait`, `steal_wait`) into an FNV-1a digest after each step. Over **2,500 / 2,500 / 1,500 fields from power-on** of *Capricorn One* / *State of the Art* / *Workbench 1.3* — **83,983,943 / 62,994,770 / 19,702,529 records, none dropped** — the digest of the unchanged machine, P1, P2, P1 + P2 and P1 + P2 + P3 is **identical for all five on all three titles** (`evidence/trace_equivalence.txt`). This is a stronger statement about the 68000's bus cycles than the Oracle can make: it says *when each granted cycle happened*.
- **The cores schedule.** `refexport_cores` (Denise's replay on a worker thread, the ADR-0080 queue and drains, `--cores-delay-seed 1`, pinned to two CPUs) with P1 + P2 + P3 on *Capricorn One*, 12,000 fields: the manifest, the rows, the raw audio and the barrier stream with groups are **byte-identical to the unchanged serial machine's**; the counters read `fqw 0`, `ww 12000`, `mw 6685`, no stall (`evidence/cores_check.txt`). The worker's `rcm` read 1.06 ms against R0541's 100 µs reading rule on this VM; I did not run the unchanged cores exporter beside it, so I do not attribute it (it is the worker's CPU time per replay, not the bus process's).

## 7. What the candidates are worth — from host to board, and what the governor does with it

**Conversion, with the basis, labelled [ESTIMATE]** (host figures are not board units; Roadmap §9B):

| | basis | core 0, *Capricorn One* heavy phase (`P`: 80.5 k cycles, 126.3 k instructions a line) |
|---|---|---|
| C1 lazy CIA | 9–13 instructions a colour clock of 556 (§3.3); plus the modulo test | **−1.3 … −1.9 k cycles a line (−1.6 … −2.3 %)** |
| C2 lazy audio | 40–50 instructions a colour clock of 556 with four channels playing (§5.2); the host puts it at 6–9 % of the bus process | **−5 … −8 k cycles a line (−6 … −10 %)** |
| C1 + C2 | additive on the host to within about one point (P1 + P2 = −11.7 % against −4.8 % and −5.9 % separately) | **−6 … −10 k cycles (−8 … −12 %), `P` from ≈ 80.5 k to ≈ 71 … 74 k** |

These ranges are wide because the board has not measured the components and the conversion assumes one instruction retires per ≈ 0.64 cycles (IPC 1.57) whatever it is. The **only** way to turn them into a board figure is the release's own K-image sitting: `[CK] P`/`S` give cycles and instructions per line on core 0, with the serial control in the same image.

**What a faster bus process is worth under the governor — said plainly.** R0544 Gate 0 (§0.2, quoting R0540's Gate 0) records that the governor holds the machine at `ratio` 100: "neither `ratio` nor cycles per field can exceed the bar". *Capricorn One*'s heavy phase already measures `P` = 80.5 k cycles a line against the bar `T` ≤ 96,450 (`COMPONENTS_ON_CORES_MILESTONE_STATE.md`): **16.5 % below it**. Taking 6–10 k cycles out would not change any title's `ratio` (it is 100). It would buy:

1. **margin** against the bar — from 16.5 % to ≈ 23–27 % on the heaviest phase of the acceptance set, and a bigger one for any title heavier than those three (the state file records R-DN6, "the board does not hold 100 % in play", as open; the bus process is where "the speed-up that remains" is, R0544);
2. **the figure the last milestone asks for** — *State of the Art*'s "the machine's capacity above real time, unpaced" (Roadmap §9B): capacity is the line budget over the line cost, so it rises exactly as `P` falls;

It would not buy any acceptance criterion of *Components on Cores* (which R0544 recommends closing on measurement). **Whether margin and capacity are worth three small releases is Francesco's decision** (Q3), and "park it" is a defensible answer: nothing in the Roadmap's acceptance set needs it before *State of the Art*.

## 8. What would need a Manifest change — and is not recommended

**None of the candidates in §5 needs one.** C1–C12 are exact at every observation point (§1). The following ideas would give more or different gain *only* by being inexact; each would need a change that is **Francesco's alone**, and **none is recommended**:

| idea | which clause it breaks | why it is not needed |
|---|---|---|
| Evaluate the CIA timers once a line (read at the line start) | §17.3 "it reads its CIA timers exactly"; §17.6 "the CIAs … are the Reference's" | P1 already reduces the evaluations by a factor of 500–4,500 *exactly*; coarser grain adds almost nothing |
| Evaluate audio countdowns per 64 colour clocks (the tap's cadence) | §17.6 "the audio and disk DMA" are the Reference's; ε = 0 on audio (§17.8) | P2 is exact and the countdown is already a subtraction at the event |
| Let the 68000 run ahead of the DMA engines by a bounded error (v2.0's estimate-and-debt) | §17.3 (v2.1 withdrew exactly this) | withdrawn in v2.1 on Francesco's choice A2 (2026-10-02), after the blind reviews its revision entry records |
| Compare only rows and audio and skip the per-line hash on acceptance | §4.4 ("should also compare the per-cycle bus trace") | the stronger instrument costs nothing at runtime; it found the P2 bug |
| Leave a CIA timer stale when no title reads it | §17.3 / §17.6 as above | the Oracle samples output; the Manifest binds the guest-visible state for *any* program (§1.3) |

**One reading that is Francesco's to settle** (Q1) is not a Manifest *change* but an *interpretation*: §17.2/§17.3 say the bus process "executes the line colour clock by colour clock, as the Frozen Reference's bus loop does" (W5), while §4.4's parenthetical and the v2.1 revision entry say that colour-clock determinism "is not required" and that internal work "may be reordered by a release the Oracle passes". This research reads the first as a description of what the bus process *does* today and the second as the licence for a release to change *how*, so long as every observation is exact. If Francesco reads W5 as a requirement of per-clock *evaluation*, every candidate in §5 would need a one-sentence erratum first — and that sentence is his.

## 9. Recommendation

**A ranked list of releases, each under the ordinary Gates; none is urgent.** (Gate Model Policy: Sonnet by default; none of these introduces new CPU state; the blind Gate 2 as R0543 ran it. The model for each Gate is decided at that release's Gate 0.)

1. **R-A — Lazy CIA (C1), the pilot.** Gate 0: this record. Gate 1: the specification and **ADR-0022 Amendment A1** (the sync points, the deadline rule, the reset). Gate 2: blind review. Gate 3: the code, the differential harness against `am_cia_e_tick`, the mutation runner, the hash-coverage exclusions, the baseline re-baselined. Gate 4: Oracle ε = 0 on the three titles on the host, the whole-machine per-line hash, the per-cycle bus trace; **a board sitting by Francesco** — a K-image comparison in the form of R0543's run sheet, reading `[CK] P`/`S` — for the board figure. Expected: ≈ 1.3–1.9 k cycles a line [ESTIMATE]. *Why first:* the smallest, the best-understood, the best-tested (400 seeds × 400 k clocks, six mutants), and it fixes the pattern (a sync-point list, a deadline, a reference kept as test oracle) that C2 reuses.
2. **R-B — Lazy audio countdown (C2).** After R-A has shipped and its board A/B has been read. Gate 1 includes the audio differential harness *before* the code; **ADR-0041 Amendment**. Expected: ≈ 5–8 k cycles a line on the demos [ESTIMATE]; the highest value and the highest risk of the list.
3. **R-C — A fresh line-resolved profile on the shipped machine, then the dispatch (C4).** After R-A and R-B, because they change what is left. A research step first (this record's method, on the board's `[CK]`/`[LP]` plus a host profile), then at most one hoisting release.
4. **C5 (quiet participants) only if a board profile shows a share** — the September board data say the share is small.

**Not worth doing:** the 68000 interpreter (C7, an Amdahl ceiling of 4–6 %), the Blitter inner loop (C8), bitplane scheduling (C9), PGO/alignment (C10), `resolve_cycle` (C3, shown nil), a stopped-CPU fast-forward (C6, which is E1 in disguise). **Not recommended, and not needed: anything that relaxes ε = 0** (§8).

**If Francesco's answer to Q3 is that margin and capacity are not wanted yet, "not worth it *now*" is the right reading of this research, and nothing is lost:** the record, the prototypes' patch, the differential harness and the method are kept, and the case reopens when *State of the Art* is read, or when a title is found that does not hold 100.

## 10. Questions for Francesco

The full text, in plain Italian with a suggested answer to each, is `q_domande.md`. In one line each:

- **Q1** Is the reading of §4.4 / the v2.1 revision entry right — that a release may change *how* the bus process computes, so long as every observation is exact — or does "colour clock by colour clock" (§17.2/§17.3) need an erratum first?
- **Q2** May the research's host numbers and the board estimates stand as the basis for opening R-A, or does he want a board profile of the bus process first?
- **Q3** Are margin and capacity above real time worth three small releases now, or parked until *State of the Art*?
- **Q4** Open R-A (the lazy CIA) as the pilot, with an ADR-0022 amendment?
- **Q5** Is the 2026-09-29 refusal of the optimisation programme (O-1…O-7, "non ratifico, respingo tutte le ADR e le ultime due release") still binding on this kind of release?
- **Q6** Is the per-cycle bus trace comparison (§4.4: "should") to be made a *must* for these releases?
- **Q7** Where does the research record live: kept uncommitted for his reading, or committed as a research record?

## 11. What this research did not establish

- **Any board figure for the bus process's components.** The only by-component board profile is September's, on a synthetic guest. The estimates of §7 are instruction-count arguments.
- **Whether the host's P1 gain, which is not the CIA's work (§6.4), will appear on the board.** The board has LTO and a different branch predictor; the host's gain is unexplained (§6.4), and whether it recurs on the A72 is a question only the K-image A/B answers.
- **A sufficient equivalence proof for the audio prototype** (§6.2 item 4).
- **The interaction with the cores schedule's wait counters on the board.** A faster core 0 changes the balance with core 1 (`fqw`, `ww`, `mw`); R0542's counters measure it.
- **Anything on Workbench's idle machine beyond §3.1:** it is paced, so it was not pursued.

## 12. Evidence index

`docs/research/r0545_bus_cia/evidence/` (all text; no ROM, ADF or firmware bytes):

| file | what it is | class |
|---|---|---|
| `host_env.txt` | the host: `uname`, `lscpu` lines, compiler, flags, `perf` absent | MEASURED |
| `host_profile_bus_shares.txt` | the bus process by component, three titles (§3.1) | MEASURED [host] |
| `host_top_lines.txt` | the hottest source lines of the bus process, three titles | MEASURED [host] |
| `cia_event_statistics.txt` | E ticks, timers running, underflows, CPU accesses, per title (§3.4) | MEASURED [host] |
| `board_ck_table.txt` | `[CK]` P/S readings per line from R0542 sitting (c) (§3.2) | DERIVED [board, committed] |
| `board_flags_am_cia_e_tick.txt` | `am_cia_e_tick` compiled with the board's flags (§3.3, §6.4) | MEASURED (a compile) |
| `prototype_timing.txt` | every A/B timing: default layout, two alignments, `-flto`, attribution variants (§6) | MEASURED [host] |
| `audio_first_version_bug.txt` | the reproduction of the audio prototype's first, wrong version (§6.2) | MEASURED |
| `cia_lazy_differential.txt` | the CIA differential test and its six broken variants (§6.1) | MEASURED |
| `oracle_lazy_cia.txt`, `oracle_lazy_aud.txt`, `oracle_both.txt`, `oracle_all.txt` | the Oracle and the per-line hash on the three titles, per prototype | MEASURED |
| `trace_equivalence.txt` | the per-cycle bus trace digests, five builds, three titles (§6.7) | MEASURED |
| `cores_check.txt` | `refexport_cores` with the prototypes (§6.7) | MEASURED |
| `resolve_exhaustive.txt` | the exhaustive decode equivalence and its broken variant (§6.3) | MEASURED |
| `prototype.diff` | the scratch patch against `main` `6e8fe37f` (six files) | the prototypes |
| `verify_quotes.sh` | every quotation, as a fixed-string grep | — |

`releases/R0545_Bus_CIA_Research/tools/`: the PC sampler (`sampler.c`), its symbolisers (`analyse.py`, `cats.py`, `busshare.py`, `toplines.py`), the lean harness (`bench_bus.c`; `-d` digests rows and audio, `-t` digests the bus trace), the CIA differential test (`test_cia_lazy.c`), the decode self-test driver (`test_resolve.c`), and the A/B, Oracle and final-check drivers (`abn.sh`, `oracle_cmp.sh`, `run_bb.sh`, `run_final.sh`). They were written for the scratch tree and name its paths; they are a record of the method, not repository tooling.

**The scratch tree** (`/home/francesco/projects/r0545-scratch/`, 260 MB of `git archive` and builds) **is deleted** at the end of the research; the patch above is what a release would start from, and the numbers in this file are what it measured.
