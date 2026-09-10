# R0449 — Gate 3 brief, the HAL part (after the §28.3 split; 2026-09-10)

Supersedes `gate3_brief.md` (which covered the model and the UART hook,
now shipped as R0452 and R0453). Model: `gate-new-mechanism-implementation`
(Opus), decided at Gate 1. Authority: the release document
`../R0449_Kickstart_Cold_Start.md` — its scope items 2–3 and its
"Findings recorded after the split" 1–5 are binding — and ADR-0055 D6's
GO (already met on main by the unmodified instrument).

Main now carries R0450 (blitter LINE), R0452 (disk sense lines) and R0453
(the UART wait hook: `uart0_set_wait_hook(audio_drain_cb, &g_audio)` is
already installed beside the mailbox hook; do not add it again).

## Branch

`release/r0449-kickstart-cold-start` — it exists on origin with no
commits of its own; reset it to current `origin/main` in a fresh worktree
at `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/wt-r0449`
(`git worktree add -B release/r0449-kickstart-cold-start <path> origin/main`).
Trailer `Co-Authored-By: Claude Opus 5 <noreply@anthropic.com>`; push
(`--force-with-lease` is acceptable ONLY for this commit-less branch);
do not merge.

## The work

1. `src/hal/rpi4/CMakeLists.txt` — `AMINDS_KICKSTART_ROM` (cache path):
   when set, in THIS order: (a) refuse if `AMINDS_ENGINE_PROFILE` is ON
   (finding 4); (b) the fail-closed placement check (finding 3: look for
   a `.git` in any parent of `CMAKE_BINARY_DIR`; none → allowed; one →
   `git check-ignore -q "<dir>/"` must return 0; git missing → refuse);
   (c) size 262,144 and sha256
   `ee05862d8102a08436ac4056da7d549db31625c7d47b24dfb7b3c9a5c113ca53`
   (`file(SHA256 …)`); (d) generate `${CMAKE_BINARY_DIR}/kickstart_image.h`
   with `file(READ … HEX)` (`static const unsigned char
   k_kickstart_rom[262144]`) and define `AMINDS_KICKSTART=1`. Unset: the
   build is today's.
2. `src/hal/rpi4/guest.c/.h` — `guest_run_kickstart(...)` under
   `AMINDS_KICKSTART`: load the ROM, reset, step under `gov_field_paced`
   with the DISPLAY and AUDIO sinks (no keyboard — finding 1), no guest
   seed, no HOSTSTUB stop, no step cap; a failing step prints its PC and
   halts. Diagnostics: the opening line with a UNIQUE banner string
   (finding 5), ROM size, sha prefix and the reset PC (not the SSP/header
   words); CIA-A PA1 (LED) transitions; a status line every 5 s of Amiga
   time (frame, PC, DMACON, BPLCON0, COLOR00, paced ratio,
   `fifo_empty_drains`, `max_drain_gap_us`), the counters reset after the
   stage's load/reset/governor prime.
3. `src/hal/rpi4/main.c` — with `AMINDS_KICKSTART`: bring-up, the R0447
   scale, then the Kickstart stage for ever; the R-PO stages compiled out
   of that image.

## Gate 4 (`docs/gate4_result.md`) — acceptance 1 and 3 (2 is met on main)

- Host `verify` green (nothing under `src/machine` changes — state it).
- Cross builds WITHOUT the variable, default and profile: warning sets
  identical to main's; the banner string ABSENT from `kernel8.img`
  (`grep -c` on the binary).
- WITH the variable, in `build-rpi4-kickstart/` inside the worktree
  (ignored by `.gitignore`): builds; the banner PRESENT; passes
  `tools/check_rpi4_boot_image.sh` incl. the 1 MiB ceiling; ROM+profile
  refused; the refusal test (a scratch build directory inside the work
  tree whose name is NOT ignored → refused, no header written, deleted
  after); the tamper test (a one-byte-changed copy at
  `/home/francesco/Amiga_ROM/.tamper-test.rom`, outside every work tree,
  refused, deleted after).
- Stage the Kickstart image as `~/aminds-target-images/kernel8-r0449-kickstart.img`
  (local — finding 2), and the main image built WITHOUT the ROM as
  `~/aminds-target-images/kernel8-r0449-main-rpo.img` (for the run
  sheet's extra R-PO boot); record both sizes and sha256. **Never commit
  or push any image; never write ROM bytes into the tree.**
Write `docs/gate3_notes.md`. Report faithfully; stop on any difference.
