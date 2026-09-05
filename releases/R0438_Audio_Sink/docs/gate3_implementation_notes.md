# R0438 (Platform Output — the HAL audio sink + Pi 4 audio) — Gate 3 implementation notes

**Model + effort in force.** Read from the settings actually in force, per
the No Magic discipline (§7.2): the repository's `.claude/settings.json`
carries a `permissions` block and **no model pin** (consistent with
CLAUDE.md — no milestone pin stands). The user-level
`~/.claude/settings.json` sets `"model": "opus"`. This Gate 3 therefore
ran on **Opus** (`claude-opus-4-8`), which is what the Gate Model Policy
requires for an escalated (genuinely-new-architecture) Gate 3 — Gate 0's
dependency analysis flagged the HAL audio boundary as new architecture and
routed Gates 2/3 to Opus. **Effort:** no `effort`/`effortLevel` key is
present in either settings file (grep found none), so the configured
effort could not be read from the settings and is not asserted here; it is
whatever the harness supplies. Recorded rather than assumed.

**Authority.** ADR-0046 (RATIFIED, seven conditions C1–C7 applied, three
ratification conditions R1–R3) is authority over code (§11.1). This gate
implemented exactly what D1–D6 decide; no design decision was reopened.

## What was built (ADR-0046 D1–D6)

- **D1 — `include/aminds/am_audio_sink.h`** (new): `am_audio_sink_t` =
  `{ am_audio_sample_fn on_sample; void *ctx; }`, `on_sample(ctx, int16_t
  left, int16_t right)` — one mixed stereo sample, by value (R2). A pure
  type header depending only on `<stdint.h>`; unlike `am_display_sink.h`
  it needs no chipset type, because the machine mixes to stereo before the
  boundary (C3 keeps the side map machine-side).
- **D2 — the stateless tap on `am_bus_t`** (`src/machine/am_bus.c`,
  `include/aminds/am_bus.h`): an optional `const struct am_audio_sink
  *audio`, NULL by default (the same `am_bus_init` memset that NULLs
  `trace`/`display`), attach/detach mirroring `am_bus_display_*`. In
  `enter_one_cck`, after a successful (`AM_OK`) tick, when a sink is
  attached and the **stateless** predicate `bus->timing->cck % 64u == 0u`
  holds (C2 — no counter field), it reads `am_chipset_audio_output` and
  mixes **by the accessor's published `side[x]`** (`left = Σ sample[x]
  where side[x]==LEFT`, `right = Σ where side[x]==RIGHT`; C3, never a
  hardcoded channel list), gating on the accessor's `AM_OK` (C5), and
  calls `on_sample`.
- **D3/D4/D5 — the Pi 4 device** (`src/hal/rpi4/am_audio_rpi4.{h,c}`,
  wired in `main.c`, row added to `src/hal/rpi4/CMakeLists.txt`): a
  single-producer/single-consumer ring the device drains into the BCM2711
  PWM peripheral, `on_sample` the producer, underrun = **hold last
  sample** (R1/C6, commented as a Platform Output convention, never
  machine state). Every constant cites the "BCM2711 ARM Peripherals"
  datasheet (PWM/CM/GPIO offsets) or the firmware; every board-specific
  choice (device, clock divisor, range/format, GPIO routing) is marked
  **VERIFY (D5)** — Francesco's Bare-Metal Target Validation. It BUILDS
  cross; it was not run or simulated on hardware.
- **D6 — the discipline guard** (`tests/check_bus_discipline.sh` check
  (6)) and the **host mock** (`tests/machine/test_audio_sink.c`).
- **E3 machine wiring** (`src/machine/am_machine.{c,h}`):
  `am_machine_attach_audio_sink`/`_detach`, forwarding to the bus, no
  engine change.

## The project's documentation conventions, dispositioned

This is a HAL-boundary release, not a CPU-instruction release; the
CPU_MILESTONE_STATE.md per-entry conventions are dispositioned rather than
left silently inapplicable (per the record-every-disposition discipline):

- **MASK/MATCH derivation:** **N/A.** No opcode is decoded; the sink is a
  per-CCK bus hook, not an instruction. No dispatch-table row is added.
- **CCR formula (reused vs newly derived):** **N/A.** No CPU flag
  behaviour. The tap only reads R0437's representation; the CCR and every
  ADR-0029/ADR-0045 observable are untouched.
- **Fallible-operation count:** the tap adds **zero** new fallible CPU
  operations. `enter_one_cck` gains one internal accessor call
  (`am_chipset_audio_output`) that is gated on `AM_OK` (C5) and is
  structurally infallible here (the chipset is initialized); on any
  non-`AM_OK` no sample is published. `am_bus_audio_attach`/`_detach`
  return the same `AM_ERROR_INVALID_ARGUMENT`/`AM_ERROR_NOT_INITIALIZED`
  shape as `am_bus_display_*`.
- **A7-aliasing behavior:** **N/A** (no stack-pointer or addressing-mode
  work).
- **PC advancement:** **N/A** (no instruction executes; the tap runs
  inside the per-colour-clock loop, which `am_machine_step` drives, and PC
  is unchanged).
- **Test / check counts:** host `verify` **28,636 → 28,684 (+48)**,
  0 FAIL, exit 0. The +48 is entirely new: **47** checks in the new
  `test_audio_sink` suite + **1** new PASS line from
  `check_bus_discipline.sh`'s check (6). The pre-existing 28,636 are
  byte-for-byte unchanged (28,684 − 48 = 28,636), which is the off-by-
  default bit-identity proof at the count level; the two-machine
  `machine_state_equal` check inside the suite is the same proof at the
  struct level.

## What the host mock proves (ADR-0046 D6)

Off-by-default (NULL sink after compose/reset/drive); off-by-default
**bit-identity** (chipset/cpu/timing byte-identical with and without the
sink attached across a driven field); the **mix equals
`am_chipset_audio_output` summed by the accessor's own `side[x]`** at every
tap instant (verified inline in the callback, stronger than a recorded
golden); the **cadence** (every tap on `cck % 64 == 0`, consecutive taps
exactly 64 CCK apart — no skips/doubles); a **two-channel same-side sum**
(channels 0 and 3, both LEFT, both non-zero, `left == sample[0]+sample[3]`
checked at the tap instant, RIGHT silent); and the **underrun-hold** as a
device/mock output policy on a self-contained host SPSC ring — never as
machine state (R1). Attach/detach API validation mirrors the display sink.

## Pi 4 audio code state

`am_audio_rpi4.{h,c}` compiles in the cross toolchain and links into
`kernel8.img`; the `-O3 -mcpu=cortex-a72 -flto` flags (R0435) still build,
and `build-rpi4 --target verify` is green (entry point, no FP/SIMD, image
size, .bss/stack, LTO libc resolution, guest-image hash all PASS). The
`am_machine_t` size assertion was updated **1,319,008 → 1,319,016** (one
pointer on `am_bus_t`) in `main.c` and the prose figure in `mmu.h`, per
ADR-0046 D6's listed bounds — read off the failing freestanding check, per
the R0428 rule. **Not hardware-validated:** the device/divisor/format/GPIO
are Francesco's bring-up VERIFY (D5); nothing here ran on silicon.

## Test-authoring bugs found and fixed (recorded, not silently corrected)

1. **Cosmetic format-literal bug.** The cadence check message was written
   `"cck %% 64 == 0"`, but the `CHECK` macro passes the message via `%s`,
   so `%%` printed literally as `%%`. Corrected to `% 64`. No behavioural
   effect.
2. **Fragile two-channel check (fixed before it could flake).** The first
   draft verified the two-channel LEFT sum *post hoc* — reading
   `am_chipset_audio_output` at the stopped instant and comparing to the
   last recorded tap, then driving 64 CCK and re-comparing. That instant
   is not generally a tap instant, so the equality could hold or fail by
   coincidence of the drive length (it passed the first run by luck).
   Replaced with an **at-the-tap-instant** check recorded inside the
   callback (`taps_two_left_nonzero`): a tap where both LEFT channels are
   non-zero and `left == sample[0]+sample[3]`, required to occur at least
   once. This is deterministic and directly proves F-AS3.

## Rule-14 deviations / findings

- **ADR-0046 internal inconsistency (resolved in favour of the ratified
  decision, not reopened).** D6's "Files" bullet lists, for `am_bus.c`,
  "its attach/detach, **the tap counter**, and the NULL-guarded mix+call."
  A tap *counter* contradicts D2 and ratification-applied condition **C2**,
  which make the tap a **stateless** `cck % 64 == 0` predicate with **no
  new bus state**. C2 is the more specific, later-applied, ratified
  decision and unambiguously governs; the "tap counter" phrase in the D6
  file list is a leftover from the pre-C2 draft. Implemented **stateless**
  (D2/C2). This is an ADR-internal wording residue, not an ADR-vs-code
  contradiction, so it was not a STOP condition — recorded here so the
  reconciliation is visible. Suggested clean-up: strike "the tap counter"
  from D6's file list when the ADR history is compiled at Gate 5.
- **`verify` DEPENDS list.** Added `test_display_sink` and
  `test_audio_sink` to the `verify` custom-target `DEPENDS`.
  `test_display_sink` was reachable only via the `$<TARGET_FILE:>`
  generator expression in the COMMAND list before; adding both to DEPENDS
  makes the build-order dependency explicit for the two Platform Output
  host mocks. Build-correctness only; no semantics change.
- **Pre-existing cross-build warnings (not introduced here).** The
  `build-rpi4` link emits the long-standing `freestanding.c:113`
  `-Wstringop-overflow` LTO warning and the RWX-LOAD-segment linker
  warning; both predate R0438 and are unrelated to the audio files. The
  build exits 0.

## Authority boundary honoured

Host-layer implementation and validation only. **No Bare-Metal Target
Validation was performed or simulated** (the Pi 4 audio device is built,
not run). The release is **not** declared frozen — Gate 4 (measurement:
the audio-path cost/latency/drift for the RTF-3 closure, recorded together
with the R0436 framebuffer-path cost per R3) and Gate 5 remain separate,
explicit steps for Francesco / the orchestrating session.
