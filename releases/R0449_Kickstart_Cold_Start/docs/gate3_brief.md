# R0449 — Gate 3 brief (ADR-0055 RATIFIED 2026-09-10; release document Gate 1 closed)

Model: `gate-new-mechanism-implementation` (Opus) — decided at Gate 1 (rule
13). Authority: `docs/adr/0055-disk-sense-lines-no-drive.md` (ratified) and
`releases/R0449_Kickstart_Cold_Start/R0449_Kickstart_Cold_Start.md` (scope
and acceptance, fixed at Gate 1). **R0450 (the blitter LINE correction) is
implemented in parallel on its own branch** — it touches `blt_start` and
`blt_line_pixel` only; this release must not touch those functions. The
integration (merging both, the end-to-end hand, the target image) is the
main session's, after both branches are pushed.

## Branch

`release/r0449-kickstart-cold-start` from `origin/main`, in a worktree at
`/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/wt-r0449`.
Commit in small steps (trailer `Co-Authored-By: Claude Opus 5
<noreply@anthropic.com>`), push, do not merge.

## Part 1 — the model (ADR-0055 D3/D5)

- `am_cia.c`/`am_cia.h`: `int am_cia_port_b_pin(const am_cia_t *cia,
  uint8_t bit)` (reusing the static `prb_read`, PBON included) and
  `am_status_t am_cia_port_a_input_bits(am_cia_t *cia, uint8_t mask,
  uint8_t value)`; the header comments of `port_a_input` (ADR-0022 D1's
  wiring data) and of `am_cia_port_a_pin` annotated per ADR-0055 D3
  (CIA-A bits 2–5 valid as of the last PRA read; out-of-model readers
  call `am_chipset_disk_sense` first).
- `am_chipset.c`/`am_chipset.h`: `am_status_t
  am_chipset_disk_sense(am_chipset_t *chipset)` exactly as D3 specifies
  (SEL0* = `am_cia_port_b_pin(&cia_b, 3u)`; `am_cia_port_a_input_bits(&cia_a,
  0x3Cu, sel0 ? 0x3Cu : 0x38u)`; NULL/uninitialised statuses).
- `am_memory.c`: the one call in the CIA read dispatch before `am_cia_read`
  when the target is CIA-A and the register is PRA, status discarded with
  the house structural argument written beside it.
- `tests/machine/test_disk_sense.c` — ADR-0055 D5's ELEVEN cases — in
  `verify`; the structural clause (D5, over all of `src/`) in a new
  `tests/check_disk_sense_structure.sh` registered in `verify` beside the
  blitter/Denise checks; mutation-verify each clause and record it.
- `sizeof(am_machine_t)` unchanged; every golden and frozen guest
  bit-identical.

## Part 2 — the HAL (release document scope items 2–4)

- `src/hal/rpi4/CMakeLists.txt`: the `AMINDS_KICKSTART_ROM` cache variable
  exactly as the release document specifies — the configure-time
  refusal FIRST (git a dependency when the variable is set; fail closed;
  `git check-ignore -q "<dir>/"`; 0 required; allowed also when outside
  every work tree), then the size and sha256 check (`file(SHA256 …)`,
  `ee05862d8102a08436ac4056da7d549db31625c7d47b24dfb7b3c9a5c113ca53`,
  262,144 bytes), then `kickstart_image.h` generated in the BUILD
  directory with `file(READ … HEX)`; a compile definition
  `AMINDS_KICKSTART=1` only when the variable is set. Without it the
  build is today's (no Kickstart symbols).
- `src/hal/rpi4/uart0.c/.h`: `uart0_set_wait_hook(void (*)(void *), void *)`,
  the `am_fb_rpi4_set_wait_hook` shape, called inside the TX-FIFO-full
  spin; `main.c` installs `audio_drain_cb` on it where it installs the
  mailbox hook. The invariant "the drain never prints" pinned by a clause
  in `tools/check_rpi4_boot_image.sh` (no `uart0_` call inside
  `am_audio_rpi4.c`).
- `src/hal/rpi4/guest.c/.h`: `guest_run_kickstart(...)` (under
  `AMINDS_KICKSTART`): `am_memory_load_rom(k_kickstart_rom, 262144)`,
  reset, step under the paced governor (`gov_field_paced`) with the
  display, audio and keyboard sinks attached — no guest seed, no HOSTSTUB
  stop, no step cap; a failing step prints its PC and halts. Diagnostics:
  the opening line (ROM size, sha prefix, reset PC — NOT the SSP/header
  words), CIA-A PA1 (LED) transitions, a status line every 5 s of Amiga
  time (frame, PC, DMACON, BPLCON0, COLOR00, paced ratio,
  `fifo_empty_drains`, `max_drain_gap_us`), counters reset after the
  stage's load/reset/governor prime (R0447's procedure).
- `main.c`: with `AMINDS_KICKSTART`, after the bring-up stages and the
  R0447 scale, the Kickstart stage for ever; the R-PO measurement stages
  compiled out of that image.

## Gate 4 (write `docs/gate4_result.md`)

Host criteria 1–3 of the release document, except what needs R0450:
- 1: `verify` green (default and Release); goldens/frozen guests
  bit-identical; `sizeof` unchanged.
- 2 (partial): the UNMODIFIED readiness instrument
  (`research/Historical_Boot_Readiness/tools/ks_dryrun.c`) on this
  branch's library, 500 frames: ADR-0055 D6's GO (`stopped=0
  dsk_len=4000 bplcon0=0302 diwstrt=0581 pra=FC`). The hand needs R0450 —
  the main session checks it at integration.
- 3: both cross builds without the variable (no Kickstart symbols, `nm`;
  the difference from main named); with the variable in
  `build-rpi4-kickstart/` (ignored): builds, passes
  `tools/check_rpi4_boot_image.sh` incl. the 1 MiB ceiling; the refusal
  test (an un-ignored scratch build directory inside the work tree →
  refused, no header written; deleted after); the tamper test (a
  one-byte-changed copy at `/home/francesco/Amiga_ROM/.tamper-test.rom`,
  outside every work tree, refused; deleted after). **Do NOT stage or
  push any image containing the ROM**; record its size and sha only.
- The C-4 evidence for "existing target stages unchanged": the grep of
  the guests' sources for CIA-B PRB/DDRB writes and a host run of each
  guest with a PB3 watch, recorded.

Report faithfully; stop and report on any oracle difference.
