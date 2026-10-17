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
 *
 * R0454 (ADR-0056): THE FIFO IS FED BY DMA. am_audio_rpi4_drain is now the
 * PRODUCER: it fills the segments of a DREQ-paced DMA chain
 * (am_pwm_dma_rpi4.c) from the ring through the unchanged R0447 resampler,
 * and the engine drains them at the PWM's rate, holding the last delivered
 * pair when it outruns the producer (ADR-0046 R1, by construction). The
 * polled drain below is kept, unchanged, as the disclosed, self-testing
 * fallback (D7). This file makes no mailbox call and never prints - it
 * runs inside the UART's and the mailbox's wait hooks
 * (tools/check_rpi4_boot_image.sh enforces both).
 */
#include "am_audio_rpi4.h"
#include <stddef.h>
#ifdef AM_CORES_FLIP_DIAG_HOOK
/* R0546 GATE 4 FINDING B1-HANG, DIAGNOSTIC kernels D10 and D10R only (-DAMINDS_FLIP_DIAG=D10|D10R; Francesco, 2026-10-17: "R0546: D10.";
 * releases/R0546_Flip_Core/docs/gate4_diag5_kernels.md): the wait hook's audio half - the crumbs around its PWM register reads (D10, D10R), and around its writes and the polled drain's entry and exit (D10) (flip_diag_watch.h). The recorder writes only its area outside .data/.bss and
 * calls nothing. Never a product. */
#include "flip_diag_watch.h"
#endif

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
#define PWM_STA_EMPT1 0x0002u   /* bit 1: the FIFO is empty */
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

/*
 * R0447's resampler, one output pair: read at the fractional position
 * between the two oldest ring samples (linear interpolation) and advance by
 * rs_step; rs_step = 1.0 consumes one ring sample per output, 1.02 consumes
 * 2 % more (the ring drains), 0.98 fewer (it fills). The rate correction is
 * therefore continuous - a slightly stretched or squeezed waveform, never a
 * dropped or repeated sample. The caller guarantees the ring is not empty.
 * R0454: moved VERBATIM out of the polled drain's loop so that the polled
 * drain and the DMA producer run ONE resampler (ADR-0056: "the resampler
 * (unchanged) fills segments"); the arithmetic is character-for-character
 * R0447's.
 */
static am_audio_rpi4_sample_t rs_take(am_audio_rpi4_t *dev)
{
    am_audio_rpi4_sample_t s;
    uint32_t next = (dev->tail + 1u) & (AM_AUDIO_RPI4_RING_CAP - 1u);
    am_audio_rpi4_sample_t s0 = dev->buf[dev->tail];
    am_audio_rpi4_sample_t s1 = (next != dev->head) ? dev->buf[next] : s0;
    int32_t f = (int32_t)(dev->rs_frac & 0xFFFFu);

    s.left  = (int16_t)(s0.left  + (((int32_t)s1.left  - s0.left)  * f >> 16));
    s.right = (int16_t)(s0.right + (((int32_t)s1.right - s0.right) * f >> 16));
    dev->last = s;
    dev->rs_frac += dev->rs_step;
    while (dev->rs_frac >= 0x10000u && dev->tail != dev->head) {
        dev->tail = (dev->tail + 1u) & (AM_AUDIO_RPI4_RING_CAP - 1u);
        dev->rs_frac -= 0x10000u;
        dev->drained++;
    }
    return s;
}

/*
 * R0454 (ADR-0056 D7 step 4): clear the FIFO with init's spacing between
 * PWM register writes (the BERR precedent, R0438 boot 3) and PWM_CTL
 * written exactly as init writes it: CLRF1, then both channels enabled in
 * FIFO mode. Run after the chain's steps 1-3 (the engine quiesced), so no
 * word lands after CLRF and shifts the channels' alternation (8.6 FIF1).
 */
static void pwm_fifo_restart(void)
{
    pwm_delay();
#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_HPC();   /* R0546 B1-HANG, D10: before the PWM_CTL write (CLRF1) */
#endif
    MMIO32(PWM_CTL) = PWM_CTL_CLRF1;
    pwm_delay();
#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_HPC();   /* R0546 B1-HANG, D10: before the PWM_CTL write (the channels on) */
#endif
    MMIO32(PWM_CTL) = PWM_CTL_PWEN1 | PWM_CTL_USEF1
                    | PWM_CTL_PWEN2 | PWM_CTL_USEF2;
    pwm_delay();
#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_HPC();   /* R0546 B1-HANG, D10: before the PWM_STA write (BERR) */
#endif
    MMIO32(PWM_STA) = PWM_STA_BERR;
#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_HPC();   /* R0546 B1-HANG, D10: pwm_fifo_restart done */
#endif
}

/* ---- R0454: what the chain asks this device (am_pwm_dma_source_t) ---- */

/* D3: the first link waits until the ring holds TARGET_FILL. */
static int dma_prefill_ready(void *ctx)
{
    const am_audio_rpi4_t *dev = (const am_audio_rpi4_t *)ctx;

    return am_audio_rpi4_ring_fill(dev) >= AM_AUDIO_RPI4_TARGET_FILL;
}

/*
 * Can the ring deliver `npairs` output pairs through the resampler without
 * running dry? The n outputs advance the 16.16 position from rs_frac by
 * n x rs_step, so the last one reads ring sample floor((rs_frac + (n-1) x
 * rs_step) / 65536) and the batch consumes floor((rs_frac + n x rs_step) /
 * 65536) samples; requiring one more than that keeps every output of the
 * segment on a queued sample - the resampler's underrun branch is never
 * taken inside a segment (the chain's hold is the only underrun, D5).
 */
static int dma_can_fill(void *ctx, uint32_t npairs)
{
    const am_audio_rpi4_t *dev = (const am_audio_rpi4_t *)ctx;
    uint64_t need = (((uint64_t)dev->rs_frac
                      + (uint64_t)npairs * (uint64_t)dev->rs_step) >> 16) + 1u;

    return (uint64_t)am_audio_rpi4_ring_fill(dev) >= need;
}

/* Fill one segment: `npairs` pairs, each sample_to_pwm(right) then
 * sample_to_pwm(left) - today's word order (D2). */
static void dma_fill(void *ctx, uint32_t *words, uint32_t npairs)
{
    am_audio_rpi4_t *dev = (am_audio_rpi4_t *)ctx;
    uint32_t i;

    for (i = 0u; i < npairs; i++) {
        am_audio_rpi4_sample_t s;

        if (dev->tail == dev->head) {
            s = dev->last;         /* unreachable after dma_can_fill; counted if not */
            dev->underruns++;
        } else {
            s = rs_take(dev);
        }
        words[2u * i] = sample_to_pwm(s.right);
        words[2u * i + 1u] = sample_to_pwm(s.left);
    }
}

int am_audio_rpi4_init(am_audio_rpi4_t *dev, uint32_t dma_mask)
{
    uint32_t sel;
    uint32_t guard;
    uint64_t freq;
    am_pwm_dma_chain_t *chain;

    if (dev == NULL) {
        return 1;
    }

    /*
     * R0454 (ADR-0056 D7) re-initialisation, steps 1-2: the producer stops
     * (ready = 0: it returns at once) and a live chain is quiesced - PWM
     * DMAC.ENAB = 0, the bounded wait for DREQ_STOPS_DMA and no outstanding
     * write, CS.RESET - before anything below touches the clock or the PWM,
     * whose configuration then performs step 4 (CTL = 0, CLRF1, CTL). The
     * chain is the board's one (bound on the first call with the mask main.c
     * queried once); lap and millisecond ticks derive from the timer and
     * C-AO-R1's rate: one 16-pair lap is 16 x 487 x 2 / 54 MHz = 288.6 us.
     */
    dev->ready = 0;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(freq));
    chain = am_pwm_dma_rpi4_open(dma_mask,
                                 ((uint64_t)AM_PWM_DMA_HOLD_PAIRS * PWM_RANGE
                                  * AM_AUDIO_RPI4_CM_DIVI * freq) / AM_AUDIO_RPI4_OSC_HZ,
                                 freq / 1000u,
                                 sample_to_pwm(0), sample_to_pwm(0));
    am_pwm_dma_chain_stop(chain);
    dev->chain = chain;
    dev->dma = NULL;
    dev->dma_src.prefill_ready = dma_prefill_ready;
    dev->dma_src.can_fill = dma_can_fill;
    dev->dma_src.fill = dma_fill;
    dev->dma_src.ctx = dev;
    dev->fifo_full_seen = 0u;
    am_audio_rs_window_reset(&dev->rs);    /* ADR-0056 A2.2(3), A3.5 */
    dev->d8.valid = 0;
    dev->fifo_probe_ticks = 0u;
    dev->fifo_probe_method = 0;

    /* The ring and counters, zeroed - the producer/consumer start empty. */
    dev->head = 0u;
    dev->tail = 0u;
    dev->last.left = 0;
    dev->last.right = 0;
    dev->produced = 0u;
    dev->dropped = 0u;
    dev->drops_at_open = 0u;
    dev->drained = 0u;
    dev->underruns = 0u;
    dev->ready = 0;
    /* R0444 (ADR-0052 D3): the elastic controller starts idle and out of
     * measurement mode; the ring is empty, so fill == target is reached as
     * production begins. */
    dev->measurement_mode = 0;
    dev->elastic_drops = 0u;
    dev->elastic_dups = 0u;
    dev->rs_frac = 0u;                      /* R0447 */
    dev->rs_step = AM_AUDIO_RPI4_RS_STEP_ONE;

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

    /*
     * R0454 (ADR-0056 D7) steps 3-5: rewrite the chain, arm on H_init, the
     * pacing self-test (<= 5 ms), the prefill. On a failure the chain has
     * quiesced the engine (steps 1-3) and step 4 follows here; the device
     * then runs the polled drain, whose held `last` is 0 - H_init's own
     * sample_to_pwm(0). A chain that fell back earlier returns at once
     * (sticky); the restart is then redundant with the configuration just
     * written, and harmless.
     */
    if (am_pwm_dma_chain_arm(chain) == 0) {
        dev->dma = chain;
    } else {
        pwm_fifo_restart();
    }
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

/*
 * R0454 (ADR-0056): the producer on the DMA path. One timer read and one
 * PWM_STA sample per call (D7's cost), the gap and FIFO instruments (D8),
 * then the chain's work (am_pwm_dma_service: CS and CONBLK_AD read once,
 * the watchdog, the appends). If the chain fell back inside this call, step
 * 4 of D7's sequence runs here and the device is on the polled drain from
 * the next call, `last` being the last pair the resampler delivered. A dsb
 * on entry and on exit (D1; section 1.3's rule), because this reads the DMA
 * block and the PWM and runs inside the UART and mailbox polls.
 */
static void dma_produce(am_audio_rpi4_t *dev)
{
    uint64_t now;
    uint32_t sta;

    __asm__ volatile("dsb sy" ::: "memory");
    __asm__ volatile("mrs %0, cntpct_el0" : "=r"(now));
    if (dev->last_drain_t != 0u && (now - dev->last_drain_t) > dev->max_drain_gap) {
        dev->max_drain_gap = now - dev->last_drain_t;
    }
    dev->last_drain_t = now;
#ifdef AM_CORES_FLIP_DIAG_HOOK
    sta = FDW_RD32(PWM_STA);   /* R0546 B1-HANG, D10/D10R: the same read, its site before and its value after */
#else
    sta = MMIO32(PWM_STA);
#endif
    if ((sta & PWM_STA_EMPT1) != 0u) {
        dev->fifo_empty_drains++;
    }
    if ((sta & PWM_STA_FULL1) != 0u) {
        dev->fifo_full_seen++;
    }
    am_pwm_dma_service(dev->dma, &dev->dma_src, now);
    if (am_pwm_dma_failed(dev->dma)) {
        pwm_fifo_restart();   /* D7 step 4 */
        dev->dma = NULL;      /* step 5: the polled drain, sticky */
    }
    __asm__ volatile("dsb sy" ::: "memory");
}

void am_audio_rpi4_drain(am_audio_rpi4_t *dev)
{
    if (dev == NULL || !dev->ready) {
        return;
    }
    if (dev->dma != NULL) {
        dma_produce(dev);
        return;
    }
    {
        /* R0447 boot 10 - the starvation instrument (see the header). */
        uint64_t now;
#ifdef AM_CORES_FLIP_DIAG_HOOK
        FDW_HPC();   /* R0546 B1-HANG, D10: the polled drain entered */
#endif
        __asm__ volatile("mrs %0, cntpct_el0" : "=r"(now));
#ifdef AM_CORES_FLIP_DIAG_HOOK
        if ((FDW_RD32(PWM_STA) & PWM_STA_EMPT1) != 0u) {   /* R0546 B1-HANG, D10/D10R */
#else
        if ((MMIO32(PWM_STA) & PWM_STA_EMPT1) != 0u) {
#endif

            dev->fifo_empty_drains++;
        }
        if (dev->last_drain_t != 0u && (now - dev->last_drain_t) > dev->max_drain_gap) {
            dev->max_drain_gap = now - dev->last_drain_t;
        }
        dev->last_drain_t = now;
    }
    /* R0447: each output pair is read at a fractional position between the
     * two oldest ring samples (linear interpolation) and the position
     * advances by rs_step; rs_step = 1.0 consumes one ring sample per
     * output, 1.02 consumes 2 % more (the ring drains), 0.98 fewer (it
     * fills). The rate correction is therefore continuous - a slightly
     * stretched or squeezed waveform, never a dropped or repeated sample. */
#ifdef AM_CORES_FLIP_DIAG_HOOK
    while ((FDW_RD32(PWM_STA) & PWM_STA_FULL1) == 0u) {   /* R0546 B1-HANG, D10/D10R */
#else
    while ((MMIO32(PWM_STA) & PWM_STA_FULL1) == 0u) {
#endif
        am_audio_rpi4_sample_t s;

        if (dev->tail == dev->head) {
            s = dev->last;
            dev->underruns++;
        } else {
            s = rs_take(dev);   /* R0454: the same R0447 arithmetic, moved into rs_take */
        }
#ifdef AM_CORES_FLIP_DIAG_HOOK
        FDW_HPC();   /* R0546 B1-HANG, D10: before the PWM_FIF1 write */
#endif
        MMIO32(PWM_FIF1) = sample_to_pwm(s.right);
#ifdef AM_CORES_FLIP_DIAG_HOOK
        if ((FDW_RD32(PWM_STA) & PWM_STA_FULL1) != 0u) {   /* R0546 B1-HANG, D10/D10R */
#else
        if ((MMIO32(PWM_STA) & PWM_STA_FULL1) != 0u) {
#endif

            /* R0447 diagnostic: the FIFO filled between the two words of a
             * pair. The channels take FIFO words alternately, so from here
             * the words land in the wrong channel until the count realigns -
             * a candidate for the crackle Francesco hears. Counted; the cure
             * (a pair-safe or DMA delivery) is decided on the count. */
            dev->half_pairs++;
            break;
        }
#ifdef AM_CORES_FLIP_DIAG_HOOK
        FDW_HPC();   /* R0546 B1-HANG, D10: before the PWM_FIF1 write */
#endif
        MMIO32(PWM_FIF1) = sample_to_pwm(s.left);
        if (dev->tail == dev->head) {
            break;
        }
    }
#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_HPC();   /* R0546 B1-HANG, D10: the polled drain returns */
#endif
}

/* R0447 diagnostic: read-and-clear the PWM error/gap flags (GAPO1/2, WERR,
 * RERR, BERR) so a run's own gaps are visible. */
uint32_t am_audio_rpi4_pwm_flags_clear(void)
{
    uint32_t sta = MMIO32(PWM_STA);
    MMIO32(PWM_STA) = PWM_STA_CLEAR_ERRORS;
    return sta;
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
    dev->drops_at_open = 0u;
    dev->drained = 0u;
    dev->underruns = 0u;
    dev->elastic_drops = 0u;
    dev->elastic_dups = 0u;
    dev->half_pairs = 0u;
    dev->fifo_empty_drains = 0u;
    dev->max_drain_gap = 0u;
    dev->last_drain_t = 0u;
    /* R0454 (ADR-0056 D8). */
    dev->fifo_full_seen = 0u;
    am_audio_rs_window_reset(&dev->rs);    /* ADR-0056 A2.2(3), A3.5 */
    dev->d8.valid = 0;
    if (dev->chain != NULL) {
        am_pwm_dma_counters_reset(dev->chain);
    }
}

uint32_t am_audio_rpi4_queue_fill(am_audio_rpi4_t *dev)
{
    uint32_t fill;

    if (dev == NULL) {
        return 0u;
    }
    fill = am_audio_rpi4_ring_fill(dev);
    if (dev->dma != NULL) {
        fill += am_pwm_dma_queued_pairs(dev->dma);
    }
    return fill;
}

void am_audio_rpi4_window_open(am_audio_rpi4_t *dev)
{
    if (dev == NULL) {
        return;
    }
    (void)am_audio_rpi4_pwm_flags_clear();   /* D8: "Read and clear STA after the prime" */
    dev->fifo_empty_drains = 0u;
    dev->fifo_full_seen = 0u;
    dev->max_drain_gap = 0u;
    am_audio_rs_window_reset(&dev->rs);    /* ADR-0056 A2.2(3), A3.5 */
    /* A3.5: `dropped` is cumulative from reset_counters, so the window's
     * own drops are the difference from here (the snapshot takes it). */
    dev->drops_at_open = dev->dropped;
    if (dev->chain != NULL) {
        am_pwm_dma_counters_reset(dev->chain);
    }
}

void am_audio_rpi4_window_snapshot(am_audio_rpi4_t *dev)
{
    const am_pwm_dma_chain_t *c;

    if (dev == NULL) {
        return;
    }
    c = dev->chain;
    dev->d8.dma = (dev->dma != NULL) ? 1 : 0;
    dev->d8.dma_hold_episodes = (c != NULL) ? c->cnt.hold_episodes : 0u;
    dev->d8.dma_late_links = (c != NULL) ? c->cnt.late_links : 0u;
    dev->d8.min_fresh_segments = (c != NULL) ? c->cnt.min_fresh : 0xFFFFFFFFu;
    dev->d8.ring_short = (c != NULL) ? c->cnt.ring_short : 0u;
    dev->d8.dma_errors = (c != NULL) ? c->cnt.errors : 0u;
    dev->d8.dma_stalls = (c != NULL) ? c->cnt.stalls : 0u;
    dev->d8.dma_fallbacks = (c != NULL) ? c->cnt.fallbacks : 0u;
    dev->d8.max_producer_gap = dev->max_drain_gap;
    dev->d8.fifo_empty_seen = dev->fifo_empty_drains;
    dev->d8.fifo_full_seen = dev->fifo_full_seen;
    am_audio_rs_window_snapshot(&dev->rs, &dev->d8.rs);
    dev->d8.window_drops = dev->dropped - dev->drops_at_open;
    dev->d8.final_fill = am_audio_rpi4_queue_fill(dev);
    dev->d8.pwm_sta = am_audio_rpi4_pwm_flags_clear();   /* D8: read again at the run's end */
    dev->d8.valid = 1;
}

/* Generic-timer helpers for the D8.10 probe's bounded waits. */
static uint64_t probe_now(void)
{
    uint64_t v;

    __asm__ volatile("mrs %0, cntpct_el0" : "=r"(v));
    return v;
}

int am_audio_rpi4_fifo_depth_probe(am_audio_rpi4_t *dev)
{
    uint64_t freq;
    uint64_t t0 = 0u;
    uint64_t deadline;
    int method = 0;

    if (dev == NULL || !dev->ready) {
        return 0;
    }
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(freq));
    __asm__ volatile("dsb sy" ::: "memory");
    dev->fifo_probe_ticks = 0u;

    if (dev->dma != NULL) {
        /* D8.10 as written: the FIFO full under the DREQ-paced refill, then
         * ENAB = 0 and time until EMPT1. */
        deadline = probe_now() + freq / 1000u;
        while ((MMIO32(PWM_STA) & PWM_STA_FULL1) == 0u && probe_now() < deadline) {
            /* spin: a HAL-owned bounded wait */
        }
        if ((MMIO32(PWM_STA) & PWM_STA_FULL1) != 0u) {
            t0 = probe_now();
            am_pwm_dma_rpi4_dreq_disable();
            method = 1;
        }
    }
    if (method == 1) {
        deadline = t0 + freq / 200u;   /* 5 ms: 8.7x the expected 577 us */
        while ((MMIO32(PWM_STA) & PWM_STA_EMPT1) == 0u && probe_now() < deadline) {
            /* spin */
        }
        if ((MMIO32(PWM_STA) & PWM_STA_EMPT1) != 0u) {
            dev->fifo_probe_ticks = probe_now() - t0;
        } else {
            method = 0;
        }
    }
    /* The stream stops here: the chain is quiesced (steps 1-3). */
    if (dev->dma != NULL) {
        am_pwm_dma_chain_stop(dev->dma);
        dev->dma = NULL;
    }
    if (method == 0 && dev->fifo_probe_ticks == 0u) {
        /* Method 2 (JUDGEMENT CALL, gate3_notes): FULL1 was never reached
         * under the DMA, or the path is polled. Fill the FIFO from the core
         * with the last delivered pair until FULL1 (bounded: the FIFO holds
         * 64 words; 256 writes is 4x), then time until EMPT1 as above. */
        uint32_t w;

        pwm_fifo_restart();
        for (w = 0u; w < 256u && (MMIO32(PWM_STA) & PWM_STA_FULL1) == 0u; w++) {
            MMIO32(PWM_FIF1) = ((w & 1u) == 0u) ? sample_to_pwm(dev->last.right)
                                                : sample_to_pwm(dev->last.left);
        }
        if ((MMIO32(PWM_STA) & PWM_STA_FULL1) != 0u) {
            t0 = probe_now();
            deadline = t0 + freq / 200u;
            while ((MMIO32(PWM_STA) & PWM_STA_EMPT1) == 0u && probe_now() < deadline) {
                /* spin */
            }
            if ((MMIO32(PWM_STA) & PWM_STA_EMPT1) != 0u) {
                dev->fifo_probe_ticks = probe_now() - t0;
                method = 2;
            }
        }
    }
    dev->fifo_probe_method = method;
    dev->ready = 0;   /* the device is stopped until the next init */
    __asm__ volatile("dsb sy" ::: "memory");
    return method;
}

void am_audio_rpi4_set_measurement_mode(am_audio_rpi4_t *dev, int on)
{
    if (dev == NULL) {
        return;
    }
    dev->measurement_mode = on ? 1 : 0;
}

/*
 * R0444 (ADR-0052 D3): the elastic controller, one call per field: a SLOW
 * tracking loop that steers the output queue toward
 * AM_AUDIO_RPI4_TARGET_FILL. *[R0454, ADR-0056 D6: this comment described
 * R0444's one-sample-per-field drop/duplicate law with a deadband; R0447
 * replaced that law with the resample step below and nothing used the
 * deadband since. Corrected here.]* Its input is THE WHOLE OUTPUT QUEUE
 * (am_audio_rpi4_queue_fill: the ring plus the DMA chain's queued pairs,
 * read by D6's protocol - smooth at the output rate, where the ring alone
 * would carry a 256-sample sawtooth at 4.6 ms, sampled once per field, the
 * modulation ANNEX A.3 warns of). DMA pairs are counted as ring samples;
 * they differ by rs_step, a quasi-static offset of about 1 sample at the
 * measured steady state and at most about 41 at the clamp (D6).
 *
 * CONCURRENCY NOTE (honest disclosure, 7.2): the controller writes only
 * rs_step; the ring's indices are the tap's (head) and the drain/producer's
 * (tail). Today all of them run on Core 0 in one loop; a multicore build
 * would move rs_step's writer to the consumer's context (ADR-0046 R2).
 */
void am_audio_rpi4_elastic_field(am_audio_rpi4_t *dev)
{
    uint32_t fill;
    int32_t err;
    int32_t dev_step;

    if (dev == NULL || !dev->ready) {
        return;
    }
    fill = am_audio_rpi4_queue_fill(dev);   /* R0454: the whole queue (D6) */
    /* R0447: proportional control of the RESAMPLE STEP, once per field.
     * err = fill - target (samples); step = 1.0 + err * 0.64/65536, i.e.
     * +-2 % at +-2048 (a full or empty ring), clamped there. The ring
     * settles where the step equals the production/consumption rate ratio:
     * for the board's 0.12 % slow PWM that is ~120 samples under target -
     * a stable offset, corrected continuously, never by a discontinuity.
     * In measurement mode (throttle OFF, the machine running ~1.2x) the
     * producer drops on overrun as before (N1); the step is still set, and
     * simply saturates at +2 %. */
    err = (int32_t)fill - (int32_t)AM_AUDIO_RPI4_TARGET_FILL;
    dev_step = (err * 41) / 64;                     /* 0.64 per sample */
    if (dev_step > (int32_t)AM_AUDIO_RPI4_RS_STEP_MAX_DEV) {
        dev_step = (int32_t)AM_AUDIO_RPI4_RS_STEP_MAX_DEV;
    } else if (dev_step < -(int32_t)AM_AUDIO_RPI4_RS_STEP_MAX_DEV) {
        dev_step = -(int32_t)AM_AUDIO_RPI4_RS_STEP_MAX_DEV;
    }
    dev->rs_step = (uint32_t)((int32_t)AM_AUDIO_RPI4_RS_STEP_ONE + dev_step);
    /* R0454 (ADR-0056 D8, A2.2(3), A3.5): the step's range from the prime
     * and from 250 fields after it, the end-of-run step, the mean - and
     * the FILL this call sampled, which the governor's lead then refers to
     * the field's deadline (am_audio_rpi4_field_lead). */
    am_audio_rs_window_field(&dev->rs, dev->rs_step, fill);
}

/* ADR-0056 A3.5: see am_audio_rpi4.h. Pure bookkeeping - the governor has
 * already read the timer; nothing here touches a register. */
void am_audio_rpi4_field_lead(am_audio_rpi4_t *dev, int32_t lead_us)
{
    if (dev == NULL || !dev->ready) {
        return;
    }
    am_audio_rs_window_lead(&dev->rs, lead_us);
}
