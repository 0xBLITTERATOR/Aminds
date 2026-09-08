# R0444 — Implementation specification: the Real-Time Governor

**Authority (§11.1):** ADR-0052 (RATIFIED 2026-09-08) > this spec > the code.
All changes are in `src/hal/rpi4/` (the model is untouched by construction).
This is target-only bring-up code: it cross-builds and is VALIDATED on the
board (Francesco's target session, §34.5), not by host execution.

## 1. `src/hal/rpi4/am_fb_rpi4.c/.h` — double buffer + zero-copy flip (D2)

### 1.1 Allocate a 2×-height virtual framebuffer
In `put_config_tags`, set the **virtual** height to **2× physical**:
`TAG_SET_VIRT_WH` value words become `AM_FB_RPI4_REQ_WIDTH` ×
`(2u * AM_FB_RPI4_REQ_HEIGHT)`. Physical W/H (`TAG_SET_PHYS_WH`) unchanged.
Store in `am_fb_rpi4_t`: `height` = physical (the drawable field height, as
today), and the granted pitch (unchanged). The back-buffer base for field
parity `p∈{0,1}` is `fb->base + p * height * pitch`. If the firmware refuses a
2× virtual height (granted virtual height < 2× physical), **fall back to single
buffer** (draw into the one buffer, `flip` a no-op), record it on the UART; the
measurement is then single-buffered (recorded).

### 1.2 The flip (set virtual offset, tag 0x00048009)
Add `am_fb_rpi4_flip(am_fb_rpi4_t *fb, unsigned parity)`: a mailbox request with
`TAG_SET_VIRT_OFFSET (0x00048009)` value words `(x=0, y = parity * height)`,
read back the granted offset (checked, per the source's "response must be
checked"). This is the present: the GPU's scan-out base moves; **no CPU copy**.
One mailbox round-trip per flip. `am_fb_rpi4_flip` is the only new public
entry; `am_fb_rpi4_sink`'s `on_line`/`on_frame` are unchanged EXCEPT the draw
target is the current back buffer (see 1.3).

### 1.3 Draw into the back buffer
`fb_on_line` writes to the back buffer's row base
(`fb->base + back_parity * height * pitch + vpos * pitch`), where
`back_parity` is a field the governor sets before each field (the buffer NOT
currently being scanned out). The R0442 colour-LUT draw (`g_xrgb_lut`) is
otherwise unchanged. `am_fb_rpi4_flush` cleans the back buffer's half only
(`height * pitch` from the back base), not the whole 2× allocation.

## 2. `src/hal/rpi4/am_audio_rpi4.c` — the elastic controller (D3)

Add an elastic controller over the existing ring (ADR-0046, unchanged tap/mix
and underrun-hold R1): a target ring fill level (e.g. half the ring), and a
**slow** adjustment — once per field, nudge how many queued samples are handed
to the PWM drain toward the target level (or a slowly-varying fractional
accumulator), NOT a per-sample fixed-ratio resample. Expose the current fill
level and a `measurement_mode` flag that makes the producer **drop on overrun**
(non-blocking) instead of backpressuring (N1 — so the capacity measurement is
not paced by the ring). Target level and gain are D4(d) VERIFY constants,
`#define`d and documented.

## 3. The governor loop (D1) — `src/hal/rpi4/main.c` (+ `guest.c` as needed)

`own-the-scan-out`: the model is the time authority, paced to the AArch64
**generic timer** (`CNTPCT_EL0`, `CNTFRQ_EL0` — R0375 established 54 MHz). After
the model advances one field (the bus produces `on_frame`), compute the field's
real-time deadline `t_deadline += CCK_per_field * CNTFRQ / 3546895` (integer
math; PAL colour clock 3,546,895 Hz) and **busy-wait `CNTPCT_EL0` to the
deadline**, then `am_fb_rpi4_flip(back_parity)` and swap `back_parity`. The wait
is the throttle; when the model is faster than real time it waits, holding real
Amiga rate. (If a vblank signal is cheaply available, issue the flip in vblank;
else at the field boundary — D2/D4b, tear a refinement.)

## 4. The R-PO capacity-measurement stage (D5) — the coherent metric

The R-PO stage adds a `+pacing` measurement that reads **capacity, not the
throttled 1.0×**: run the busy guest with the **full governor code path active**
— per-field: compute the deadline (arithmetic), issue the flip round-trip, run
the elastic controller once — but **skip the throttle busy-wait AND any
vblank-align wait, and put the audio ring in drop-on-overrun mode** (N1). The
ratio printed is then the residual **capacity** (guest/wall with the governor's
compute+flip+resampler cost included but no real-time idle). Print:
`+pacing` (capacity), and the derived governor overhead
`= (busy+output) − (+pacing capacity)`. Pre-declared reading (D5): capacity
≥ 1.15× (⇔ overhead ≤ 0.03×) ships; else not shipped + optimize governor first.
Also print a **paced field-rate check** (governor throttle ON): the R0375
line-interval must still read ~2 s at the Amiga rate (D4c) — proves pacing
actually holds real time.

## 5. Verification (Gate 3/4)

Cross build green (both configs); `verify` green (host parts unaffected — the
governor is target-only, compiled into the rpi4 image, syntax-checked by
`check_rpi4_driver_syntax.sh` if it enumerates main.c); `sizeof(am_machine_t)`
UNCHANGED (governor state is HAL-side); no heap (the 2× buffer is a mailbox
allocation; controller state is file-static); `git diff` names only
`src/hal/rpi4/` + the release folder. Record the new kernel size/sha. The
bring-up VERIFY items (D4) are Francesco's target session: (a) the flip pages
scan-out (2× virtual height granted); (b) vblank timing available or
field-boundary flip; (c) paced field rate holds real Amiga time; (d) elastic
audio holds underruns=0 over minutes. Target acceptance: the `+pacing` capacity
≥ 1.15× and governor overhead ≤ 0.03×.

## 6. Out of bounds

The model; the Display Representation and sink boundary; the colour LUT (R0442)
and collision LUT (R0443) — pacing consumes their output; the audio tap/mix and
underrun-hold (ADR-0046 — the controller sits on top); interlace field-to-rows
(re-deferred to Historical Boot, ADR-0052 D6).
