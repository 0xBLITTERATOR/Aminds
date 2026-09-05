# R0436 — Gate 4 validation report (the display framebuffer)

**Verdict: PASS (host).** The HAL display-sink boundary (ADR-0044) is
implemented, the host mock proves the model-side path, and the
off-by-default bit-identity invariant holds. The Pi 4 VideoCore
framebuffer code is built in the cross toolchain but is NOT
hardware-validated — that bring-up and its measurements are Francesco's
Bare-Metal Target Validation (§34.5), handed off.

## Independent verify (main session, re-run)

- **Host `verify`: 28,608 PASS / 0 FAIL.** Baseline before R0436 was
  28,567 / 0. Delta **+41**, fully accounted: +40 new host-mock checks
  (`test_display_sink`) + 1 new discipline check (`check_bus_discipline.sh`
  check 5). **28,608 − 41 = 28,567 — every prior suite bit-identical**,
  because the sink is NULL by default (`am_bus_init`); this is the
  load-bearing off-by-default invariant, and it holds.
- **Cross build (`build-rpi4`): green** with the R0435 flags
  (`-O3 -mcpu=cortex-a72 -flto`); `kernel8.img` 504,632 bytes. Cross
  boot-image `verify` green: entry point, no FP/SIMD, `.bss`/stack bounds,
  no undefined symbols, the three LTO-inlined libc symbols (memset/memcpy/
  snprintf) accounted, and the R0375 frozen guest hash unchanged.
- The `am_machine_t` struct-size assertion (R0398/F-3) and `mmu.h` figure
  moved 1,319,000 → 1,319,008 (one pointer — the display-sink field),
  caught inside `verify`, working as intended.

## Obligations (ADR-0044 D6) — disposition

1. **Host `verify` unchanged with no sink attached** — MET (28,567
   bit-identical; the "freshly composed machine has NO display sink"
   assertion passes).
2. **The mock receives every line of a frame, borrowed pointers valid,
   reconstructed frame byte-identical to the published Display
   Representation** — MET: per-line delivery with `vpos` walking
   0,1,2,… (nothing dropped or duplicated); the C-DN8 copy window proven
   (the mock's last copied line is byte-identical — colour, code, sprites
   — to `am_chipset_display_line`).
3. **The sink NULL by default, asserted** — MET.
4. **The Pi 4 framebuffer bring-up and Denise's picture on screen** —
   OWED to Francesco's bare-metal step (§34.5): the channel-8 mailbox tag
   sequence, the returned base/pitch/geometry, and cache/bus-address
   coherency are the D4 VERIFY items. Code built, not run on hardware,
   not simulated as run.
5. **The Platform-Output per-frame cost this adds** — OWED: measured on
   the target under the frozen R0375 method with the framebuffer live;
   this is the measurement the RTF-3-closure condition
   (`attribution.md` §12) requires before RTF-3 closes. If it erodes the
   busy machine below 1.25×, RTF-3 closure suspends and E1's evaluation
   opens (Francesco's condition, 2026-09-05).

## Gate-3 design notes — verified implemented

- Sink fires only on an `AM_OK` tick — confirmed at the `enter_one_cck`
  call site.
- `on_line` before `on_frame` at the field wrap — proven by the mock
  (every 'F' preceded by an 'L'; the pre-frame line is a field-bottom
  line).
- The zero-`units` startup line suppressed — proven ("NO zero-units line
  was ever delivered").

## Discipline guard (check 5) — audited

The greppable predicate `am_chipset_display_line(` appears in
`src/machine/*.c` only in `am_bus.c` is enforced by a comment-stripped,
directory-swept check that FAILS LOUDLY if the stripper is unavailable
(R0387 discipline). `am_bus.c` (the licensed caller) and `am_chipset.c`
(the defining TU, M-25 exclusion) are excluded; every other machine TU is
swept. Green.

## Target bring-up results (D4, Francesco's sessions, 2026-09-05)

**The framebuffer works on the board.** Captures and UART log:
`releases/R0436_Display_Framebuffer/tests/target/`.

- **Boot 1** — `mailbox init FAILED code=2`. Diagnosis: the transport
  works (it posted and drained a channel-8 reply); the firmware returned
  a non-success response the instrument had collapsed to a bare number.
  The instrument was rebuilt to print the firmware's own response code
  and raw output words, try both request shapes (combined / split), and
  read back granted geometry; `hdmi_force_hotplug=1` was added.
- **Boot 2** — `mailbox init OK (attempt 1) base=0x3EADD000 pitch=3648
  912x313@32bpp`. `hdmi_force_hotplug=1` fixed boot 1 (a cold-boot
  display-detect miss). Granted geometry is exactly the requested
  912x313; pitch 3648 = 912x4, no padding. The eight COLOR00 bands
  rendered full-width in the correct vertical order — **the pixel path,
  `units`->columns and `vpos`->row are verified on hardware**. Two
  defects the capture exposed, both fixed and then CONFIRMED at boot 3:
  - **F-TGT1 (R<->B swap) — FIXED, confirmed:** the granted 32-bpp buffer
    is [R,G,B,X] with R in the low byte despite the RGB pixel-order tag;
    the pack wrote R high, so red showed blue. `expand_12_to_xrgb8888`
    corrected; boot 3 shows the intended colours.
  - **F-TGT2 (cache coherency) — FIXED, confirmed:** pixels drawn through
    the cached mapping were only partly evicted before scan-out (clean
    bands where evicted, torn streaks where not). `am_fb_rpi4_flush()`
    (dc cvac over the drawn region) added and called after the draw; boot
    3 shows clean bands, no streaks. Owner: the pacing release decides
    continuous-display coherency (per-frame flush vs. a non-cacheable
    framebuffer mapping); trigger: the first release that updates the
    display every field.
- **Boot 3** — colour and coherency confirmed, but Francesco's review of
  the captures found two further artifacts, both in the bring-up TEST
  PATTERN driver (`main.c`), NOT in the display sink or framebuffer HAL
  (which stay correct):
  - **F-TGT3 (field overrun) — fixed, awaiting confirmation:** the driver
    elapsed a fixed 227*40 CCK per band = 320 lines, overrunning the
    312/313-line PAL field (`AM_TIMING_CCK_PER_FRAME_PAL` = 70824 =
    312*227), so band 7 (orange) wrapped over row 0 — orange showed at the
    top as well as the bottom.
  - **F-TGT4 (mid-line seam) — fixed, awaiting confirmation:** COLOR00 was
    rewritten between fixed-CCK elapses that land mid-scanline (reset
    leaves hpos != 0), so each band boundary fell mid-line, leaving a
    vertical seam.

    Fix (both): the driver steps one CCK at a time, rewrites COLOR00 only
    at a new line (vpos changed), picks the band from the real vpos, and
    stops when the field wraps — line-aligned edges, exactly one field, no
    wrap. `kernel8.img` rebuilt.

- **Boot 4** — F-TGT3 (field overrun) confirmed FIXED: orange is only at
  the bottom, colour order correct, right edge perfectly clean. A residual
  remains:
  - **F-TGT5 (band-boundary left-edge notch) — characterised; a test-
    pattern artifact, NOT a display-path defect.** At each band boundary
    the boundary line's leading pixel(s) at the SCREEN'S LEFT EDGE still
    carry the previous band's colour, a small notch. Root cause (verified,
    not guessed): the model has NO COLOR00 write latency (writes apply
    immediately, `am_chipset.c` COLOR00 handler) and `am_bus_elapse` steps
    exact CCK, so the notch is the boundary line's first pixel being
    emitted with the previous COLOR00 *before* the CPU's per-line write
    lands, made visible because the framebuffer maps the FULL 912-period
    line including the horizontal border. The right edge is clean (COLOR00
    does not change there), which confirms the cause. It affects ONLY this
    synthetic bring-up pattern, which rewrites COLOR00 at every scanline
    boundary from the CPU; real content (bitplanes through the palette, or
    a Copper colour-split at a defined point) never does this. A CPU-poke
    timing tweak cannot win cleanly — writing earlier only moves the notch
    to the previous line's right edge, because COLOR00 must change
    somewhere and the border is mapped. The faithful clean bar is a Copper
    or static-bitplane pattern; and "map the active window vs the full
    line" is a display-release design decision. Owner/decision: Francesco
    (freeze-and-document vs. invest in a Copper/bitplane pattern); the
    line-vs-active-window mapping question travels to the display/pacing
    release.

**Status:** the display-sink and framebuffer PATH is hardware-validated
(F-TGT1/F-TGT2/F-TGT3 confirmed; the path renders colour, geometry,
coherency, `vpos`->row and `units`->columns correctly). The only residual
is F-TGT5, a cosmetic artifact of the synthetic test pattern, not a
display-path defect. **Francesco's disposition (2026-09-05): accept
F-TGT5 as a documented test-pattern artifact and freeze — do not
gold-plate the scaffolding; the "active window vs full line" mapping
question travels to the display/pacing release.** D4 is therefore CLOSED
and R0436 is complete: the HAL display sink and its Pi 4 VideoCore
framebuffer are hardware-validated. The `.preview.jpg` files
beside the `.HIF` captures are the embedded full-size JPEG previews,
extracted so the evidence is viewable without a HEIF decoder.
