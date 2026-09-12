# R0461 — Gate 3 addendum

**Release:** R0461, Display Fidelity Mapping (Platform Output milestone).
**Decision under implementation:** ADR-0058, RATIFIED by Francesco
2026-09-12, revision 3.
**Model in force:** Opus 5, the session's own model. No subagent was
invoked for this Gate: ADR-0058's Gate 0 found no new architecture or
CPU state (the mechanism is a crop and a row duplication inside an
existing sink), so the Gate Model Policy's default applies and
`gate-new-mechanism-implementation` was deliberately not used.

## What was built

1. **The window's numbers, authored once, on the machine side.**
   `include/aminds/am_chipset.h` gains four constants —
   `AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD` (258), `_PERIODS` (640),
   `_FIRST_LINE` (44), `_LINES` (256) — with the AHRM quotation that
   sources them ($2C81 / $2CC1) and the derivation written out. They
   live in the model because the window is what DIWSTRT/DIWSTOP open;
   the platform consumes them and never re-derives them (D6.8, and
   ADR-0037 D3's single-spelling rule carried across the layer
   boundary, §16.3).
2. **The requested geometry: 640 × 512.**
   `src/hal/rpi4/am_fb_rpi4.h` derives `AM_FB_RPI4_REQ_WIDTH` and
   `_REQ_HEIGHT` from those constants — no number of its own — and the
   comment that used to justify 912 × 313 now states why the window,
   why 1:1 horizontally, and why ×2 vertically.
3. **The crop, in the shipped sink.** `fb_on_line` drops lines outside
   44..299, maps period *u* to column *u* − 258, and writes each pixel
   to rows 2·(vpos − 44) and +1. A short line's unfillable columns are
   filled black by C-PC1; leaving them would show the field before
   last, because this is the back buffer.
4. **The same crop in both replica sinks.** `efficient_on_line` and
   `lut_on_line` in `main.c` — attempt 2's blocking finding (N-1).
   Without this, the R-PO stage would have written the wrong rectangle
   and `+lut+audio`, the figure ADR-0056 D8.6 binds on, would have read
   about 30 % cheaper on a path this release does not ship.
5. **The bands stage's appearance, written down before the sitting.**
   The bands come from `vpos*8/313`, so their edges are at vpos 40, 79,
   118, 157, 196, 235, 274 and the window is 44..299: **red never
   appears**, green is first and short (70 of 512 rows), five bands are
   whole (78 rows each), orange is last, short (52 rows) and reaches the
   bottom edge. **Seven stripes, not eight.** The UART text now says so
   too, with the three ways the crop could be wrong (an eighth stripe,
   any red, orange short of the bottom).

## What was verified, and how

- **`test_display_window`** (13 checks, 0 failures, inside `verify`).
  It re-derives the window from **the model's own gate** — the same
  `p = 2·hpos + (q ≥ 2)`, `hstart ≤ p < hstop` comparison `am_chipset.c`
  evaluates per period — and asserts the four constants equal what that
  gate produces, including that the open periods are contiguous. A
  correction to Denise's window derivation therefore fails this test
  instead of leaving the platform presenting the old rectangle. It also
  checks the decoding of $2C81/$2CC1 (including the V8 complement rule),
  the column and row arithmetic at both edges, and the square-pixel
  ratio.
- **`tests/check_display_window_spelling.sh`** (D6.8's repository check,
  inside `verify`). Four checks: each constant is `#define`d exactly
  once and in `am_chipset.h`; the AHRM citation is attached to that
  block; **no source file spells 258, 897, 299 or 640 as a literal**
  (comments stripped first with `gcc -fpreprocessed -dD -E -P`, so
  prose about the window is not a violation — the lesson of R0460's
  quote verifier, which passed on its own header until it was made
  comment-blind; integer suffixes are in the pattern, so `258u` does
  not slip past); and every sink names all four constants, with a count
  that fails if either replica loses its crop.
  **Mutation-tested**, three mutations, each caught: a bare `299u` in a
  sink, a second `#define` in the HAL header, and a replica rewritten
  with `44u`.
- **Cross build**: exit 0, 0 errors, only the four pre-existing
  `freestanding.c` `snprintf` warnings.
- **`tools/check_rpi4_boot_image.sh`**: every check PASS, exit 0.
  *(Recorded because it nearly was not: run without the cross toolchain
  on `PATH`, the script reports three FAILs and one VACUOUS pass — the
  SIMD check greps empty `objdump` output. The run above had
  `aarch64-none-elf-*` on `PATH`. This is a real sharp edge in the
  script and is entered in the register.)*
- **`verify`**: 29,012 PASS, 0 FAIL.

## Findings

**F1 — an R0460 erratum that had broken `verify` (repaired here).**
R0460 made `main.c` print `AMINDS_IMAGE_NAME` / `AMINDS_IMAGE_CONFIG`,
compile definitions supplied only inside the rpi4 CMake scope;
`tools/check_rpi4_driver_syntax.sh` compiles `main.c` **outside** that
scope. From that commit the `verify` target failed with
`'AMINDS_IMAGE_NAME' undeclared` — which is evidence that R0460 did not
run `verify` after the change. Repaired by supplying both macros to the
syntax check alone, with the value `"syntax-check-only"`, so a real
image built without them remains a defect rather than acquiring a silent
default. Recorded rather than folded in silently (§7.2), and reported to
Francesco because it is another release's defect.

**F2 — a process failure of my own, disclosed.** While mutation-testing
the spelling check I reverted the mutations with `git checkout --` on
files whose Gate 3 edits were **not yet committed**, and destroyed them.
They were re-applied from the session transcript and rebuilt; the
committed state is the verified one, and nothing shipped from the lost
copy. The practice that follows: commit before mutating, and mutate a
copy.

**F3 — `am_fb_rpi4_flip` and `am_fb_rpi4_init` needed no change.** Both
derive their extents from `height × pitch`. Only the NUMBERS stated in
ADR-0052 A1.1/A1.2 moved, and they are annotated in place.

## Amended ADRs, annotated in place

- **ADR-0044 D5** — the geometry bullet now carries the window mapping;
  **D4** — the VERIFY list extended with the three new items (the
  rectangle is the window, no border, seven bands).
- **ADR-0052 D2** — the request is 640 × 512; **A1.1** — the per-field
  clean is 1,310,720 bytes / 20,480 lines (1.15×); **A1.2** — the whole
  allocation is 640 × 1,024; **A1.6** — the step-granular tear's ROWS
  double (its extent in machine lines does not); **D6 C4** — the
  interlace hand-off's owner moves from the closed Historical Boot
  milestone to Platform Output, and the decision it faces is narrower
  now that 640 × 512 is already the interlaced window's own size.

## What remains

The **one extra boot** (D4): R0461's own image, inside the sitting R0454
already needs, never on R0454's image. It carries D7's VERIFY list and
D4's bar check on the existing R-PO stage. Until it is read, nothing in
this release is validated on hardware.
