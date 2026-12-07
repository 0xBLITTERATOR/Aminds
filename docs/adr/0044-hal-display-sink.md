# ADR-0044 — The HAL display sink: the Platform Output boundary for video

- **Status:** **RATIFIED by Francesco, 2026-09-05** ("ratifico"); **D2 and condition C2 amended by ADR-0066 (R0518, ratified 2026-10-03)** for the scanline machine — inline note at D2;
  **FROZEN (Gate 5) 2026-09-05** with R0436. Two blind Opus Gate 2
  reviews (attempt 1 FAIL→remediated, attempt 2 PASS WITH CONDITIONS) and
  the Gate 3 design notes and deviations are recorded in
  `releases/R0436_Display_Framebuffer/docs/adr_history.md`. Release
  document: `releases/R0436_Display_Framebuffer/R0436_Display_Framebuffer.md`.
- **Date:** 2026-09-05.
- **Release:** R0436 (Platform Output, release 1). Gate 0 record:
  `releases/R0436_Display_Framebuffer/docs/research_gate0.md` — F-PO1–F-PO5.
- **Discharges:** **ADR-0008's deferred abstract HAL interface** — the
  interface it registered "when a core component needs an actual reason
  to call a future HAL interface", display output being that consumer
  (F-PO2). This ADR is that interface, for the video half; audio and
  input get their own sinks in later Platform Output releases behind the
  same pattern.
- **Ground truth:** Manifest §21.3 (the display pipeline flow), §14.4
  (HAL boundaries), §6.3 (architectural authority), §34.5/§34.7
  (validation, observability); Exec v1.4 §4.4 and `ANNEX_Reactivity_Mechanisms.md`
  §A.2 (the deferred pacing decision); the BCM2711 VideoCore mailbox property interface — documented (the
  firmware property-interface reference and the peripherals datasheet),
  used by the RTF research instruments on the `research/rt-fidelity`
  branch, but NOT present in the shipped tree (`guest.c` on main reads the
  clock through the ARM generic timer `cntpct_el0`, not the mailbox): the
  framebuffer mailbox sequence is wholly a bring-up VERIFY (D4).
  Emu68/WinUAE not consulted.

## Context

Denise has produced a Display Representation since R0427 — a per-line
colour+code+sprite buffer read through `am_chipset_display_line`
(`am_display_line_t`) — with no consumer: the machine's video is
modelled and invisible. Manifest §34.7 makes observability mandatory for
validation, and §21.3 fixes the pipeline `Virtual Amiga Video State →
Display Representation → Platform Output Layer → Physical Display`. This
release builds the last two arrows for the reference platform: a HAL
display sink (the Platform Output Layer) and its Pi 4 VideoCore
framebuffer implementation (the Physical Display). It decides the
BOUNDARY and the mapping, and deliberately does NOT decide pacing — the
two-physical-clocks governor (Exec §4.4) is undecidable without
measuring what the Pi 4 display path accepts, and this release is the
instrument that produces that measurement (F-PO3), not the release that
spends it.

## Decisions

### D1 — The sink is a callback boundary, per completed line, modelled on the input bridge

A new header `include/aminds/am_display_sink.h` declares:

```c
typedef void (*am_display_line_fn)(void *ctx, const am_display_line_t *line);
typedef void (*am_display_frame_fn)(void *ctx);   /* the frame wrap (vpos → 0) */

typedef struct am_display_sink {
    am_display_line_fn on_line;    /* one completed line, borrowed pointers */
    am_display_frame_fn on_frame;  /* the field boundary; NULL allowed      */
    void               *ctx;
} am_display_sink_t;
```

`on_frame` carries only `ctx` in this release (the buffer is single, D3,
so the frame boundary needs no payload here). Whether the pacing release
needs field parity (even/odd interlace) and field length at the boundary
is left open and NAMED as accepted rework: if it does,
`on_frame` gains those arguments then, an ADR-0008-style signature
extension, not a surprise mid-implementation. The interlace field
alternation reaches framebuffer rows at the pacing release; this release
draws one field progressively. *(Re-deferred in place 2026-09-08 by ADR-0052
D6 (R0444, the pacing release): the governor is about TIME, not interlace
geometry, so it takes no interlace rows and no `on_frame` signature extension
— the interlace-to-rows mapping moves to the Historical Boot milestone, with
real interlaced software as its trigger. The sink boundary stays unchanged at
R0444.)* *(Closed 2026-09-23 by ADR-0058 Amendment A2, R0488, ratified: the
trigger fired — Capricorn One's interlaced pictures — and the mapping landed
in the HAL: the field's parity reaches the sink once per field through
`am_fb_rpi4_set_field`, read from the timing's flop after the wrap, and
under LACE a line goes to ONE row, `2·(vpos − 44) + parity`. The `on_frame`
signature extension named here as accepted rework was declined; `on_frame`
keeps its one argument.)*

The struct shape is the input bridge's (`am_input_bridge`'s
callback-plus-context, ADR-0034 — a shape precedent only); the CALL-SITE
precedent is the R0396 bus trace hook (D2), because a completed line is
observable only inside the bus's per-colour-clock loop, not from the
machine's instruction step. The sink is a
function-pointer boundary the platform implements and the bus invokes. Per-LINE, not per-frame,
because (a) the Display Representation is a per-line buffer valid only
until the next line boundary (ADR-0037 C-DN8 — "64 microseconds of
machine time; a consumer that holds them across a boundary reads a
buffer being rewritten"), so the sink must consume or copy within that
window, and (b) per-scanline delivery is what the latency budget's §4.1
("quantize input per scanline, not per frame") and any future
beam-racing (ANNEX_Reactivity §A.2 Branch A) will need. `on_frame`
marks the field boundary for the implementation's own buffer swap.

### D2 — The bus invokes the sink per completed line; the boundary stays one-directional (§14.2, §14.3, §21.3)

> **[Amendment by ADR-0066 (R0518), RATIFIED by Francesco 2026-10-03.]** For the scanline machine the bus keeps the call site, now `am_bus_deliver_rows` reading Denise's row ring, delivering at its `hpos` 0 hook and at every barrier; Denise's process never calls the sink; `am_display_line_t` gains `frame` and `serial`; condition C2's check (5) is retargeted to the ring's read function (in `am_bus.c` only) and `am_bus_deliver_rows` (from `am_bus.c` and `am_machine.c` only). The Frozen Reference keeps `am_chipset_display_line` (ADR-0066 D3, Amends).

> **[Amendment by ADR-0068 (R0520), RATIFIED by Francesco 2026-10-03.]** "At every barrier": at every boundary, the step's on the host schedule (ADR-0068 D1).

A completed line is published inside `den_tick` at `hpos == 0`, reached
only inside the bus's per-colour-clock loop (`enter_one_cck` →
`am_chipset_tick`); the machine's `am_machine_step` is instruction-grained
and never sees an individual `hpos == 0`. The sink is therefore a
**NULL-guarded hook on `am_bus_t`**, the exact shape of the R0396 bus
trace hook: `enter_one_cck`, after a successful (`AM_OK`) `am_chipset_tick`,
tests `timing->hpos == 0` (a line just completed) and, if a sink is
attached and the accessor yields a valid line, calls `on_line` with
`am_chipset_display_line`'s result — and, when `timing->vpos == 0`,
`on_frame` (the line before the frame). The bus owns the call site (it
owns the per-CCK loop); the platform owns the implementation; neither the
chipset nor any engine calls the sink (chipset placement is rejected —
§14.2 layer responsibility, §14.3 no leakage — a participant reaching a
HAL sink is exactly the coupling those sections forbid). The sink reads
only `am_chipset_display_line`, which reads only Denise's own buffers, so
"the display system must not bypass the recreated video hardware model"
(§21.3) holds by construction. It is OPTIONAL — NULL by default
(`am_bus_init`), so every existing host suite and the R0375 guest run
bit-identically with no sink, exactly as the R0396 trace hook does. This
is one optional call site in `am_bus.c` — a machine-layer change to the
bus, not to any engine (chipset/cpu/timing) and not a semantic change.
The platform attaches through a machine-layer helper
(`am_machine_attach_display_sink`) at `am_machine_init` (ADR-0015 E3, the
single wiring site), the same place the bus and chipset are wired; the
helper keeps the HAL sink type out of the machine's own header (§14.3).

> **[Amended by ADR-0072 (R0528), RATIFIED by Francesco 2026-10-06.]** **The bus still owns the call site**: for a logged machine it is `am_bus_present` in `am_bus.c`, called by the machine layer outside `enter_one_cck` (and once from the producer on a full log, E-PRES-FULL); the implementation stays the platform's. A machine without a log is unchanged (D3, D5).

### D3 — The Pi 4 implementation: a VideoCore mailbox framebuffer, free-running (F-PO3)

> **Superseded in its "free-running" clause 2026-09-09 by ADR-0052 (R0444,
> SHIPPED, target-validated):** the model is now paced to real Amiga time
> by the Real-Time Governor (own-the-scan-out on the generic timer), and the
> framebuffer is double-buffered with a zero-copy page flip. Everything
> else in this decision (the mailbox framebuffer, the mapping) stands.

`src/hal/rpi4/` gains a framebuffer module: it allocates and configures
a linear framebuffer through the VideoCore mailbox (channel 8, the tag
sequence a bring-up VERIFY item, D4), and its `on_line`/`on_frame`
callbacks map the Display Representation into it (D5). It is
**free-running and ungoverned**: one model field drawn as the model
produces it, no Real-Time Governor, no frame repeat/drop, no drift
compensation. That is the GOVERNOR deferral Exec §4.4 requires until the
display path is measured. **The BUFFER policy is not deferred, because a
draw must have one, and it is stated as a decision:
single-buffered — the sink draws each line directly into the one
VideoCore framebuffer as it arrives, tearing on scan-out, with no swap
(`on_frame` is a no-op for the buffer in this release; double-buffering
is the pacing release's, with the swap policy its measurement decides).**
*Amended in place 2026-09-07 by ADR-0048 (R0440, ratified): the DRAW
PATH clause — "draws each line directly … as it arrives" — becomes "the
sink converts each line into a cache-resident staging buffer and a
BCM2711 DMA channel copies it into the framebuffer, lagging the model by
up to one line"; the BUFFER policy in this same sentence — single-
buffered, tearing on scan-out, no swap, `on_frame` a no-op — and the
deferrals to the pacing release are UNCHANGED. Measured reason: the
direct draw's DRAM traffic cost the busy machine ~6% (research/
Platform_Output_Cost); the copy leaves Core 0 (ADR-0047 D3, C-DN8's
disposition). D5's mapping is unchanged; D4's VERIFY list gains
ADR-0048 D4's items.*
"No pacing" is true of the governor, not of the buffer, which is
single. Tearing and the real refresh rate are expected and are the
measurements the pacing release consumes, not defects here.

### D4 — The bring-up VERIFY items are Francesco's Bare-Metal Target Validation (§34.5)

*Amended in place 2026-09-07 by ADR-0049 (R0441, ratified): the chosen depth is now 16-bit RGB565, not 32-bit XRGB8888; the VERIFY list gains the granted-depth read-back, the 16-bpp pitch (1,824 bytes) and its alignment, and the RGB565-vs-BGR565 byte/bit order — the analogue of R0436's 32-bit R-in-low-byte, settled by the eight-band capture. If the firmware refuses 16, the sink falls back to 32-bit XRGB8888. See ADR-0049 D2.*

*Extended in place 2026-09-12 by ADR-0058 D7 (R0461, ratified): the
requested geometry changes from 912 × 313 to 640 × 512, so the granted
geometry read-back is re-owed at the new request, and three items join
the list — that the presented rectangle IS the window and not an
off-by-one neighbourhood of it; that the picture has no border; and
that the bands stage now shows SEVEN stripes, not eight (see the
expectation written out in `main.c`). ADR-0049's in-place amendment of
this decision is the precedent.*

The mailbox tag sequence (allocate buffer, set physical/virtual size,
set depth, set pixel order, get pitch), the returned framebuffer base
and pitch, and whether the Pi 4 firmware in this configuration yields a
linear framebuffer at the chosen depth, are confirmed on the board by
Francesco — the datasheet and the firmware property-interface
documentation are the authority (F-PO0 VERIFY), the board the arbiter.
The host mock (D5) proves the model-side path with no hardware.

### D5 — The mapping, and the host mock as the Gate 4 instrument

- **Colour:** the Display Representation's 12-bit RGB (4:4:4) expands to
  the framebuffer's depth (D4's chosen depth — 32-bit XRGB8888 the
  likely bring-up choice; each 4-bit component replicated to 8 bits,
  `c | c<<4`, the exact expansion stated so it is not magic). *Amended
  in place 2026-09-07 by ADR-0049 (R0441): the RGB565 alternative expands
  the same bit-replication to 5 and 6 bits — `r5=(r4<<1)|(r4>>3)`,
  `g6=(g4<<2)|(g4>>2)`, `b5=(b4<<1)|(b4>>3)`, packed `(r5<<11)|(g6<<5)|b5`
  — injective, so lossless for OCS 4:4:4. **Correction 2026-09-08: R0441
  was MEASURED and did NOT ship (byte-proportionality refuted on the
  board); the shipped depth is and remains 32-bit XRGB8888 (`c|c<<4`).**
  The RGB565 code lives on the unmerged R0441 branch. Geometry and the
  host mock below are unchanged.* **Amended in place 2026-09-08 by ADR-0050
  (R0442, ratified): the mapping arithmetic above is unchanged, but the
  32-bit XRGB8888 draw path applies it via a precomputed 4096-entry table
  (`g_xrgb_lut`, built once at init from `expand_12_to_xrgb8888`) — one
  L1-cached indexed load per pixel replacing the inline conversion; output
  byte-identical. Mechanism only; no fidelity or geometry change.**
- **Geometry:** *[R0550 (ADR-0058 A3), RATIFIED 2026-11-02 ("R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»"): the sink's rectangle is periods 242..913 × lines 44..299; the column is `period − 242`; 672 × 512; the six columns 908..913 have no machine data and are black.]* *[R0579 (ADR-0058 A5), RATIFIED 2026-12-04 ("a: ratifico (Recommended)"): the sink's rectangle is periods 186..969 x lines 44..299; the arrival of row w now also writes into the rows of line w-1 (the tail): a sink write keyed on one line lands in another's rows.]* *[R0581 (ADR-0058 A6), RATIFIED 2026-12-06 ("a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"): the sink's rectangle is periods 186..969 x lines 29..312 on the tall frame; the first line comes from the frame (fb->tall); the arrival of vpos 311 also writes black into line 312's rows.]* `units` periods per line (904/908/912) map to
  framebuffer columns; the field's lines to rows; progressive for now
  (the interlace field alternation reaches rows in the pacing release,
  not here — one field per draw). *(Re-deferred in place 2026-09-08 by
  ADR-0052 D6: the pacing release (R0444) takes no interlace rows — the
  mapping moves to Historical Boot; see the D1 annotation above.)*
  *(2026-09-23, ADR-0058 A2, R0488: "progressive for now" is now
  "progressive under LACE = 0, woven under LACE = 1" — see the D1
  annotation.)*
  **Amended in place 2026-09-12 by ADR-0058 D1/D3 (R0461, ratified):
  the sink no longer presents the whole line and the whole field. It
  presents the standard PAL display WINDOW and nothing else — periods
  258..897 and lines 44..299 — because a PAL set showed what the window
  opens, not what Denise generates. Period `u` maps to column
  `u − 258` (1:1, nothing resampled) and each window line to TWO rows,
  `2·(vpos − 44)` and `+1`, which makes a lores pixel two columns by two
  rows: square, the aspect Commodore published for PAL lores (44/44) —
  *with LACE clear; under LACE (ADR-0058 A2, R0488, 2026-09-23) to the ONE
  row `2·(vpos − 44) + parity`, two columns by one row*.
  Lines outside the window are dropped; a short line's unfillable
  columns are set to black (ADR-0052 C-PC1). The four numbers are
  authored once, on the machine side
  (`AM_CHIPSET_PAL_STD_WINDOW_*`, ADR-0058 D6.8), and this mapping is
  checked on the host against the model's own gate
  (`test_display_window`, 13 checks).**
- **The host mock:** a test `am_display_sink` that records every
  `on_line` into a frame buffer in host memory; the Gate 4 suite runs
  the R0427–R0431 listings with the mock attached and reconstructs a
  frame, byte-checking that what reaches the sink is exactly what
  `am_chipset_display_line` published (the sink adds and drops nothing).
  This is the observability proof that needs no board.

### D6 — Gate 3 bounds and Gate 4 obligations

**Files:** `include/aminds/am_display_sink.h` (new), `src/machine/am_bus.c`
and `include/aminds/am_bus.h` (the optional sink field on `am_bus_t`, its
attach/detach, and the NULL-guarded per-CCK call at `hpos == 0` in
`enter_one_cck` — R0396's trace-hook shape; `am_bus_init` NULLs it),
`src/machine/am_machine.c` (the wiring at `am_machine_init`, E3),
`tests/check_bus_discipline.sh` (a new check that the display sink is
reached only from its licensed layer: `check_bus_discipline.sh` (3)
matches only `am_bus_*`/`am_memory_*` shapes, so it would not catch a
sink call leaking into a participant TU, and a function-pointer sink call
is not greppable by name. The greppable, load-bearing predicate is its
one data source: **`am_chipset_display_line(` appears in `src/machine/*.c`
only in `am_bus.c`** — that accessor had zero `src/` callers before this
release, so the check asserts the single licensed caller and fails the
moment a participant TU reaches for the line), `src/hal/rpi4/`
(the framebuffer module, its CMake rows, the wiring in `main.c`),
`tests/machine/test_display_sink.c` (new, the mock), `CMakeLists.txt`,
the release folder, ADR-0008 (annotated: the deferred interface
discharged for video). **No `src/machine/` engine change** beyond the
one optional call site; the Display Representation and every engine are
untouched. **No frozen suite changes** (the sink is off by default:
`verify` unchanged — a claim the sweep verifies).

**Obligations:** (1) host `verify` unchanged with no sink attached; (2)
the mock receives every line of a frame, borrowed pointers valid,
reconstructed frame byte-identical to the published Display
Representation; (3) the sink NULL by default, asserted; (4) the Pi 4
framebuffer bring-up and Denise's picture on screen — Francesco's
bare-metal step (§34.5), handed off; (5) the Platform-Output per-frame
cost this adds is the first component the RTF-3-closure condition needs
measured (`attribution.md` §12) — recorded for the pacing release.

## Alternatives considered and rejected

- **(A) A per-frame sink (one callback per field with the whole frame).**
  Rejected: the Display Representation is per-line and valid only to the
  next line boundary (C-DN8); a per-frame sink would force the machine
  to hold or copy a whole field, machine state the model does not keep,
  and it forecloses per-scanline latency (§4.1) and beam-racing (§A.2 A).
- **(B) Draw directly from Denise's buffers in the HAL, no interface.**
  Rejected: §14.4 requires the HAL behind "the same interface" across
  boards, and §6.3 forbids an ad-hoc boundary; a Pi-5 or other board
  must reuse the sink, not re-reach into the chipset.
- **(C) Decide pacing now (own-scan-out vs lock-to-display, the
  governor).** Rejected: Exec §4.4 and §A.2 say it is decided by
  measuring what the Pi 4 display path accepts, and that measurement
  needs this release's framebuffer to exist. Deciding it now would be
  fabricated (§6.4). Deferred to the pacing release with this release as
  its instrument.
- **(D) Bypass observability, keep Denise unvalidated on hardware until
  Historical Boot.** Rejected: §34.7 makes observability mandatory and
  the Roadmap places Platform Output before Historical Boot for exactly
  this reason.

## Consequences

- The Display Representation gets its first consumer; Denise is
  observable on the reference hardware (§34.7).
- ADR-0008's deferred HAL interface is discharged for video; audio
  (§21.4) and input reuse the pattern.
- The machine model gains one optional call site and no engine change;
  the sink off by default keeps every existing run bit-identical.
- The pacing decision (Exec §4.4) is explicitly deferred with this
  release as its instrument; the two-physical-clocks governor, custom
  PAL timing and the Stage-5 SMP question are the pacing release's.
- The first Platform-Output per-frame cost is added, the first component
  the RTF-3-closure condition needs (`attribution.md` §12).

## Future implications

- The pacing release consumes this release's display-path measurements
  and decides own-scan-out vs lock-to-display (§A.2), the governor's
  reference clock (§4.4) and custom PAL timing.
- The audio sink (§21.4) and the input path (the latency annex) are the
  milestone's next boundaries behind this pattern.
- Interlace fields reach framebuffer rows at the pacing release (this
  release draws one field progressively). *(They reached them at R0488,
  ADR-0058 A2, 2026-09-23, not at the pacing release — see D1.)*
