# ADR-0044 — The HAL display sink: the Platform Output boundary for video

- **Status:** **RATIFIED by Francesco, 2026-09-05** ("ratifico"), after
  two blind Opus Gate 2 reviews (attempt 1 FAIL→remediated, attempt 2
  PASS WITH CONDITIONS, all conditions applied). Proceeding to Gate 3
  (implementation, Opus per the Gate 0 dependency analysis), Gate 4, Gate
  5. The clean decisions/alternatives/consequences text and the move of
  this attempt history to `releases/R0436_Display_Framebuffer/docs/adr_history.md`
  are produced at Gate 5 (the project's ratified-ADR-text discipline).
  History below retained until then. *(Gate 1 draft 2026-09-05; revised
  the same day after Gate 2 attempt 1* — blind Opus,
  `releases/R0436_Display_Framebuffer/docs/gate2_review_attempt1.md`,
  FAIL with bounded remediation: B1 the call site was placed in the
  machine layer "at den_tick's hpos==0", which is unreachable from the
  instruction-grained `am_machine_step` — the line completes inside the
  bus's per-CCK loop, so the sink is a NULL-guarded per-CCK hook on
  `am_bus_t`, the R0396 trace-hook shape, and "no src/machine engine
  change" is corrected to "one optional hook in `am_bus.c`"; B2 the
  "mailbox proven in-repo (guest.c)" claim was false — `guest.c` on main
  reads the clock through the ARM generic timer, and the mailbox client
  lives only in the research-branch RTF instruments, so the mailbox is a
  bring-up VERIFY, not proven in the shipped tree; C1–C5 applied). **Gate 2 attempt 2** (blind Opus,
  `releases/R0436_Display_Framebuffer/docs/gate2_review_attempt2.md`):
  **PASS WITH CONDITIONS** — both blockers re-verified closed against the
  code (B1: the per-CCK bus hook reaches the completed line exactly once
  and the layering is clean; B2: no mailbox client in the shipped tree),
  two documentation/guard conditions applied (attempt-2 C1: the release
  doc's exclusions swept to the corrected bus-edge placement; attempt-2
  C2: the discipline guard made greppable via the single licensed
  `am_chipset_display_line` caller), and three non-blocking Gate 3 notes
  recorded. **Handed to Francesco for ratification — the one hard stop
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
  §A.2 (the deferred pacing decision); the BCM2711 VideoCore mailbox property interface — documented (the
  firmware property-interface reference and the peripherals datasheet)
  and used by the RTF research instruments on the `research/rt-fidelity`
  branch, but **NOT present in the shipped tree** (`guest.c` on main
  reads the clock through the ARM generic timer `cntpct_el0`, not the
  mailbox — *attempt 1: B2* corrected "proven in-repo"): the framebuffer
  mailbox sequence is wholly a bring-up VERIFY (D4). Emu68/WinUAE not
  consulted.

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
is left open and NAMED as accepted rework (*attempt 1: C5*): if it does,
`on_frame` gains those arguments then, an ADR-0008-style signature
extension, not a surprise mid-implementation. The interlace field
alternation reaches framebuffer rows at the pacing release; this release
draws one field progressively.

The struct shape is the input bridge's (`am_input_bridge`'s
callback-plus-context, ADR-0034 — a shape precedent only); the CALL-SITE
precedent is the R0396 bus trace hook (D2), because a completed line is
observable only inside the bus's per-colour-clock loop, not from the
machine's instruction step (*attempt 1: B1*). The sink is a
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

**Corrected at Gate 2 attempt 1 (B1).** A completed line is published
inside `den_tick` at `hpos == 0`, which is reached only inside the bus's
per-colour-clock loop (`enter_one_cck` → `am_chipset_tick`); the
machine's `am_machine_step` is instruction-grained and never sees an
individual `hpos == 0`, so the draft's "the machine calls the sink at
that instant" was unimplementable. The sink is therefore a
**NULL-guarded hook on `am_bus_t`**, the exact shape of the R0396 bus
trace hook: `enter_one_cck`, after `am_chipset_tick`, tests
`timing->hpos == 0` (a line just completed) and, if a sink is attached,
calls `on_line` with `am_chipset_display_line`'s result — and, when
`timing->vpos == 0`, `on_frame`. The bus owns the call site (it owns the
per-CCK loop); the platform owns the implementation; neither the chipset
nor any engine calls the sink (chipset placement is rejected — §14.2
layer responsibility, §14.3 no leakage — a participant reaching a HAL
sink is exactly the coupling those sections forbid). The sink reads only
`am_chipset_display_line`, which reads only Denise's own buffers, so
"the display system must not bypass the recreated video hardware model"
(§21.3) holds by construction. It is OPTIONAL — NULL by default
(`am_bus_init`), so every existing host suite and the R0375 guest run
bit-identically with no sink, exactly as the R0396 trace hook does. This
is one optional call site in `am_bus.c` — **a machine-layer change to the
bus, not to any engine (chipset/cpu/timing) and not a semantic change**;
the earlier "no src/machine engine change" is corrected accordingly. The
wiring is `am_machine_init`'s (ADR-0015 E3, the single wiring site), the
same place the bus and chipset are wired.

### D3 — The Pi 4 implementation: a VideoCore mailbox framebuffer, free-running (F-PO3)

`src/hal/rpi4/` gains a framebuffer module: it allocates and configures
a linear framebuffer through the VideoCore mailbox (channel 8, the tag
sequence a bring-up VERIFY item, D4), and its `on_line`/`on_frame`
callbacks map the Display Representation into it (D5). It is
**free-running and ungoverned**: one model field drawn as the model
produces it, no Real-Time Governor, no frame repeat/drop, no drift
compensation. That is the GOVERNOR deferral Exec §4.4 requires until the
display path is measured. **The BUFFER policy is not deferred, because a
draw must have one, and it is stated as a decision (*attempt 1: C3*):
single-buffered — the sink draws each line directly into the one
VideoCore framebuffer as it arrives, tearing on scan-out, with no swap
(`on_frame` is a no-op for the buffer in this release; double-buffering
is the pacing release's, with the swap policy its measurement decides).**
"No pacing" is true of the governor, not of the buffer, which is
single. Tearing and the real refresh rate are expected and are the
measurements the pacing release consumes, not defects here.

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

**Files:** `include/aminds/am_display_sink.h` (new), `src/machine/am_bus.c`
and `include/aminds/am_bus.h` (the optional sink field on `am_bus_t`, its
attach/detach, and the NULL-guarded per-CCK call at `hpos == 0` in
`enter_one_cck` — R0396's trace-hook shape; `am_bus_init` NULLs it),
`src/machine/am_machine.c` (the wiring at `am_machine_init`, E3),
`tests/check_bus_discipline.sh` (a new check that the display sink is
reached only from its licensed layer — the outward edge is new and
`check_bus_discipline.sh` (3) matches only `am_bus_*`/`am_memory_*`
shapes, so it would not catch a sink call leaking into a participant TU;
*attempt 1: C2*, tightened at *attempt 2: C1*). The greppable,
load-bearing predicate is: **`am_chipset_display_line(` appears in
`src/machine/*.c` only in `am_bus.c`** — the sink reads the completed
line through that one accessor, which today has zero `src/` callers, so
the check asserts the single licensed caller and fails the moment a
participant TU reaches for the line (a function-pointer sink call is not
greppable, but its one data source is), `src/hal/rpi4/`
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

## Gate 3 implementation notes (from Gate 2 attempt 2, non-blocking)

Recorded now so they are not rediscovered mid-implementation; none
change the boundary:

- **Fire the sink only on an `AM_OK` tick.** `enter_one_cck` returns a
  status; the `hpos == 0` sink call belongs after the tick has succeeded,
  so a faulting cycle does not publish a half-formed line.
- **`on_line` before `on_frame` at the field wrap.** When a tick both
  completes a line (`hpos == 0`) and wraps the field (`vpos == 0`),
  deliver the line first, then the frame boundary, so the last line of
  the field reaches the sink before the frame is signalled.
- **The zero-`units` startup line.** The first `hpos == 0` after reset,
  before any real line has been fetched, must not deliver a spurious
  line; guard on the display-line accessor's own validity, not on
  `hpos == 0` alone.

## Future implications

- The pacing release consumes this release's display-path measurements
  and decides own-scan-out vs lock-to-display (§A.2), the governor's
  reference clock (§4.4) and custom PAL timing.
- The audio sink (§21.4) and the input path (the latency annex) are the
  milestone's next boundaries behind this pattern.
- Interlace fields reach framebuffer rows at the pacing release (this
  release draws one field progressively).
