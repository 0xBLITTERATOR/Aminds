# R0497 — The bench image's short path: the bring-up stages built out by default

**OPENED and IMPLEMENTED 2026-09-24** on Francesco's instruction of the same
day (*"dal prossimo test riduci al minimo le evidenze di boot … per
contenere i tempi dei test su RPi4"*), under Manifest §28.3 (a build
configuration change to the Platform image). Owner: Platform Output
(the image and its HAL entry point). No `src/machine/` change.

## Gate 0

The boot ran ≈ 55 s of bring-up stages and ≈ 90 lines before the ROM's
first instruction on every sitting. Three things those stages did are
load-bearing for the stage that follows and were found by reading
`main.c`, not assumed: the machine shutdown before the stage, the
firmware DMA-mask query, and the four wait/run-end hooks installed inside
R0438's stage (ADR-0059 D3 item 2 among them — without the storage
driver's hook a card transfer starves the PWM FIFO). **No new
architecture**: a build option in the pattern of R0460's `AMINDS_NO_MUSIC`,
the hooks factored into one function. Main session. *(Model in force:
Fable; rule 14.)*

## Gate 1

`specs/bench_image_short_path.md`.

## Gate 2

Proven-pattern release (a build option, an existing pattern); reviewed on
the main session against the spec: the three dependencies (§3) each have
one line on the short path, and the boot-image check's hook clause still
counts one installation site.

## Gate 3

- `src/hal/rpi4/CMakeLists.txt`: `option(AMINDS_BRINGUP_STAGES … OFF)`,
  the definition, `stages=on|off` in the banner's configuration string.
- `src/hal/rpi4/main.c`: `r0374_pass` computed once, the tables under
  `#ifndef AMINDS_BRINGUP_STAGES if (!r0374_pass)`; the stages from R0375
  to R0438 under `#ifdef AMINDS_BRINGUP_STAGES` with the short path as its
  `#else` (framebuffer init, DMA mask, audio init, `install_wait_hooks()`,
  one line); R0447's scale and R0459's music under a second
  `#ifdef AMINDS_BRINGUP_STAGES` inside the existing `AM_ENGINE_PROFILE`
  guard; `install_wait_hooks()` defined once after `g_audio`, called from
  R0438's stage and the short path; `AM_R0497_STAGE_HELPER` on the two
  helpers only the stages call. A first build failed on the boot-image
  check because `hal_wait_cb`'s definition line had gained the attribute
  and the check's `awk` anchors on `^static void hal_wait_cb` — the
  attribute was wrong there anyway (both paths call it) and was removed.

## Evidence

| criterion | result |
|---|---|
| `r0497-bench` (`stages=off`, Wb13_1.adf) | cross build rc 0, `kernel8.img` **871,596 B** (R0496's 896,932 − 25.3 KB); banner `[layout=default kickstart=yes music=on stages=off disk=Wb13_1.adf]` |
| `r0497-stages` (`stages=on`) | cross build rc 0, 897,004 B (R0496's + 72 B: the R0374 branch and the one-line helper); banner `stages=on` |
| Pi 4 `verify` on each | **40 PASS / 0 FAIL** and **40 PASS / 0 FAIL** |
| host `verify` | see the state file row (run after this document) |
| the three dependencies carried | by reading: shutdown at the same line; the mask queried on the short path; `install_wait_hooks()` at both sites, `grep -c 'am_sd_rpi4_set_wait_hook(hal_wait_cb'` = 1 |

## Gate 4 — the board

The next sitting Francesco does anyway: the bench image boots from the
banner straight to Kickstart; `fifo_empty_drains=0` on the status lines
(the hooks are in); audio as with `r0496-bench`. Not an extra sitting.

## Gate 5

After that boot. `NEXT_BENCH_SITTING.md` already names `r0497-bench` as the
image to build.

---

## Gate 5 — FROZEN 2026-09-24 *(block written by R0502 on 2026-09-29, the Frozen Reference disposition sweep; the freeze is dated to its evidence)*

Declared frozen in the register and in commit `d077e3a4` on 2026-09-24; this block was owed to the document. §32.1 functional: the bring-up stages build out by default; the image boots from the banner straight to its stage (commit `4cefa0e1`). §32.3 validation: host `verify` and the boot-image check on the short path (Gate 3); bare-metal — the images of the 2026-09-24 sitting (`r0498-bench`, `r0498-stage`) were built from `main` after this release with the default option, and booted by its short path. §32.4: no ADR; no register row of its own.
