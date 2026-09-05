# ADR-0044 — The HAL display sink: the Platform Output boundary for video

- **Status:** **Proposed** (Gate 1 draft, 2026-09-05). Blind Gate 2
  review pending, then **Francesco's ratification — the one hard stop
  (§6.3: a HAL boundary is never modified unilaterally).** **Model, read
  from the settings files:** project `.claude/settings.json` —
  `permissions` only; user file — `"model": "opus"` (Gates 0/1 on Opus,
  a rule-13 deviation recorded under rule 14; Gate 0 escalates Gates 2
  and 3 to Opus — a new HAL boundary). Release document:
  `releases/R0436_Display_Framebuffer/R0436_Display_Framebuffer.md`.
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
  §A.2 (the deferred pacing decision); the BCM2711 VideoCore mailbox
  (proven in-repo, `guest.c`'s clock query). Emu68/WinUAE not consulted.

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

The shape is the input HAL bridge's (`am_input_bridge`'s
callback-plus-context, ADR-0034): a function-pointer sink the machine
calls, its implementation the platform's. Per-LINE, not per-frame,
because (a) the Display Representation is a per-line buffer valid only
until the next line boundary (ADR-0037 C-DN8 — "64 microseconds of
machine time; a consumer that holds them across a boundary reads a
buffer being rewritten"), so the sink must consume or copy within that
window, and (b) per-scanline delivery is what the latency budget's §4.1
("quantize input per scanline, not per frame") and any future
beam-racing (ANNEX_Reactivity §A.2 Branch A) will need. `on_frame`
marks the field boundary for the implementation's own buffer swap.

### D2 — The machine calls the sink; the boundary stays one-directional (§14.3, §21.3)

The sink is invoked at the one instant the Display Representation
completes a line — the same `hpos == 0` publication `den_tick` already
performs (the line just finished is `den_done_*`). The machine layer
owns the call site; the HAL owns the implementation; the machine never
knows what the sink does (§14.3 no leakage). "The display system must
not bypass the recreated video hardware model" (§21.3) is structural:
the sink reads only `am_chipset_display_line`, which reads only Denise's
own buffers. The sink is OPTIONAL — NULL by default (`am_machine_init`),
so every existing host suite and the R0375 guest run unchanged with no
sink attached, exactly as the bus trace hook (R0396) and the input
bridge are off by default. **The wiring site is `am_machine`'s, the one
place that already sees every subsystem (ADR-0015 E3), by the same rule
that put the bus/chipset wiring there.**

### D3 — The Pi 4 implementation: a VideoCore mailbox framebuffer, free-running (F-PO3)

`src/hal/rpi4/` gains a framebuffer module: it allocates and configures
a linear framebuffer through the VideoCore mailbox (channel 8, the tag
sequence a bring-up VERIFY item, D4), and its `on_line`/`on_frame`
callbacks map the Display Representation into it (D5). It is
**free-running and ungoverned**: one model field drawn as the model
produces it, no Real-Time Governor, no frame repeat/drop, no drift
compensation. That is the deferral Exec §4.4 requires until the display
path is measured; this release's whole pacing content is "none, and
here is why" (F-PO3). Tearing and the real refresh rate are expected and
are the measurements the pacing release consumes, not defects here.

### D4 — The bring-up VERIFY items are Francesco's Bare-Metal Target Validation (§34.5)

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
  `c | c<<4`, the exact expansion stated so it is not magic).
- **Geometry:** `units` periods per line (904/908/912) map to
  framebuffer columns; the field's lines to rows; progressive for now
  (the interlace field alternation reaches rows in the pacing release,
  not here — one field per draw).
- **The host mock:** a test `am_display_sink` that records every
  `on_line` into a frame buffer in host memory; the Gate 4 suite runs
  the R0427–R0431 listings with the mock attached and reconstructs a
  frame, byte-checking that what reaches the sink is exactly what
  `am_chipset_display_line` published (the sink adds and drops nothing).
  This is the observability proof that needs no board.

### D6 — Gate 3 bounds and Gate 4 obligations

**Files:** `include/aminds/am_display_sink.h` (new), the machine wiring
(`src/machine/am_machine.c` — the optional sink field and its call at
the line-publication instant; `am_machine_init` NULLs it), `src/hal/rpi4/`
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
  release draws one field progressively).
