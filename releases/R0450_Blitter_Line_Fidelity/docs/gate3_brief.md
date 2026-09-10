# R0450 — Gate 3 brief (ADR-0036 Amendment A1, RATIFIED 2026-09-10)

Model: `gate-new-mechanism-implementation` (Opus) — rule 13, decided once
(the release is escalated by its Gate 0 finding). The authority is the
ratified text: `docs/adr/0036-blitter.md`, section "Amendment A1 (R0450)",
especially A1.2 (the decisions and register rows), A1.6 (Gate 3 bounds and
Gate 4 obligations), and the sweep record
`releases/R0450_Blitter_Line_Fidelity/docs/gate3_stale_comment_sweep.md`.

## Work on a branch

`release/r0450-blitter-line-fidelity` from `main` (create it in a worktree
under `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/wt-r0450`
— do not use the primary checkout). Commit in small steps with the trailer
`Co-Authored-By: Claude Opus 5 <noreply@anthropic.com>`; push the branch;
do not merge.

## The code (A1.6 — exactly this)

1. `src/machine/am_chipset.c` `blt_start`: with LINE = 1, `blt_a_hold :=
   blt_rot16(chipset, blt_adat, START)` (START = BLTCON0 15-12 as of this
   write; through `blt_rot16`, its one spelling). AREA unchanged.
2. `blt_line_pixel`: the LINE vertical step adds ±`blt_mod[2]` (BLTCMOD) to
   BOTH `blt_pt[2]` and `blt_pt[3]`; `blt_mod[3]` is not read in the
   function.
3. No struct change; `sizeof(am_machine_t)` unchanged at all three sites.
4. Every STALE hit of the sweep record updated (comments, test messages,
   `am_chipset.h`'s `blt_a_hold` writer list) — the record's dispositions
   are the list; STANDS hits untouched.

## The tests (A1.6)

- `tests/machine/test_blitter_line_kickstart.c` in `verify` (CMake target,
  `add_test`, the `verify` dependency): the 28 LINE programs of the hand
  from a **per-program write stream** you regenerate and commit as evidence
  under `releases/R0450_Blitter_Line_Fidelity/tests/host/` — values as
  written, in the ROM's order, including BLTSIZE and the ABSENT BLTADAT
  write before each second-plane blit, holding offsets (`pc`), registers
  and values ONLY — **no instruction-word (`op`) field, no ROM bytes**
  (milestone rule 1). Regenerate it with a copy of the investigation's
  instrument (`research/Historical_Boot_Readiness/tools/gate0_hand/`,
  `ks_hand4.c`) extended to log register writes; the ROM is read in place
  at `/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom` (never
  copied). The test drives registers directly and embeds no ROM code.
- The oracle computed in the test independently of the model:
  j_k = ⌊(2·k·dy + dx)/(2·dx)⌋, ties toward the minor step (C-BL4) — #27
  and #33 marked as asserting the convention; plane 2 pre-set ENTIRELY;
  each pair in the ROM's order with no BLTADAT write before the second
  blit (the continuation case).
- Probes: C-BL20 (ASH changed between the ADAT load and BLTSIZE); the
  continuation probe; C-BL21 with BLTDMOD ≠ BLTCMOD AND with BLTCPT ≠
  BLTDPT; D11's listing oracles unchanged (`test_blitter` bit-identical).
- White-box: read `blt_a_hold` after the BLTSIZE write and before the
  first step — AREA leaves it as loaded, LINE sets rot16(adat, START).
- Structural clauses in `tests/check_blitter_structure.sh`'s style:
  `blt_mod[3]` read in `blt_line_pixel` 0 times; `blt_a_hold` assigned in
  `blt_start` exactly once. Mutation-verify both (and the white-box
  assertion): record each mutation and the check that caught it.

## Gate 4 (write `docs/gate4_result.md`)

- `verify` green in the default AND the Release configuration; every
  golden and frozen guest bit-identical (busy/busy_real 134,784,170 CCK,
  timed 134,782,603); `sizeof` unchanged; no heap; both cross builds
  (`src/hal/rpi4`, toolchain file; default and
  `-DAMINDS_ENGINE_PROFILE=ON`) with warning sets identical to main's.
- **The rejection, shown (A1.5/R-2):** the readiness instrument with
  DSKCHANGE* low (`research/Historical_Boot_Readiness/tools/ks_gated.c`)
  on three libraries — START correction only, D correction only, neither —
  each 520 frames, each expected to end on the white screen; logs and
  final frames committed (PNG); a different outcome → stop and report.
- **End to end:** the same instrument on the amended library: frame-400
  status `dmacon=03D0`, `color1=000`; the last frame the hand (PNG
  committed). "Complete hand" means the display enabled and the drawing
  complete and contained — no pixel-exact reference exists.
- Timing: not required (no hot-path change beyond one assignment per
  LINE BLTSIZE); state it.

Report every oracle's verdict plainly; if anything differs, stop and
report — never regenerate a golden.
