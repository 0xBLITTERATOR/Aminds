/*
 * am_audio_sink.h - R0438 (ADR-0046 Decision 1): the HAL audio sink,
 * the Platform Output Layer's audio boundary.
 *
 * THE §21.4 LAST TWO ARROWS. Manifest §21.4 fixes the audio pipeline as
 *   Paula audio generation -> audio output representation
 *                          -> audio buffering -> physical output.
 * Paula has produced the audio output representation since R0437 (the
 * four per-channel signed samples and their fixed stereo sides, read
 * through am_chipset_audio_output); this header is the third arrow - the
 * boundary the machine hands ONE MIXED STEREO SAMPLE to and the platform
 * implements. The device-side ring buffer and its physical output (the
 * fourth arrow) are the Pi 4 implementation's (src/hal/rpi4/), one board
 * behind this boundary. ADR-0008's deferred abstract HAL interface,
 * discharged for audio (video was R0436); the shape mirrors ADR-0044's
 * display sink exactly.
 *
 * THIS IS A PURE TYPE HEADER. It declares one function-pointer type and
 * a two-field struct and includes nothing but <stdint.h> (for int16_t,
 * the mixed sample's type). It carries NO platform dependency and, unlike
 * am_display_sink.h, no chipset dependency either: the machine mixes the
 * four channels down to a stereo sample BEFORE it reaches the sink
 * (ADR-0046 D1, alternatives A/B rejected), so the boundary speaks only
 * int16_t and the side map (am_chipset_audio_output's side[x], SRC-4,
 * ADR-0045 D4) stays machine knowledge and is not re-encoded here
 * (ADR-0046 C3, §16.3 No Hidden Coupling). am_bus.h may therefore depend
 * on it without the machine layer gaining any knowledge of a HAL
 * implementation (§14.3): the bus reads a struct of function pointers it
 * never resolves, and the platform - and only the platform - fills them
 * in (ADR-0046 D2).
 *
 * THE SHAPE PRECEDENT is the display sink (am_display_sink_t, ADR-0044)
 * and, one further back, the input bridge (am_input_bridge_t, ADR-0034):
 * a callback plus an opaque context. The CALL-SITE precedent is the R0436
 * display hook: a mixed output sample is observable only inside the bus's
 * per-colour-clock loop, not from the machine's instruction step
 * (ADR-0046 D2).
 *
 * PER MIXED STEREO SAMPLE, NOT PER CHANNEL AND NOT PER BLOCK (ADR-0046 D1,
 * alternatives A/B rejected). Per channel would push the two-channels-per-
 * side sum (SRC-4) into every board's HAL and duplicate machine knowledge;
 * per block would force a buffering policy into the boundary. One mixed
 * stereo sample keeps the sink free of both, and a device-side ring
 * (ADR-0046 D4) supplies the buffering the sink does not.
 *
 * BY VALUE (ADR-0046 ratification condition R2). The sample is passed by
 * value, and the device-side ring is single-producer/single-consumer, so
 * a future multicore build needs a lock-free queue but NO change to this
 * interface's shape.
 */
#ifndef AMINDS_AM_AUDIO_SINK_H
#define AMINDS_AM_AUDIO_SINK_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * One MIXED stereo sample at the tap rate (ADR-0046 D2's K = 64 colour
 * clocks). `left` and `right` are signed 16-bit: each is the sum of the
 * two Paula channels assigned to that side (SRC-4: 0,3 = LEFT, 1,2 =
 * RIGHT), each channel -8192..+8128, so a side sum is -16384..+16256 -
 * comfortably inside int16, no saturation (ADR-0046 C1).
 *
 * SINCE ADR-0045 AMENDMENT A1 (R0498) WHAT ARRIVES IS THAT SUM THROUGH
 * THE MACHINE'S AUDIO OUTPUT STAGE - the A500's own low-pass network,
 * which is part of the machine and not of any platform (A1.D1) - so the
 * bound above is the stage's INPUT. Its output overshoots: a full-scale
 * step peaks at 18,588 and the cascade's l1 bound is +-23,363 (l1 gain
 * 1.42595), both still inside int16, and the overshoot is faithful (an analog
 * network does it too). Passed by value
 * (R2). The sink consumes or copies the sample within the call; nothing
 * is borrowed.
 *
 * R0519 (ADR-0067 D3): WHEN IT IS CALLED. The new machine's sample is
 * computed by Paula's output process from the tap's recorded inputs and
 * delivered by the bus, in tap order, at the end of every step (so every
 * tap's sample arrives by the end of the step that executed the tap, as in
 * the Reference), at each line close, at the end of a machine reset and at
 * the sink's attach and detach. A driver that does not step
 * (am_bus_elapse, am_bus_cpu_cycle, am_bus_settle) receives samples at line
 * closes. on_sample must not call am_bus_audio_attach, am_bus_audio_detach
 * or am_machine_reset: such a call returns AM_ERROR_INVALID_ARGUMENT.
 *
 * R0528 (ADR-0072 D3, D4): FOR A MACHINE GIVEN A PRESENTATION LOG
 * (am_machine_present_start, include/aminds/am_present.h) the bus appends the
 * sample to the log at those delivery points and the DRAIN calls on_sample,
 * in tap order, outside the clock: at the end of every successful
 * am_machine_step, at the end of am_machine_reset, at the attach and detach of
 * either sink, and once inside the clock when the log is full (E-PRES-FULL).
 * A driver that does not step receives the samples at the next drain, or
 * when it calls am_bus_present itself. From inside on_sample (and on_line,
 * on_frame) of such a machine am_machine_step, am_machine_reset,
 * am_machine_present_start and the sinks' attach and detach return
 * AM_ERROR_INVALID_ARGUMENT and change nothing.
 */
typedef void (*am_audio_sample_fn)(void *ctx, int16_t left, int16_t right);

typedef struct am_audio_sink {
    am_audio_sample_fn on_sample;   /* one mixed stereo sample at the tap rate */
    void              *ctx;
} am_audio_sink_t;

#ifdef __cplusplus
}
#endif

#endif /* AMINDS_AM_AUDIO_SINK_H */
