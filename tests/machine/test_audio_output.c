/*
 * test_audio_output.c
 *
 * Host-Side Automated Validation for R0437 - Platform Output: Paula's
 * AUDIO OUTPUT REPRESENTATION (ADR-0045, RATIFIED by Francesco in
 * advance; Gate 2 attempt 3 PASS WITH CONDITIONS, C1 applied). Same
 * tiny, dependency-free [PASS]/[FAIL] style as every other suite here.
 *
 * WHAT IS UNDER TEST. ADR-0029 built Paula's four audio state machines
 * but stopped at the DAC - aud_outbuf and aud_vol were STORED AND NOT
 * CONSUMED. R0437 completes the machine-side output representation: the
 * penhi-selected signed sample byte (aud_outsample) stored at two arc
 * instants, and am_chipset_audio_output(), which multiplies it by the
 * volume READ LIVE from AUDxVOL and reports the fixed stereo side. This
 * suite asserts, against the ADR's own oracles:
 *
 *   D1/D3 byte selection - HIGH byte first (state 010), LOW byte second
 *                          (state 011), selected from aud_outbuf, tied
 *                          to node02D9's own sinewave samples.
 *   D2    volume math     - out = signed_byte x clamp(AUDxVOL,0..64) at
 *                          0/16/32/48/64 (node00DC), positive AND
 *                          negative bytes (signedness, node00D7).
 *   D4    stereo sides    - SRC-4: 0,3 = LEFT; 1,2 = RIGHT (node00D9 as
 *                          adjudicated on Historical Fidelity).
 *   D2/D3 the LIVE read   - a mid-playback AUDxVOL write is seen by the
 *                          accessor WITHOUT a DMA restart (O-3, the
 *                          deep-investigation finding: volcntrld is the
 *                          counter phase-reset, not a value latch).
 *   C2    reset silence   - a reset machine reports 0 on every channel.
 *   C4    determinism     - two instances driven identically are
 *                          whole-machine equal, aud_outsample included.
 *         a GOLDEN         - the accessor's output across a known
 *                          waveform + a volume ramp reproduces byte for
 *                          byte (generated from the completed engine;
 *                          aud_outsample is new state, C4).
 *
 * THE ORACLES, none of them this implementation:
 *   1. ADR-0045 D1-D4 and the AHRM nodes it cites (node00DA byte order,
 *      node00D7 the 8-bit signed DAC, node00DC/node0017 the 65-level
 *      volume, node00D9 the stereo sides).
 *   2. node02D9's own sinewave.asm samples (0, 90, 127, 90, 0, -90,
 *      -127, -90), the same the R0413 suite plays.
 *   3. Arithmetic on the byte and the volume, written here, not read
 *      out of the engine.
 *
 * NO EXTERNAL ORACLE covers any of this: SingleStepTests and MCL68 are
 * CPU-only and never touch Paula. Disclosed per R0402 S-6's precedent.
 *
 * R0519 (ADR-0067 D1, R-PA2) RETIRES THE ACCESSOR for the new machine: its
 * clamp and side map moved, verbatim, into Paula's output process
 * (src/machine/am_paula.c), which reads the eight raw values the bus
 * records at each cadence clock (am_chipset_audio_inputs) and outputs only
 * the FILTERED stereo mix - the per-channel product is no longer observable
 * as such. The assertions stay where they live, re-homed in two halves:
 * groups 1-5 and 7 read the chipset half through audio_output() below - the
 * inputs from am_chipset_audio_inputs, the product and the side from ADR-0045
 * D2/D4 transcribed here (the oracle, as oracle 3 already was) - so the
 * golden still proves the byte selection and the live volume read byte for
 * byte; and group 8 (new) proves the MOVED arithmetic end to end: Paula's
 * settled output for held inputs equals the products summed by side (the
 * filter's DC gain is one, ADR-0045 A1).
 *
 * PAL IS THE PROFILE (am_machine_init's own): 227 CCK per line.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_timing.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int g_failures = 0;

#define CHECK(cond, message) \
    do { \
        if (cond) { \
            printf("  [PASS] %s\n", message); \
        } else { \
            printf("  [FAIL] %s\n", message); \
            g_failures++; \
        } \
    } while (0)

static am_machine_t g_m;

/* ------------------------------------------------------------------ *
 * Register addresses / helpers, the R0413 suite's own idiom.
 * ------------------------------------------------------------------ */
#define SINE_DATA     0x00002000u
#define COPPER_PARK   0x00002800u

static void chip_write(am_machine_t *m, uint8_t sel, uint16_t value)
{
    (void)am_chipset_custom_write(&m->chipset, sel, value);
}

static am_status_t compose(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init(m);
}

static void put(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

static int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}

/*
 * R0519 (ADR-0067 D1): the per-channel view the retired accessor returned,
 * composed from the chipset's inputs (am_chipset_audio_inputs - the live
 * aud_outsample[x] and the RAW aud_vol[x]) and ADR-0045 D2/D4 transcribed:
 * out = byte x min(vol & 0x7F, 64), sides 0,3 LEFT and 1,2 RIGHT. Paula's
 * moved copy of the same arithmetic is proved by group 8.
 */
static am_status_t audio_output(const am_chipset_t *chipset, am_chipset_audio_output_t *out)
{
    static const uint8_t side[4] = {
        (uint8_t)AM_AUDIO_SIDE_LEFT, (uint8_t)AM_AUDIO_SIDE_RIGHT,
        (uint8_t)AM_AUDIO_SIDE_RIGHT, (uint8_t)AM_AUDIO_SIDE_LEFT
    };
    int8_t os[4];
    uint16_t vol[4];
    am_status_t st;
    unsigned x;

    if (out == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    st = am_chipset_audio_inputs(chipset, os, vol);
    if (st != AM_OK) {
        return st;
    }
    for (x = 0u; x < 4u; x++) {
        uint16_t masked = (uint16_t)(vol[x] & 0x7Fu);
        int v = (masked > 64u) ? 64 : (int)masked;
        out->sample[x] = (int16_t)((int)os[x] * v);
        out->side[x] = side[x];
    }
    return AM_OK;
}

/* The Copper parked on a WAIT that never wakes (R0411 idiom): a Copper
 * running from PC 0 could reach the very registers under test. */
static void park_the_copper(am_machine_t *m)
{
    put(m, COPPER_PARK, 0xFFFFu);
    put(m, COPPER_PARK + 2u, 0xFFFEu);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_PARK & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
}

static void set_location(am_machine_t *m, unsigned x, uint32_t address)
{
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 6u * x),
               (uint16_t)((address >> 16) & 0x0007u));
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCL + 6u * x),
               (uint16_t)(address & 0xFFFEu));
}

static void set_channel(am_machine_t *m, unsigned x, uint32_t lc,
                        uint16_t len, uint16_t per, uint16_t vol)
{
    set_location(m, x, lc);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LEN + 6u * x), len);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0PER + 6u * x), per);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0VOL + 6u * x), vol);
}

static void set_vol(am_machine_t *m, unsigned x, uint16_t vol)
{
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0VOL + 6u * x), vol);
}

static void enable_audio(am_machine_t *m, unsigned x)
{
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(0x8000u | 0x0200u | (uint16_t)(1u << x)));
}

/* node02D9's own eight samples, two per word, "stored in byte address
 * order" (node00DA): 0, 90, 127, 90, 0, -90, -127, -90. */
static const uint16_t k_sinewave[4] = { 0x005Au, 0x7F5Au, 0x00A6u, 0x81A6u };

static void lay_out_sinewave(am_machine_t *m)
{
    unsigned i;
    for (i = 0u; i < 4u; i++) {
        put(m, SINE_DATA + 2u * i, k_sinewave[i]);
    }
}

/* ================================================================== *
 * GROUP 1 - BYTE SELECTION (D1/D3): high byte first, low byte second,
 * selected from aud_outbuf, tied to node02D9's samples.
 * ================================================================== */
static void test_group1_byte_selection(void)
{
    unsigned i;
    int invariant_ok = 1;
    /* the distinct (high, low) pairs we expect to see, in order, once
     * the block is running: word1 (127,90), word2 (0,-90), word3
     * (-127,-90), then word0 as the block repeats (0,90). */
    static const int8_t want_hi[4] = { 127, 0, -127, 0 };
    static const int8_t want_lo[4] = { 90, -90, -90, 90 };
    unsigned seen = 0u;
    int8_t last_hi = 0;

    printf("test_group1_byte_selection\n");

    (void)compose(&g_m);
    park_the_copper(&g_m);
    lay_out_sinewave(&g_m);
    set_channel(&g_m, 0u, SINE_DATA, 4u, 447u, 64u);
    enable_audio(&g_m, 0u);

    /* Twelve word periods is ample for three passes of a 4-word block. */
    for (i = 0u; i < 12u * 2u * 447u; i++) {
        uint8_t st;
        int16_t high, low;

        if (!elapse(&g_m, 1u)) {
            invariant_ok = 0;
            break;
        }
        st = g_m.chipset.aud_state[0];
        high = (int16_t)(int8_t)(g_m.chipset.aud_outbuf[0] >> 8);
        low = (int16_t)(int8_t)(g_m.chipset.aud_outbuf[0] & 0xFFu);

        if (st == (uint8_t)AM_CHIPSET_AUD_OUT_HI) {
            if ((int16_t)g_m.chipset.aud_outsample[0] != high) {
                invariant_ok = 0;
            }
            last_hi = (int8_t)high;
        } else if (st == (uint8_t)AM_CHIPSET_AUD_OUT_LO) {
            if ((int16_t)g_m.chipset.aud_outsample[0] != low) {
                invariant_ok = 0;
            }
            /* a (high, low) pair completes at the low byte; advance
             * through node02D9's expected order exactly once per pair. */
            if (seen < 4u && last_hi == want_hi[seen]
                    && (int8_t)low == want_lo[seen]) {
                seen++;
            }
        }
    }

    CHECK(invariant_ok,
          "*** at EVERY colour clock: state 010 (penhi) => aud_outsample is the "
          "aud_outbuf HIGH byte; state 011 (/penhi) => the LOW byte - byte "
          "selected from aud_outbuf, never from aud_state mid-arc (D1/D3/C7)");
    CHECK(seen == 4u,
          "*** the samples come out in node02D9's order: (127,90), (0,-90), "
          "(-127,-90), (0,90) - high byte then low byte, node00DA's byte "
          "address order through the model's big-endian chip read (D1)");
}

/* ================================================================== *
 * GROUP 2 - VOLUME MATH (D2): out = signed_byte x clamp(AUDxVOL,0..64),
 * at 0/16/32/48/64 (node00DC Table 5-2), positive AND negative bytes.
 *
 * Direct mode gives a KNOWN held byte with no timing: writing AUDxDAT
 * with the channel idle, DMA off and no interrupt pending fires Figure
 * 5-8's 000->010 arc (ADR-0029 D2's last row), loading aud_outbuf and
 * storing the HIGH byte as aud_outsample. The byte is then a constant we
 * chose, not a value read from the engine.
 * ================================================================== */
static void expect_volume_curve(unsigned x, int8_t byte, const char *label)
{
    static const uint16_t vols[5] = { 0u, 16u, 32u, 48u, 64u };
    unsigned i;
    int ok = 1;
    char msg[256];

    for (i = 0u; i < 5u; i++) {
        am_chipset_audio_output_t out;
        int32_t want = (int32_t)byte * (int32_t)vols[i];

        set_vol(&g_m, x, vols[i]);   /* costs no machine time - read LIVE */
        if (audio_output(&g_m.chipset, &out) != AM_OK) {
            ok = 0;
            break;
        }
        if ((int32_t)out.sample[x] != want) {
            ok = 0;
        }
    }
    (void)snprintf(msg, sizeof(msg),
                   "*** %s: out = %d x {0,16,32,48,64} = {0, %d, %d, %d, %d} "
                   "- volume linear in amplitude, node00DC Table 5-2 (D2)",
                   label, (int)byte, (int)byte * 16, (int)byte * 32,
                   (int)byte * 48, (int)byte * 64);
    CHECK(ok, msg);
}

static void test_group2_volume_math(void)
{
    am_chipset_audio_output_t out;

    printf("test_group2_volume_math\n");

    /* positive byte: AUD0DAT high byte $7F = +127 */
    (void)compose(&g_m);
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD0DAT, 0x7F5Au);
    CHECK(audio_output(&g_m.chipset, &out) == AM_OK
              && (int)g_m.chipset.aud_outsample[0] == 127,
          "direct-mode AUD0DAT $7F5A loads the high byte $7F = +127 as the "
          "selected sample (node00DA/D1)");
    expect_volume_curve(0u, 127, "positive sample +127");

    /* negative byte: AUD1DAT high byte $81 = -127 (signedness, node00D7) */
    (void)compose(&g_m);
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD1DAT, 0x81A6u);
    CHECK((int)g_m.chipset.aud_outsample[1] == -127,
          "direct-mode AUD1DAT $81A6 loads the high byte $81 = -127 - the DAC "
          "is 8-bit SIGNED two's complement (node00D7)");
    expect_volume_curve(1u, -127, "negative sample -127");

    /* the clamp == the bit-6 decode (No Magic): AUDxVOL is stored WHOLE
     * and RAW; a value with bit 6 set (>=64) decodes to 64, and bits
     * above bit 6 are ignored - min(v & 0x7F, 64). */
    (void)compose(&g_m);
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD0DAT, 0x7F5Au);   /* +127 */
    set_vol(&g_m, 0u, 0x0040u);   /* bit 6 set => 64 */
    (void)audio_output(&g_m.chipset, &out);
    CHECK(out.sample[0] == (int16_t)(127 * 64),
          "AUDxVOL bit 6 forces maximum: $40 decodes to 64 (node0017), so "
          "+127 x 64 = 8128");
    set_vol(&g_m, 0u, 0x007Fu);   /* $7F = bit6 + 63 => clamps to 64 */
    (void)audio_output(&g_m.chipset, &out);
    CHECK(out.sample[0] == (int16_t)(127 * 64),
          "clamp == decode: $7F (bit 6 set) clamps to 64, NOT 63+64 - "
          "min(v & 0x7F, 64) equals node0017's bit-6 encoding for every input");
    set_vol(&g_m, 0u, 0xFFC0u);   /* stray high bits above bit 6 ignored */
    (void)audio_output(&g_m.chipset, &out);
    CHECK(out.sample[0] == (int16_t)(127 * 64),
          "bits above bit 6 are ignored by the 6-bit register decode (node0017)");

    /* full-scale range check: -128 x 64 = -8192, the low bound */
    (void)compose(&g_m);
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD0DAT, 0x805Au);   /* high byte $80 = -128 */
    set_vol(&g_m, 0u, 64u);
    (void)audio_output(&g_m.chipset, &out);
    CHECK((int)g_m.chipset.aud_outsample[0] == -128
              && out.sample[0] == (int16_t)(-8192),
          "full range: -128 x 64 = -8192, the signed-16 low bound; +127 x 64 "
          "= +8128 the high bound - the product cannot overflow int16 (D2, no "
          "saturation)");
}

/* ================================================================== *
 * GROUP 3 - STEREO SIDES (D4, SRC-4): 0,3 = LEFT; 1,2 = RIGHT.
 * ================================================================== */
static void test_group3_stereo_sides(void)
{
    am_chipset_audio_output_t out;

    printf("test_group3_stereo_sides\n");

    (void)compose(&g_m);
    park_the_copper(&g_m);
    (void)audio_output(&g_m.chipset, &out);

    CHECK(out.side[0] == (uint8_t)AM_AUDIO_SIDE_LEFT,
          "*** SRC-4: channel 0 -> LEFT (printed HRM 1e p.136 + real hardware, "
          "node00D9; the web edition's R-L-L-R is the recorded error)");
    CHECK(out.side[1] == (uint8_t)AM_AUDIO_SIDE_RIGHT,
          "*** SRC-4: channel 1 -> RIGHT");
    CHECK(out.side[2] == (uint8_t)AM_AUDIO_SIDE_RIGHT,
          "*** SRC-4: channel 2 -> RIGHT");
    CHECK(out.side[3] == (uint8_t)AM_AUDIO_SIDE_LEFT,
          "*** SRC-4: channel 3 -> LEFT");
    CHECK(AM_AUDIO_SIDE_LEFT == 0 && AM_AUDIO_SIDE_RIGHT == 1,
          "the side is a FIXED map a later mixing/sink release consumes and "
          "must NOT re-decide (ADR-0029)");
}

/* ================================================================== *
 * GROUP 4 - THE LIVE READ (D2/D3, O-3): a mid-playback AUDxVOL write is
 * seen by the accessor WITHOUT a DMA restart. This is the one thing the
 * deep investigation turns on - volcntrld is the counter phase-reset,
 * not a value latch, so the value is read live.
 * ================================================================== */
static void test_group4_live_read(void)
{
    am_chipset_audio_output_t before, after;
    uint8_t  state_pre, state_post;
    uint32_t ptr_pre, ptr_post;
    uint16_t outbuf_pre, outbuf_post;
    int8_t   sample_pre, sample_post;
    int16_t  want_before, want_after;

    printf("test_group4_live_read_no_dma_restart\n");

    (void)compose(&g_m);
    park_the_copper(&g_m);
    lay_out_sinewave(&g_m);
    set_channel(&g_m, 0u, SINE_DATA, 4u, 447u, 64u);
    enable_audio(&g_m, 0u);

    /* run into steady DMA playback (well past the first word period) */
    if (!elapse(&g_m, 3u * 2u * 447u)) {
        CHECK(0, "steady-playback drive");
        return;
    }

    /* capture the instant BEFORE the volume write */
    state_pre = g_m.chipset.aud_state[0];
    ptr_pre = g_m.chipset.aud_ptr[0];
    outbuf_pre = g_m.chipset.aud_outbuf[0];
    sample_pre = g_m.chipset.aud_outsample[0];
    (void)audio_output(&g_m.chipset, &before);
    want_before = (int16_t)((int)sample_pre * 64);

    CHECK(before.sample[0] == want_before,
          "steady playback at VOL 64: the accessor reports the held byte x 64");

    /* the mid-playback write - NO machine time elapses, so no arc fires,
     * no DMA is restarted, no fetch happens. */
    set_vol(&g_m, 0u, 32u);

    state_post = g_m.chipset.aud_state[0];
    ptr_post = g_m.chipset.aud_ptr[0];
    outbuf_post = g_m.chipset.aud_outbuf[0];
    sample_post = g_m.chipset.aud_outsample[0];
    (void)audio_output(&g_m.chipset, &after);
    want_after = (int16_t)((int)sample_pre * 32);

    CHECK(after.sample[0] == want_after && want_after != want_before,
          "*** the AUDxVOL write to 32 is seen by the accessor IMMEDIATELY: "
          "the held byte x 32 - HALF the amplitude, no DMA restart needed "
          "(D2/D3, the live read; node00E7 tremolo, RKM node0035 ADCMD_PERVOL)");
    CHECK(state_post == state_pre
              && ptr_post == ptr_pre
              && outbuf_post == outbuf_pre
              && sample_post == sample_pre,
          "*** and it disturbs NOTHING: aud_state, aud_ptr, aud_outbuf and "
          "aud_outsample are all unchanged across the volume write - the byte "
          "is not re-stored and the state machine did not move (volcntrld is "
          "the counter phase-reset, not a value latch)");

    /* volume 0 mid-playback silences without stopping DMA */
    set_vol(&g_m, 0u, 0u);
    (void)audio_output(&g_m.chipset, &after);
    CHECK(after.sample[0] == 0
              && g_m.chipset.aud_state[0] == state_pre,
          "AUDxVOL 0 mid-playback silences the channel (the tracker idiom) with "
          "the state machine still running - never a forced zero from the "
          "accessor, the volume simply reads 0 (C6)");
}

/* ================================================================== *
 * GROUP 5 - RESET SILENCE (C2) and accessor contract.
 * ================================================================== */
static void test_group5_reset_and_contract(void)
{
    am_chipset_audio_output_t out;
    unsigned x;
    int all_zero = 1;
    am_chipset_t bare;

    printf("test_group5_reset_silence_and_contract\n");

    (void)compose(&g_m);
    if (audio_output(&g_m.chipset, &out) != AM_OK) {
        all_zero = 0;
    }
    for (x = 0u; x < 4u; x++) {
        if (out.sample[x] != 0 || g_m.chipset.aud_outsample[x] != 0) {
            all_zero = 0;
        }
    }
    CHECK(all_zero,
          "*** a freshly reset machine reports SILENCE: aud_outsample zero on "
          "every channel, accessor sample 0 (C2)");

    /* re-reset a running machine and confirm the byte clears */
    lay_out_sinewave(&g_m);
    set_channel(&g_m, 0u, SINE_DATA, 4u, 447u, 64u);
    enable_audio(&g_m, 0u);
    (void)elapse(&g_m, 2u * 2u * 447u);
    CHECK(g_m.chipset.aud_outsample[0] != 0,
          "a playing channel has a non-zero selected byte");
    (void)am_chipset_reset(&g_m.chipset);
    CHECK(g_m.chipset.aud_outsample[0] == 0
              && g_m.chipset.aud_outsample[1] == 0
              && g_m.chipset.aud_outsample[2] == 0
              && g_m.chipset.aud_outsample[3] == 0,
          "am_chipset_reset zeroes aud_outsample on every channel (C2, the "
          "explicit reset line - reset may not memset)");

    /* argument validation, the am_chipset_display_line contract - R0519:
     * carried by am_chipset_audio_inputs, the accessor's successor as the
     * chipset's audio read (ADR-0067 D2) */
    {
        int8_t os[4];
        uint16_t vol[4];
        CHECK(am_chipset_audio_inputs(NULL, os, vol) == AM_ERROR_INVALID_ARGUMENT,
              "am_chipset_audio_inputs(NULL, ...) is rejected");
        CHECK(am_chipset_audio_inputs(&g_m.chipset, NULL, vol) == AM_ERROR_INVALID_ARGUMENT
                  && am_chipset_audio_inputs(&g_m.chipset, os, NULL) == AM_ERROR_INVALID_ARGUMENT,
              "am_chipset_audio_inputs(chipset, NULL, ...) is rejected, either array");
        memset(&bare, 0, sizeof(bare));   /* initialized == 0 */
        CHECK(am_chipset_audio_inputs(&bare, os, vol) == AM_ERROR_NOT_INITIALIZED,
              "am_chipset_audio_inputs on an uninitialised chipset is rejected");
        (void)out;
    }
}

/* ================================================================== *
 * GROUP 6 - DETERMINISM (C4): two instances driven identically are
 * whole-machine equal, aud_outsample covered by the chipset memcmp.
 * ================================================================== */
static am_machine_t g_a, g_b;

static void drive_scenario(am_machine_t *m)
{
    park_the_copper(m);
    lay_out_sinewave(m);
    set_channel(m, 0u, SINE_DATA, 4u, 447u, 64u);
    enable_audio(m, 0u);
    (void)elapse(m, 5u * 447u);
    set_vol(m, 0u, 32u);          /* a live volume change on the way */
    (void)elapse(m, 5u * 447u);
}

static void test_group6_determinism(void)
{
    int equal;

    printf("test_group6_determinism\n");

    (void)compose(&g_a);
    (void)compose(&g_b);
    drive_scenario(&g_a);
    drive_scenario(&g_b);

    equal = (am_chipset_state_equal(&g_a.chipset, &g_b.chipset));
    CHECK(equal,
          "*** two instances driven identically are whole-chipset equal - the "
          "new aud_outsample[4] is covered by the same memcmp that covers all "
          "of ADR-0029's fields, no determinism plumbing added (C5)");
    CHECK(g_a.chipset.aud_outsample[0] == g_b.chipset.aud_outsample[0],
          "and the two instances store the SAME selected byte (C4: the "
          "cross-instance memcmp is unaffected by the new field)");
    CHECK(am_paula_state_equal(&g_a.paula, &g_b.paula),
          "R0519: and their output stages' filter state is equal (it left the "
          "chipset for am_paula_t, ADR-0067 D5)");
}

/* ================================================================== *
 * GROUP 8 - R0519 (ADR-0067 D1): THE MOVED ARITHMETIC, END TO END. Paula's
 * output process applies ADR-0045 D2's clamp and D4's side map to each TAP
 * entry, mixes and filters. Its filter has unity DC gain (ADR-0045 A1), so
 * for inputs held constant the output SETTLES on the products summed by
 * side - exactly, on the shipped coefficients, by tap 60 for a full-scale
 * step. Each case feeds 400 identical TAPs to a fresh Paula (one record per
 * tap) and compares the last sample with arithmetic written here.
 * ================================================================== */
static am_den_record_t g_rec8;

static int paula_settled(const int8_t os[4], const uint16_t vol[4], int16_t *l, int16_t *r)
{
    static am_paula_t p;
    am_pa_sample_t s;
    unsigned i;

    if (am_paula_init(&p) != AM_OK) {
        return 0;
    }
    for (i = 0u; i < 400u; i++) {
        am_den_record_open(&g_rec8, p.cursor.serial, 0u, 0u, 0u);
        if (am_paula_test_append(&g_rec8, (uint8_t)AM_PA_KIND_TAP, 0u, os, vol) != AM_OK) {
            return 0;
        }
        am_den_record_close(&g_rec8);
        if (am_paula_process(&p, &g_rec8, g_rec8.pa_n, 1u) != AM_OK) {
            return 0;
        }
    }
    if (!am_paula_sample_at(&p, p.samples_produced - 1u, &s)) {
        return 0;
    }
    *l = s.left;
    *r = s.right;
    return 1;
}

static void test_group8_paula_moved_arithmetic(void)
{
    static const struct {
        int8_t os[4];
        uint16_t vol[4];
        int16_t left, right;
        const char *what;
    } c[] = {
        { { 127, 0, 0, 0 }, { 0x0040u, 0, 0, 0 },  127 * 64, 0,
          "*** +127 at AUD0VOL $40 settles LEFT at 8128: bit 6 forces 64 (node0017), channel 0 is LEFT" },
        { { 127, 0, 0, 0 }, { 0x007Fu, 0, 0, 0 },  127 * 64, 0,
          "*** +127 at $7F settles at 8128: the clamp min(v & 0x7F, 64), not 63 + 64" },
        { { 127, 0, 0, 0 }, { 0xFFC0u, 0, 0, 0 },  127 * 64, 0,
          "*** +127 at $FFC0 settles at 8128: bits above bit 6 are ignored" },
        { { 127, 0, 0, 0 }, { 32u, 0, 0, 0 },      127 * 32, 0,
          "+127 at 32 settles at 4064: the volume is linear in amplitude (node00DC)" },
        { { -128, 0, 0, 0 }, { 64u, 0, 0, 0 },     -8192, 0,
          "*** -128 at 64 settles at -8192: the signed DAC (node00D7), the low bound" },
        { { 0, 100, 0, 0 }, { 0, 64u, 0, 0 },      0, 6400,
          "*** channel 1 alone settles on the RIGHT side only (SRC-4)" },
        { { 0, 0, -50, 0 }, { 0, 0, 48u, 0 },      0, -2400,
          "*** channel 2 alone settles on the RIGHT side only (SRC-4)" },
        { { 0, 0, 0, 90 }, { 0, 0, 0, 16u },       1440, 0,
          "*** channel 3 alone settles on the LEFT side only (SRC-4)" },
        { { 127, 127, -127, 64 }, { 64u, 64u, 64u, 48u }, 127 * 64 + 64 * 48, 127 * 64 - 127 * 64,
          "*** all four: LEFT = ch0 + ch3, RIGHT = ch1 + ch2 - the mix by the moved side map (ADR-0046 D2/C3)" },
    };
    unsigned i;

    printf("test_group8_paula_moved_arithmetic (R0519)\n");
    for (i = 0u; i < sizeof c / sizeof c[0]; i++) {
        int16_t l = 0;
        int16_t r = 0;
        CHECK(paula_settled(c[i].os, c[i].vol, &l, &r) && l == c[i].left && r == c[i].right, c[i].what);
    }
}

/* ================================================================== *
 * GROUP 7 - THE GOLDEN (D6 obligation 6): the accessor's output across
 * node02D9's sinewave and a volume ramp reproduces byte for byte. The
 * golden is GENERATED FROM THE COMPLETED ENGINE (aud_outsample is new
 * state, C4). --generate <dir> writes it; the default run checks it.
 * ================================================================== */
#define GOLDEN_TICKS 3000u
#define RECORD_MAX   256u

static int golden_script(am_machine_t *m, uint32_t k)
{
    /* one setup at k==0, then a volume ramp that exercises the live read */
    if (k == 0u) {
        park_the_copper(m);
        lay_out_sinewave(m);
        set_channel(m, 0u, SINE_DATA, 4u, 447u, 64u);
        /* channel 3 held at a constant byte by direct mode, LEFT side */
        chip_write(m, AM_CHIPSET_CUSTOM_AUD3DAT, 0x40C0u);   /* +64 held */
        set_vol(m, 3u, 48u);
        enable_audio(m, 0u);
        return 1;
    }
    if (k == 900u)  { set_vol(m, 0u, 48u); return 1; }
    if (k == 1800u) { set_vol(m, 0u, 16u); return 1; }
    if (k == 2400u) { set_vol(m, 0u, 0u);  return 1; }
    return 0;
}

static void format_record(am_machine_t *m, char *buf, size_t n)
{
    am_chipset_audio_output_t o = { { 0, 0, 0, 0 }, { 0, 0, 0, 0 } };   /* R0519: audio_output is local now, so the compiler sees the error path */

    (void)audio_output(&m->chipset, &o);
    (void)snprintf(buf, n, "%u %d %d %d %d %u %u %u %u",
                   (unsigned)m->timing.cck,
                   (int)o.sample[0], (int)o.sample[1],
                   (int)o.sample[2], (int)o.sample[3],
                   (unsigned)o.side[0], (unsigned)o.side[1],
                   (unsigned)o.side[2], (unsigned)o.side[3]);
}

static void run_golden(am_machine_t *m, FILE *out, FILE *golden,
                       int *ok, uint32_t *first_diff, char *want, char *got)
{
    char record[RECORD_MAX];
    char line[RECORD_MAX];
    uint32_t k;

    *ok = 1;
    *first_diff = 0xFFFFFFFFu;

    (void)compose(m);
    if (out != NULL) {
        (void)fprintf(out, "# audio_output_sineramp - the accessor across "
                           "node02D9's sinewave + a live-volume ramp\n");
        (void)fprintf(out, "# cck; sample 0..3; side 0..3\n");
    }
    if (golden != NULL) {
        int h;
        for (h = 0; h < 2; h++) {
            if (fgets(line, (int)sizeof(line), golden) == NULL) {
                *ok = 0;
                return;
            }
        }
    }

    for (k = 0u; k < GOLDEN_TICKS; k++) {
        (void)golden_script(m, k);
        if (!elapse(m, 1u)) {
            *ok = 0;
            return;
        }
        format_record(m, record, sizeof(record));
        if (out != NULL) {
            (void)fprintf(out, "%s\n", record);
        }
        if (golden != NULL && *ok) {
            if (fgets(line, (int)sizeof(line), golden) == NULL) {
                *ok = 0;
                *first_diff = k;
                (void)snprintf(want, RECORD_MAX, "<end of golden>");
                (void)snprintf(got, RECORD_MAX, "%s", record);
            } else {
                size_t len = strlen(line);
                while (len > 0u && (line[len - 1u] == '\n' || line[len - 1u] == '\r')) {
                    line[--len] = '\0';
                }
                if (strcmp(line, record) != 0) {
                    *ok = 0;
                    *first_diff = k;
                    (void)snprintf(want, RECORD_MAX, "%s", line);
                    (void)snprintf(got, RECORD_MAX, "%s", record);
                }
            }
        }
    }
    if (golden != NULL && *ok) {
        if (fgets(line, (int)sizeof(line), golden) != NULL) {
            *ok = 0;
            *first_diff = GOLDEN_TICKS;
            (void)snprintf(want, RECORD_MAX, "%s", line);
            (void)snprintf(got, RECORD_MAX, "<end of replay>");
        }
    }
}

static void test_group7_golden(void)
{
    char path[512];
    char want[RECORD_MAX];
    char got[RECORD_MAX];
    uint32_t first_diff;
    int ok;
    FILE *g;

    printf("test_group7_golden\n");

    (void)snprintf(path, sizeof(path),
                   "%s/tests/machine/frozen/audio_output_sineramp.golden",
                   AM_SOURCE_DIR);
    g = fopen(path, "r");
    if (g == NULL) {
        CHECK(0, "the frozen golden audio_output_sineramp.golden opens");
        return;
    }
    run_golden(&g_m, NULL, g, &ok, &first_diff, want, got);
    (void)fclose(g);

    CHECK(ok,
          "*** audio_output_sineramp reproduces BYTE FOR BYTE the golden the "
          "completed engine wrote: the accessor's per-CCK output across "
          "node02D9's sinewave and a 64->48->16->0 live-volume ramp (D6 obl 6)");
    if (!ok && first_diff != 0xFFFFFFFFu) {
        printf("         first difference at tick %u\n", (unsigned)first_diff);
        printf("         golden: %s\n", want);
        printf("         replay: %s\n", got);
    }
}

static int generate_golden(const char *dir)
{
    char path[512];
    char want[RECORD_MAX];
    char got[RECORD_MAX];
    uint32_t first_diff;
    int ok;
    FILE *out;

    (void)snprintf(path, sizeof(path), "%s/audio_output_sineramp.golden", dir);
    out = fopen(path, "w");
    if (out == NULL) {
        printf("  [FAIL] cannot open %s for writing\n", path);
        return 1;
    }
    run_golden(&g_m, out, NULL, &ok, &first_diff, want, got);
    (void)fclose(out);
    printf("  generated %s (%u ticks)\n", path, (unsigned)GOLDEN_TICKS);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc >= 3 && strcmp(argv[1], "--generate") == 0) {
        printf("Generating R0437 audio-output golden into %s\n\n", argv[2]);
        return generate_golden(argv[2]);
    }
    if (argc > 1) {
        printf("usage: %s [--generate <dir>]\n", argv[0]);
        return 2;
    }

    printf("=== R0437 Audio Output Representation (ADR-0045) ===\n\n");
    test_group1_byte_selection();
    test_group2_volume_math();
    test_group3_stereo_sides();
    test_group4_live_read();
    test_group5_reset_and_contract();
    test_group6_determinism();
    test_group7_golden();
    test_group8_paula_moved_arithmetic();

    printf("\n%s\n", g_failures == 0 ? "ALL PASS" : "FAILURES PRESENT");
    return g_failures == 0 ? 0 : 1;
}
