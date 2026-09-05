# R0437 — Gate 3 implementation notes (Acceptance tests + implementation)

**Model and effort this step ran on (read from the settings files, No
Magic §7.2):**
- Project `/home/francesco/projects/Aminds/.claude/settings.json`: a
  `permissions` block plus `additionalDirectories` only — **no `model`
  key, no effort key** (matches CLAUDE.md's "carries no model pin").
- User `/home/francesco/.claude/settings.json`: `"model": "opus"`; **no
  `effortLevel`/`effort` key present as read this session** — so Max
  effort is **not confirmable from the settings files** and is recorded
  as unreadable rather than assumed. Configured model **opus**, the Gate
  0 escalation of Gates 2/3 for this genuinely-new-mechanism release
  (Gate Model Policy rule 13). Running model reported by the
  environment: `claude-opus-4-8`.
- R0437 is a Platform Output / Custom Chipset release, **not** the
  Machine Timing design phase, so the Fable/Max design-phase override
  does not apply.

**Branch:** `release/r0437-audio-output`, cut from `main` at 3ed6d22.
**Authority:** implemented exactly ADR-0045 D1–D6 (ratified in advance;
Gate 2 attempt 3 PASS WITH CONDITIONS, C1 applied). No design decision
re-opened; no ADR-vs-code contradiction found — D6 was already swept to
the live-read vocabulary at C1, and the code adds exactly one field with
no latch and no stored product.

## What was implemented (smallest correct change, §6.5)

- `include/aminds/am_chipset.h`: **one** new field `int8_t
  aud_outsample[4]` (D3); the `am_chipset_audio_output_t` output struct
  and the `am_audio_side_t` enum (LEFT=0, RIGHT=1); the accessor
  declaration `am_chipset_audio_output()`. No `aud_volcnt`, no stored
  product (D2/D3).
- `src/machine/am_chipset.c`:
  - HIGH-byte store inside `aud_pbufld1` (all three `pbufld1` arcs set
    `aud_state := 010` immediately after, so this is correct for every
    one) — `aud_outsample[ch] = (int8_t)(aud_outbuf[ch] >> 8)`;
  - LOW-byte store at the single `010→011` flip site —
    `aud_outsample[ch] = (int8_t)(aud_outbuf[ch] & 0xFF)`;
  - the byte is selected **explicitly from `aud_outbuf`** at each
    instant, never by reading `aud_state` mid-arc (C7 — `aud_pbufld1`
    runs before `aud_state` is updated);
  - the reset path zero-initialises `aud_outsample[0..3]` alongside
    `aud_vol`/`aud_outbuf` (C2); `init` takes its zero from the
    whole-struct memset (0 is canonical);
  - the accessor `am_chipset_audio_output()`: per channel `sample =
    aud_outsample × min(aud_vol & 0x7F, 64)` with the volume read
    **live**, plus the fixed stereo side. Pure read; mutates nothing.
- `docs/adr/0029-audio-dma.md`: annotated in place (dated 2026-09-05) —
  the DAC stored-not-consumed bundle discharged via a **live register
  read** (`volcntrld` left as the counter phase-reset, arc table
  **unamended**), SRC-4 discharged (0,3 = LEFT), and item 8's HAL
  disposition noting the ADR-0008 trigger re-points once more to the
  next Platform Output release.
- `tests/machine/test_audio_output.c` + golden
  `tests/machine/frozen/audio_output_sineramp.golden`; registered in
  `CMakeLists.txt` (executable, `AM_SOURCE_DIR`, `add_test`, the
  `verify` command chain, and the build/clean target list).

## Project documentation conventions (CPU_MILESTONE_STATE.md style)

Several conventions are CPU-instruction conventions; this is a chipset
read-out release, so each is stated with its status rather than left
implicit:

- **MASK/MATCH derivation:** **N/A** — no opcode decode is added. The
  six audio registers (AUDxLCH/LCL/LEN/PER/VOL/DAT) were decoded at
  R0413 (ADR-0029 D5) and are **unchanged**; R0437 adds a machine
  read-out and one register-consuming accessor, no dispatch entry.
- **"CCR formula" analogue — the output formula, and its origin:**
  `out = aud_outsample × clamp(aud_vol, 0..64)`, clamp = `min(v & 0x7F,
  64)`. **Origin: the clamp REUSES node0017's bit-6 volume encoding**
  (bit 6 forces 64, bits 5-0 give 0..63) already stored raw since
  R0413 — `min(v & 0x7F, 64)` equals `(v & 0x40) ? 64 : (v & 0x3F)` for
  every input (proved by the group-2 clamp-vs-decode checks). The
  multiply itself is **newly consumed** here (node00DC, linear in
  amplitude); no CPU CCR is involved.
- **Fallible-operation count:** the accessor has **3** fallible
  early-returns — NULL `chipset`, NULL `out`, `!initialized` — the same
  three, in the same order, as `am_chipset_display_line` (**reused**
  contract). The two byte-store sites are infallible pure assignments.
- **A7-aliasing behaviour:** **N/A** — no CPU register file, no stack
  pointer touched.
- **PC advancement:** **N/A** — no instruction is executed; the byte
  store is inside `aud_tick` (CCK-clocked), the accessor is a pure read.
- **Test/check counts:** **28** new host checks across 7 groups
  (byte-selection 2, volume math 8, stereo 5, live-read 4,
  reset/contract 6, determinism 2, golden 1). Golden:
  `audio_output_sineramp.golden`, 3000 records, 3002 lines; regenerates
  byte-identically (verified). Generated from the **completed** engine
  (C4: `aud_outsample` is new state, not an ADR-0029 observable).

## Discipline verification (ADR-0029 observables byte-identical)

Full host `verify`, both runs on this branch:

- **Before the new suite** (engine change applied, suite not yet
  registered): **28608 PASS, 0 FAIL, exit 0.** This is the proof that
  the additive byte store changed **no** ADR-0029 observable — both
  audio test executables (`test_audio_dma`, `test_audio_quiescence`),
  all **57** audio-state goldens (they capture selected fields, not the
  whole struct — `aud_outsample` is not among them), and R0432's
  `aud_quiet` quiescence gate stayed green and byte-identical.
- **After the new suite:** **28636 PASS, 0 FAIL, exit 0.** Delta =
  **+28**, exactly the new suite's checks; nothing else moved.
- The cross-instance determinism memcmps (whole-struct) stay green
  because both instances store the same new byte (C4/C5); the one new
  field is covered by the existing `machine_state_equal` chipset memcmp,
  no determinism plumbing added.

## Rule-14 deviations and test-authoring bugs (recorded, not silently fixed)

1. **CMake `verify` echo apostrophe — test/build-authoring bug, found
   and fixed.** The first draft of the `verify`-chain echo for the new
   suite read `"...Paula's audio output..."`. CMake's `-E echo` emitted
   it into the shell command and `/bin/sh` reported *"Unterminated
   quoted string"*, aborting `verify` **before** the new suite ran
   (exit 2, and the PASS count fell because later suites never ran). No
   existing echo in `CMakeLists.txt` uses an apostrophe — the
   convention is to avoid one. Fixed by rewording to *"the Paula audio
   output representation..."*. Recorded per this project's practice of
   logging test-authoring bugs rather than quietly correcting them.
2. **Unused locals in the group-1 first draft** (`sequence_ok`,
   `have_pair`, `last_lo`) — removed before the first successful build;
   noted for completeness, no behavioural effect.

No `smallest-correct-change` deviation, no incidental refactor, no
architectural change. The ADR-0029 arc table was **not** amended
(confirmed against the code: `volcntrld` markers on the two entry arcs
only, unchanged).

## Authority boundary (not done here)

- **Bare-Metal Target Validation:** NOT performed — Francesco's alone.
  The eventual target validation this release will need is the audible
  path, which does not exist yet: R0437 builds no HAL audio boundary and
  no Pi 4 audio device (ADR-0045 D5). The representation is validated
  host-side only; the target audio device and its bring-up belong to the
  next Platform Output release, where the ADR-0008 HAL trigger fires.
- **Gate 4 / Gate 5:** not performed. The branch is left un-merged for
  Gate 4 (acceptance review) and Gate 5 (freeze) on the main session.
- **Suggested Gate 4 target-side witness** (for the audible-output
  release, recorded here so it is not rediscovered): a CCK-resolution
  capture of a mid-playback AUDxVOL envelope on real hardware would
  close deep-investigation residuals R1/R2 (the 64-CCK raster and the
  exact sub-raster latency), both below R0437's per-sample granularity.
