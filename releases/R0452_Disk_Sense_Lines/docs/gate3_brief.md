# R0452 — Gate 3 brief (ADR-0055 RATIFIED 2026-09-10)

Model: `gate-new-mechanism-implementation` (Opus) — rule 13, decided at
R0449's Gate 1 for this work. Authority: `docs/adr/0055-disk-sense-lines-no-drive.md`
(ratified) and this release's document `../R0452_Disk_Sense_Lines.md`.
This is Part 1 of R0449's former brief (`../../R0449_Kickstart_Cold_Start/docs/gate3_brief.md`),
now its own release under Manifest §28.3. Parallel work: R0450 (blitter
`blt_start`/`blt_line_pixel`) — do not touch those functions.

## Branch

`release/r0452-disk-sense-lines` from `origin/main`, worktree at
`/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/wt-r0452`.
Trailer `Co-Authored-By: Claude Opus 5 <noreply@anthropic.com>`; push; do not merge.

## The work (ADR-0055 D3/D5)

- `am_cia.c`/`am_cia.h`: `int am_cia_port_b_pin(const am_cia_t *cia,
  uint8_t bit)` (reusing the static `prb_read`, PBON included) and
  `am_status_t am_cia_port_a_input_bits(am_cia_t *cia, uint8_t mask,
  uint8_t value)`; header comments of `port_a_input` and
  `am_cia_port_a_pin` annotated per D3.
- `am_chipset.c`/`am_chipset.h`: `am_status_t am_chipset_disk_sense(am_chipset_t *chipset)`
  exactly as D3 (SEL0* = `am_cia_port_b_pin(&cia_b, 3u)`;
  `am_cia_port_a_input_bits(&cia_a, 0x3Cu, sel0 ? 0x3Cu : 0x38u)`).
- `am_memory.c`: the one call in the CIA read dispatch before `am_cia_read`
  when the target is CIA-A and the register is PRA; status discarded with
  the house structural argument beside it.
- `tests/machine/test_disk_sense.c` — the ELEVEN D5 cases — in `verify`.
- `tests/check_disk_sense_structure.sh`, registered in `verify` beside the
  blitter/Denise checks: strip comments first (the
  `check_blitter_structure.sh` way); exclude definitions/declarations
  before counting calls; `port_a_input` assigned only in `am_cia.c`;
  `am_cia_port_a_input_bits(` called from exactly one function
  (`am_chipset_disk_sense`) with the literal `0x3Cu`;
  `am_chipset_disk_sense(` called from exactly one site in `am_memory.c`;
  every `am_cia_port_a_pin(` call in `src/` passes a literal bit, and no
  bit 2–5 unless the CIA argument is `cia_b`. Scope: `src/` per D5 (scan
  `include/` too only if you record why — the field is declared there).
  Mutation-verify every clause; record each mutation and the check that
  caught it.

## Gate 4 (`docs/gate4_result.md`) — the release document's acceptance 1–4

`verify` green (default and Release); goldens and frozen guests
bit-identical; `sizeof` unchanged; the UNMODIFIED readiness instrument
(`research/Historical_Boot_Readiness/tools/ks_dryrun.c`, built against
this branch's library) 500 frames: D6's GO (`stopped=0 dsk_len=4000
bplcon0=0302 diwstrt=0581 pra=FC`), log committed (register values only —
no ROM bytes); the C-4 evidence (grep of the guests' sources for CIA-B
PRB/DDRB writes + a host run of each guest with a PB3 watch); both cross
builds clean. Never regenerate a golden; stop and report on any
difference. Write `docs/gate3_notes.md` too.
