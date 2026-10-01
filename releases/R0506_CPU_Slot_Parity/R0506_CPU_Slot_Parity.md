# R0506 — *State of the Art* on the Reference, part 3: which memory cycles the 68000 may use

**OPENED 2026-09-30** as the third step-(2) release of the Frozen Reference
milestone, out of R0505's third finding. **The decision below was RATIFIED
by Francesco the same day (*"Ok T506, le Dita sono proprio quelle dei primi
frame"*) and is implemented — Gates 1–4 (host) below; the board half is
his.** *(The paragraph that follows is the Gate 0 record as it was put to
him.)* This is a Gate 0 record and a decision put to Francesco, because what
it touches is ratified core timing: ADR-0015 D4's **F-6 / H-3** (the 68000 uses the
even-numbered memory cycles; a mis-phased access waits one colour clock for
the next even slot), and every count built on it (ADR-0016 C8, ADR-0024 A1's
entry charges, ADR-0036 D7/A2's denial arithmetic, the frozen reset cost,
the Denise golden traces).

## The finding

With R0504 and R0505 in place the demo is correct scene by scene but
**8 % slow**: its end screen at frame 13,750 on the Reference against
12,750 on vAmiga (`7ae95310`, headless, same ROM and ADF). The lag is made
in the blitter-heavy dancer scenes. Measured in the first pastel scene
(frames 3500–4100), where the demo's Copper list executes 45–51 colour
MOVEs on every displayed line:

| | Reference today | vAmiga | Reference, experiment |
|---|---|---|---|
| animation steps (word `$50092`) per 100 frames | 23–25 | **50** | **50** |
| the step handler's duration (entry `$0500D4` → `rte` `$050108`) | mean **3.68 frames**, max 4.61 | ≤ 2 (one step per SOFT) | mean **1.39**, max 1.79 |
| scene length | 875 frames | 450 | 450 |
| end screen | frame 13,750 | 12,750 | **12,750** |

Where the Reference's handler spends its time (`sota_prof`, frames
3700–4000): 83 % in CPU steps of ≥ 64 colour clocks — the blits' own spans
(clear 29.9k, fill 33.7k CCK under this scene's bus load) account for a
quarter; **the rest is ordinary register-only instructions of the line
drawer taking 40–60 CCK each** (`$0507E0 addiw`: 56; `$05081C movew`: 49),
because the Copper's MOVE run takes every even slot of the line and F-6
lets the 68000 use only even slots: for ~180 CCK of every displayed line the
CPU cannot fetch an instruction. Freeing the blitter's idle slots (C-BL1,
tried first) changed little (3.68 → 3.39 frames). **Letting the 68000 take
the first free slot of either parity** — the experiment column, one
predicate in `am_bus.c`'s `cpu_slot_is_eligible`, reverted — reproduces
vAmiga to the frame: same step rate, same scene length, same end frame.

## What the sources say

- **Primary (AHRM node012B):** *"The 68000 uses only the even-numbered
  memory access cycles … the allocation of alternate memory cycles to the
  68000 makes it appear to the 68000 that it has the memory all of the time
  … Some 68000 instructions do not match perfectly with the allocation of
  even cycles and cause cycles to be missed. If cycles are missed, the 68000
  must wait until its next available memory slot before continuing"*, with
  Figure 6-10 (*"odd cycle, assigned to other devices / even cycle,
  available to the 68000"*). F-6/H-3 is the literal reading of this text and
  it is what the Reference does. The text describes the **allocation** in
  the uncontended machine; it does not say what Agnus does when the even
  slot is taken by the Copper or the blitter and the odd one is free.
- **Secondary, hypothesis grade, pinned:** WinUAE `975a167c`
  `custom.cpp:16079` `dma_cycle()` — the 68000's chip access is granted at
  the first colour clock whose slot is free and not a bitplane fetch, **of
  either parity**, waiting one colour clock at a time; vAmiga `7ae95310`
  `Agnus.cpp:489` `executeUntilBusIsFree()` — the same, no parity test. The
  two agree; their independence is not established.
- **Original software, gross outcome:** the demo's animation is
  music-locked on real Amigas; at the Reference's step rate it would run at
  half speed against the music in every dancer scene. **Francesco can add a
  hardware datum with a stopwatch**: on his Amiga 500, the time from the
  Spaceballs dragon to the end text is ≈ 3 min 35 s if the machine takes
  either parity (frame 12,750 − 2,000 at 50 Hz) and ≈ 3 min 55 s if it does
  not (13,750) — a 20-second difference, the secondary class's own kind of
  evidence.

## What changes if the rule changes (measured under the experiment)

`verify` fallout: **38 checks in 13 suites**, every one an assertion of the
parity convention or a count built on it — `test_machine_timed_bus` (the
mis-phased NOP's 3 CCK), `test_memory_map` and `test_esync_access` (chip
from an odd slot costs 3), `test_iack_esync` and `test_machine_boundary_poll`
(ADR-0024 A1's "+ slot wait 1"), `test_timing_master_clock` (300 NOPs + 2
parity CCK), `test_agnus_skeleton` (beam reads land on even hpos),
`test_copper` / `test_blitter` / `test_blitter_nasty_unit` (the 68000
"totally starved" by a MOVE run or a nasty blit), `test_bus_trace`,
`test_machine_stepping` (the documented reset cost), and the two Denise
golden traces (`test_denise_trace`, `test_denise_quiescence`), which are
frozen outputs of a CPU-timed run. Also: every board number of the
Reference's baseline moves (the machine does less waiting), R0375's speed
figure included.

## Francesco's observations on `r0505-bench` (2026-09-30), mapped

- *"Alla fine la musica era finita ma si vedeva ancora una ballerina
  danzare"*: the board reached the end screen at t = 275 s (frame 13,772);
  the soundtrack is Amiga-time fixed and ended around t = 255 s. The last
  scene played on for twenty seconds without music — the 8 % lag itself.
- *"Tra t=170 e t=175 … poi una schermata gialla per qualche secondo"*: the
  `$04C000` part ends when its VBLANK-driven counter (`$4C4EE`) reaches 408
  (`$4C226: cmpiw #408; bcs`), and its last phase is a yellow flash
  (`color00 = $0FF5`). On the Reference that phase holds for ≈ 500 frames
  (8,550–9,050), on vAmiga ≈ 250 — the same counter starved by the same
  rule; the part's total is 900 frames here against 750 there.
- *"Nei primi frame tra le dita è pieno di artefatti"*: the first red-dancer
  scene. Our frames show the whole figure over the grain, as Amiberry's
  screenshot of that scene does; vAmiga renders the scene as a magnified
  close-up and is the odd one out there, so it cannot arbitrate the fingers.
  A same-pose comparison against a WinUAE-core capture is the check, and
  poses cannot be aligned across machines until the timing agrees — after
  this release's decision.

Every observation still open on this title therefore leads to the same
decision.

## The decision (his)

The rule to adopt, if he agrees: **the 68000 is granted the first open slot
at or after its request, whatever its parity; nothing else in the priority
order changes** (fixed DMA, Copper and blitter still outrank it; the
released-cycle rule of ADR-0036 A2 becomes a special case of it). ADR-0015
D4 amended; F-6/H-3 rewritten as *the allocation of the uncontended
machine*; the 38 assertions re-derived under the new rule, each with its
new number stated, and the two Denise goldens regenerated and re-frozen.
Alternatives: (a) keep F-6 and record the demo's 8 % as a known deviation of
the Reference — honest, but the Reference then measures a machine that
runs this title's dancers at half speed; (b) wait for his stopwatch before
deciding.

This is a Manifest §6.3 decision on ratified core timing; it does not
proceed without him.

---

## The decision — RATIFIED by Francesco 2026-09-30 ("Ok T506")

**The 68000 is granted the first open slot at or after its request, whatever
its parity; nothing else in the priority order changes.** A slot is open
when no other owner holds it in that colour clock: not a REFRESH slot, not a
fixed channel's transfer, not a bitplane cell, not the Copper's, not the
blitter's. F-6 and H-3 are re-read as the allocation of the uncontended
machine; ADR-0036 A2's released cycle (C-BL22) becomes a special case. There
is no separate ADR text, at his choice (as for R0504 and R0505): ADR-0015 D4
carries a dated amendment note pointing here, ADR-0036 and ADR-0024 carry the
consequential notes. In the same message he placed the fingers artefact: *"le
Dita sono proprio quelle dei primi frame"* — the very first frames of the
first dancer scene, carried below as the next finding.

## Gate 1 — specification

The rule has no new state and one predicate. Its specification is the
existing suites, re-derived: every assertion that counted a parity wait
now counts what the slot's owner costs, and its message says which owner.
The mechanical record — every old number beside its new one — is
`docs/fallout_rederivation.md` (`git diff -U0` of the eleven test files at
Gate 4). The Denise golden traces, frozen outputs of CPU-timed runs, are
regenerated from this engine and re-frozen as its baseline.

## Gate 3 — implementation (done)

`src/machine/am_bus.c`, `cpu_slot_is_eligible`: the parity test
(`AM_SLOT_CPU_ELIGIBLE(hpos) || blitter_released`) is replaced by an
ownership test — REFRESH class denied, a fixed channel's transfer in this
clock denied (`am_chipset_fixed_slot_taken`, new inline in
`include/aminds/am_chipset.h` reading `dma_slot_taken`), then the existing
bitplane/Copper/blitter claim tests. In the denial loop every denial is
recorded as `steal_wait`; `waits` (H-3's mis-phase) no longer occurs.
Nothing else in `src/`.

## Gate 4 — host

| | |
|---|---|
| host `verify` (Release) | **rc 0, 29,677 `[PASS]`, 0 `[FAIL]`** — `logs/r0506_verify.log`, summary in `docs/evidence/verify_summary.md` |
| assertions re-derived | **25 `CHECK` lines in 11 files** plus two helpers (`a1_slot_wait`, `slot_wait_after_anchor`) that now return 0 — Gate 0 had counted 38 failing checks in 13 suites under the *experiment*; the ratified rule still denies REFRESH and fixed-channel slots, and `test_timing_master_clock` and `test_machine_stepping` pass unchanged under it |
| goldens | 5 regenerated: `denise_state_hires0/1`, `denise_trace_busy/busyreal/rulez` (the others regenerate byte-identical) |
| the demo vs vAmiga | measured at Gate 0 under the same rule: L1 handler 1.39 frames, 50 steps / 100 frames, end screen at frame **12,750** — vAmiga's frame |
| cross build `r0506-bench` | rc 0, `kernel8.img` 872,100 B, boot-image check **40/0** (`logs/r0506_boot_check.log`) |

The new numbers, by suite (old → new):

- `test_machine_timed_bus`: a NOP after an odd boundary 3 → **2** CCK; the boundary stays odd; a 32-bit access from an odd slot **4** CCK.
- `test_memory_map`, `test_esync_access`: chip access from an odd slot 3 → **2** CCK, `waits` 0 (the custom-register probe in `test_memory_map` now parks itself on an even slot first, since the machine no longer does).
- `test_iack_esync`, `test_machine_boundary_poll`: ADR-0024 A1's "+ slot wait 1" → **0**; entry 20 + dur from either parity; the vector read's premise is an odd anchor, not a wait.
- `test_agnus_skeleton`: beam reads compose at the slot of grant; slot 227 is reachable through the bus.
- `test_bitplane_dma`: a request on a stolen even cell (cell 2, plane 6, BPU=6) waits **2** (cell 3 is plane 2's, cell 4 opens), `steal_wait` 2 / `waits` 0; the control moved from cell 1 — plane 4's in a BPU=4 line, a theft — to an open odd slot three CCK before DDFSTRT: **0** waits.
- `test_blitter`: BLTPRI=1, 7 CCK, `steal_wait` 7 / `waits` 0; BLTPRI=0, `steal_wait` 3 / `waits` 0.
- `test_copper`: inside a MOVE run the 68000 is **no longer starved** — spent 0, no wait (the run holds the even slots; the odd ones are open). This is the mechanism of the demo's 8 %.
- `test_blitter_nasty_unit` (R0496's own file, amended where the assertions live): 3/0, 3/0, 4/0, 3/0; case 6 spent 0 at $41.
- `test_bus_trace`: no parity wait record.

## Gate 4 — the board (Francesco)

`r0506-bench` (`NEXT_BENCH_SITTING.md`). What the rule predicts, by eye and
by clock: the end screen **within a second or two of the music's end**
(≈ 3 min 35 s from the dragon), no dancer after the music; the yellow
screen at t ≈ 170–175 s about **half as long** as at `r0505-bench`; the
`ratio` column lower through the dancer scenes. The fingers of the first
frames are the next finding, not this release's: a photograph or Amiberry
capture of those first frames, if he can take one, is the input that
finding needs.

## Gate 4 — the board, read (2026-10-01)

Francesco's capture of `r0506-bench` (`docs/board_sitting_2026-10-01/capture.txt`):
*"Ok schermata gialla e fine musica con video"* — the yellow screen is
short and the end page arrives with the music's end. In the capture the
end page (`color00=$0FFF`, `pc=$0400CA`) is at t = 255 s, **frame 12,770**,
against vAmiga's ≈ 12,750 and `r0505-bench`'s 13,772; `ratio` holds 99–102
throughout. *"Comunque sono sempre presenti artefatti, sia sulle dita che
lungo tutta la demo. Le ultime schermate da T=250 ne sono un esempio
lampante."* — carried to R0507, whose Gate 0 found the mechanism (the
blitter's idle cycles).

## Gate 5 — FROZEN 2026-10-01

§32.1: the rule as ratified, the 25 re-derived assertions green; §32.2:
one predicate in the arbiter, ADR-0015 D4 amended in place, ADR-0036 and
ADR-0024 annotated; §32.3: host `verify` 29,677/0, the board run above;
§32.4: this document, `docs/evidence/`, `docs/fallout_rederivation.md`,
the sitting. Known limitations carried to R0507: the artefacts he names
(the opening hands scene, the final scenes).
