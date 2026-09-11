# R0454 — Gate 3 brief (2026-09-11)

**Model:** Opus (`gate-new-mechanism-implementation`), under rule 13,
as Gate 0 decided: a new HAL bus-master mechanism.

**Authority:** ADR-0056, RATIFIED 2026-09-11, revision 4
(`docs/adr/0056-audio-dma-delivery.md`). D1–D9 are binding in full, with
D9's decisions as ratified:
- the ADR-0052 D3 amendment;
- the ≤ 0.58 ms recovery bound;
- the prefill to `TARGET_FILL`;
- C-AD1;
- R-AD3.

The attempt-3 review (`gate2_review_attempt3.md` §4) is the checklist
the revision-4 text answers.

## Branch

Create `release/r0454-audio-dma-delivery` from `origin/main`, in a
worktree at an **absolute** path:

```
git worktree add -b release/r0454-audio-dma-delivery /tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/wt-r0454 origin/main
```

- Never work in `/home/francesco/projects/Aminds`.
- Commit with explicit paths, trailer
  `Co-Authored-By: Claude Opus 5 <noreply@anthropic.com>`.
- Push the branch; do not merge.
- **R0456 is being implemented in parallel** on
  `release/r0456-presentation-coherency`: the flip cleans first, init
  clears, `main.c` changes to `gov_prime` and to the R-PO print. It
  merges first. Keep your edits to `am_fb_rpi4.c/.h` to the one
  addition, `am_fb_rpi4_query_dma_mask`. When R0456 is on `main`, merge
  `origin/main` into your branch, resolve, and re-run the checks. If
  R0456 has not merged by the time you finish, report it and stop; the
  session integrates.

## The work

- **`src/hal/rpi4/am_pwm_dma_rpi4.c/.h` (new):**
  - the channel choice from the mask (D1);
  - the CBs and TI fields named in D1, Lite-reserved bits written 0;
  - the segments, the per-segment holds and `H_init` (D2);
  - the append protocol with `seq` bookkeeping (D4), the self-test's two
    stages, the fallback sequence and the watchdog (D7).
  - It never prints and never calls the mailbox; it records status for
    `main.c`.
  - **Split the pure chain logic** (the bookkeeping, the append decisions,
    the hold invariants, the watchdog rules) into a part that builds on
    the host against a simulated engine, apart from the MMIO glue.
- **`src/hal/rpi4/am_audio_rpi4.c/.h`:**
  - the producer, which replaces the FIFO pushes on the DMA path: the
    resampler (unchanged) fills segments;
  - the whole-queue observable, with the controller's read protocol (D6);
  - `TARGET_FILL` = 2,304 (C-AD1);
  - the prefill (D3);
  - the counters, windows and snapshot (D8);
  - the polled fallback (today's code), sticky;
  - the `dsb` at producer entry and exit;
  - the stale `DEADBAND` prose and the 16-word FIFO statements corrected.
- **`src/hal/rpi4/am_fb_rpi4.c/.h`:** `am_fb_rpi4_query_dma_mask` (tag
  `0x00060001`) only.
- **`src/hal/rpi4/main.c` and `guest.c`:**
  - the mask query once per boot, in the first stage that initialises
    audio, passed to every `am_audio_rpi4_init`;
  - the prints of the driver's recorded status and of D8's counters on
    each reading line;
  - the prime re-armed in all three reading stages;
  - the FIFO-depth statements corrected.
- **`tools/check_rpi4_boot_image.sh`:** no `uart0_` and no mailbox call
  in `am_audio_rpi4.c` or `am_pwm_dma_rpi4.c`.
- **The host unit** (`releases/R0454_Audio_DMA_Delivery/tests/host/`,
  registered in `CMakeLists.txt` and in `verify`, following
  `test_colour_lut`'s pattern of compiling a HAL translation unit on the
  host):
  - It is **adversarial.** The simulated engine fetches CBs from memory at
    every transfer start, and a store becomes engine-visible only at its
    clean or at a random earlier eviction.
  - It asserts:
    - every fresh segment plays exactly once and in order;
    - D5's invariant (a hold replays the last delivered pair);
    - D4's 0.58 ms bound;
    - the watchdog rules raise no false trips in legitimate holds;
    - the self-test fallbacks.
  - Its cases: the prefill; two appends inside one hold lap; a refill
    batch longer than one lap; N = 2 wrap-around, with a reachability
    check on every store; a runtime error; a stall; an unknown
    `CONBLK_AD`; re-init while live.
- **Do not touch `src/machine`.**

## Gate 4 (host) — `docs/gate4_host_result.md`

- Host `verify` green, with its count; the new unit included.
- Cross builds, default and profile, warning sets as main's.
- `check_rpi4_boot_image.sh` PASS, plus a mutation run of its new
  clause.
- Stage `~/aminds-target-images/kernel8-r0454-rpo.img` (the branch's
  default image) and record its size and sha256. The Kickstart session
  image (R0449 + R0456 + R0454) is built by the session after
  integration.

Write `docs/gate3_notes.md` (every file, every judgement call) and
`docs/gate4_host_result.md`. Push. Remove the scratch builds. Stop.
