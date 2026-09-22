# R0485 — Temporal Model Inventory

**Research artifact (Roadmap §6) recorded as a release (Manifest §28).
Revision 7 — FROZEN. Six blind review attempts (`gate2_blind_review.md`):
7 B / 13 C / 11 M, 2 B / 7 C / 6 M, 2 B / 4 C / 5 M, 2 B / 3 C / 4 M, 1 B /
3 C / 5 M, then PASS WITH CONDITIONS (0 B / 2 C / 4 M) — every finding
verified against the source and applied.** It maps the
machine's causal structure **as it is built and ratified today**: who advances
time, the order of the participants inside one colour clock, what each
consumes and produces, when and by whom a result is first observable, and which
temporal-decoupling mechanisms the model already contains. It classifies
nothing as deferrable or parallelisable (Releases G–H) and judges neither the
MC68000 (C) nor the chipset (D) beyond stating their structure.

**Evidence classes.** The brief's §19 classes are used as defined there —
**[M]** measured, **[D]** logically derived from documented machine behaviour
or validated (ratified) architecture, **[I]** inferred, **[E]** estimated,
**[H]** hypothetical — plus one this inventory needs and declares: **[C]** =
*read from the code at the cited line*. A [C] statement is an implementation
fact, not evidence of architectural intent (brief §1: *"code is not evidence of
architectural intent by itself"*); where an ADR also decides it, both are
cited and the class is [D]. Line numbers are those of `main` at `5f410a12`.

---

## 1. Who advances time — the master structure

**Fact 1.1 [D].** Machine time is a monotonic 64-bit colour-clock counter owned
by `am_timing_t`, advanced by `am_timing_tick` one CCK per call; the 68000
clock is defined as exactly 2 × CCK; no frequency exists inside the machine
(ADR-0013 Decision 1). **One qualification the record carries [C]:** a machine
reset rewinds it — `am_machine_reset` → `am_timing_reset` returns `cck` and
`frame` to zero (`am_machine.c:159`, `:182`), and the shipped loop takes that
reset on /KBRST (R0475; `main.c:2138–2139`; `guest.c:857–860`: *"MACHINE TIME
CAN REWIND"*). Any pending-history or frontier design must say what a rewind
does to it.

**Fact 1.2 [D].** `am_machine_step` advances the machine by one of three
amounts — one CCK when no instruction executes, one exception sequence, or one
instruction with its bus waits — and *in every case time advances only through
one-CCK ticks* (ADR-0013 Decision 2).

**Fact 1.3 [D] — while an instruction executes, the CPU's bus cycles are what
advance the machine.** The execution model is ADR-0013's A3: *atomic
instruction handlers; every CPU bus cycle timed through the memory access
path; the chipset caught up lazily, one CCK at a time, at each bus cycle and
each instruction boundary* (Decision 3). In code [C]: `am_bus_cpu_cycle`
(`am_bus.c:446`) first settles the previous cycle's debt (`settle_debt`, one
`enter_one_cck` per owed CCK), then spins the grant loop — one `enter_one_cck`
per ineligible or stolen slot — then records `AM_BUS_CYCLE_CCK` (2) as new debt
to be settled by the next cycle or the boundary; an E-synchronised access
computes its duration and settles it *inside the same call*, leaving no debt.
`am_bus_instruction_boundary` (`:952`) settles what the instruction's internal
cycles owe (ADR-0013 D3(c), ADR-0015 D5).

**Fact 1.4 [C] — inside `src/`, `enter_one_cck` (`am_bus.c:79`) is the only
caller of `am_timing_tick` (`:92`), and it has three call sites:** `settle_debt`
(`:255`), the grant loop (`:593`) and `am_bus_elapse` (`:711`). Those three are
reached by:

1. **the CPU bus cycle** — `am_bus_cpu_cycle` (`:446`): `settle_debt` for the
   previous cycle's debt, then the grant loop;
2. **the instruction boundary** — `am_bus_instruction_boundary` (`:952`):
   `am_bus_settle` (`:968`, on the success path of every instruction) and then
   `am_bus_elapse` for the documented remainder (`:998`);
3. **an explicit elapse** — `am_bus_elapse` (`:696`) called by
   `am_machine_step` for a STOPped CPU (`am_machine.c:406`, one CCK per step;
   the code's own words: *"the machine is not stopped, only the CPU is"*) and
   by HAL stages that run the machine without a CPU (`main.c:2626`, `:2826`);
4. **the failure-path settle** — `am_bus_settle` (`:685`) called directly by
   `am_machine_step` when a step fails after a grant (`am_machine.c:350`,
   `:430`, `:565`, `:587`; ADR-0015 D6's contract).

Host tests also call `am_timing_tick` (22 sites) and `am_bus_settle` (59
sites) directly on composed machines under `tests/machine/`; that is test
scaffolding, outside the machine's own paths.

**Consequence 1.5 [D].** While the CPU executes, the chipset advances in whole
colour clocks *serially, inside the CPU's own call*; when the CPU is stopped or
absent, it advances through path 3 — still serially, still one CCK at a time.
There is no chipset "thread" and no chipset clock of its own. **Every later
analysis of "CPU/chipset separation" starts from this: today the chipset never
advances except as a consequence of a call that the CPU's step, or an explicit
elapse, makes.**

**Consequence 1.6 [D].** The CPU's *internal* time (decode, effective-address
arithmetic, ALU work) has **no colour-clock resolution in the model**: an
instruction handler is atomic and its internal cycles are charged as a count at
the boundary (ADR-0013 D3; ADR-0015 D5). Only bus cycles are placed in CCK
time. This is an *Aminds architectural* fact, not a historical one — the real
68000's microcode runs in real time between bus cycles — and it shapes
Release C: the question "can execution be separated from commit" meets a model
in which execution already happens at one instant per instruction.

**Fact 1.7 [D] — arbitration is decided per CCK, never predicted.** A CPU
arbitrated access waits until `cpu_slot_is_eligible` (`am_bus.c:271`): an
**even** `hpos` by `AM_SLOT_CPU_ELIGIBLE` (`am_chipset.h:2936`, a macro whose
parameter is named `cck` but which the bus applies to `hpos`, `am_bus.c:283` —
the parity is `hpos`'s, because line lengths are odd, `0015:232`), not claimed
by bitplane, copper or blitter — three predicates *read from
chipset state after that clock's chipset tick*. "A grant is decided at the CCK
it applies to" (ADR-0013 D3(b)). A slot that was the CPU's and was taken by
Agnus is counted as a steal (`steal_wait++` `am_bus.c:561–565`,
`am_chipset_note_cpu_denied` `:588`); a parity-ineligible clock only
increments `waits` (`:589–591`) [C].

---

## 2. One colour clock, in order

`enter_one_cck` (`am_bus.c:79`) is the *only* place a colour clock is entered.
Its order, with each stage's line [C]:

| # | stage | site | consumes | produces | observable by |
|---|---|---|---|---|---|
| 0 | LACE publish | `am_bus.c:83` | BPLCON0 LACE (chipset) | timing's interlace flop input (ADR-0040) | field length, VPOS |
| 1 | `am_timing_tick` | `:92` | its own counters | `cck`, `hpos`, `vpos`, `frame`, field flops | every reader of VPOSR/VHPOSR; every slot test |
| 2 | `am_chipset_tick` | `:98` | timing, memory | see §3 | — |
| 3 | drive word boundary | `:141` | `cck == am_drive_next_boundary_cck` | one MFM word into the controller (ADR-0061 Amendment A1, R0467) | DSKBYTR, the DSKSYNC path, DMA words |
| 4 | display line at `hpos == 0` | `:176` | the FINISHED line (`am_chipset_display_line`) | `on_line` / `on_frame` to the HAL sink | the framebuffer (outside the machine) |
| 5 | audio sample every 64 CCK | `:220` | the four channels' current output (`am_chipset_audio_output`, a pure read, ADR-0045) | `on_sample` to the HAL sink | the audio ring (outside the machine) |

Stages 3, 4, 5 are **event-shaped**: the drive acts only at a CCK it has itself
scheduled (ADR-0061 A1 — engaged as D4.6's fallback after RTF-3 failed), the
display only at the line boundary, the audio only every 64th clock. **Stage 2
is per-clock.**

---

## 3. Inside `am_chipset_tick` (`am_chipset.c:9777`) — the participants' order

The order inside the tick is ratified piecewise: `spr_tick` before `den_tick`
(ADR-0038 D6), `blt_tick` **last**, after every claim and every
`dma_slot_taken` write of the clock (ADR-0036 D6: *"Moving it earlier is a
defect"*), Denise's append-or-flush at its place (ADR-0054 D1), the audio stage
before the derive block (ADR-0029 D7), and the two derivation points of the IPL
(ADR-0023 D3). The AHRM's F-6 priority order (fixed DMA, Copper, blitter, then
the 68000) governs **the bus grant**, not this order. Per stage [C]:

| # | stage (site) | reads (changeable per CCK) | writes | first observer of the write, and WHEN |
|---|---|---|---|---|
| a | `dma_slot_taken := 0` (`:9818`) | — | the clock's "a DMA channel used this slot" flag | `blt_tick`, stage l of the SAME clock (`:7428`) — its only reader |
| b | CIA E-tick **every 5 CCK** (`AM_TIMING_E_PERIOD_CCK = 5`, `am_timing.h:84`: E = CPU/10 = CCK/5), TOD at its rate (`:9837`–`:9860`) | CIA timer state, PB6/PB7, TOD alarm | timers, `irq_line` | the CPU by E-synchronised reads (ADR-0024), at the next E cycle; the IRQ edge at stage g, same clock |
| c | VBL and interrupt inputs, pots (`:9886`–`:10001`) | `vpos`/`hpos`, POTGO, port pins | INTREQ bits (VERTB, …), POT counters | INTREQR at the next CPU read; `derive_ipl` at stage m, same clock |
| d | **audio** `aud_tick` (`:10040`) | slot position, DMACON, ADKCON, AUDxLEN/PER/VOL/DAT, **chip RAM at the channel's pointer** | period/length counters, state, output sample, AUDxIR into INTREQ, DMA requests, `dma_slot_taken` (`aud_service`, `:5373`); the DMA word delivered **through the write path** (`aud_deliver`, `:5188` → `am_chipset_custom_write`) | the IPL at stage m (same clock) then the CPU at its next boundary; the HAL sample at stage 5, **at most 64 CCK later — nothing reads the sample sooner** |
| e | **disk** `dsk_tick` (`:10077`) | DMACON, DSKLEN, the drive's word (stage 3 of the *previous* clock), **chip RAM** | FIFO, chip RAM (read path), DSKBLK, `dma_slot_taken` (`:6133`) | the CPU by RAM at its next read; the IPL at stage m |
| f | serial `ser_tick` (`:10115`) | SERPER, SERDAT, the receive line | shift state, TBE/RBF | SERDATR at the next read; the IPL at stage m |
| g | CIA IRQ edges (`:10146`–`:10158`) | `irq_line` of both CIAs | INTREQ PORTS / EXTER | `derive_ipl`, same clock |
| h | **bitplane DMA** `bpl_tick` (`:10180`) | DMACON, BPLCON0, DDFSTRT/STOP, DIWSTRT/STOP, BPLxPT, **chip RAM** | BPLxDAT, `bpl_claimed`, `bpl_fetched`, and **the plane-1 landing LOGGED into Denise's pending run** (ADR-0054 D1; log bounded at 64 entries, `am_chipset.h:2817`; an overflow is flush site 2 of 5, `:4275`) | the copper's claim test (i) and the sprite engine's (j, `:4951`) and the CPU's grant, same clock; Denise at its flush; the CPU by BPLxPT at its next read |
| i | **copper** `cop_tick` (`:10200`) | DMACON, `vpos`/`hpos`, BBUSY (`cop_blitter_gate`), `bpl_claimed`, **chip RAM at `cop_pc`** | `cop_pc`, `cop_claimed`, and MOVEs through **`am_chipset_custom_write_offset`** (`cop_execute`, `:4462`, the call at `:4474`), which reaches `am_chipset_custom_write` for a writable register (`:2997`) and so flushes Denise when the register is a Denise input | every register the MOVE targets: a later stage of the SAME clock (j, k, l), or the CPU at its next read |
| j | **sprite DMA** `spr_tick` (`:10230`) | DMACON, SPRxPT, `vpos`, `bpl_claimed` (`:4951`, written by stage h at `:4282` in the same clock), **chip RAM** | SPRxPOS/CTL/DATA/DATB through `spr_deliver` (`:4794` → `am_chipset_custom_write`), `dma_slot_taken` (`:4988`) | Denise, immediately (the write flushes the pending run) |
| k | **Denise** (`:10293`–`:10303`) | at `hpos == 0`: flush the previous line's run, tick clock 0; otherwise **append this clock** — reading only `timing->hpos`/`vpos` to describe the span | the pending-run descriptor; at a flush, the line buffers, `den_hold`, CLXDAT, the two quiet flags | the display sink at the line boundary (stage 4); a CLXDAT read (flush first, `:3088`); a Denise-input write (flush first, `:1392`) |
| l | **blitter** `blt_tick` (`:10349`) | DMACON, BLTCONx, pointers, modulos, `dma_slot_taken`, **chip RAM (A, B, C reads; D writes)** | chip RAM, BBUSY, BLIT interrupt, `blt_claimed` | the CPU at its next bus cycle (RAM, DMACONR); the copper by `cop_blitter_gate` at the **next** clock; every DMA reader of that RAM at its next slot; the IPL at stage m |
| m | `derive_ipl` **only if `changed`** (`:10373`); also run OUTSIDE the tick on the drive's DSKSYN path (`:3296–3303`, a caller of ADR-0023 D3's second derivation point) | INTREQ, INTENA | the IPL | the CPU at its next instruction boundary (`am_machine.c:283`) |

**Fact 3.1 [D] — the write path is the universal coupling.** Copper MOVEs,
sprite DMA words (ADR-0028: *"the write path carries the semantics"*) and
audio DMA words (ADR-0029: `aud_deliver` goes through
`am_chipset_custom_write`) all arrive through the register write path — the
same door the CPU uses. A register write is therefore an *event any
participant can raise at any clock*, and the model treats it so: Denise's
deferral flushes at every Denise-input write whoever the writer is (ADR-0054 D1
case 1, `:1392`). The five flush sites are `:1392` (input write), `:4275`
(landing-log overflow), `:3088` (CLXDAT read), `:10294` (line boundary),
`:9610` (`am_chipset_denise_sync`).

**Fact 3.2 [C] — chip RAM is read by six participants within a clock-window.**
Audio, disk, bitplane, copper, sprite and blitter read chip RAM inside stage 2;
disk and blitter also write it; the CPU reads and writes it between clocks.
The *value* a reader sees depends on the exact interleaving this order fixes —
which is what "deterministic historical behaviour" means here.

**Fact 3.3 [D] — three outputs leave the machine only at coarse boundaries.**
The display line (per line, stage 4), the audio sample (per 64 CCK, stage 5),
the storage write-through (per field, at a stop point — ADR-0059 D3 as amended
by A2, ratified; A3 PROPOSED). Everything else is observable at colour-clock
granularity by the CPU or by another participant.

---

## 4. Observation points — when the CPU, a participant, or the outside first sees a result

| observer | what it sees | when | site |
|---|---|---|---|
| CPU register read | any custom register's *current* value; CLXDAT and the Denise pipeline outputs after a flush | the read's own bus cycle, after that clock's chipset tick | `am_chipset_custom_read` `:1070`, `_read_effect` `:3063` |
| CPU memory read | chip RAM as left by every DMA stage **up to and including the grant clock's tick** — the transfer happens at the grant CCK, after that clock's `am_chipset_tick` (blitter and disk writes included) and before the two owed clocks are entered | the read's bus cycle, at its grant CCK | ADR-0015 D4 (`0015:235–241`); `am_bus.c:480–505`, `:600–667` |
| CPU instruction boundary | the IPL derived at stage m | before the next instruction — sampled at the start of a step (ADR-0013 D2) | `am_machine.c:283` |
| CIA register read | CIA state at the E cycle the access lands on | E-synchronised (ADR-0024) | `am_bus_cpu_cycle` ESYNC branch |
| copper WAIT / SKIP | `vpos`/`hpos`, BBUSY | its own clock | `cop_condition_met`, `cop_blitter_gate` |
| DMA engines | chip RAM | their slots | stage 2 |
| display sink | one finished line | `hpos == 0` | `am_bus.c:176` |
| audio sink | one mixed sample | every 64 CCK | `am_bus.c:220` |
| storage | the medium's changed sectors | once per field, at a stop point | `main.c:1904` (`ks_write_through`), called from `ks_field` `:2189` |
| tests and instruments | Denise's state | `am_chipset_denise_sync` (ADR-0054 D4) | `:9610` |
| **HAL stages that elapse the machine themselves** | `timing.vpos`, `timing.frame` between one-CCK elapses — **and the same stage WRITES a Denise input from outside** (COLOR00 once per line, `main.c:2622`, through `am_chipset_custom_write_offset` → flush site 1) | per CCK, from outside the model | `main.c:2616`, `:2622`, `:2627` [C] |
| **the guest loop itself, every step** | `timing.cck` before the step (`:827`) and after (`:846–848`), `timing.frame` (`:850`); **two participants' state: the CPU's PC** (`:826`, read every iteration, consumed on the failure path) **and CIA-A's PA1 output pin, the power LED** (`:914–918`), sampled that finely because *"on the host model the ROM produces a 15-CCK pulse on this pin that a sparser sampler misses"* (`:798–802`) | per step — which is per CCK while the CPU is STOPped (`am_machine.c:406`) | `guest.c` [C] |
| **the guest loop's status line, every `KS_STATUS_CCK`** | the PC, DMACON, BPLCON0, COLOR00, the disk counters, the drive's motor/cylinder/side/dirty flags, the controller's state and DSKLEN | periodic, far coarser than a clock | `guest.c:946–1010` [C] |

**Fact 4.1 [C].** In the **Kickstart image's guest loop** (`guest.c`) the
machine's three sinks receive a line, a sample and a field's sectors — coarse.
The loop itself reads **per step** (one CCK while the CPU is STOPped): timing
(`cck`, `frame`), the CPU's PC, and CIA-A's PA1 pin — the last on purpose at
that granularity, for a 15-CCK pulse the host model produces (`:798–802`); and
**periodically**, at `KS_STATUS_CCK`, a status set of participant state
(`:946–1010`). The governor reads `timing.cck` twice per field (`main.c:1065`, `:1077`).
The per-step reads **mutate nothing and flush nothing** — the LED read is a
derived value from a `const` CIA (`am_cia.c:401–406`); that is the property
Release E needs, and it holds. **Every other colour-clock-
granular observation of a participant's state is made by the CPU or by another
participant.** Instruments outside the image (`am_chipset_denise_sync`,
`tools/research/run_guest_hash.c`) observe any state per step; they are not
the shipped machine. That is the shape ADR-0054 exploited: Denise's
per-clock work is observable inside the machine only through CLXDAT and its
own inputs, and outside only per line. **Outside that loop the scope does not
hold:** HAL stages that call `am_bus_elapse(…, 1, …)` and read `vpos` after
each (`main.c:2616`) *are* per-clock external observers — of timing, not of a
participant's state. Release E must treat the guest loop and the HAL stages as
two different execution shapes.

---

## 5. Temporal-decoupling mechanisms the model ALREADY contains

The precedents. Kind: **skip** (work provably a no-op omitted), **reorder**
(work moved within one clock), **event** (per-clock work replaced by a
scheduled instant), **defer** (work postponed past its clock with its inputs
held), **decouple** (machine time separated from another clock).

| mechanism | decision | status | kind | what makes it exact |
|---|---|---|---|---|
| **Bus cycle debt** — a CPU bus cycle transfers at the grant CCK and its two colour clocks are entered afterwards, at the next cycle or the boundary (the DEFERRED-ELAPSE form, `am_bus.h:414–425`) | ADR-0015 D4 (`0015:241`: *"at the grant CCK and then elapses two CCK"*); the boundary remainder is ADR-0013 D3(c) / ADR-0015 D5 | ratified, shipped | defer | the access's own value is fixed before the debt is paid; the chipset sees the same clocks in the same order |
| **Atomic instruction handler** — all internal CPU time charged at the boundary | ADR-0013 D3 | ratified, shipped | defer | only bus cycles are architecturally visible in CCK time (1.6) |
| **Audio quiescence gate** | ADR-0041 | ratified, shipped | skip | the skipped work would write back the values already held |
| **Denise quiescence gates** (playfield, sprites) | ADR-0042 D1–D3 | ratified, shipped | skip | idem; the flags are pure functions of state, re-derived at defined instants |
| **Serial quiescence gate** | ADR-0043 | ratified, shipped | skip | idem |
| **`derive_ipl` only if `changed`** | code-level (`:10373`, rationale `:186`); acknowledged by ADR-0029 D7 (`0029:162`, *"feeding the same `changed` path"*); ADR-0023 D3 itself says "derived eagerly at two deterministic points" | shipped | skip | an unchanged INTREQ/INTENA derives the same IPL |
| **Denise pipeline hoists** | ADR-0053 D1 | ratified, shipped | reorder | a shift register advanced four times by one equals once by four |
| **Denise deferred run** | **ADR-0054 D1** | ratified, shipped, A72-confirmed | **defer** | every input write flushes first; the one non-flushing input (the plane-1 landing) is logged *in its place in the run*, the log bounded and its overflow a flush; replayed ticks see exactly the inputs they would have seen |
| **Denise quiet run** | ADR-0054 D2 | ratified, shipped | skip (over a run) | a run's extent known in advance turns n identical periods into one fill |
| **Audio countdown fast path** | R0481 (no ADR) | shipped | skip | the same decrement at the same clock; what is skipped is pure reads |
| **Denise serializer step** | R0484 (no ADR) | shipped, not yet on the board | reorder | identical state after every clock, proved by oracle and per-step hash |
| **The drive's scheduled word boundary** | ADR-0061 Amendment A1 (R0467) | ratified, shipped | event | the boundary is a deterministic function of the drive's own state (serializer period 112 CCK) |
| **CIA E-tick** | ADR-0022 / ADR-0024 (`AM_TIMING_E_PERIOD_CCK = 5`) | ratified, shipped | event (historical) | the E clock IS CPU/10 = CCK/5 |
| **Storage stop points** | ADR-0059 D3, A2 ratified (A3 PROPOSED) | shipped | decouple | machine time does not advance during card I/O; the governor re-primes only when the stop reached a field (`main.c:2003–2005`) |
| **The real-time governor** — machine time paced to wall time per field | ADR-0052 (ADR-0056 for the audio clock) | ratified, shipped | decouple | outside the machine: it decides *when* a step runs, never what it computes |
| **The console transmit ring** — a status print no longer stops machine time for the wire's 32.8 ms | R0483 (no ADR) | shipped, not yet on the board | decouple | outside the machine: the bytes are copied, the machine steps while the UART drains (`uart0.c:114`, `guest.c:840`) |

**Observation 5.1 [D].** Of the thirteen mechanisms inside the machine model
(the three outside it decouple machine time from wall time or from a wire)
three are of kind *defer*, and they are of two natures: the bus cycle debt
and the atomic handler defer **time** (the clocks are entered later, in order;
nothing is computed early or late), whereas ADR-0054 D1 defers **a
participant's work past its clock** and must therefore hold that
participant's inputs. **D1 is the single precedent for
temporal ownership in the brief's sense** — a pending history, a frontier, a
flush discipline. Release B reconstructs why it holds.

**Observation 5.2 [D].** Every mechanism above is **same-core**. The model has
never published a result across an execution boundary; the HAL sinks receive
completed lines and samples by callback *inside the machine's own step*.

---

## 6. Where the time goes [M, host] — the demo's heaviest phase, after R0484

Source: `host_profile_after_r0484.md` in this release (the raw aggregation),
from the run recorded in `releases/R0484_Denise_Serializer_Step/docs/
gate0_profile.md` §4 — four merged passes, 1,432 samples, frames 9250–10250
of Capricorn One; the phase is lores, two planes, sprites quiet (that file's
§2) with four audio channels live (its §3b).

| participant | share of sampled host time |
|---|---|
| Denise | 27.3 % |
| blitter | 14.3 % |
| bitplane DMA | 11.2 % |
| 68000 side — an UPPER bound: the group includes the memory accessors the DMA engines also call | ≤ 10.5 % |
| Paula audio (four live channels) | 9.4 % |
| `am_chipset_tick` self + `derive_ipl` | 8.8 % |
| `enter_one_cck` + timing | 7.4 % |
| disk (drive idle) | 4.1 % |
| copper | 2.0 % |
| sprite DMA | 1.1 % |
| serial, CIA | 1.6 % |
| everything else (`_init`, libc) | 2.2 % |

**Observation 6.1 [M, host; I for the board].** On this workload the 68000
side is **at most 10.5 %** of the time; **the per-colour-clock chipset
bookkeeping is 87 %**, and 2.2 % is outside the model. R-PERF3 (`PLATFORM_INPUT_MILESTONE_STATE.md:206`)
showed the demo mostly polls `VHPOSR` and `DMACONR` in tight loops — the
cheapest thing a real Amiga does, and here each poll is an ARBITRATED bus cycle (`am_memory.c:135`) that pays two
colour clocks of chipset advance *at least* — plus one clock per ineligible or
stolen slot in the grant loop (`am_bus.c:561–593`). The host→board proxy is ~5.2 (range
5.0–5.4) with `ipc=1.90` and zero L1 misses (evaluation §0): the board is
compute-bound inside L1, so shares are expected to transfer approximately [I].

**Observation 6.2 — the capacity figures, by class.** Full Kickstart 1.3
workload with both sinks attached, unpaced: **1.15–1.26×** [M, board;
R-PERF1]. Capricorn One's heaviest phase: **0.87× → 0.95×** [M, board; R0481
sitting], **~1.0× after R0484** [E, a host projection through the proxy — not
a board figure]. RTF-3's 1.15× capacity is a **13.0 %** cost reduction
(1 − 1/1.15); on the host's 823 ms per window after R0484 (3,292.6 ms over
four windows, `R0484_Denise_Serializer_Step/docs/gate0_profile.md` §3) that
is **716 ms**, a further −107 ms [E, host].

---

## 7. The inventory, per participant — the brief's §9 questions 1–5

For each: **(1) what temporal event creates its input, (2) what state/history
it consumes, (3) what it produces, (4) WHEN another component can first observe
that result, (5) the earliest observation deadline** — the worst case, in
colour clocks where the structure gives one. Questions 6–14 belong to C–H.

### 7.1 MC68000
1. Its own previous instruction's completion; the IPL sampled at the
   boundary; memory contents; the bus grant.
2. Registers, the prefetch queue (ADR-0035), memory through timed bus cycles,
   the IPL, the grant.
3. Register state, memory writes, custom-register writes, and — while it
   executes — the advance of machine time itself (1.3).
4. A memory or register write lands at the grant CCK, after that clock's
   chipset tick, so a participant first sees it **at the very next colour
   clock** — any DMA reader of that word, any stage reading that register;
   the IPL it causes: itself, at its next boundary. Symmetrically, a CPU read
   sees every participant's writes up to and including the grant clock's tick.
5. **The next colour clock** [D] — the tightest deadline in the machine.
   There is no CCK-granular internal state to defer (1.6).

### 7.2 Memory system and bus
1. Every access, CPU or DMA.
2. Contents; the address map (ADR-0016); the slot grid and claims.
3. Contents; the timing of CPU accesses (waits, E-sync, steals).
4. Any participant at its next read — the next colour clock at the earliest.
5. The next colour clock [D]. The bus is the model's *serialisation point* by
   construction (ADR-0013 D3(b), ADR-0015).

### 7.3 Agnus — beam counters and timing
1. Each `am_timing_tick`.
2. Its own counters, the LACE bit.
3. `hpos`, `vpos`, `frame`, the slot grid every participant tests.
4. Every participant of the same clock, immediately after the tick.
5. Zero — consumed within the clock it is produced [D].

### 7.4 DMA (the slot grid and the claims — brief §7's own entry)
1. `am_timing_tick`: the slot is a function of `hpos`.
2. `hpos` parity, DMACON, each engine's window and pointers.
3. `bpl_claimed`, `cop_claimed`, `blt_claimed`, `dma_slot_taken`.
4. The CPU's grant test at the same clock (claims); `blt_tick` at the same
   clock (`dma_slot_taken`); the copper at the same clock (`bpl_claimed`).
5. Zero — arbitration is decided and consumed within the clock [D].

### 7.5 Bitplane DMA
1. The slot grid inside the DDF window.
2. DMACON, BPLCON0, DDF/DIW registers, BPLxPT, chip RAM at the pointer.
3. BPLxDAT (Denise's input, logged), the pointer advance, `bpl_claimed`,
   `bpl_fetched`.
4. The claim: the copper, the sprite engine and the CPU at the same clock;
   the data: Denise at its flush; the pointer: the CPU at its next read.
5. **Same clock** for the claim; the flush for the data [D]. The claim binds
   it to the clock; the data is already deferred through Denise's log.

### 7.6 Copper
1. Its instruction stream in chip RAM, the beam position, BBUSY, DMACON.
2. `cop_pc`, chip RAM, `vpos`/`hpos`, BBUSY, `bpl_claimed`.
3. Register writes (any writable register, its own COPJMP included),
   `cop_claimed`.
4. **A later stage of the same clock** for a register a later stage reads
   (sprites, Denise, blitter), otherwise the CPU at its next read.
5. **Zero to one clock** [D]. The copper is a *writer of arbitrary inputs* at
   beam-determined instants — the participant that most tightly couples the
   others to the clock grid.

### 7.7 Sprite DMA
1. The slot grid, `vpos` against SPRxPOS/CTL, SPRxPT.
2. DMACON, SPRxPT, chip RAM, `vpos`, `bpl_claimed` (same-clock, from stage h).
3. SPRxPOS/CTL/DATA/DATB writes (Denise inputs), pointer advance.
4. Denise, **immediately** — the write flushes the pending run.
5. Immediate [D]. On a display with live sprites the pending run is therefore
   short: at most the span between consecutive sprite DMA words.

### 7.8 Denise
1. A register write to a Denise input (any writer) or a plane-1 landing.
2. Its own serializers, histories, colour registers, BPLCONx, DIW, the sprite
   registers, `den_hold`, CLXCON; the pending run's span and landing log.
3. The line buffers (colour, code, presence per period), `den_hold`, CLXDAT,
   the two quiet flags.
4. CLXDAT: the CPU at its next read (flush first). The line: the display sink
   at the line boundary. Nothing else in the machine reads Denise's output.
5. **The next Denise-input write** [D] — once per line on a copper-driven
   display with per-line palette changes, less with mid-line MOVEs, and every
   sprite DMA word on a display with live sprites (7.7). Fully reconstructed
   in Release B.

### 7.9 Blitter
1. BLTSIZE written (start), then the slot grid and DMA priority per clock.
2. BLTCONx, pointers, modulos, masks, chip RAM (A/B/C), `dma_slot_taken`,
   DMACON (BLTPRI).
3. Chip RAM (D), BBUSY, BLIT interrupt, `blt_claimed`.
4. BBUSY: the CPU at its next bus cycle (the demo's dominant loop, R-PERF3)
   and the copper at the **next** clock; RAM: any DMA reader at its next slot,
   the CPU at its next read; the interrupt: the IPL at stage m.
5. **One colour clock** for BBUSY and for any RAM word another channel's next
   slot reads [D]. Its *inputs* are fixed at BLTSIZE for the whole operation
   except `dma_slot_taken`/BLTPRI (arbitration) and RAM contents another
   writer might change under it [D].

### 7.10 Paula — audio
1. The slot grid (`AUD_SLOT0 + 2·channel`), period expiries, AUDxDAT writes.
2. DMACON, ADKCON, AUDxLEN/PER/VOL/DAT/PT, chip RAM at the pointer.
3. Output samples, AUDxIR, DMA requests, pointer advance.
4. The sample: the HAL sink, **at most 64 CCK later**; the interrupt: the IPL
   at stage m of the same clock, the CPU at its next boundary; the pointer and
   the DMA word: the CPU at its next read of AUDxPT/AUDxDAT.
5. The sample: **64 CCK**; the interrupt: **one clock** [D].

### 7.11 Paula — disk
1. The drive's scheduled word boundary (ADR-0061 A1), DSKLEN writes.
2. DMACON, DSKLEN, ADKCON, DSKSYNC, the drive's words, chip RAM.
3. Chip RAM (read path), the drive's write serializer, DSKBLK, DSKSYNC.
4. RAM: the CPU at its next read, another DMA reader at its next slot; the
   interrupt: the IPL at stage m.
5. **One clock** for the interrupt; **the DMA slot** for RAM [D]. Its input
   cadence is slow: one word per 112 CCK (the drive's serializer period,
   ADR-0061 D4).

### 7.12 Paula — serial
1. SERDAT writes, the receive line's edges, the bit clock.
2. SERPER, SERDAT, the line.
3. TBE/RBF, SERDATR.
4. SERDATR: the CPU at its next read; the interrupt: the IPL at stage m.
5. One clock for the interrupt [D]; the bit interval is `(SERPER RATE) + 1`
   colour clocks (`ser_bit_interval`, `:6178–6181`) [C].

### 7.13 CIAs
1. The E clock (every **5 CCK**), TOD ticks, port pins, CPU E-synchronised
   accesses.
2. Timer latches and counters, control registers, pins.
3. Timer underflows, `irq_line` (PORTS/EXTER at stage g), port outputs, the
   keyboard handshake (ADR-0034).
4. The CPU by an E-synchronised read at the next E cycle (ADR-0024); the IPL
   at stage m of the clock the edge is seen.
5. **The E cycle, 5 CCK** [D]. (Not the coarsest interrupt cadence in the
   machine: DSKSYN is raised on the drive's word-boundary path, once per 112
   CCK at most — 7.11.)

### 7.14 Interrupts (INTREQ/INTENA → IPL)
1. Every source above at its own clock.
2. INTREQ, INTENA.
3. The IPL (`derive_ipl`, stage m — and, for DSKSYN, at the drive's word
   boundary outside the tick, `:3296–3303`).
4. The CPU at its next instruction boundary.
5. **The next instruction boundary** [D] — after at most one instruction's
   bus cycles; ADR-0023's two derivation points fix when a change becomes the
   sampled level.

### 7.15 Input (keyboard, mouse, joystick)
1. The Pico's packets, delivered by the board loop **once per field**
   (`ks_field`), into CIA-A's serial receive model and the port models.
2. Host events; the models' own handshake state.
3. CIA SP/CNT handshake bytes, JOYxDAT counts, button pins.
4. The CPU by CIA and JOYxDAT reads, at its next read after the field's
   delivery.
5. Historical: the keyboard's own clocking (ADR-0034 D3); the board delivers
   per field, so input latency is already one field by convention [D].

### 7.16 Inter-component register paths (brief §7's own entry)
1. A write through `am_chipset_custom_write` by the CPU, the copper, sprite DMA
   or audio DMA (3.1) — and, outside the Kickstart image, by a HAL stage
   (`main.c:2622`, COLOR00 per line).
2. The register file; for Denise inputs, the pending run (flushed first).
3. The new register value; side effects of strobes; a Denise flush.
4. **A later stage of the same colour clock**, for a register that stage
   reads; otherwise the next clock or the CPU's next read.
5. **Zero** [D]. The register file is shared state with no latency: this is
   the coupling that makes the brief's "same-cycle interactions" (§12) a real
   class — and in this machine the unit is the colour clock, half a bus cycle.

### 7.17 Output paths (display, audio, storage)
1. The line boundary; every 64th clock; the field boundary at a stop point.
2. The finished line; the four channels' current outputs; the medium's
   changed sectors.
3. A framebuffer line; a stereo sample in the ring; a card write.
4. Outside the machine: the next vertical refresh; the DMA engine of the PWM
   ring; the card.
5. Coarse by construction (3.3): **line / 64 CCK / field** — the only
   boundaries at which anything already crosses toward another execution
   context, and today it crosses by callback on the same core (5.2).

---

## 8. What this inventory establishes, and what it does not

**Established:**

- **E1 [D].** Inside `src/`, time advances only through `enter_one_cck`
  (three call sites, the one `am_timing_tick` caller), reached from four paths: the CPU's bus-cycle
  debt, the instruction boundary, an explicit elapse (STOP, or a HAL stage),
  and the failure-path settle. While an instruction executes the CPU's bus
  cycles are what pay colour clocks; there is no chipset clock of its own.
- **E2 [D].** The thirteen-stage order inside a clock is ratified piecewise
  and load-bearing; two couplings run through all of it — the **write path**
  (the CPU and the copper write arbitrary registers at any clock; sprite and
  audio DMA write their own fixed ranges through the same door; bitplane DMA
  lands its words outside it, into the log) and **chip RAM** (six DMA readers,
  two DMA writers, the CPU).
- **E3 [C], in the shipped image.** The machine's three exits are coarse
  (line / 64 CCK / field). The Kickstart loop reads, per step — per CCK under
  STOP — timing, the CPU's PC and CIA-A's LED pin, and a periodic status set;
  none of those mutates or flushes anything. HAL stages that elapse the machine one CCK at a time read
  timing too. Every other participant's state is observed at colour-clock
  granularity only by the CPU or by another participant. Instruments and
  tests outside the image observe anything per step and are not the shipped
  machine.
- **E4 [D].** Of the thirteen mechanisms inside the machine model three are
  of kind *defer* — the bus cycle debt and the atomic handler, which defer
  *time* (the clocks are entered later, in order, nothing computed early or
  late), and ADR-0054 D1, which defers *a participant's work* and must hold
  its inputs — six are skips, two reorders, two events; three more, outside
  the model, decouple machine time from wall time or from the console wire.
  All same-core.
- **E5 [M, host].** On the demo's heaviest phase the 68000 side is at most
  10.5 % of the time; Denise, the blitter, bitplane DMA, audio and the
  per-clock frame are the rest.

**Not established here, deliberately:** whether any participant's work can be
deferred *past the deadlines in §7* without changing what an observer sees
(C, D, G, H); what the HAL does to a boundary (E); whether any of it is faster
on the Cortex-A72 (G, H, I).

**Two questions handed to Release B, sharpened:**

- **Q-B1.** ADR-0054 D1's frontier is *"the first observation or input change
  after its clock"*. In §7 every participant except Denise has a first
  observer at **the same or the next colour clock** — through the write path,
  chip RAM or arbitration. Is Denise's slack a property of Denise (an
  output-only participant whose only in-machine observation is CLXDAT), or
  would any participant *with no in-machine observer* have it?
- **Q-B2.** D1 works because Denise's inputs arrive through **one door** (the
  write path, plus one logged landing) so a flush-at-every-input rule is cheap
  to state and to check. Which other participants have a one-door input
  structure? §7 suggests: none of the DMA engines — they read chip RAM, which
  has many writers.
