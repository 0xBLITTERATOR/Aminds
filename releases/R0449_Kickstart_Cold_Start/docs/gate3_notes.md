# R0449 — Gate 3 notes, the HAL part (2026-09-10/11)

Run by the `gate-new-mechanism-implementation` subagent (Opus 5), per
`gate3_brief_hal.md` (which supersedes `gate3_brief.md`). Branch
`release/r0449-kickstart-cold-start`, based on `origin/main` `fb2f4d26`.
Commits: `6932d1d5` (the ROM path), `d68869a9` (the runner and the stage).
Not merged. `origin/main` has since gained one docs-only commit
(`2c9b8cb3`, R0451 Gate 1: the state file, ADR-0024, R0451's document); it
touches none of this release's files.

**Scope of the diff** (`git diff --stat fb2f4d26..HEAD`): `src/hal/rpi4/`
`CMakeLists.txt` (+150), `guest.c` (+201), `guest.h` (+28), `main.c`
(+90/−2). **Nothing under `src/machine/`, `include/`, `tests/`, `tools/`
or the root `CMakeLists.txt` changes.** Without `AMINDS_KICKSTART_ROM`, both
cross images are byte-identical to main's (`gate4_result.md` §2).

**CPU-milestone documentation conventions.** MASK/MATCH, the CCR formula,
the fallible-operation count, A7 aliasing and PC advancement do not apply:
this release adds no instruction and touches no CPU or machine state. It is
HAL build and runner code only.

## 1. What was implemented, in the brief's order

1. **`src/hal/rpi4/CMakeLists.txt` — `AMINDS_KICKSTART_ROM`** (a `FILEPATH`
   cache variable, empty by default). When it is set, the checks run in
   this order, and each refusal states its reason before any header is
   written:
   - **(a)** the variable together with `AMINDS_ENGINE_PROFILE=ON` is
     refused (finding 4).
   - **(b)** placement, fail-closed (finding 3): look for a `.git` (a
     directory, or a worktree's `.git` file) in `CMAKE_BINARY_DIR` or any
     parent. None → allowed. One → `git check-ignore -q "<dir>/"`, run from
     that work tree, must return 0. Git not found, 1 or 128 → refused.
   - **(c)** the file: an absolute path, 262,144 bytes, and `file(SHA256)`
     equal to `ee05862d…a5c113ca53`.
   - **(d)** only then `file(READ … HEX)` generates
     `${CMAKE_BINARY_DIR}/kickstart_image.h`
     (`static const unsigned char k_kickstart_rom[262144]`, plus
     `KICKSTART_ROM_SIZE` and `KICKSTART_ROM_SHA256`). After that:
     `AMINDS_KICKSTART=1`, and the build directory is added as an include
     path.

   With the variable unset the build is today's.
2. **`guest.c/.h` — `guest_run_kickstart`**, compiled under
   `AMINDS_KICKSTART` only.
   - Sequence: init; `am_memory_load_rom(k_kickstart_rom, 262144)`;
     reset. The overlay stays the ROM's to release, the way
     `research/Historical_Boot_Readiness/tools/ks_dryrun.c` drives the
     model.
   - Then the opening line, the display and audio sinks' attach,
     `on_start`, and stepping for ever.
   - No keyboard (finding 1), no guest seed, no HOSTSTUB stop, no step cap.
     A stopped CPU keeps being stepped (`am_machine_step` elapses one CCK
     per stopped step).
   - A failing step prints its status, its PC, the frame and the cck, and
     returns. `kernel_main` then returns into `boot.S`'s `wfe` loop.
3. **`main.c`.** With `AMINDS_KICKSTART`, the image runs bring-up (stages
   1–8, R0375, R0436, R0438), then the R0447 scale, then the Kickstart
   stage.
   - The R-PO and R-PO +pacing stages are compiled out, together with their
     static sinks and `gov_field_measure`, whose only users they are;
     `-Werror` would reject them unused.
   - R0422's keyboard stage follows the stage's `return`, so it is
     unreachable and the compiler drops it. Its banner is absent from the
     Kickstart image.
   - The UART hook of R0453 is already installed in R0438's stage and is
     not added again.

## 2. Decisions made at Gate 3, with their reasons

- **G3-D1: a refusal also removes a stale `kickstart_image.h`** left in the
  same directory by an earlier configure. Not in the brief. It keeps "no
  header is written" true when an existing directory is reconfigured, and a
  stale header in an unignored directory would carry ROM bytes. It was
  tested with a placeholder, not ROM bytes.
- **G3-D2: absolute path.** The release document names the variable as
  "<absolute path outside the tree>". Step (c) refuses a relative path, so
  it is never resolved against an unstated directory.
- **G3-D3: disclosed limit (TOCTOU).** Steps (c) and (d) are two reads of
  the same file, so a file replaced between them within one configure run is
  not caught at configure time. The ROM is registered as a configure
  dependency (`CMAKE_CONFIGURE_DEPENDS`), so a change after configure re-runs
  every check at the next build. For extra evidence, Gate 4 compared the
  embedded 262,144 bytes with the file in place.
- **G3-D4: the HAL half arrives as callbacks.** `drain`, `on_start`,
  `on_field` and `on_status` keep the governor and the audio device in
  `main.c`, the shape of `guest_play_scale`.
  - `ks_on_start` runs after load, reset and attach. It is the governor
    prime followed by R0447's four-line counter procedure: zero the
    counters, `g_gapo_armed = 0`, clear the PWM flags.
  - Re-arming means `gov_field_paced` zeroes `fifo_empty_drains` and
    `max_drain_gap` once more 1 s of Amiga time in (R0447 boot 10, start-up
    gaps excluded).
  - The status figures are cumulative from that arm (m-6).
- **G3-D5: the ratio.** It is Amiga time over wall time for each 5 s window,
  ×100, rounded to nearest. It is per window, so a slow stretch cannot hide
  in an average. The windows tile wall time: each window starts at the
  instant the previous one was measured, so a status line's own print time
  is charged to the next window.
- **G3-D6: CIA-A PA1 is sampled after every step.** Host evidence: the ROM
  produces a 15-CCK pulse on the model's pin at frame 16, and a sampler at
  the 32-step drain cadence misses it (it sees 1 transition in 60 s of the
  3). The level is printed as a pin value, never as "bright" or "dim". The
  polarity is not needed here and is not claimed.
- **G3-D7: three status fields beyond the brief's list.**
  - **`throttled` and `temp_mC`.** Acceptance 5 asks `throttled = 0x0`
    over the run, and a stage that never ends has no "after" at which
    `print_health` could read it. So `ks_on_status` makes one mailbox
    round-trip per 5 s; the framebuffer driver's wait hook drains the FIFO
    while it spins.
  - **`max_step_cck`**, the longest single `am_machine_step` of the window.
    This is finding G3-F1's attribution instrument: without it, one target
    session could not tell a long model step from any other starvation
    source (the scarcest-resource rule).
  - Each costs a compare per step or a call per 5 s.
- **G3-D8: the opening line.** The banner
  `=== Aminds R0449 - Kickstart 1.3 cold start ===`, the ROM size, the
  first 16 hex digits of the configure-verified sha256 and the reset PC read
  from `m->cpu.pc`. No SSP or header word (state file §3, m-13).

## 3. Finding G3-F1 — Copper-held model steps; acceptance 7 predicted to FAIL as pre-declared

**This needs a decision before the target session.** The evidence is host
evidence about the model and the ROM together (milestone rule 2), from
scratch probes that link `build/libaminds_machine.a`. None was committed.

- **What.** Under Kickstart 1.3, 244 single `am_machine_step` calls in the
  first 60 s last ≥ 600 CCK. From frame 111 most last ≈ 68,100–68,241 CCK
  (≈ 19.2 ms of Amiga time, most of a PAL field), roughly one per frame. In
  total that is 12.5 M CCK (3.5 s of Amiga time). They occur between frames
  109 and 353 (≈ 2.2 s to 7.1 s after reset) and never afterwards, up to
  frame 3000. The step distribution: 30,602,510 steps < 100 CCK, 286 in
  100–300, then 1 / 24 / 31 / 41 / 147 in the bins < 1000 / < 5000 /
  < 20000 / < 60000 / ≥ 60000.
- **Why, on the model.** Sampled at every line inside those steps: the
  blitter is idle, `cop_claimed` is set at every line, and `cop_pc` walks
  from `$000422` to `$010F06`. That is ≈ 68 KB of chip RAM, well past a list
  at `COP1LC = $000420`, restarting each field. The CPU's next chip access
  waits until the Copper stops.

  This is the register row **"Unbounded denial under a Copper MOVE run"**
  (ADR-0027's faithful non-termination posture), met here in a bounded,
  per-field form. That row's trigger is "Historical Boot's first
  encounter"; it has arguably fired. **Whether a real A500 running this ROM
  also has a Copper walking past its list at this time, and whether the
  68000 would be locked out by it, is NOT established here — a question,
  not a claim.**
- **Why it matters to R0449.** The HAL cannot run the audio drain inside a
  step. A step of 68,241 CCK spans ≈ 19.2 ms of Amiga time. For the gap to
  stay under the PWM FIFO's 144 µs, the model would have to run ≈ 133× real
  time. So on the target each such step should empty the FIFO:
  - `fifo_empty_drains` is predicted to rise through the t=5 s and t=10 s
    windows (of the order of 244), then stay flat.
  - `max_drain_gap_us` is a cumulative maximum and is predicted to stay in
    the milliseconds for the rest of the run.
  - Acceptance 7 (`fifo_empty_drains = 0` and `max_drain_gap_us < 144`,
    cumulative from the arm) is therefore **predicted to FAIL as
    pre-declared.**
  - The guest plays no tone. The only non-zero audio is one DC step on LEFT,
    0 → −5504 at frame 318 (`gate4_result.md` §5), so the ear would hear
    nothing but possibly one click.
  - PREDICTED FROM HOST EVIDENCE — A72 TO VERIFY.
- **What this release did about it:** nothing to the model, and nothing to
  the delivery path. Both are outside R0449's scope under §28.3, as the
  split made plain, and the criterion is pre-declared (condition-trigger
  discipline). The runner prints `max_step_cck` per window, so the session
  can attribute whatever it measures.
- **Options for the decision** (not decided here):
  - (i) Run the session as planned. Acceptance 7 reads as it reads, and the
    per-window `max_step_cck` beside the cumulative counters attributes it.
  - (ii) Before the session, add per-window counters (reset at each status
    line) beside the cumulative ones. This is a small HAL change, and it
    would let the windows from t=15 s be read against < 144 µs. It would
    amend acceptance 7's measurement procedure (m-6) and must be recorded as
    such before the measurement.
  - (iii) Give the finding to the register: the polled-delivery residual
    (owner: DMA delivery, its own ADR) for the long step as "a wait the HAL
    does not own", and the Copper-denial row for the model question.

## 4. Host evidence the target can be checked against

The model is deterministic from reset, and attaching the display and audio
sinks changes none of these fields (checked: identical output with both
sinks attached). So every machine-side field the runner prints is predicted
exactly, and `gate4_result.md` §5 lists them. As in R0375, a divergence on
the target in those fields is a porting defect to investigate, not a
tolerance. Informational; it adds no acceptance criterion.

## 5. Test-authoring and implementation defects found and fixed during Gate 3

- **CMake regex has no `{n}` quantifier.** The first line-breaking pattern
  `((0x..,){16})` matched nothing, so the scratch test header came out as
  one line. Replaced by a `string(REPEAT)`-built 16-fold pattern; checked
  byte-identical on a random 256 KB file before the ROM was used.
- **The refusal function first took one named argument**, so a reason
  passed as several strings would have lost everything after its first
  chunk. Fixed before the first configure (`string(JOIN "" … ${ARGV})`).
- **`ARGV` is a `;`-list, so a `;` inside a reason is dropped.** Seen in
  the refusal test's message ("(milestone rule 1) use …"). Reworded, and the
  constraint is now stated in a comment.
- **The first draft of the status window re-read the timer after printing**,
  so each window would have excluded the line's print time (a slight bias
  above 100). Fixed before the first build: windows now tile wall time.

## 6. Observation outside this release (for the orchestrating session)

Five build directories are **tracked on main**: `build-chk-with/`,
`build-chk-without/`, `build-rpi4-prof/` and `build-rpi4-prof-real/`
(added by `7c2ebb4e`, R0443), and `build-rpi4-merged/` (`93ad996b`). That is
264 files, including 5 `kernel8.img` and 5 `.elf`. They predate the ROM, so
they hold no ROM bytes. They matter here only because they are neither
ignored nor removed: the placement check refuses a Kickstart configure into
any of them (`check-ignore` answers 1). Not touched (§6.5). Owner and
trigger are for the main session to set.
