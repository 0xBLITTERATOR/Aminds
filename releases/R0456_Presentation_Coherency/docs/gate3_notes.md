# R0456 — Gate 3 notes (2026-09-11, main session, Sonnet)

Authority: ADR-0052 Amendment A1, RATIFIED 2026-09-11
(`docs/adr/0052-real-time-governor.md`, "## Amendment A1"), per
`docs/gate3_brief.md`. Implemented exactly as specified; no conflict
found between A1 and the existing code that would have required
stopping.

## Files changed

### `src/hal/rpi4/am_fb_rpi4.h`

- New field `am_fb_rpi4_t.last_flip_parity` (unsigned): the half
  `am_fb_rpi4_flip` most recently presented, 0/1, reset to 0 by
  `am_fb_rpi4_init`. Named to mirror the existing `back_parity` field.
- `am_fb_rpi4_init`'s doc comment: documents return code 4 (the new
  alias-bit check) and the function's new by-construction zero/clean and
  scan-out-reset side effects.
- `am_fb_rpi4_flip`'s doc comment: rewritten for A1.1 (clean first,
  record the parity, no longer O(1)).
- `am_fb_rpi4_flush`'s doc comment: rewritten to state the continuous-
  display decision is now A1.1/A1.2, and that flush is the R0436 bands
  stage's own one-shot clean, not part of that path (Amends item 4 asks
  for this .c-side rewrite; ADR-0052 A1.5's Consequences bullet asks for
  it in `.h` too - both done since neither cross-references replaces the
  other).

### `src/hal/rpi4/am_fb_rpi4.c`

- **`g_clean_stride`** (file static, `uint32_t`, default 64u): the
  cache-clean line stride, read from `CTR_EL0.DminLine` in
  `am_fb_rpi4_init` (`4u << ((ctr >> 16) & 0xF)` - the Arm ARM's own
  definition of the smallest data-cache line, Manifest §4.3.1). Not
  named in A1's text as a variable, but required to satisfy "the stride
  derived at init from CTR_EL0.DminLine" without hardcoding 64 a second
  time.
- **`fb_clean_lines(addr, len)`** (new static helper): the shared
  clean-with-wait-hook-every-1024-lines loop A1.1/A1.2 both need -
  `am_fb_rpi4_init`'s whole-allocation clear and `am_fb_rpi4_flip`'s
  per-present clean call it. Judgement call: A1's text describes this
  loop twice (once per call site) rather than naming a shared function;
  factoring it into one static helper is the minimal way to avoid two
  copies of the same `dc cvac`/`dsb sy`/wait-hook logic disagreeing over
  time, and it changes no externally observable behaviour.
- **`fb_post_virt_offset(fb, parity)`** (new static helper, factored out
  of the pre-R0456 `am_fb_rpi4_flip` body): posts the "set virtual
  offset" mailbox request and records `flip_resp`/`flip_yoff`/
  `last_flip_parity`. Judgement call: `am_fb_rpi4_init` needs to do
  exactly this (reset the scan-out to y=0) but must run before
  `fb->ready` is set, so it cannot call the public `am_fb_rpi4_flip`
  (which now checks `fb->ready`). Factoring the mailbox-post-and-record
  step into its own static function, callable by both, avoided
  duplicating that sequence a third time.
- **`am_fb_rpi4_init`**: after the existing base/pitch plausibility
  check (return 3), added in the brief's own order:
  1. the alias-bit check (`(g_mbox[base_idx] >> 30) & 0x3) != 0x3`),
     returning a new code 4 on failure. Judgement call: reused the
     already-captured `base_combined`/`base_split` raw words for the
     "records the word" requirement rather than adding a redundant
     field - `main.c`'s R0436 bring-up stage already prints both on
     every path, success or failure.
  2. the CTR_EL0 read and the zero+clean of the whole allocation (both
     halves when double-buffered), via `fb_clean_lines`.
  3. the scan-out reset to y=0 (`fb_post_virt_offset(fb, 0)`, only when
     double-buffered) and `last_flip_parity = 0` (always, matching the
     single-buffer fallback which has no offset to post).
  The pre-existing LUT fill and `fb->ready = 1` are unchanged and now
  run after these three steps.
- **`am_fb_rpi4_flip`**: restructured per A1.1. The old single combined
  guard (`fb == NULL || !fb->ready || !fb->double_buffered`) is now two
  separate checks: `fb == NULL || !fb->ready` returns immediately (no
  clean - nothing to clean for an unready/absent fb), then the clean
  runs unconditionally (single-buffer fallback included), THEN
  `!fb->double_buffered` returns (recording the parity first), THEN the
  mailbox post runs via `fb_post_virt_offset`. This exact ordering is
  what `tools/check_rpi4_boot_image.sh`'s new clause checks.
- Header comments of `am_fb_rpi4_flip` and `am_fb_rpi4_flush` (the
  "ZERO-COPY ... O(1)" text) rewritten in both files - see brief item 1's
  last sentence.

### `src/hal/rpi4/main.c`

- `gov_prime`: `g_fb.back_parity` is now
  `(g_fb.last_flip_parity & 1u) ^ 1u` instead of always `0u` - starts the
  next run on the half OTHER than the one last presented (A1.1's
  field-after-prime fix).
- The R-PO +pacing stage's paced run (`gov_field_paced`): `g_gapo_armed
  = 0` added right before this run's `gov_prime()` call (N-6) - mirrors
  the exact pattern already used by the R0447 LISTEN stage just above it
  in the file, since after the LISTEN scale `g_gapo_armed` stays set and
  `gov_arm_instrument` would otherwise do nothing for this run.
  `fifo_empty_drains`/`max_drain_gap_us` are printed on the same output
  line as `paced(throttle ON)=`, computed with `g_gov.freq` (valid
  because `gov_prime` was just called, same pattern as the LISTEN
  stage's own `freq` read, reused instead of a second `mrs`).
- The "PRE-DECLARED" line re-worded to the ratified bar (A1.7-1:
  capacity >= 115 binding, overhead reported, not binding) and the
  what-ships-if-it-fails path (A1.7-2, the clear only). The section
  header two lines above it (`=== Aminds R-PO +pacing ... (ADR-0052
  D5) ===`) was left unchanged - the brief names only the PRE-DECLARED
  line for rewording, and touching the header would be outside the
  smallest correct change.
- Confirmed unchanged (per brief item 3's last bullet, "Gate 3 does NOT
  call a flush at the call site"): the only `am_fb_rpi4_flush` call site
  in this file is the R0436 bands stage; `am_fb_rpi4_flip`'s one call
  site (`gov_present_and_track`) has never called flush.

### `tools/check_rpi4_boot_image.sh`

- New clause (between the R0453 audio-drain check and the R0375
  embedded-guest-image check): extracts `am_fb_rpi4_flip`'s body
  (comments stripped first, same discipline as the audio-drain clause)
  and checks that the clean (`fb_clean_lines(`) appears before both the
  single-buffer branch (`!fb->double_buffered`) and the mailbox post
  (`fb_post_virt_offset(`), by line number within the extracted body.
  Source-level because LTO inlines `am_fb_rpi4_flip` into its one caller,
  so the disassembly carries no function boundary to check against
  (the same reason the existing memset/memcpy self-call checks operate
  on named disassembly ranges that a `-flto` build can make vacuous -
  R0435 D3 - this one avoids that by not depending on symbols at all).
- **`RPI4_FB_SRC`** environment override (judgement call, not asked for
  verbatim in the brief but needed to satisfy it): defaults to the real
  tracked `src/hal/rpi4/am_fb_rpi4.c`, mirroring the existing
  `RPI4_OBJDUMP`/`RPI4_NM`/`RPI4_READELF` override pattern already in
  this script. Lets Gate 4 point the clause at a scratch MUTATED copy
  (the mutation pair) without ever touching the tracked file in place
  and reverting it - safer than a sed-in-place-then-restore on a file
  under version control.

## Confirmed out of scope (not touched)

- `src/machine/` and `include/aminds/`: `git diff --stat` against both
  is empty.
- No golden file regenerated (`tests/execution/frozen/rulez68k.bin` and
  its hash are unchanged; the embedded-guest-image check still PASSes).
- The Normal-Non-cacheable mapping alternative (A1.4(b)) - not chosen,
  per A1's own text; its trigger is A1.6's register row.
- vblank-timed flips - out of scope per the release document.

## Judgement calls, summarised

1. Two small static helpers (`fb_clean_lines`, `fb_post_virt_offset`)
   factored so the two A1 call sites (init's clear, flip's clean/post)
   share code instead of duplicating it. Neither changes observable
   behaviour; both are private to `am_fb_rpi4.c`.
2. Init's alias-bit failure (code 4) reuses the existing
   `base_combined`/`base_split` diagnostic fields instead of adding a
   new one, since the only caller that prints detailed diagnostics
   (`main.c`'s R0436 bring-up stage) already prints them on every path.
3. `RPI4_FB_SRC` override added to the check script to make the
   mutation-pair proof possible without mutating the tracked file.
4. The R-PO +pacing section header text was left as "(ADR-0052 D5)" -
   only the PRE-DECLARED line itself was in scope for rewording.

No architecture question was open at Gate 3; A1 was implementable as
written throughout.
