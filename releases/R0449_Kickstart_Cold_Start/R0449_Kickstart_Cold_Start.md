# R0449 — Kickstart 1.3 cold start: the real System ROM executed from reset, its first frame on the target's display

**Status:** OPENED 2026-09-10 (the Historical Boot milestone's first
release, opened with the milestone by Francesco's instruction). **Gate 0 COMPLETE 2026-09-10** (`docs/research_gate0.md` F-KS1–F-KS6; `docs/gate0_hand_investigation.md`: the hand is not drawn because of a MODEL DEFECT in the blitter LINE engine → its own release R0450, ADR-0036 Amendment A1). **Gate 1: ADR-0055 (the disk sense lines under the no-drive posture) PROPOSED; blind Gate 2 pending; ratification Francesco's.** R0449 depends on R0450 for the hand; without it the ROM's outcome on the target would be the white screen. **Milestone:** Historical Boot (Roadmap v1.4, approved
2026-09-10). **Design owners:** ADR-0016 (memory map, overlay), ADR-0022
(CIAs), ADR-0031 (disk DMA — the "no drive" posture this release gives a
convention to), ADR-0044/0052 (display path and governor the ROM's frame
travels through), ADR-0008 (HAL boundary — the ROM loading path). **Model
policy:** to be decided by Gate 0's dependency analysis; the working
expectation is main session for the HAL loading path and the runner, and
`gate-architecture-review` (Opus) if the disk-line semantics become an
ADR. **Ground truth:** AHRM (node0171 reset/overlay, node0117/014A CIA
ports, node018F/01AA disk sensing, node00D3 memory map, node02E3 ROM
size/entry), the MC68000 PRM; the ROM's behaviour on the host model is
evidence about model + ROM, never a hardware source.

## Objective

The machine executes Kickstart 1.3 rev 34.5 from reset on the Raspberry
Pi 4, and the first frame Kickstart itself paints reaches the Pi's
display through the shipped pipeline — the "insert Workbench" hand screen
if the path allows it, otherwise whatever the ROM paints, captured and
reported as exactly that. The ROM's serial output and the power LED bit
are echoed on the Pi UART as diagnostics.

## Starting point (measured on the host, 2026-09-10 — `research/Historical_Boot_Readiness/findings.md` Part D)

The image already boots on the model: overlay released, grey → grey →
white, DMA/interrupts on, exec running, in < 3 s of Amiga time, no step
failure. With DSKCHANGE* at its idle 1 the trackdisk arms a track read
the model cannot complete and the system parks in exec's idle STOP; with
DSKCHANGE* low the probe passes into strap's polling loop but no hand is
drawn within 10 s (a bitmap allocated, no bitplane enabled, `COP1LC`
unchanged).

## Scope (to be fixed at Gate 1)

IN: (1) a ROM loading path — configure-time, out-of-tree, untracked
embedding (`AMINDS_KICKSTART_ROM=<path>` → a generated header in the build
directory; without the variable the build is today's image); (2) a
`kickstart_run` target runner: no guest seed, no HOSTSTUB stop, reset →
step under the governor with display, audio and keyboard attached; TXD
decoded at SERPER's rate and CIA-A PA1 transitions echoed on the UART;
(3) the ONE model-side change: disk-absent line semantics on CIA-A
PA2–PA5 (DSKCHANGE* low at power-on / no diskette per node01AA; TK0*,
RDY*, WPRO* decided in the same breath) — a convention or a small ADR
amending ADR-0031's "no drive" posture; (4) whatever Gate 0's host
investigation of the hand-drawing path finds to be a MODEL defect, if it
is small and sourced — otherwise it becomes the next release; (5) H-6's
disposition. OUT: a drive/ADF layer (release 2), mouse, autoconfig, RTC,
any Workbench-era work.

## Gate plan

- **Gate 0 (in progress):** `docs/research_gate0.md` — (a) the host
  investigation of the hand path with the disk absent
  (`docs/gate0_hand_investigation.md`); (b) protocol sweeps for the
  disk-line semantics and the reset/overlay facts the runner relies on;
  (c) the dependency analysis (model policy) and H-6.
- **Gate 1:** this document completed; ADR if needed.
- **Gate 2–5:** per the Gate Model Policy; Gate 4 on the target is
  Francesco's alone (serial log + captured frame, scrutinised pixel-wise
  before any "hand screen" claim; the real-time measurement on the
  Kickstart workload owed by the performance cadence).

## Acceptance (draft, to be pre-declared at Gate 1)

1. The target boots the real image (the runner's own line: ROM sha,
   size, reset vector) and runs ≥ 60 s of Amiga time with the governor at
   1.00× and `throttled = 0x0`.
2. The UART shows the ROM's own behaviour: LED bit transitions (and
   any serial output), never a HOSTSTUB or a step failure.
3. A frame painted by the ROM is captured from the Pi's display
   (photo) and matches what the host instrument predicts for the same
   point of the boot (colour sequence; the hand if reached).
4. `verify` green; `sizeof(am_machine_t)` unchanged unless the ADR says
   otherwise; both cross builds clean.
