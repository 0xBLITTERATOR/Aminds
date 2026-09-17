# R0467 — Gate 0 research record: event-sampled pins and a scheduled word boundary

**Investigated 2026-09-16 by the `gate-deep-investigation` subagent (Fable 5.1;
effort not configured, recorded as unknown), under
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`.** Nothing was written into the
repository by the agent; its two scratch artefacts (a Release-mode and an
LTO-mode copy of `libaminds_machine`, and a microbenchmark) lived outside it and
are host proxies, not board evidence.

**Verified by the orchestrating session** against the code and the committed
captures. Where the session's verification changes or strengthens a finding, it
says so in place. **The agent's headline caveat was accepted, acted on, and then
superseded by a measurement it recommended** — see §0.1.

---

## 0. What this record establishes

| question | answer | grade |
|---|---|---|
| What the tick genuinely needs a clock for | rotation (`word` every 112 CCK) and the index at word 0 — nothing else | established (code + AHRM) |
| What is edge-driven off CIA pin changes | the motor latch (SEL0* falling), the step (PB0 falling while selected), the side (PB2 level), the two pin-driven run ends | established (Table 8-5, node01AA, node0110) |
| Is the event set closed for PB0–PB3? | **yes**: CIA-B PRB write, CIA-B DDRB write, CIA-B reset at the RESET instruction. No other writer of `prb`/`ddrb` exists and CIA-B port B has no input provider | established by repository sweep |
| Is it closed for PB7? | no — PBON paths also move PB7 — **but PB7 is consumed only at a SEL0\* falling edge**, which is always one of the three events, where the live level is read | established, with one sub-CCK race recorded as H-DT1 |
| Can rotation stay exact without a per-CCK call? | **yes**: a boundary scheduled every 112 CCK while the motor latch is on, first at (motor-on tick + held phase) | established by derivation |
| What it costs and saves | today ≈165 (LTO) to ≈200 (non-LTO) executed instructions per CCK, **always**; after: ≈4, plus one boundary call per 112 CCK with the motor on | counts derived from the code; board transfer is H-DT2 |
| Does the board evidence attribute the loss to the tick? | **yes — but on RTF-3, not on the D8 counters** | see §0.1 |

### 0.1 The attribution, and how it was got right the second time

The agent's lead finding was that **the comparison this release was opened with
does not discriminate**: R0454's board run sat on the ROM's hand screen for the
whole D8 window, while the 2026-09-16 run boots Workbench, and the degradation
appears exactly where Workbench takes the screen (t = 15 s, `bplcon0=$A302`,
`dmacon=$03F0`) rather than at t = 0 where the tick was already running. The
session verified this directly from the committed capture: at **t = 5 s, with
the tick running and a diskette inserted, `max_drain_gap_us` reads 143** —
indistinguishable from R0454's 145–147 taken **with no drive in the model at
all**. The release's original attribution was therefore withdrawn: it compared
two different guest workloads, which is precisely what Francesco's measurement
discipline forbids.

The agent then named the measurement that *would* discriminate, and noted it is
**perishable**: **RTF-3 on the standard image, taken before the change**. The
R-PO busy guest is the same frozen R0375 program in every era, so the comparison
is at identical workload by construction.

**Francesco ran it the same day** (`docs/evidence/uart_rtf3_before.txt`):

| quantity, same guest, same 134,784,170 CCK | R0454 (no drive in the model) | 2026-09-16 |
|---|---|---|
| **`none` — no sinks at all** | **138 / 137 / 133** | **110** |
| `busy+output` | **125 / 130 / 130** | **104** |

`busy+output = 104` against the pre-declared **≥ 115**: **RTF-3 fails**, and the
bare machine has lost about a fifth of its speed. The thermal control is flat
(`none x4` = 110 110 110 110, `throttled=0x0`, 30–39 °C), so D4's validity
condition holds and this is the model's cost, not heat.

**So the attribution stands, on evidence that discriminates.** And both
mechanisms turn out to be real: the tick removes the headroom (1.38× → 1.10×
bare), and the Workbench workload consumes what is left — which is why the D8
counters are fine at t = 5 s and collapse at t = 15 s.

**Consequence for the bar** (carried into the release document): **RTF-3 ≥ 1.15×
is the primary criterion**, as D4.6 always said. The D8 counters are read beside
it. If RTF-3 clears and the counters do not fully recover on the Kickstart boot,
the residual is the Workbench-era workload's own real-time cost — a new finding
under §28.3, not an extension of this release. That fork is declared **before**
the sitting.

---

## 1. What the tick does, classified line by line

`am_drive_tick` (`src/machine/am_drive.c:675-809`), on every colour clock,
whether or not anything changed:

| lines | work | needs a clock? | driven by | source |
|---|---|---|---|---|
| `:686-695` | the never-initialised guard (`trk_len`) | no | — | model |
| `:702` | `drive->cck++` | only as a **timestamp** for `last_write_cck` | — | ADR-0061 D5.4, D3.1 |
| `:710-715` | sample five pins via `am_chipset_disk_drive_pins` | no | pin **levels** | Table 8-5 rows PB0–PB3, PB7 |
| `:728-730` | motor latch ← PB7 at SEL0* falling | no | **edge** | Table 8-5 *"Each drive will latch the motor signal at the time its select signal turns on"*; node01AA *"D flip-flop … clocked by the off-to-on (high-to-low) transition of its SELxB- signal"*; node0110 pin 8 |
| `:739-769` | step on PB0 falling while selected; direction from PB1; CHNG* reset | no | **edge** of PB0, level of PB1 | Table 8-5 *"a quick pulse (high, momentarily low, then high)"*; DIRB *"set up before the actual step pulse, with a separate write"* |
| `:774` | side ← 1 − PB2 | no | **level** | node01AA SIDEB- |
| `:775` | `prev_pins` ← pins | no | bookkeeping | D3.3 |
| `:780-785` | run ends on SEL0* rising and on motor → off | no | **edges** | D5.2, node01AA |
| `:794-807` | **rotation**: `rot_cck`, `word` every 112 CCK; the boundary's work (synthesis, write-state, store or deliver, index at word 0) | **yes** | time, motor on | G2b (300 RPM — hypothesis, ADR-0060 S6); node01AA INDEX *"once for each revolution"* |

**Five of the six things the tick does are functions of pin levels and edges**,
and every edge is caused by a discrete, identifiable event (§2). Only rotation
advances with time — in a fixed grid (112 CCK) from a fixed anchor (the motor-on
tick). D4.6's *"rotation needs a clock"* is correct and does **not** require a
per-CCK **call**; it requires a call at a CCK the drive can name in advance.

---

## 2. The hazard: every path that can move PB0–PB3 or PB7

### 2.1 What a pin is here

`am_chipset_disk_drive_pins` (`am_chipset.c:3450-3473`) reads five bits through
`am_cia_port_b_pin` → `prb_read`: `(prb & ddrb) | (port_b_input & ~ddrb)`, with
PB6/PB7 overridden by the timers when PBON is set. A pin level is a function of
exactly five CIA-B fields: `prb`, `ddrb`, `port_b_input`, `crb` and the timer-B
output state.

### 2.2 The writers, by repository sweep (not recall)

Eight writers of `prb`/`ddrb`/`cra`/`crb` in `am_cia.c`; `port_b_input` written
once (`am_cia.c:40`, to `$FF`, in `am_cia_init`) with **no setter anywhere**;
`am_cia_write` called from exactly one place in `src/` (`am_memory.c:679`,
`timed_byte_write`); `am_cia_reset` reached only through `am_chipset_reset`,
whose callers are `am_machine_reset` and the RESET clause (`am_machine.c:499`).

### 2.3 The path table

| # | path | moves | seen by an event hook? | disposition |
|---|---|---|---|---|
| P1 | CIA-B **PRB** write (`am_cia.c:614`) via `timed_byte_write` | PB0–PB3, PB7 | **yes — hook site A** | event |
| P2 | CIA-B **DDRB** write (`:616`), same site | PB0–PB3, PB7 | **yes — hook site A** | event |
| P3 | CIA-B reset at the **RESET instruction** (`am_machine.c:499`) | all five to their pull-ups (node0153: *"The port pins are set as inputs and port registers to zero (although a read of the ports will return all highs because of passive pull-ups)"*) | **no PRB/DDRB write happens — this is the path a memory-side hook alone would miss.** **Hook site B**: the RESET clause raises the event after `am_chipset_reset` and `am_drive_dresb` | event |
| P4 | `am_machine_reset` | all five | not needed: the drive is reset in the same call | covered |
| P5 | CIA-B **CRB** write with PBON, START, or a **TBHI** one-shot | **PB7 only** (node0135: *"PB6 for timer A and PB7 for timer B. This function overrides the DDRB control bit"*) | no hook, **and none needed**: PB7 is consumed only at a SEL0* falling edge, which is P1/P2/P3 | recorded |
| P6 | timer-B **underflow** and the pulse's fall | PB7 only | same as P5 | recorded — the one sub-CCK difference (§2.4) |
| P7 | CRA with PBON / timer-A underflow | **PB6 only** (SEL3*, not read) | — | irrelevant |
| P8 | `port_b_input` | none — constant `$FF`, no setter | — | closed |

**Closure.** For PB0–PB3 the set {P1, P2, P3} is closed. ADR-0055 E1's objection
(*"the event set is not closed (DDRB writes; PBON underflows)"*) is answered on
its own terms: DDRB writes are in the set, and PBON reaches only PB6/PB7, of
which PB7 is latched solely at a SEL0* edge.

**P3 is the path that must not be forgotten.** A write-side hook alone would miss
it: a RESET while DF0 is selected would leave `prev_pins` saying "selected" until
the guest's next PRB write, and D5.2's run end on SEL0* rising would fire late.
The amendment must name hook site B explicitly, or this release introduces the
very defect it was sent to avoid.

### 2.4 H-DT1 — the one difference between the two models

Per-CCK, the motor latch takes PB7 at the tick **after** the write; event-driven,
it takes PB7 **at** the write. If timer B underflows with PBON set on CRB at
exactly that next tick's E tick, the two latch different values. No source
describes this race; no Commodore software drives DSKMOTOR* from CIA-B timer B
with PBON; Table 8-5 requires MTRXD* *"set up … before selecting"* and node01AA
gives 1.4 µs of setup and hold around the SELxB* edge — longer than one colour
clock (282 ns). **The event model is, if anything, closer to the hardware's
stated contract.** Recorded as a hypothesis; no behaviour is chosen on it.

---

## 3. Rotation without a per-CCK call

### 3.1 The per-CCK model's exact semantics

A *boundary tick* is a tick entered with `rot_cck == 0` while the motor is on; it
delivers `word`, then `rot_cck` becomes 1; after tick b+111 it wraps and `word`
becomes W+1; b+112 is the next boundary. When the motor latches on at tick m with
a frozen phase r, the first boundary is at `m + ((112 − r) mod 112)` and delivers
the frozen word. The motor-on tick is `m = now + 1`, because the write lands
after `am_bus_cpu_cycle` has elapsed the whole ESYNC duration (`am_bus.c:596-647`).

### 3.2 The rule Gate 1 should specify

- **State:** `rot_cck` → `rot_hold` (0..111, colour clocks from motor-on to the
  first boundary); `cck` removed; `next_boundary_cck` (uint64, `UINT64_MAX` while
  the motor is off) added. `word`'s meaning sharpens to **"the word the next
  boundary delivers"**.
- **Boundary call** from `enter_one_cck`, where the tick is called today, when
  `bus->timing->cck == next_boundary_cck` (one load, one compare): with SEL0* low
  and a medium present do today's boundary work; then `word = (word + 1) %
  trk_len`, `next_boundary_cck += 112`. Scheduled **whenever the motor is on**,
  selected or not, loaded or not — the disk keeps turning while deselected
  (Table 8-5's *"remember"*), I-DM5 keeps gating only the work.
- **Motor off** at `now`: `t = now + 1`; `rot_hold = next_boundary_cck − t`;
  `next_boundary_cck = UINT64_MAX`.
- **Motor on** at `now`: `next_boundary_cck = now + 1 + rot_hold`.
- **Init / reset:** `word = 0`, `rot_hold = 0`, `next_boundary_cck = UINT64_MAX`.
- **Exactness:** every boundary falls at the same colour clock and delivers the
  same word as today, for every sequence of motor events, inserts, ejects, resets
  and DRESBs. D7.1(c)'s two-index test (709,408 CCK apart) and D7.1(d)'s
  full-track read with no lost word are the behavioural checks that already
  exist and must pass unchanged.
- **Rejected alternative:** computing `word` lazily from an origin at each read —
  removes a negligible 31.7 k calls/s at the price of making `word` derived and
  turning every white-box reader into arithmetic.

### 3.3 What each consumer needs of the drive's time

| consumer | under the rule |
|---|---|
| `last_write_cck` | the boundary call receives `now = bus->timing->cck` and stamps it; identical at every store, because a store happens only inside a boundary |
| index → CIA-B FLAG | same tick, same slot; the disclosed one-CCK EXTER latency (D4.5) unchanged |
| `writes_quiet` | reads `trk_dirty` and the controller's `pending`; no time |
| `am_machine_reset` | rewinds `last_write_cck`, `rot_hold`, `next_boundary_cck` |
| the RESET instruction | keeps `word` and `last_write_cck`; **captures** `rot_hold` and disarms the schedule — D3.2's "rotation is kept" becomes "the phase is kept" |

### 3.4 The event handler and its wiring

`am_drive_pins_event(drive, chipset, now)`: read the named chipset query, apply
D3.4's rules exactly as `am_drive_tick:710-785` does today, update `prev_pins`,
end runs, arm or disarm the schedule. Two callers: **site A** in
`am_memory.c`'s `timed_byte_write` after a successful CIA-B PRB/DDRB write,
through a new `am_bus_drive_pins_event(bus)` (Memory → Bus is an existing
direction); **site B** in the RESET clause after `am_drive_dresb`.

A4-C3's constraints are met: each event's levels seen in order, one synchronous
call per event, through a named chipset query, no chipset → drive call. C-DM11
and C-DM13 come out identically, because each write is one event judged on the
levels after it. `am_drive.c` still calls no `am_bus_*` or `am_cia_*`, so
`check_bus_discipline.sh` (2) and (3) hold as written.

---

## 4. The cost, predicted

| piece | non-LTO | LTO |
|---|---|---|
| per-CCK total, motor off (**today's always-paid case**) | ≈200 executed instructions | ≈165, five out-of-line calls |
| after the rule, motor off | — | **≈4** |
| after the rule, motor on | — | ≈4 + one boundary call per 112 CCK |

Host proxy (not a Cortex-A72), `am_bus_elapse` over 10 PAL seconds, LTO: drive
detached 10.40 ns/CCK; attached with the motor off **17.84** (+7.44); motor on,
selected, with a medium 19.01 (+8.61). The boundary work itself is ≈1.2 ns/CCK —
10–15 % of the drive's current cost. **The rule removes ≈100 % of the per-CCK
cost with the motor off and ≈85–90 % with it on.**

**Board transfer (H-DT2):** at 1.0× a Pi 4 at 1.5 GHz has 423 core cycles per
colour clock. ≈165 branchy instructions with five calls plausibly cost 80–120
cycles. **The board reading confirms the order of magnitude directly**: `none`
fell from 138 to 110, i.e. the bare machine's per-CCK budget grew by ~25 %, which
is the same fifth-to-quarter the instruction count predicts.

---

## 5. The measurement

### 5.1 What RTF-3 can and cannot see

The R-PO +pacing guest is the frozen R0375 busy program; it never writes CIA-B
port B. With the medium inserted at the first drain callback, RTF-3 measures
**the always-paid per-CCK cost and nothing else** — which is exactly what makes
it the discriminating instrument (§0.1), and also what makes it blind to the
motor-on and boundary costs after the change.

### 5.2 The sitting (two boots, in this order)

The **"before"** reading is **already taken and committed**
(`docs/evidence/uart_rtf3_before.txt`) — that box is ticked and cannot be
re-opened.

1. **R0467 standard image:** `[R-PO+pacing] busy+output=` — the criterion,
   **≥ 115**, against the recorded 104. `lead_min5_us` reported beside it, not
   gated.
2. **R0467 Kickstart image**, ADR-0059 D8's boot 2 method: the `[R0454 KS] D8`
   line at t = 60 s read against the 2026-09-16 capture, plus the 5-second status
   lines for the time structure. `bad_sectors = 0` and AmigaDOS booting off the
   diskette are the behavioural floor.

### 5.3 How to read the D8 counters, with the fork declared in advance

Reference posture after the prime is 0 / 0 / ≥ 1 (ADR-0056 `:514-518`); R0454's
board figures were 0 / 0 / 4. Per §0.1 the counters are **secondary** to RTF-3
here. If RTF-3 clears 115 and the counters do not fully recover, the residual is
the Workbench-era workload's own cost — **a new finding under §28.3, not an
extension of this release**.

---

## 6. Blast radius — swept, every hit dispositioned

| file | disposition |
|---|---|
| `src/machine/am_drive.c` | tick → `am_drive_pins_event` + the boundary; fields per §3.2; the D3.3 comment replaced by the closure argument |
| `include/aminds/am_drive.h` | header prose, fields, entry comments; inline accessor for `next_boundary_cck` |
| `src/machine/am_bus.c:109-132`, `include/aminds/am_bus.h:574-590`, `:840-852` | the call and its cost comment; new `am_bus_drive_pins_event`; prose |
| `src/machine/am_memory.c:676-687` | **hook site A** added |
| `src/machine/am_machine.c:181-183`, `:499-522` | **hook site B** added; reset prose; the clause's fallible-operation count rises by one |
| `src/machine/am_chipset.c:3440-3473` | unchanged; one-line note that the query is now called at events only |
| `tests/machine/test_disk_drive.c` | §7 |
| `tests/machine/test_disk_sense.c` | **no change expected** — every case goes through timed PRA reads whose ESYNC wait already ticks the machine; re-run as the behavioural floor |
| `tests/check_bus_discipline.sh` | participant lists **unchanged** (`am_drive.c` is still called from `enter_one_cck`); the "ticks once per colour clock" comment updated |
| `src/hal/rpi4/main.c:160-171`, `mmu.h:22`, `test_disk_drive.c:1332-1340` | the two `sizeof` re-measured at Gate 3, never predicted |
| `releases/R0462_Drive_And_Medium/tests/host/ks_disk_run.c:202-243` | still compiles; `index_word0` still counts one per revolution |
| `docs/adr/0061-drive-and-medium.md` | **Amendment A1**, §9 |
| `releases/R0462_Drive_And_Medium/specs/drive_and_medium.md` | R0462 is frozen: R0467's own specification supersedes by reference; no edit to the frozen file |
| `PLATFORM_INPUT_MILESTONE_STATE.md` | rows R0462 and R0467 |

No CMake change unless Gate 1 adds a test file. No HAL header changes.

---

## 7. What must not change, and which assertions are about the mechanism

**Behaviour that must pass unweakened** (`tests/machine/test_disk_drive.c`
unless noted): every vector and round-trip; motor latching including C-DM11; the
step, its refusal at cylinder 0 and its clamp at 79; CHNG* with and without a
medium; the swap test; side polarity; RDY*; C-DM13; the sense value `$28`; the
diskette surviving `am_machine_reset`; DRESB turning only the motor off; two
indices exactly 709,408 CCK apart; no index when deselected, stopped or empty;
EXTER one CCK late; the full-track read with no lost word; the contiguous write;
completion without a drive; no read call while writing; every run-end case; the
seam; writes-quiet; two machines byte-identical; the one-way arrows. **All of
`test_disk_sense.c`.** And the host Kickstart run re-run: 131 DSKBLK, 300
rotations, cylinder 71, `bad_sectors = 0` at frame 9,000 — a frame-by-frame diff
of its `[frame N]` lines against `ks_host_medium_9000.log` is the strongest cheap
equivalence check available, and Gate 4 should run it.

**Assertions about the mechanism, which legitimately change — each with its
reason:**

| line | assertion | why it changes |
|---|---|---|
| `:659-663` | DRESB keeps `rot_cck`, `word`, `cck` | `cck` removed; `rot_cck` → `rot_hold` captured at DRESB; `word` kept |
| `:679` | after reset: `rot_cck == 0 && word == 0` | → `rot_hold == 0 && word == 0 && next_boundary_cck == UINT64_MAX` |
| `:685-690` | `last_write_cck == 0 && drive.cck == timing.cck` | the drive has no clock; the "agrees with the master clock" property moves to a write test: the stamp equals `timing.cck` at the boundary that stored the word |
| `:275-279` `seed_rotation` | `word = W; rot_cck = 0` | → `word = W; next_boundary_cck = timing.cck + 1` |
| `:756-758` | `first = m->drive.cck` | → `m->timing.cck`; the 709,408 difference unchanged |
| `:785-787` | `first == 0` from `drive.word` right after the NTSC index | `word` now names the **next** boundary's word: reads 1. Either assert `== 1` with that reason, or assert on the FLAG's tick being a multiple of 112 from the seed |
| `:487` | `prev_pins == 0x8F` at power-up | **unchanged** |

---

## 8. Established vs hypothesis, with triggers

| id | statement | class | trigger |
|---|---|---|---|
| E-DT1 | PB0–PB3 change only through P1–P3; PB7 additionally through PBON paths consumed only at a SEL0* edge | established by sweep + node0135/node0153 | any new writer of `prb`/`ddrb`/`port_b_input`/`crb`, or a new caller of `am_cia_write`/`am_cia_reset` in `src/` — **a structure check should count them** |
| E-DT2 | the scheduled boundary reproduces the per-CCK boundary and word exactly | established by derivation, checked by D7.1(c)/(d) | those tests failing; a `[frame N]` diff against `ks_host_medium_9000.log` |
| **E-DT3** | **the per-CCK tick costs the bare machine about a fifth of its speed** — `none` 138/137/133 → 110, `busy+output` 118–130 → 104, at identical guest workload | **established by board measurement 2026-09-16** | — (discharged as a finding; the repair's own reading is §5.2) |
| H-DT1 | the PBON/SEL0* sub-CCK race; the hardware's 1.4 µs setup/hold favours the event model | hypothesis | hardware evidence of the latch's sampling instant; software driving DSKMOTOR* from timer B |
| H-DT2 | ≈80–120 A72 cycles per CCK today, ≈4 after | hypothesis, order confirmed by E-DT3 | boot 1 of §5.2 |
| H-DT3 | removing the tick restores the D8 window to 0 / 0 / ≥ 4 | **hypothesis, weaker than RTF-3** | boot 2; if not restored, a new §28.3 finding on the Workbench-era budget |

**Sources and weight (Family B):** Table 8-5 (node018F), node01AA and node0110 —
primary, three convergent statements on the motor flip-flop; node0135, node0153,
node0131 (CIA Appendix F) — primary, the pin function and the reset level, read
in this session from the node cache and not only through `am_cia.c`'s
transcriptions; ADR-0024 D2 for the ESYNC length, which under the rule is no
longer load-bearing. **The emulators were not consulted** — nothing here is a
disk-format or rotation-speed question, so ADR-0060 S6's admission does not
apply. **Family A:** this release decides no new hardware behaviour; the signal
sweep is R0462's, and the new sweeps are of the repository.

---

## 9. ADR-0061 Amendment A1 — what it must say

1. **D4.6:** the criterion was never read at R0462's Gate 4 and **has now been
   read: 104 against ≥ 115, a fail**; the fallback is engaged on that evidence.
   RTF-3 stays the go/no-go and is read again at R0467's Gate 4, with the D8
   counters beside it and §5.3's fork declared.
2. **D3.1 field table:** `rot_cck` → `rot_hold`; `cck` removed;
   `next_boundary_cck` added; `word`'s meaning sharpened.
3. **D3.2 reset table:** rows for the three fields; the RESET note becomes "the
   RESET clause raises the pin event after `am_chipset_reset`".
4. **D3.3 Pins:** sampled at events, not per colour clock; the event set P1–P3
   with the closure argument and the PBON clause; the *"No step pulse is missed"*
   paragraph replaced (the ESYNC argument is retired, not contradicted).
5. **D4.1:** the schedule replaces "Every CCK: sample the pins"; the boundary's
   work unchanged.
6. **D4.4:** "per-CCK participant" → "a scheduled participant in the terminating
   chain"; the two new entries and the inline accessor added to the public
   surface list — **new public surfaces, Francesco's (§6.3)**.
7. **Alternative (L)** becomes the decision; the per-CCK tick moves to the
   alternatives with its measured cost.
8. **Register:** the "Drive tick cost" row discharged by amendment; new rows
   E-DT3, H-DT1, H-DT2, H-DT3, and E-DT1's structure check.
9. **Consequences:** blast radius per §6; `sizeof` re-measured; R0462's
   specification sections superseded by reference.

---

## 10. Recommendation

A narrow implementation change inside an already-ratified architecture whose ADR
pre-declared this exact fallback and its constraints. It does not need a fresh
Gate 2 architecture pass beyond the amendment's own blind review, which D4.6
already requires. Two new public entries and one accessor are the whole
architectural surface, and they are the drive's, in the direction the ADR already
licenses.

**Proceed to Gate 1 on §3.2's rule and §2.3's two hook sites.** The fork of §5.3
goes into the release document now, not at Gate 4.
