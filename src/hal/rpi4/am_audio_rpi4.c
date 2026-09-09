/*
 * am_audio_rpi4.c - R0438 (ADR-0046 D3/D4/D5): the BCM2711 PWM audio
 * device, the single-producer/single-consumer ring, and the free-running
 * drain onto the 3.5 mm A/V jack.
 *
 * SOURCES (No Magic, §7.2; No Fabricated Knowledge, §6.4): the PWM
 * register offsets and bit positions, the clock-manager (CM) offsets and
 * password, and the GPIO function-select layout are the "BCM2711 ARM
 * Peripherals" datasheet ("Pulse Width Modulator", "Clock Manager",
 * "General Purpose I/O"). Every constant below cites which section it
 * comes from; none is a carried-over guess. Emu68/WinUAE were not
 * consulted (ADR-0046 ground-truth line).
 *
 * NOT HARDWARE-VALIDATED. This code BUILDS in the cross toolchain; the
 * DEVICE choice (PWM-to-jack vs I2S vs HDMI), the PWM clock divisor, the
 * sample range/format, and the GPIO alt-function routing are Francesco's
 * Bare-Metal Target Validation (ADR-0046 D5, §34.5). Each such choice is
 * marked VERIFY and set to a documented default the board confirms or
 * corrects - it is NOT asserted here as measured fact. The host mock
 * (tests/machine/test_audio_sink.c) proves the model side with no board.
 */
#include "am_audio_rpi4.h"
#include <stddef.h>

#define MMIO32(addr) (*(volatile uint32_t *)(uintptr_t)(addr))

/*
 * BCM2711 low-peripheral-mode base 0xFE000000, the same base am_fb_rpi4.c
 * and uart0.c derive their windows from (datasheet §1.2.4 "ARM
 * addresses"). The peripherals below sit at fixed offsets from it.
 */
#define PERIPHERAL_BASE 0xFE000000u

/* GPIO (datasheet "General Purpose I/O": base + 0x200000). GPFSEL4 selects
 * the function of GPIO 40..49 (three bits each); GPIO 40 and 41 are the
 * two PWM0 channels routed to the analogue A/V path. WHICH alt function
 * and whether GPIO 40/41 are the right pins on THIS board is a VERIFY item
 * (D5) - Pi 4 moved analogue audio off the legacy pins on some revisions. */
#define GPIO_BASE   (PERIPHERAL_BASE + 0x200000u)
#define GPFSEL4     (GPIO_BASE + 0x10u)
#define GPIO_ALT0   0x4u   /* function-select code 100b = ALT0 (datasheet GPIO) */

/* Clock manager for the PWM clock (datasheet "Clock Manager"; the CM lives
 * at base + 0x101000, CM_PWMCTL at 0xA0, CM_PWMDIV at 0xA4). Every write
 * needs the password 0x5A in the top byte or it is ignored. */
#define CM_BASE     (PERIPHERAL_BASE + 0x101000u)
#define CM_PWMCTL   (CM_BASE + 0xA0u)
#define CM_PWMDIV   (CM_BASE + 0xA4u)
#define CM_PASSWD   0x5A000000u
#define CM_CTL_ENAB 0x00000010u   /* bit 4: clock enable */
#define CM_CTL_BUSY 0x00000080u   /* bit 7: clock running */
#define CM_CTL_SRC_OSC 0x00000001u /* bits 3:0 = 1: the 19.2 MHz oscillator */

/* The oscillator that clocks the CM on the Pi 4 is 54 MHz on some board
 * 54 MHz on the Pi 4 (confirmed: the boot-3/4 drain of 54e6/2/1024 = 26.4 kHz
 * matches, retiring the earlier 54-or-19.2 VERIFY). The divisor below
 * is written for the source actually selected; the integer part sits in
 * bits 23:12 of CM_PWMDIV (datasheet "Clock Manager"). */
#define CM_DIV_INT(n) (((uint32_t)(n) & 0xFFFu) << 12)

/* PWM0 (datasheet "Pulse Width Modulator": base + 0x20C000). PWM1 at
 * +0x20C800 is the alternative the VERIFY may select instead. */
/*
 * PWM1, not PWM0 (D5 VERIFY resolved, boot-4). On BCM2711 there are two PWM
 * controllers - PWM0 at 0xFE20C000 and PWM1 at 0xFE20C800 (datasheet §8.6;
 * confirmed by RPi's PhilE on the forums) - and the onboard 3.5mm jack is
 * wired to GPIO 40/41, which are PWM1_0/PWM1_1 (not PWM0 as on older Pis).
 * Boot-4 drove PWM0: it transmitted (drained ~26 kHz) but into pins that do
 * not reach the jack, so no sound. Same register map/offsets/bits and the
 * same clock manager as PWM0; only the base moves. Same 4 KB page, so the
 * MMU mapping already covers it. */
#define PWM_BASE    (PERIPHERAL_BASE + 0x20C800u)
#define PWM_CTL     (PWM_BASE + 0x00u)
#define PWM_STA     (PWM_BASE + 0x04u)
#define PWM_RNG1    (PWM_BASE + 0x10u)
#define PWM_DAT1    (PWM_BASE + 0x14u)
#define PWM_FIF1    (PWM_BASE + 0x18u)
#define PWM_RNG2    (PWM_BASE + 0x20u)
#define PWM_DAT2    (PWM_BASE + 0x24u)

/* PWM_CTL bits (datasheet PWM_CTL table). */
#define PWM_CTL_PWEN1 0x0001u   /* channel 1 enable  */
#define PWM_CTL_USEF1 0x0020u   /* channel 1 uses the FIFO, not DAT1 */
#define PWM_CTL_CLRF1 0x0040u   /* clear the FIFO (write-1)          */
#define PWM_CTL_PWEN2 0x0100u   /* channel 2 enable  */
#define PWM_CTL_USEF2 0x2000u   /* channel 2 uses the FIFO           */

/* PWM_STA bits (datasheet PWM_STA table). */
#define PWM_STA_FULL1 0x0001u   /* bit 0: the FIFO is full */
#define PWM_STA_BERR  0x0100u   /* bit 8: bus error (register-write collision) */
#define PWM_STA_STA1  0x0200u   /* bit 9: channel 1 is transmitting */
/* Write-1-to-clear error bits: WERR1 RERR1 GAPO1-4 BERR (datasheet PWM_STA). */
#define PWM_STA_CLEAR_ERRORS 0x01FCu

/*
 * The PWM range - the counter's wrap, i.e. the number of PWM-clock ticks
 * per output sample and therefore the sample's bit depth. 1024 gives a
 * 10-bit sample and a carrier of PWM_clock / 1024. The exact range and the
 * divisor that pairs with it to hit the wanted sample rate are the central
 * D5 VERIFY: this default is the documented Pi analogue-audio choice, not
 * a measured one.
 */
/*
 * R0447 — THE PWM RATE IS MATCHED TO THE MODEL'S TAP (ADR-0046 D5's central
 * VERIFY, completed from R0444's target boot; ADR-0052 D3's premise
 * corrected). The bus publishes one mixed stereo pair every 64 colour
 * clocks (ADR-0046 D2), i.e. at real Amiga time 3,546,895 / 64 =
 * 55,420.2 pairs/s. The R0438 default — 54 MHz / DIVI 2 / range 1024 —
 * drains 26,367 pairs/s (each pair is one word per channel from the shared
 * FIFO, one PWM period): a 2.10x mismatch, so a paced machine (R0444) drops
 * every other sample in the ring. The "~5 %" ADR-0052 D3 assumed was a
 * misreading of R0438's produced-minus-drained, which is the ring's size.
 *
 * With the 54 MHz oscillator undivided (DIVI 1) the range that lands on the
 * tap is round(54,000,000 / 55,420.2) = 974.4 -> 974: 55,441.5 pairs/s,
 * +0.038 % fast. That residual is 21 pairs/s, well inside the elastic
 * controller's one-duplicate-per-field (50/s) reach (ADR-0052 D3), so the
 * ring settles at TARGET_FILL instead of saturating. The first attempt,
 * DIVI 1 / range 974 (9.93 bits), drained 38 pairs/s on the board (R0447
 * boot 1) - the fallback DIVI 2 / range 487 (8.93 bits, the same rate) is
 * the configuration in force, recorded as Platform Output convention
 * C-AO-R1.
 */
#define AM_AUDIO_RPI4_OSC_HZ   54000000u
/* R0447 boot 1 (2026-09-09): DIVI 1 / range 974 drained 38 pairs/s on the
 * board - the PWM clock does not run usefully at 54 MHz undivided. The
 * pre-declared fallback is in force: DIVI 2 (27 MHz, the clock R0438 proved
 * running) with range 487 = round(27e6 / 55,420.23) -> 27e6 / 487 =
 * 55,441.5 pairs/s (+0.038 %), 487 levels = 8.93 bits. */
#define AM_AUDIO_RPI4_CM_DIVI  2u
#define AM_AUDIO_RPI4_TAP_HZ_X100 5542023u   /* 3,546,895 / 64 = 55,420.23, x100 */
#define PWM_RANGE   487u   /* round(27e6 / 55420.23); 27e6 / 487 = 55,441.5 pairs/s */

/*
 * Signed 16-bit sample -> unsigned PWM value in [0, PWM_RANGE). Bias to
 * unsigned then scale down to the range's bit depth. With PWM_RANGE = 1024
 * (10-bit) the shift is 16 - 10 = 6 after the +32768 bias. The exact
 * mapping (bit depth, dither, the mid-scale bias) is a VERIFY item (D5);
 * this is the straightforward linear map, stated so it is not magic.
 */
static uint32_t sample_to_pwm(int16_t s)
{
    uint32_t u = (uint32_t)((int32_t)s + 32768);   /* 0..65535 */
    return (u * PWM_RANGE) >> 16;                    /* 0..PWM_RANGE-1 (R0447: 974 levels) */
}

/*
 * Space consecutive writes across the CPU<->PWM clock-domain boundary. The
 * PWM runs at osc/div (27 MHz; R0447's DIVI-1 attempt did not run on the board), far slower than the ~1.5 GHz CPU; the
 * datasheet requires >= 2 PWM clock cycles between register writes, and
 * boot-3 proved the cost of ignoring it: PWM_STA showed BERR set and STA1
 * (transmitting) never set - the PWEN write had collided and been lost.
 * ~300 iterations is a few hundred ns, comfortably > 2 PWM cycles.
 */
static void pwm_delay(void)
{
    volatile uint32_t d;

    for (d = 0u; d < 300u; d++) {
        /* spin */
    }
}

int am_audio_rpi4_init(am_audio_rpi4_t *dev)
{
    uint32_t sel;
    uint32_t guard;

    if (dev == NULL) {
        return 1;
    }

    /* The ring and counters, zeroed - the producer/consumer start empty. */
    dev->head = 0u;
    dev->tail = 0u;
    dev->last.left = 0;
    dev->last.right = 0;
    dev->produced = 0u;
    dev->dropped = 0u;
    dev->drained = 0u;
    dev->underruns = 0u;
    dev->ready = 0;
    /* R0444 (ADR-0052 D3): the elastic controller starts idle and out of
     * measurement mode; the ring is empty, so fill == target is reached as
     * production begins. */
    dev->measurement_mode = 0;
    dev->elastic_drops = 0u;
    dev->elastic_dups = 0u;

    /*
     * Route GPIO 40 and 41 to ALT0 (= PWM1_0/PWM1_1 on BCM2711, datasheet
     * §5.3; ALT0 was already correct - it is PWM1 these pins carry). GPFSEL4 holds
     * three function bits per pin; GPIO 40 is field 0 (bits 2:0), GPIO 41
     * field 1 (bits 5:3). VERIFY (D5): the alt code and whether these pins
     * carry analogue audio on this board.
     */
    sel = MMIO32(GPFSEL4);
    sel &= ~((0x7u << 0) | (0x7u << 3));
    sel |= (GPIO_ALT0 << 0) | (GPIO_ALT0 << 3);
    MMIO32(GPFSEL4) = sel;

    /*
     * Program the PWM clock: stop it, set the divisor, start it from the
     * oscillator. The kill/enable handshake and the password are the
     * datasheet's ("Clock Manager", "General instructions"). The divisor
     * value is a VERIFY item (D5) - CM_DIV_INT(2) is a placeholder integer
     * divisor the board confirms against the wanted sample rate.
     */
    MMIO32(CM_PWMCTL) = CM_PASSWD | CM_CTL_SRC_OSC;   /* disable (clear ENAB) */
    for (guard = 0u; guard < 100000u; guard++) {
        if ((MMIO32(CM_PWMCTL) & CM_CTL_BUSY) == 0u) {
            break;   /* clock has stopped */
        }
    }
    MMIO32(CM_PWMDIV) = CM_PASSWD | CM_DIV_INT(AM_AUDIO_RPI4_CM_DIVI);   /* R0447: DIVI 2 = 27 MHz (DIVI 1 failed on the board) */
    MMIO32(CM_PWMCTL) = CM_PASSWD | CM_CTL_SRC_OSC | CM_CTL_ENAB;
    for (guard = 0u; guard < 100000u; guard++) {
        if ((MMIO32(CM_PWMCTL) & CM_CTL_BUSY) != 0u) {
            break;   /* clock is running */
        }
    }

    /*
     * Configure both PWM channels: range = PWM_RANGE, clear the FIFO, then
     * enable both channels in FIFO mode. Channels 1 and 2 carry the left
     * and right samples respectively (VERIFY: the left/right-to-channel
     * assignment, D5). Both channels share FIF1 in this simple bring-up;
     * feeding two channels from one FIFO is a VERIFY corner (D5) and the
     * elastic release may split them.
     */
    pwm_delay();                       /* let the freshly-enabled clock settle */
    MMIO32(PWM_CTL) = 0u;              /* disable both channels while configuring */
    pwm_delay();
    MMIO32(PWM_STA) = PWM_STA_CLEAR_ERRORS;  /* clear stale BERR/WERR/RERR/GAPO */
    pwm_delay();
    MMIO32(PWM_RNG1) = PWM_RANGE;
    pwm_delay();
    MMIO32(PWM_RNG2) = PWM_RANGE;
    pwm_delay();
    MMIO32(PWM_CTL) = PWM_CTL_CLRF1;  /* clear the FIFO */
    pwm_delay();
    MMIO32(PWM_CTL) = PWM_CTL_PWEN1 | PWM_CTL_USEF1
                    | PWM_CTL_PWEN2 | PWM_CTL_USEF2;
    pwm_delay();
    MMIO32(PWM_STA) = PWM_STA_BERR;   /* clear any BERR the config writes raised */

    dev->dbg_clk_ctl = MMIO32(CM_PWMCTL);
    dev->dbg_clk_div = MMIO32(CM_PWMDIV);
    dev->dbg_pwm_ctl = MMIO32(PWM_CTL);   /* confirm PWEN1/USEF1 actually took */
    dev->dbg_pwm_sta = MMIO32(PWM_STA);
    dev->ready = 1;
    return 0;
}

uint32_t am_audio_rpi4_pwm_sta(void)
{
    return MMIO32(PWM_STA);
}

/* on_sample: the RING PRODUCER (ADR-0046 D4). Write one mixed stereo
 * sample; if the ring is full (over-run) drop it and count the drop -
 * counted, never silent (R0387's rule). By value (R2). */
static void audio_on_sample(void *ctx, int16_t left, int16_t right)
{
    am_audio_rpi4_t *dev = (am_audio_rpi4_t *)ctx;
    uint32_t next;

    if (dev == NULL) {
        return;
    }
    next = (dev->head + 1u) & (AM_AUDIO_RPI4_RING_CAP - 1u);
    if (next == dev->tail) {
        dev->dropped++;   /* ring full: over-run, the elastic release's concern */
        return;
    }
    dev->buf[dev->head].left = left;
    dev->buf[dev->head].right = right;
    dev->head = next;
    dev->produced++;
}

am_audio_sink_t am_audio_rpi4_sink(am_audio_rpi4_t *dev)
{
    am_audio_sink_t s;
    s.on_sample = audio_on_sample;
    s.ctx = dev;
    return s;
}

uint32_t am_audio_rpi4_ring_free(const am_audio_rpi4_t *dev)
{
    uint32_t used;

    if (dev == NULL) {
        return 0u;
    }
    /* head is the producer's index, tail the consumer's (drain). */
    used = (dev->head - dev->tail) & (AM_AUDIO_RPI4_RING_CAP - 1u);
    return (AM_AUDIO_RPI4_RING_CAP - 1u) - used;   /* leave one slot */
}

void am_audio_rpi4_drain(am_audio_rpi4_t *dev)
{
    if (dev == NULL || !dev->ready) {
        return;
    }
    /*
     * Push samples into the PWM FIFO while it has room. This release POLLS
     * (no DMA/IRQ) - the simplest drain a free-running bring-up needs
     * (ADR-0046 D3); DMA pacing is the elastic release's (§A.3).
     *
     * On an EMPTY ring the device HOLDS THE LAST DELIVERED SAMPLE (the
     * underrun policy, ADR-0046 D4/C6, ratification condition R1): it feeds
     * dev->last again rather than a forced-silence zero, avoiding a click.
     * This is a PLATFORM OUTPUT convention - it never feeds back into the
     * machine model and carries no Historical-Fidelity claim about Paula.
     */
    while ((MMIO32(PWM_STA) & PWM_STA_FULL1) == 0u) {
        am_audio_rpi4_sample_t s;

        if (dev->tail == dev->head) {
            /* underrun: hold the last delivered sample */
            s = dev->last;
            dev->underruns++;
        } else {
            s = dev->buf[dev->tail];
            dev->tail = (dev->tail + 1u) & (AM_AUDIO_RPI4_RING_CAP - 1u);
            dev->last = s;
            dev->drained++;
        }
        /* On BCM2711 the jack channels are SWAPPED vs older Pis (D5, boot-4):
         * channel 1 (the first FIFO word, GPIO 40) = RIGHT, channel 2 (the
         * second word, GPIO 41) = LEFT (Pi 4 schematic; matches Circle's
         * AudioLeft=41/AudioRight=40). So write RIGHT then LEFT. Both channels
         * share FIF1 in this bring-up (VERIFY, D5). */
        MMIO32(PWM_FIF1) = sample_to_pwm(s.right);
        if ((MMIO32(PWM_STA) & PWM_STA_FULL1) != 0u) {
            break;
        }
        MMIO32(PWM_FIF1) = sample_to_pwm(s.left);

        /*
         * A one-shot underrun-hold drain would spin forever feeding the
         * held sample once the ring runs dry. Break after the ring is
         * empty AND we have topped the FIFO once, so the caller's loop
         * paces the next drain - the free-running measurement, not a busy
         * spin.
         */
        if (dev->tail == dev->head) {
            break;
        }
    }
}

/*
 * R0444 (ADR-0052 D3): the ring fill level (samples queued), producer's
 * view - the same head-tail-masked count am_audio_rpi4_ring_free is the
 * complement of.
 */
uint32_t am_audio_rpi4_ring_fill(const am_audio_rpi4_t *dev)
{
    if (dev == NULL) {
        return 0u;
    }
    return (dev->head - dev->tail) & (AM_AUDIO_RPI4_RING_CAP - 1u);
}

/* R0447: zero the bring-up and elastic counters so a stage can read ONE
 * run's figures (R0444's capture printed counters accumulated since init,
 * which could not attribute the drops to the paced run). */
void am_audio_rpi4_reset_counters(am_audio_rpi4_t *dev)
{
    if (dev == NULL) {
        return;
    }
    dev->produced = 0u;
    dev->dropped = 0u;
    dev->drained = 0u;
    dev->underruns = 0u;
    dev->elastic_drops = 0u;
    dev->elastic_dups = 0u;
}

void am_audio_rpi4_set_measurement_mode(am_audio_rpi4_t *dev, int on)
{
    if (dev == NULL) {
        return;
    }
    dev->measurement_mode = on ? 1 : 0;
}

/*
 * R0444 (ADR-0052 D3): the elastic controller, one call per field. It sits
 * on top of the unchanged ADR-0046 ring: a SLOW tracking loop that steers
 * the fill toward AM_AUDIO_RPI4_TARGET_FILL against the ~5% rate mismatch
 * R0438 measured. At most ONE sample is moved per field, and only once the
 * fill has drifted outside the deadband, so this is decisively cheaper than
 * the per-sample fixed-ratio resample D3 rejects (one comparison and, rarely,
 * one pointer bump per ~20 ms field).
 *
 * Too full (drifting toward overrun / latency): DROP the oldest queued
 * sample - advance the consumer index once. Too empty (drifting toward
 * underrun): DUPLICATE the newest queued sample - re-enqueue it once, so the
 * drain has one more to play before the underrun-hold (ADR-0046 R1, the
 * safety net, still beneath). In measurement_mode the fill-raising branch is
 * suppressed so the controller can never add work that paces the D5 capacity
 * run; the drop branch is harmless (it only frees a slot).
 *
 * CONCURRENCY NOTE (honest disclosure, 7.2): the drop branch moves the
 * consumer index (tail), the dup branch the producer index (head). Today the
 * whole governor - the producer tap, this controller and the drain - runs in
 * the single pacing loop on Core 0, so both are safe. If the multicore path
 * (currently HOLD, Gate 0) is ever opened, the fill-RAISING (head) move must
 * move to the producer context alongside the N4 board-agnostic separation;
 * the drop is already a consumer-side action, and R1's underrun-hold stays
 * the safety net for the empty direction either way.
 */
void am_audio_rpi4_elastic_field(am_audio_rpi4_t *dev)
{
    uint32_t fill;

    if (dev == NULL || !dev->ready) {
        return;
    }
    fill = (dev->head - dev->tail) & (AM_AUDIO_RPI4_RING_CAP - 1u);

    /* R0447: the correction is PROPORTIONAL to the fill error and clamped -
     * (|fill - target| >> 7) samples per field, at most AM_AUDIO_RPI4_ELASTIC_MAX
     * (16). One sample per field (R0444) reaches 50 samples/s, enough for the
     * +0.038 % nominal residual (21/s) but not for the ~1 % the board's drain
     * rate print suggests (55,420 - 54,871 = 549/s); 16 per field = 800/s
     * covers 1.4 %. Inside the deadband nothing moves; at the deadband edge
     * the step is 2, at a full ring 16. Still a slow controller, not a
     * resample (ADR-0052 D3); a nudge of at most 16 in 1,108 samples/field. */
    if (fill > AM_AUDIO_RPI4_TARGET_FILL + AM_AUDIO_RPI4_ELASTIC_DEADBAND) {
        uint32_t k = (fill - AM_AUDIO_RPI4_TARGET_FILL) >> 7;
        if (k > AM_AUDIO_RPI4_ELASTIC_MAX) {
            k = AM_AUDIO_RPI4_ELASTIC_MAX;
        }
        /* Too full: drop the k oldest samples (the consumer catches up). */
        while (k != 0u && dev->tail != dev->head) {
            dev->tail = (dev->tail + 1u) & (AM_AUDIO_RPI4_RING_CAP - 1u);
            dev->elastic_drops++;
            k--;
        }
    } else if (!dev->measurement_mode
               && fill != 0u
               && fill + AM_AUDIO_RPI4_ELASTIC_DEADBAND
                      < AM_AUDIO_RPI4_TARGET_FILL) {
        uint32_t k = (AM_AUDIO_RPI4_TARGET_FILL - fill) >> 7;
        if (k > AM_AUDIO_RPI4_ELASTIC_MAX) {
            k = AM_AUDIO_RPI4_ELASTIC_MAX;
        }
        /* Too empty: duplicate the newest queued sample k times, while the
         * ring has room (leave one slot, matching am_audio_rpi4_ring_free). */
        while (k != 0u) {
            uint32_t next = (dev->head + 1u) & (AM_AUDIO_RPI4_RING_CAP - 1u);
            uint32_t last;
            if (next == dev->tail) {
                break;
            }
            last = (dev->head - 1u) & (AM_AUDIO_RPI4_RING_CAP - 1u);
            dev->buf[dev->head] = dev->buf[last];
            dev->head = next;
            dev->elastic_dups++;
            k--;
        }
    }
}
