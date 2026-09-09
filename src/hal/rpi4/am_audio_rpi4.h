/*
 * am_audio_rpi4.h - R0438 (ADR-0046 D3/D4/D5): the Raspberry Pi 4 audio
 * device, the physical-output end of the §21.4 pipeline.
 *
 * This is the platform's implementation of the HAL audio sink
 * (am_audio_sink_t): its on_sample writes one mixed stereo sample into a
 * single-producer/single-consumer RING BUFFER (ADR-0046 D4), and the
 * device drains that ring into the BCM2711 PWM peripheral, which drives
 * the analogue audio onto the 3.5 mm A/V jack. On UNDERRUN (the ring
 * empty when the device wants a sample) the device REPEATS THE LAST
 * DELIVERED SAMPLE - a hold (ADR-0046 D4/C6). THIS UNDERRUN POLICY IS A
 * PLATFORM OUTPUT CONVENTION, NOT THE EMULATED MACHINE'S (ratification
 * condition R1): it never feeds back into the machine model and carries no
 * Historical-Fidelity claim about Paula.
 *
 * FREE-RUNNING (ADR-0046 D3). The tap produces samples at the fixed K = 64
 * model rate; the device plays them at its own physical rate; the mismatch
 * (drift, underruns) is MEASURED, not corrected. The elastic-audio
 * resampler and the DAC-clock governor (Exec §4.4, §A.3) are the NEXT
 * release's, which consumes this release's bring-up measurements.
 *
 * Per ADR-0008 this is a CONCRETE Pi 4 driver, confined to src/hal/rpi4/
 * and never included from src/machine/. The board-agnostic boundary is
 * am_audio_sink.h; this file is one board behind it.
 *
 * BRING-UP VERIFY (ADR-0046 D5, §34.5 - Francesco's alone): the audio
 * DEVICE choice (PWM onto the 3.5 mm jack vs I2S vs HDMI audio), the PWM
 * clock divisor, the sample format and range, the GPIO alt-function
 * routing, and whether the free-running rate is audibly acceptable are
 * confirmed ON THE BOARD. The "BCM2711 ARM Peripherals" datasheet (PWM,
 * clock manager, GPIO) and the firmware are the authority; the host mock
 * (tests/machine/test_audio_sink.c) proves the model side with no
 * hardware. Nothing here has been run on silicon (No Fabricated
 * Knowledge, §6.4: every board-specific choice below is marked VERIFY,
 * not asserted as validated).
 */
#ifndef AMINDS_HAL_RPI4_AM_AUDIO_RPI4_H
#define AMINDS_HAL_RPI4_AM_AUDIO_RPI4_H

#include <stdint.h>
#include "aminds/am_audio_sink.h"

/*
 * The device-side ring depth. A power of two so the head/tail wrap is a
 * mask (single-producer/single-consumer, ADR-0046 D4/R2). This is NOT yet
 * a declared latency figure - the ring's depth AS latency, double-
 * buffering and the drift control loop are the elastic release's (§A.3);
 * this depth is only "enough to decouple the K=64 producer from a polling
 * drain for the bring-up measurement". The exact depth the audio path
 * needs is a VERIFY item (D5).
 */
#define AM_AUDIO_RPI4_RING_POW2  12u
#define AM_AUDIO_RPI4_RING_CAP   (1u << AM_AUDIO_RPI4_RING_POW2)   /* 4096 */

/*
 * R0444 (ADR-0052 D3): the elastic controller's tuning constants. Both are
 * D4(d) bring-up VERIFY figures (settled on the board over a minutes-long
 * run holding underruns=0), #defined and documented here rather than
 * buried as literals.
 *
 * TARGET_FILL is the ring fill level the controller steers toward - half
 * the usable ring, so there is equal slack to absorb a burst of production
 * (toward overrun) or a burst of drain (toward underrun). DEADBAND is the
 * no-action band around the target: the controller nudges by at most ONE
 * sample per field, and only once the fill has drifted outside +/- DEADBAND,
 * so the adjustment is SLOW (a tracking loop, D3), never a per-sample
 * fixed-ratio resample. RING_CAP/16 = 256 samples ~= 4.6 ms at 55.4 kHz.
 */
#define AM_AUDIO_RPI4_TARGET_FILL   (AM_AUDIO_RPI4_RING_CAP / 2u)   /* 2048 */
#define AM_AUDIO_RPI4_ELASTIC_DEADBAND (AM_AUDIO_RPI4_RING_CAP / 16u) /* 256 */
#define AM_AUDIO_RPI4_RS_STEP_ONE      0x10000u  /* R0447: resample step 1.0 (16.16) */
#define AM_AUDIO_RPI4_RS_STEP_MAX_DEV  1311u     /* R0447: +-2.0 % of 0x10000 - the controller's reach */

typedef struct am_audio_rpi4_sample {
    int16_t left;
    int16_t right;
} am_audio_rpi4_sample_t;

typedef struct am_audio_rpi4 {
    /*
     * The single-producer/single-consumer ring (ADR-0046 D4/R2). `head`
     * is the producer's (on_sample); `tail` is the consumer's (the drain).
     * Passing samples by value and one writer/one reader is what lets a
     * future multicore build swap this for a lock-free queue with no
     * change to the am_audio_sink interface (R2).
     */
    am_audio_rpi4_sample_t buf[AM_AUDIO_RPI4_RING_CAP];
    volatile uint32_t head;
    volatile uint32_t tail;
    am_audio_rpi4_sample_t last;   /* the last sample delivered - the underrun hold */

    uint32_t produced;   /* samples on_sample accepted (bring-up counter)   */
    uint32_t dropped;    /* samples dropped because the ring was full (over-run) */
    uint32_t drained;    /* samples handed to the PWM FIFO                   */
    uint32_t underruns;  /* times the drain held the last sample (empty ring) */

    int ready;           /* non-zero once the PWM device init succeeded      */

    /*
     * R0444 (ADR-0052 D3): the elastic controller's state. It sits ON TOP
     * of the ADR-0046 tap/mix and underrun-hold (all unchanged): a SLOW
     * once-per-field tracking loop that keeps the ring fill near
     * AM_AUDIO_RPI4_TARGET_FILL against the ~5% producer/consumer rate
     * mismatch R0438 measured, WITHOUT a per-sample resample. Each field it
     * may drop the oldest queued sample (fill too high) or duplicate the
     * newest (fill too low) - at most one, and only outside the deadband.
     * elastic_drops/dups count those nudges (bring-up diagnostics).
     *
     * measurement_mode makes the producer strictly DROP on overrun and the
     * controller take no fill-raising action, so nothing can pace the D5
     * capacity measurement on the ring (N1). It does NOT change the shipped
     * playback path (which already drops on a full ring); it only guarantees
     * the non-blocking invariant for the measurement.
     */
    int      measurement_mode; /* N1: producer drops on overrun, never blocks */
    uint32_t elastic_drops;    /* elastic controller dropped an oldest sample  */
    uint32_t elastic_dups;     /* elastic controller duplicated a newest sample*/
    /* R0447: the elastic controller is a SLOWLY-VARYING RESAMPLE RATIO
     * (ADR-0052 D3's second option), not a drop/duplicate: the drain reads
     * the ring through a 16.16 fractional position with linear
     * interpolation, advancing rs_step per output pair (0x10000 = 1.0);
     * the per-field controller sets rs_step from the fill error, bounded
     * to +-2 %. No sample is ever discarded or repeated, so no click. */
    uint32_t rs_frac;   /* 16.16 position inside buf[tail] (0 .. 0xFFFF) */
    uint32_t rs_step;   /* 16.16 ring samples consumed per output pair   */
    uint32_t half_pairs; /* R0447 diagnostic: drains that broke between the two words of a pair */
    /* R0447 boot 10 - THE STARVATION INSTRUMENT. Boot 9's verdict: the
     * HAL-synthesised scale (C) and the model's scale paced WITHOUT the
     * flip (A) are clean; WITH the flip (B) it crackles, in the first notes
     * of each scale. The model's own stream is exact on the host (221,680
     * taps, every value a sine value, no skip), so the gap is the core
     * blocked inside the flip's mailbox round-trip longer than the 8-pair
     * FIFO's 144 us. Counted here, not inferred: fifo_empty_drains = drains
     * that found the FIFO ALREADY EMPTY (EMPT1) on entry - each is a gap
     * that has happened; max_drain_gap = the longest interval between two
     * drains (timer ticks). */
    uint32_t fifo_empty_drains;
    uint64_t max_drain_gap;
    uint64_t last_drain_t;

    /* D5 VERIFY diagnostics, captured at init and readable after: the
     * clock-manager control (bit 7 = BUSY/running) and divisor readbacks,
     * and the PWM status at init. main.c prints them so one bare-metal
     * capture pinpoints a silent PWM (clock not running vs FIFO not
     * consumed) rather than reporting a bare "OK". */
    uint32_t dbg_clk_ctl;   /* CM_PWMCTL readback after enable (bit 7 = running) */
    uint32_t dbg_clk_div;   /* CM_PWMDIV readback                                */
    uint32_t dbg_pwm_ctl;   /* PWM_CTL readback after config (PWEN1=bit0, USEF1=bit5) */
    uint32_t dbg_pwm_sta;   /* PWM_STA at end of init                            */
} am_audio_rpi4_t;

/*
 * Configure the BCM2711 PWM audio path and mark `dev` ready. Returns 0 on
 * success, non-zero on a configuration problem. `dev` is caller-owned
 * static storage (ADR-0016 C10, the target's no-heap rule); it is fully
 * initialised here. The PWM clock divisor, range and GPIO routing are the
 * D5 VERIFY items - this sets documented defaults and the board confirms.
 */
int am_audio_rpi4_init(am_audio_rpi4_t *dev);

/*
 * The HAL audio sink backed by `dev`. on_sample writes one mixed stereo
 * sample into the ring (dropping it, counted, if the ring is full - the
 * over-run case). `dev` must outlive the returned sink and should be
 * am_audio_rpi4_init'd first; if it is not ready on_sample still records
 * into the ring (harmless) so a host smoke test needs no PWM.
 */
am_audio_sink_t am_audio_rpi4_sink(am_audio_rpi4_t *dev);

/*
 * Drain the ring into the PWM FIFO: push queued samples while the FIFO has
 * room, and on an empty ring HOLD THE LAST SAMPLE (the underrun policy,
 * R1/C6). Called from the platform's own loop at the device's pace; this
 * release polls (no DMA/IRQ), which is the simplest drain a bring-up
 * measurement needs - DMA pacing is the elastic release's (§A.3). No-op if
 * the device is not ready.
 */
void am_audio_rpi4_drain(am_audio_rpi4_t *dev);

/*
 * Free slots in the ring (producer's view), so a paced bring-up loop can
 * produce only when there is room and let the real-time PWM drain set the
 * pace. Leaves one slot (full/empty disambiguation). Read-only.
 */
uint32_t am_audio_rpi4_ring_free(const am_audio_rpi4_t *dev);

/* Live read of the PWM status register (D5 diagnostics): lets the bring-up
 * show whether the FIFO is still full after the drain loop (PWM not
 * consuming) vs cycling. Reads hardware; no state. */
uint32_t am_audio_rpi4_pwm_sta(void);

/*
 * R0444 (ADR-0052 D3): the ring fill level (samples currently queued,
 * producer's view). The controller's input and a bring-up readout. 0 if
 * dev is NULL.
 */
uint32_t am_audio_rpi4_ring_fill(const am_audio_rpi4_t *dev);
/* R0447: zero produced/dropped/drained/underruns/elastic_* (per-run readings). */
void am_audio_rpi4_reset_counters(am_audio_rpi4_t *dev);
uint32_t am_audio_rpi4_pwm_flags_clear(void);   /* R0447 diagnostic: PWM_STA read-and-clear */

/*
 * R0444 (ADR-0052 D3 / §4 N1): put the device in measurement mode so the
 * producer strictly drops on overrun and the elastic controller takes no
 * fill-raising action - the non-blocking guarantee the D5 capacity
 * measurement needs. `on` non-zero enables. No effect on the shipped
 * playback path.
 */
void am_audio_rpi4_set_measurement_mode(am_audio_rpi4_t *dev, int on);

/*
 * R0444 (ADR-0052 D3): the elastic controller, run ONCE PER FIELD by the
 * governor. A slow tracking loop: nudges the ring by at most one sample per
 * field toward AM_AUDIO_RPI4_TARGET_FILL, only once the fill has drifted
 * outside the deadband. Never a per-sample resample. No-op if dev is NULL
 * or not ready.
 */
void am_audio_rpi4_elastic_field(am_audio_rpi4_t *dev);

#endif /* AMINDS_HAL_RPI4_AM_AUDIO_RPI4_H */
