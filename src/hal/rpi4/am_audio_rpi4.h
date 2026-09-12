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
#include "am_audio_rs_window.h"
#include "am_pwm_dma_rpi4.h"   /* R0454 (ADR-0056): the DMA delivery chain */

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
 * R0444 (ADR-0052 D3), R0447, R0454: the elastic controller's constants.
 *
 * TARGET_FILL is the level of THE WHOLE OUTPUT QUEUE the controller steers
 * toward (ADR-0056 D6, amending ADR-0052 D3's observable): the ring fill
 * plus the DMA chain's queued fresh segments x 256 plus the current
 * segment's remainder. 2,304 samples (41.6 ms) = the code constant 2,048
 * the ring carried before R0454, plus one 256-pair segment: the chain holds
 * six to seven segments and the ring keeps about one segment of slack for
 * whole-segment refills. It is also the prefill threshold: at each stage
 * start the first link out of H_init waits until the ring holds it (D3).
 * This is Platform Output convention C-AD1, ratified by Francesco
 * 2026-09-11. On the polled fallback (ADR-0056 D7) the whole queue is the
 * ring (plus the PWM FIFO, which nothing reads) and the same target applies.
 *
 * The control law itself is R0447's and unchanged: once per field the
 * resample step is set from the error, err x 41 / 64, clamped to +/- 2 %
 * (AM_AUDIO_RPI4_RS_STEP_MAX_DEV). (R0454, D6: the DEADBAND macro and the
 * one-sample-per-field drop/duplicate law this comment used to describe
 * were R0444's, retired by R0447; nothing used them, and the macro is gone.)
 */
#define AM_AUDIO_RPI4_TARGET_FILL   ((AM_AUDIO_RPI4_RING_CAP / 2u) + AM_PWM_DMA_SEG_PAIRS)   /* 2304 (C-AD1) */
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
     * once-per-field tracking loop that keeps the whole output queue near
     * AM_AUDIO_RPI4_TARGET_FILL. Since R0447 its actuator is the resample
     * step below (rs_step), not a drop/duplicate. elastic_drops/dups are
     * the retired R0444 law's counters; nothing increments them any more and
     * they read 0 (kept because main.c's lines print them).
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
     * blocked inside the flip's mailbox round-trip longer than the FIFO's
     * run time. *[R0454: that was written as "the 8-pair FIFO's 144 us"; the
     * FIFO is 64 words = 32 pairs, about 577 us (datasheet Figure 14 and
     * section 8.1; R0447 boot 2's 34 pairs per refill; ADR-0056 R-AD3,
     * pending its direct VERIFY). 144 us survives only as the polled
     * fallback's conservative rule.]* Counted here, not inferred:
     * fifo_empty_drains = producer/drain calls that found the FIFO ALREADY
     * EMPTY (EMPT1) on entry - each is a gap that has happened (on the DMA
     * path this is ADR-0056 D8's fifo_empty_seen); max_drain_gap = the
     * longest interval between two calls (timer ticks; on the DMA path D8's
     * max_producer_gap). */
    uint32_t fifo_empty_drains;
    uint64_t max_drain_gap;
    uint64_t last_drain_t;

    /*
     * R0454 (ADR-0056): the DMA delivery. `chain` is the board's one chain
     * (am_pwm_dma_rpi4_open), kept even after a fallback so main.c can print
     * its recorded status; `dma` is the same pointer while the DMA path is
     * live and NULL on the polled path (no usable channel, a failed
     * self-test, or a runtime fallback - sticky, D7). `dma_src` is what the
     * chain asks this device for (the ring through the resampler).
     */
    am_pwm_dma_chain_t  *chain;
    am_pwm_dma_chain_t  *dma;
    am_pwm_dma_source_t  dma_src;
    /* D8's device-side instruments: FULL1 in a call's sample (the DREQ
     * threshold semantics: a level comparison keeps the FIFO near 7 words,
     * a free-space one near full), and the resample step's range. */
    uint32_t fifo_full_seen;
    /* ADR-0056 A2.2(3) and A3.5: the controller's per-field instrument
     * window - the step's range since the prime and from 250 fields after
     * it, the end-of-run step A3's binding clause reads, the mean, the
     * leads and the lead-corrected queue q_dl. It is a pure unit so the
     * host can check it (am_audio_rs_window.h). */
    am_audio_rs_window_t rs;
    /* A3.5: `ring_dropped` is cumulative from am_audio_rpi4_reset_counters,
     * not from the prime, so the prime records its value and the snapshot
     * reports the window's own drops. Without that, a drop inside the
     * window cannot be told from one before it, and q_dl's reading would
     * be unsound. */
    uint32_t drops_at_open;
    /* D8's snapshot, taken at the run's end BEFORE any print
     * (am_audio_rpi4_window_snapshot); main.c prints it. */
    struct am_audio_rpi4_d8 {
        int      valid;
        int      dma;                  /* 1 = the DMA path was live at the snapshot */
        uint32_t dma_hold_episodes;
        uint32_t dma_late_links;
        uint32_t min_fresh_segments;   /* 0xFFFFFFFF = no producer call in the window */
        uint64_t max_producer_gap;     /* timer ticks */
        uint32_t fifo_empty_seen;
        uint32_t fifo_full_seen;
        uint32_t ring_short;
        am_audio_rs_snapshot_t rs;     /* A2.2(3) + A3.5; 0xFFFFFFFF = no field in the window */
        uint32_t window_drops;         /* A3.5: ring drops inside [prime, run end] */
        uint32_t dma_errors;
        uint32_t dma_stalls;
        uint32_t dma_fallbacks;
        uint32_t final_fill;           /* the whole queue at the run's end */
        uint32_t pwm_sta;              /* PWM_STA at the run's end (read and cleared) */
    } d8;
    /* D8.10 (R-AD3's VERIFY): the FULL1 -> EMPT1 time and how the FIFO was
     * filled (am_audio_rpi4_fifo_depth_probe). */
    uint64_t fifo_probe_ticks;
    int      fifo_probe_method;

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
 *
 * R0454 (ADR-0056 D1, D7): `dma_mask` is the firmware's usable-DMA-channel
 * mask, queried ONCE per boot by main.c (am_fb_rpi4_query_dma_mask) and
 * passed to every init; this driver makes no mailbox call. Init runs D7's
 * re-initialisation: a live chain is stopped first (the fallback sequence's
 * steps 1-4), the PWM configured as before, then the chain is rewritten,
 * armed on H_init and pacing-self-tested (a busy-wait of at most 5 ms) and
 * the prefill entered. Any failure leaves the device on the polled path,
 * recorded in dev->chain (main.c prints it); a fallback is sticky for the
 * rest of the boot. Init itself still returns 0: polled delivery is a
 * working device.
 */
int am_audio_rpi4_init(am_audio_rpi4_t *dev, uint32_t dma_mask);

/*
 * The HAL audio sink backed by `dev`. on_sample writes one mixed stereo
 * sample into the ring (dropping it, counted, if the ring is full - the
 * over-run case). `dev` must outlive the returned sink and should be
 * am_audio_rpi4_init'd first; if it is not ready on_sample still records
 * into the ring (harmless) so a host smoke test needs no PWM.
 */
am_audio_sink_t am_audio_rpi4_sink(am_audio_rpi4_t *dev);

/*
 * The producer (R0454, ADR-0056 D3/D4), called at every wait the HAL owns
 * and every DRAIN_EVERY model steps - the same call sites and the same
 * name as R0438's drain, so the hooks did not move. On the DMA path it
 * issues a dsb on entry and exit (D1, section 1.3), reads the timer and
 * PWM_STA once, and hands the chain the ring through the unchanged R0447
 * resampler: every free segment is refilled while the ring holds a
 * segment's worth. An underrun is the chain's hold (the last delivered pair,
 * ADR-0046 R1 by construction, D5). On the polled path (the fallback, D7)
 * it is R0438/R0447's drain, unchanged: push queued samples while the FIFO
 * has room, and on an empty ring hold the last sample. No-op if the device
 * is not ready. Never prints (it runs inside the UART's wait).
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
/*
 * R0454 (ADR-0056 D6): the whole output queue - the ring fill plus the DMA
 * chain's queued fresh pairs and the current segment's remainder, read by
 * D6's protocol. Equal to the ring fill on the polled path. The elastic
 * controller's input and D8's final_fill.
 */
uint32_t am_audio_rpi4_queue_fill(am_audio_rpi4_t *dev);
/* R0447: zero produced/dropped/drained/underruns/elastic_* (per-run readings).
 * R0454: also D8's instruments and snapshot. */
void am_audio_rpi4_reset_counters(am_audio_rpi4_t *dev);
/*
 * R0454 (ADR-0056 D8): the counter window [prime, run end]. window_open, at
 * the prime (the stage's first second of Amiga time), reads-and-clears
 * PWM_STA and resets every D8 counter; window_snapshot, at the run's end
 * before any print, copies them, the whole queue (final_fill) and PWM_STA
 * (read and cleared) into dev->d8.
 */
void am_audio_rpi4_window_open(am_audio_rpi4_t *dev);
void am_audio_rpi4_window_snapshot(am_audio_rpi4_t *dev);
/*
 * R0454 (ADR-0056 D8.10): R-AD3's VERIFY, run at a stage end. With the
 * FIFO full (FULL1) under the DMA, set PWM_DMAC.ENAB = 0 and time until
 * EMPT1 (expect about 577 us for 64 words) - method 1. If FULL1 is never
 * seen under the DMA within 1 ms (a level-comparison DREQ keeps the FIFO
 * near 7 words), the chain is stopped, the FIFO filled by the core to
 * FULL1 with the last delivered pair and timed the same way - method 2. 0 =
 * not measured. The result is in dev->fifo_probe_ticks/_method. The stream
 * is stopped afterwards: the device is not ready until the next init.
 */
int am_audio_rpi4_fifo_depth_probe(am_audio_rpi4_t *dev);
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
 * governor. A slow tracking loop: since R0447 it sets the resample step
 * from the fill error (err x 41 / 64, +/- 2 %); since R0454 the fill is the
 * whole output queue (am_audio_rpi4_queue_fill, ADR-0056 D6). No-op if dev
 * is NULL or not ready.
 */
void am_audio_rpi4_elastic_field(am_audio_rpi4_t *dev);

/*
 * R0454 (ADR-0056 A3.5): that field's LEAD, handed over by the governor
 * immediately after the controller's sample, on PACED fields only, as
 * signed microseconds (the field's deadline minus the sample instant; it
 * is negative on a field that overruns). It pairs with the fill and the
 * step of the elastic_field call just made - never with a fresh read -
 * and it is what q_dl subtracts to refer the queue to the deadline. An
 * unpaced field hands over nothing and is counted in the step statistics
 * only.
 */
void am_audio_rpi4_field_lead(am_audio_rpi4_t *dev, int32_t lead_us);

#endif /* AMINDS_HAL_RPI4_AM_AUDIO_RPI4_H */
