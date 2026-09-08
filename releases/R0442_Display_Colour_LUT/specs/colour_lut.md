# R0442 — Implementation specification: the colour LUT

**Authority (§11.1):** ADR-0050 (RATIFIED 2026-09-08) > this spec > the tests
> the code. Nothing here touches `src/machine/`, `include/aminds/`, the
display-sink boundary, or the host mock `test_display_sink.c` — the model side
is untouched by construction.

## 1. `src/hal/rpi4/am_fb_rpi4.c` — the table and the draw path

### 1.1 The table (ADR-0050 D1)

A file-static table, above `am_fb_rpi4_init`:

```c
/* R0442 (ADR-0050 D1): precomputed 12-bit-OCS -> XRGB8888 table. 4096
 * entries (the whole 0x0RGB domain), 16 KB in BSS (no heap, ADR-0016 C10),
 * filled once at init from expand_12_to_xrgb8888 (the mapping stays the
 * single source of truth; the table is derived, not a magic blob). One
 * L1-cached indexed load per pixel then replaces the ~10-op inline
 * conversion; output is byte-identical (D2). */
static uint32_t g_xrgb_lut[4096];
```

`expand_12_to_xrgb8888` (`am_fb_rpi4.c:322`) **stays** — it is the table's
generator and the host oracle. Not moved, not changed (§6.5).

### 1.2 The init fill (ADR-0050 D1)

In `am_fb_rpi4_init`, once `fb->ready` is about to be set (after the geometry
is granted; the fill is independent of the grant but belongs to init), fill
the table:

```c
{
    uint32_t c;
    for (c = 0u; c < 4096u; c++) {
        g_xrgb_lut[c] = expand_12_to_xrgb8888((uint16_t)c);
    }
}
```

4096 iterations, once at boot. Placed so it runs on every successful init,
before any line is drawn.

### 1.3 The draw path (ADR-0050 D1, D2)

`fb_on_line`'s inner loop changes **one line** — the conversion call becomes
a masked table index:

```c
for (x = 0u; x < n; x++) {
    volatile uint32_t *px = (volatile uint32_t *)(row + (uintptr_t)x * 4u);
    *px = g_xrgb_lut[line->colour[x] & 0x0FFFu];   /* R0442: was expand_12_to_xrgb8888(line->colour[x]) */
}
```

The `& 0x0FFFu` bounds the index to 0..4095 (defensive — a stale source word
can never index past the table; and identity holds anyway, since
`expand_12_to_xrgb8888` reads only the low 12 bits). Everything else in
`fb_on_line` (the NULL/ready/vpos guards, `n = min(units, width)`, the `row`
base off the granted pitch) is unchanged. The store width stays 4 bytes
(32-bpp XRGB8888 — main's depth; R0441's 16-bpp is not merged).

## 2. `src/hal/rpi4/main.c` — the R-PO stage (ADR-0050 D4)

The R-PO stage prints the four-run matrix at identical workload (busy guest,
frozen R0375 method):

- `none` ×4 (busy, no output — the validity control),
- `+fbeff` (the INLINE draw — a build/stage that calls `expand_12_to_xrgb8888`
  per pixel, today's path, the oracle baseline),
- `+lut` (the TABLE draw — `g_xrgb_lut[...]`, display only),
- `+lut+audio` (table draw + audio tap — the RTF-3 figure).

The `+fbeff` (inline) vs `+lut` (table) pair is the in-image delta that tests
the hypothesis. The stage prints, per D4, the **validity gate** (`none` flat
within ±1 AND `throttled=0x0` throughout, via `am_fb_rpi4_query_health`), the
**ship rule** (D3: ships iff coherent and `+lut` ≥ `+fbeff`), and **D5's RTF-3
rule** (≥1.25× closes; 1.24-1.25× Francesco's margin; below opens dirty-line
skipping / Q-DN-COST). No absolute floor pinned to a prior image.

How the inline vs table paths coexist in the one image for the comparison: a
compile-time or run-time selector in the R-PO stage draws a representative
field through each path and times it (the shippable `fb_on_line` uses the
table; the `+fbeff` measurement calls the retained `expand_12_to_xrgb8888`
directly over the same field). The eight-band stage uses the shipped
(table) path — the bands must be pixel-identical to main (a coherency check).

## 3. Host test (ADR-0050 D2) — wired into `verify`

`releases/R0442_Display_Colour_LUT/tests/host/test_colour_lut.c`:

- `#include "am_fb_rpi4.c"` (reaching the `static` `expand_12_to_xrgb8888`
  directly — the `#include`-the-driver technique of R0441's git-history
  `test_rgb565.c`, committed unwired/unmerged; the technique is the
  precedent, not a running test);
- builds a local `uint32_t ref[4096]` by the same loop and asserts
  `ref[c] == expand_12_to_xrgb8888((uint16_t)c)` over **all 4096 c**
  (exhaustive equivalence — the byte-identity guarantee);
- asserts the four sample colours explicitly (`0x000→0x00000000`,
  `0xF00→0x000000FF` (R in the low byte, R0436's verified order),
  `0x0F0→0x0000FF00`, `0x00F→0x00FF0000`, `0xFFF→0x00FFFFFF`);
- asserts `(line->colour[x] & 0x0FFFu)` indexing is identity for the low-12
  domain (mask redundant-but-safe).

**Wiring (the Gate 2 B1 correction):** an `add_executable(test_colour_lut …)`
+ `add_test(NAME test_colour_lut …)` in `CMakeLists.txt`, following the
mechanical pattern `test_display_sink` uses, and added to the `verify` custom
target's dependency list. **Gate 3 must demonstrate the hosted compile+link+
run is clean under the project's `-Wall -Wextra -Werror`** — no
`-Wunused-function` on the driver's statics (every static is reachable from an
`extern`), the inline A64 asm assembling on the verify host — before this is
declared discharged. If the hosted TU cannot compile cleanly under `-Werror`
for a reason not foreseen, that is a Gate 3 finding to record, not to paper
over.

## 4. Verification (Gate 3/4)

`cmake --build build --target verify` green; `test_colour_lut` runs and passes
(4096/4096); `git diff --stat` touches only `src/hal/rpi4/`, `CMakeLists.txt`,
the release folder (and the ADR annotations already on main); both cross
builds green; `sizeof(am_machine_t)` unchanged; the shipped kernel is NOT
byte-identical (the sink changed — the table is +16 KB BSS plus a few
instructions) — record its new size/sha256; `check_no_dynamic_allocation.sh`
passes (the table is static BSS).

## 5. Out of bounds

The model; the sink boundary and its host mock; the mapping arithmetic
(unchanged — the table derives from it); dirty-line skipping (D6); the 16-bpp
path (R0441, unmerged); double-buffering / swap / governor; the audio path
(only tapped in the `+…+audio` run, unchanged).
