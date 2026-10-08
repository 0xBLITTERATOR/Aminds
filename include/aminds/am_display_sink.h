/*
 * am_display_sink.h - R0436 (ADR-0044 Decision 1): the HAL display sink,
 * the Platform Output Layer's video boundary.
 *
 * THE §21.3 THIRD ARROW. Manifest §21.3 fixes the display pipeline as
 *   Virtual Amiga Video State -> Display Representation
 *                             -> Platform Output Layer -> Physical Display.
 * Denise has produced the Display Representation since R0427 (a per-line
 * colour+code+sprite buffer read through am_chipset_display_line); this
 * header is the third arrow - the boundary the machine hands a completed
 * line to and the platform implements. ADR-0008's deferred abstract HAL
 * interface, discharged for video (audio and input reuse the pattern in
 * later Platform Output releases).
 *
 * THIS IS A PURE TYPE HEADER. It declares two function-pointer types and
 * a three-field struct and includes nothing but am_chipset.h (for
 * am_display_line_t, the line the sink is handed). It carries no platform
 * dependency, so am_bus.h may depend on it without the machine layer
 * gaining any knowledge of a HAL implementation (§14.3): the bus reads a
 * struct of function pointers it never resolves, and the platform - and
 * only the platform - fills them in (ADR-0044 D2).
 *
 * THE SHAPE PRECEDENT is the input bridge (am_input_bridge_t,
 * ADR-0034): a callback pair plus an opaque context. The CALL-SITE
 * precedent is a different one - the R0396 bus trace hook - because a
 * completed line is observable only inside the bus's per-colour-clock
 * loop, not from the machine's instruction step (ADR-0044 D2, corrected
 * at that ADR's Gate 2 attempt 1 B1).
 *
 * PER LINE, NOT PER FRAME (ADR-0044 D1, alternative A rejected). The
 * Display Representation is a per-line buffer valid only until the next
 * line boundary (ADR-0037 convention C-DN8: "64 microseconds of machine
 * time; a consumer that holds them across a boundary reads a buffer
 * being rewritten"). A per-frame sink would force the machine to hold or
 * copy a whole field - state the model does not keep - and would
 * foreclose per-scanline latency (Exec §4.1) and beam-racing
 * (ANNEX_Reactivity §A.2 Branch A). So the sink consumes or copies each
 * line inside the C-DN8 window; on_frame merely marks the field boundary
 * for the implementation's own buffer policy.
 */
#ifndef AMINDS_AM_DISPLAY_SINK_H
#define AMINDS_AM_DISPLAY_SINK_H

#include "aminds/am_chipset.h"   /* am_display_line_t - the borrowed line */

#ifdef __cplusplus
extern "C" {
#endif

/*
 * One completed scan line. `line` and every pointer inside it are
 * BORROWED: valid only for the duration of this call (ADR-0066 D3,
 * ADR-0037 D5 and C3 as amended; the slot is released when the call
 * returns). A sink that keeps them must COPY inside this call. (The
 * Frozen Reference's accessor keeps ADR-0037 C-DN8's one-line-time
 * contract.)
 *
 * R0528 (ADR-0072 D3, D4): WHEN IT IS CALLED. A machine given a presentation
 * log (am_machine_present_start, include/aminds/am_present.h) does not call
 * this inside the bus's clock. The bus appends the row to the log - the
 * colour words copied - and the DRAIN calls on_line from the log, in log
 * order, at the end of every successful am_machine_step, at the end of
 * am_machine_reset and at the attach and detach of either sink; once inside
 * the clock when the log is full (E-PRES-FULL, ADR-0072 D5). The row is the
 * log's slot, borrowed for the call only: `code` and `sprites` are NULL (no
 * sink reads them), `colour` stays valid until this call returns and is
 * reused after AM_PRES_ROWS further rows. From inside this callback
 * am_machine_step, am_machine_reset, am_machine_present_start and both
 * sinks' attach and detach return AM_ERROR_INVALID_ARGUMENT and change
 * nothing. `flags` bit 0 = a RESET instruction executed in this line. A
 * machine without a log calls it in the clock as before.
 *
 * R0532 (ADR-0072 A1.D2): with a copy range declared (am_machine_present_window),
 * `colour[]` is valid only for the declared periods of a row whose `vpos` lies in
 * the declared lines; every other word of `colour[]`, and all of it for a row
 * outside the declared lines, is unspecified (the slot's earlier content). A
 * machine with no range declared delivers the whole row.
 */
typedef void (*am_display_line_fn)(void *ctx, const am_display_line_t *line);

/*
 * The field boundary (post-tick vpos wrapped to 0). It carries only
 * `ctx` in this release: the buffer is single (ADR-0044 D3), so the
 * frame boundary needs no payload here. Whether the pacing release needs
 * field parity (even/odd interlace) and field length at the boundary is
 * NAMED as accepted ADR-0008-style rework (ADR-0044 D1, attempt-1 C5) -
 * if it does, on_frame gains those arguments then, not as a surprise
 * mid-implementation. (R0488, ADR-0058 A2.D2: the rework was DECLINED -
 * the field's parity reaches the sink through the HAL's own per-field
 * hand-off, am_fb_rpi4_set_field, read from the timing's flop after the
 * wrap; on_frame keeps its one argument.) NULL is allowed: a sink that does not care about
 * the field boundary leaves it NULL and the bus skips the call.
 *
 * R0528 (ADR-0072): for a machine with a presentation log on_frame is called
 * by the drain, immediately after the on_line of the row that closes the field,
 * outside every step (the refusals of on_line's note apply here too; ADR-0067
 * D3 (iv)'s reset from on_frame is withdrawn for such a machine, ADR-0072 D4).
 * The field's parity is published in the log (field_lace, field_lof) before
 * the call, for the HAL's per-field work. NOTE: a logged machine marks the
 * field only if this pointer is non-NULL when the row is appended - the HAL
 * relies on it (ADR-0072 D8) and must not leave it NULL.
 */
typedef void (*am_display_frame_fn)(void *ctx);

typedef struct am_display_sink {
    am_display_line_fn  on_line;    /* one completed line, borrowed pointers */
    am_display_frame_fn on_frame;   /* the field boundary; NULL allowed      */
    void               *ctx;
} am_display_sink_t;

#ifdef __cplusplus
}
#endif

#endif /* AMINDS_AM_DISPLAY_SINK_H */
