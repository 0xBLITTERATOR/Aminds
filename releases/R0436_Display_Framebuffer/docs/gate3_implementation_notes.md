# R0436 — Gate 3 implementation notes (ADR-0044, the HAL display sink)

**Model / effort, read from the settings files (No Magic §7.2).** Project
`/home/francesco/projects/Aminds/.claude/settings.json` carries a
`permissions` block **only — no `model` pin**. User
`/home/francesco/.claude/settings.json` carries `"model": "opus"` (and
`permissions`, `agentPushNotifEnabled`). The session therefore runs on
**Opus**, which is what Gate 0's dependency analysis escalated Gate 3 to
(a new HAL boundary). **Effort:** neither settings file, as read for this
step, contains an `effortLevel` key — CLAUDE.md states the user level
forces `effortLevel: max` globally, but I **cannot confirm that from the
settings files** and record the gap rather than assert it. This is not
the Machine Timing design phase (closed 2026-08-24); no `fable` override
applies. Gate 3 ran on Opus per the Gate Model Policy escalation, no
deviation.

## What was built (ADR-0044 D1–D6, exactly)

1. **`include/aminds/am_display_sink.h`** (new) — `am_display_sink_t`
   (`on_line`, `on_frame`, `ctx`) exactly as D1 declares it; `on_frame`
   carries only `ctx` this release (C5). A pure type header: it includes
   only `am_chipset.h` (for `am_display_line_t`).
2. **The bus hook** — `include/aminds/am_bus.h` gains an optional
   `const struct am_display_sink *display` field on `am_bus_t` (R0396
   trace-hook shape and posture, NULL by default via `am_bus_init`'s
   `memset`) and `am_bus_display_attach`/`am_bus_display_detach`.
   `src/machine/am_bus.c`'s `enter_one_cck`, after `am_chipset_tick`
   returns `AM_OK`, calls `on_line` when `timing->hpos == 0` and the line
   is genuinely available, then `on_frame` when `timing->vpos == 0` —
   on_line before on_frame at the wrap.
3. **Machine wiring** — `src/machine/am_machine.c` gains
   `am_machine_attach_display_sink` / `am_machine_detach_display_sink`
   (the E3 site; see Deviation D-1), forwarding to the bus functions. No
   engine (chipset/cpu/timing) change.
4. **The discipline guard** — `tests/check_bus_discipline.sh` gains
   check (5): `am_chipset_display_line(` appears in `src/machine/*.c`
   only in `am_bus.c` (C2), plus a positive assertion that the one
   licensed caller is actually present.
5. **Host mock** — `tests/machine/test_display_sink.c` (new), registered
   in `CMakeLists.txt` and the `verify` target.
6. **The Pi 4 mailbox framebuffer** — `src/hal/rpi4/am_fb_rpi4.{c,h}`
   (new), wired as an R0436 bring-up stage in `src/hal/rpi4/main.c`,
   added to `src/hal/rpi4/CMakeLists.txt`. **Built in the cross
   toolchain; NOT hardware-validated (D4, §34.5 — Francesco's).**

## Documentation-convention items (CPU_MILESTONE_STATE.md style)

Most of the CPU-instruction conventions do not apply to a HAL-boundary
release; they are stated as N/A explicitly (No Magic §7.2) rather than
silently omitted:

- **MASK/MATCH derivation:** **N/A.** No opcode is added or decoded; no
  dispatch entry changes. The change is a coordinator hook and a HAL
  boundary, not an instruction.
- **CCR formula and origin:** **N/A.** No condition codes are computed;
  the CPU is untouched (`am_cpu.c` unchanged; check (2) still confirms no
  participant reaches `am_cpu_t`).
- **A7-aliasing behaviour:** **N/A.** No addressing-mode / register-file
  path; the release adds no `An`/A7 handling.
- **PC advancement:** **N/A.** No instruction executes in the new code;
  the sink is driven by the per-CCK bus loop, not the instruction stream.
- **Fallible-operation count (stated):**
  - `am_bus_display_attach`: **2** guarded returns (NULL bus →
    `AM_ERROR_INVALID_ARGUMENT`; not initialized →
    `AM_ERROR_NOT_INITIALIZED`).
  - `am_bus_display_detach`: **2** (same two).
  - `am_machine_attach_display_sink`: **2** (NULL machine; not
    initialized) before forwarding.
  - `am_machine_detach_display_sink`: **2** (same two).
  - `am_fb_rpi4_init`: **3** non-zero failure returns (NULL `fb`; mailbox
    rejected; implausible base/pitch) plus `0` on success.
  - The `enter_one_cck` hook adds **no** new fallible operation to the
    tick path: it runs only after the tick's own `AM_OK`, and its
    `am_chipset_display_line` call is a read-only accessor whose non-`AM_OK`
    result is guarded (`== AM_OK && units > 0`), never propagated as a
    tick failure.
- **Test/check counts (stated):** `test_display_sink.c` is **5 test
  functions, 40 host checks** (all PASS). `check_bus_discipline.sh` gains
  **1 PASS** (check (5)).

## The three Gate-2 attempt-2 Gate-3 notes — honoured

- **Note 1 (fire only on `AM_OK`).** `enter_one_cck` now captures the
  `am_chipset_tick` status and returns on non-`AM_OK` *before* the hook; a
  faulting cycle publishes no line.
- **Note 2 (`on_line` before `on_frame`).** At the wrap CCK
  (`hpos == 0 && vpos == 0`) the completed line is delivered first, then
  `on_frame`. Proved by `test_on_line_before_on_frame_at_wrap`: every 'F'
  in the delivery-sequence log is immediately preceded by an 'L', and the
  line before each frame is a field-bottom line (vpos ≥ 311).
- **Note 3 (startup guard).** The hook guards on the accessor's own
  validity (`line.units > 0`), not on `hpos == 0` alone. Proved by
  `test_startup_line_guard`: no zero-units line is ever delivered.

## Off-by-default bit-identity — the load-bearing invariant

- **Host `verify` before:** **28567 PASS, 0 FAIL** (baseline on
  `main`/HEAD `ddf92b0`).
- **Host `verify` after:** **28608 PASS, 0 FAIL.**
- **Delta = +41, fully accounted:** +40 from the new
  `test_display_sink` suite, +1 from `check_bus_discipline.sh` check (5).
  **Existing suites unchanged: 28608 − 41 = 28567.** No prior suite's
  check count moved — the sink is NULL by default (`am_bus_init`'s
  `memset`), so every existing run is bit-identical, exactly the R0396
  trace-hook mechanism. `test_off_by_default` asserts a freshly composed
  machine has `bus.display == NULL` and driving it does not attach one.
- **Cross build:** `build-rpi4` configures and builds green
  (`-O3 -mcpu=cortex-a72 -flto`, R0435 flags preserved); the sole warning
  is the pre-existing RWX-LOAD-segment linker warning. Cross `verify`
  (boot-image checks) green. The `am_machine_t` size assertion in
  `main.c` and the figure in `mmu.h` were updated 1,319,000 → 1,319,008
  (one pointer; see below).

## Rule-14 deviations and recorded decisions

- **D-1 — the E3 wiring site is a machine-layer helper, not a literal
  `am_machine_init` call.** ADR-0044 D2/D6 say the wiring is
  "am_machine_init's (ADR-0015 E3)". `am_machine_init` cannot name a HAL
  sink at composition time without coupling the machine layer to the HAL
  (§14.3 forbids it), and the sink is provided by the platform *after*
  init. Implemented as `am_machine_attach_display_sink` /
  `am_machine_detach_display_sink` defined beside `am_machine_init` — the
  machine layer *is* the wiring site (E3's principle), the platform calls
  it, and the bus field stays private. `am_display_sink_t` is a pure
  function-pointer type, so no platform dependency crosses §14.3. This is
  an interpretation of an imprecise phrase, not a design change; the
  boundary (bus hook, off-by-default, per-line) is exactly as ratified.
- **D-2 — `am_bus.h` forward-declares `struct am_display_sink` rather
  than `#include`-ing `am_display_sink.h`.** The Gate-2 attempt-2
  observation O4 anticipated `am_bus.h → am_display_sink.h`. But
  `am_display_sink.h` pulls in `am_chipset.h`'s full type content, and
  `am_bus.h` holds a strict no-type-content discipline (§16.2/§16.3 — it
  forward-declares Timing, Chipset and Memory for exactly this reason).
  The field is a pointer, so a forward declaration suffices; the include
  lives in `am_bus.c`, where the hook is dereferenced. O4 is an
  observation, not a decision; D6 requires only "the optional sink field
  on `am_bus_t`", which this satisfies while preserving the header rule.
- **D-3 — check (5) also excludes `am_chipset.c` (the defining TU).** The
  C2 predicate as literally worded ("`am_chipset_display_line(` appears
  in `src/machine/*.c` only in `am_bus.c`") matches the accessor's
  *definition* in `am_chipset.c`, which the call-shape grep cannot
  distinguish from a call. Following check (4)'s own M-25 defining-TU
  exclusion (which excludes `am_memory.c`), check (5) excludes
  `am_chipset.c`. The producer TU carries no §14.3-inversion risk anyway
  (checks (2)/(3) already deny it any `am_bus_*` or timed edge, and the
  sink field is bus-private). The guard's intent — no *caller* outside
  `am_bus.c` — is met exactly.
- **D-4 — `am_machine_t` size figure moved (within D6's bounds, not a
  deviation, recorded for completeness).** Adding the sink pointer grew
  `am_machine_t` by 8 bytes; `main.c`'s R0398/F-3 `_Static_assert` and
  `mmu.h`'s prose figure were updated 1,319,000 → 1,319,008. ADR-0044 D6
  lists both files; this is the R0398 erratum remedy working as intended
  (the freestanding syntax check inside `verify` caught the stale figure).

## Authority boundary honoured

Host-testing layer only. **No Bare-Metal Target Validation performed and
none simulated:** `am_fb_rpi4.c`'s mailbox tag sequence, the returned
base/pitch/geometry, and the cache/bus-address coherency are written from
the BCM2711 datasheet and the firmware property-interface documentation
and are D4 VERIFY items for Francesco. The release is **not** frozen —
Gate 4 (acceptance) and Gate 5 (freeze) remain the main session's, and
the branch is left unmerged.

## Files changed / added

- `include/aminds/am_display_sink.h` (new)
- `include/aminds/am_bus.h`
- `src/machine/am_bus.c`
- `include/aminds/am_machine.h`
- `src/machine/am_machine.c`
- `tests/check_bus_discipline.sh`
- `tests/machine/test_display_sink.c` (new)
- `CMakeLists.txt`
- `src/hal/rpi4/am_fb_rpi4.h` (new)
- `src/hal/rpi4/am_fb_rpi4.c` (new)
- `src/hal/rpi4/main.c`
- `src/hal/rpi4/mmu.h`
- `src/hal/rpi4/CMakeLists.txt`
