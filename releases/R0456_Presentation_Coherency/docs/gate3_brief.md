# R0456 — Gate 3 brief (2026-09-11)

**Model:** Sonnet, as ADR-0052 A1 records (rule 14, a documented choice).

**Authority:** ADR-0052 Amendment A1, RATIFIED 2026-09-11, revision 4
(`docs/adr/0052-real-time-governor.md`, the section "## Amendment A1").
A1.1, A1.2 and A1.5 are binding. The release document's Scope summarises
them.

## Branch

Create `release/r0456-presentation-coherency` from `origin/main`, in a
worktree at an **absolute** path:

```
git worktree add -b release/r0456-presentation-coherency /tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/wt-r0456 origin/main
```

- Never use `/home/francesco/projects/Aminds` for the work.
- Commit with explicit paths, trailer
  `Co-Authored-By: Claude Opus 5 <noreply@anthropic.com>`.
- Push the branch. Do not merge.

## The work (`src/hal/rpi4/` only, plus the check script)

1. **`am_fb_rpi4_flip(fb, parity)`.**
   - It cleans FIRST, before any early return, keyed on its `parity`
     argument: the `parity` half when double-buffered, the one buffer in
     the single-buffer fallback.
   - The clean is a 64-byte-stride `dc cvac` over `height * pitch`
     bytes, with the stride derived at init from `CTR_EL0.DminLine`
     (4 << DminLine bytes). It is bracketed by `dsb sy`, and it calls the
     driver's wait hook every 1,024 lines.
   - Then, and only when double-buffered, it posts the mailbox message.
   - It records the last flipped parity in the driver struct.
   - Update the header comments ("ZERO-COPY … O(1)") of the flip and the
     flush, in both `.c` and `.h`.
2. **`am_fb_rpi4_init`**, after the firmware grants the buffer:
   - check the alias bits of the returned bus address (bus >> 30 == 3).
     On failure it records the word, and init fails (A1.1's ground
     truth);
   - zero the whole allocation (2 × height × pitch when double-buffered,
     height × pitch otherwise), cleaning it and calling the wait hook every
     1,024 lines;
   - set the virtual offset to 0 and the recorded parity to 0.
3. **`main.c`:**
   - `gov_prime` starts on the half other than the recorded last flipped
     parity;
   - the R-PO +pacing stage clears `g_gapo_armed` before its paced run
     (N-6), and prints `fifo_empty_drains` and `max_drain_gap_us` on the
     paced line;
   - re-word the printed "PRE-DECLARED (D5)" rule to the ratified bar:
     capacity >= 115 binding, overhead reported.
   - Gate 3 does NOT call a flush at the call site: the flip does it.
4. **`tools/check_rpi4_boot_image.sh`:** a source-level clause.
   `am_fb_rpi4_flip`'s body must contain the clean before its
   single-buffer early return and before the mailbox post. Prove it with a
   mutation pair on a scratch copy; each must FAIL:
   - the clean removed;
   - the clean moved after the post or after the return.
5. **Do not touch the model** (`src/machine`, `include`). Keep
   `am_fb_rpi4.c` warning-free under `-Werror`: host `verify`
   compiles it (`test_colour_lut`).

## Gate 4 (host) — `docs/gate4_host_result.md`

- Host `verify` green, with its command count.
- Cross builds, default and profile, warning sets identical to main's
  (the four known `freestanding.c` warnings).
- `check_rpi4_boot_image.sh` PASS, plus the mutation pair.

**The target images for the next session**, staged locally in
`~/aminds-target-images/`: never committed, never pushed (the ROM rule,
L1-d).
- **(a) `kernel8-r0456-ks.img`:** release/r0449-kickstart-cold-start plus
  R0456. Build it in a scratch worktree on a scratch branch (for example
  `research/r0456-ks-session`, never pushed if it carries nothing but the
  merge; delete it after) that merges both branches, configured with
  `-DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`
  in a git-ignored `build-rpi4-kickstart/`.
- **(b) `kernel8-r0456-rpo.img`:** the R0456 branch's default image.

Record each image's size and sha256. The toolchain is under
`~/.local/opt/arm-gnu-toolchain-*/bin`: put it on PATH for the build AND
for `check_rpi4_boot_image.sh`, and give the toolchain file an absolute
path.

Write `docs/gate3_notes.md` (every file, every judgement call) and
`docs/gate4_host_result.md`. Push. Remove the scratch build trees. Stop.
