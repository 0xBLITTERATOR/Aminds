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

#endif /* AMINDS_HAL_RPI4_AM_AUDIO_RPI4_H */
