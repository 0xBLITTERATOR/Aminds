/*
 * test_audio_sink.c - R0438 (ADR-0046): the HAL audio sink, host side.
 *
 * THE GATE 4 OBSERVABILITY INSTRUMENT (ADR-0046 D6). A host
 * am_audio_sink_t records every mixed stereo sample the bus hands it and
 * proves the model-side path with NO hardware:
 *
 *   - OFF BY DEFAULT / BIT-IDENTITY: a freshly composed machine has no
 *     audio sink, and attaching one and driving perturbs no machine state
 *     (chipset/cpu/timing byte-identical to a run with no sink), because
 *     the tap READS the representation and the predicate is STATELESS
 *     (ADR-0046 D2/C2).
 *   - THE MIX: at each tap instant the delivered (left, right) equals
 *     am_chipset_audio_output summed BY THE ACCESSOR'S OWN side[x] map
 *     (0,3 = LEFT; 1,2 = RIGHT), never a hardcoded channel list (C3) - the
 *     sink adds and drops nothing.
 *   - THE CADENCE: every tap lands on timing->cck % 64 == 0, and
 *     consecutive taps are exactly 64 CCK apart - no skips, no doubles
 *     (D2/C4).
 *   - A TWO-CHANNEL SAME-SIDE SUM: two channels on one side sum into that
 *     side's output (F-AS3), with a non-trivial Paula waveform.
 *   - THE UNDERRUN-HOLD is a PLATFORM OUTPUT behaviour (ratification
 *     condition R1), NOT machine state: it is proved on a host SPSC ring
 *     mock, decoupled from the machine, exactly where the Pi 4 device's
 *     policy lives - never asserted as a property of am_machine_t.
 *
 * The Pi 4 audio device (src/hal/rpi4/am_audio_rpi4.*) is NOT exercised
 * here: its PWM/clock bring-up is Francesco's Bare-Metal Target Validation
 * (ADR-0046 D5). This test is the half that needs no board.
 *
 * PAL IS THE PROFILE (am_machine_init's own): 227 CCK per line, 312 lines.
 * The eight sinewave samples and the channel-setup idiom are R0437's
 * (test_audio_output.c / the R0413 suite), reused so a known waveform
 * reaches the sink.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_timing.h"
#include "aminds/am_audio_sink.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int g_failures = 0;

#define CHECK(cond, msg)                                                      \
    do {                                                                      \
        if (cond) { printf("  [PASS] %s\n", (msg)); }                         \
        else { printf("  [FAIL] %s\n", (msg)); g_failures++; }                \
    } while (0)

#define LINE_CCK  227u
#define LINES     312u
#define FIELD_CCK (LINE_CCK * LINES)

/* ---- The host mock: a recording am_audio_sink implementation ---- *
 *
 * It holds a pointer to the machine so that, INSIDE the tap callback (when
 * the machine state is current), it can independently read
 * am_chipset_audio_output and sum it by side - the direct proof that what
 * the sink was handed equals what the accessor published. Tests are the
 * accessor's licensed callers; only src/machine is bound by the discipline
 * guard's check (6). */

#define CAP_SAMPLES 65536u

typedef struct audio_mock {
    const am_machine_t *m;      /* to re-read the accessor at the tap instant */
    int16_t  left[CAP_SAMPLES];
    int16_t  right[CAP_SAMPLES];
    uint64_t cck[CAP_SAMPLES];
    uint32_t count;
    int      overflow;          /* the recorder ran out of room               */
    int      mix_mismatch;      /* R0498: delivered != accessor-summed-by-side,
                                 * counted only where the output stage has
                                 * SETTLED on a constant sum (must be 0) */
    int32_t  last_sum_l, last_sum_r;
    uint32_t steady;            /* consecutive taps with an unchanged sum */
    /* R0498: a scratch chipset whose output stage is stepped in
     * parallel with the machine's, so the delivered pair can be checked
     * against the accessor's sum AT EVERY TAP and not only on a DC
     * plateau. It is never ticked and never sees a register write - the
     * filter is the only thing in it that runs. */
    am_chipset_t shadow;
    int      shadow_mismatch;
    int      cadence_bad;       /* a tap landed off cck % 64 == 0 (must be 0)  */
    int      null_ctx;          /* on_sample was handed a NULL ctx (must be 0) */
    /*
     * A tap at which BOTH LEFT channels (0 and 3, SRC-4) carried a
     * non-zero sample AND the delivered left equalled their sum: the
     * two-channel same-side sum, checked AT the tap instant (robust, not
     * post-hoc). Counted, so the test can require it actually happened.
     */
    uint32_t taps_two_left_nonzero;
} audio_mock_t;

static void mock_on_sample(void *ctx, int16_t left, int16_t right)
{
    audio_mock_t *k = (audio_mock_t *)ctx;
    am_chipset_audio_output_t out;
    int32_t exp_left = 0;
    int32_t exp_right = 0;
    unsigned x;

    if (k == NULL) {
        return;   /* cannot record; the ctx-null flag below never gets set */
    }
    if (k->m == NULL) {
        k->null_ctx = 1;
    }

    /* THE CADENCE: the tap must fire only on cck % 64 == 0 (D2/C2/C4). */
    if (k->m != NULL) {
        uint64_t now = k->m->timing.cck;
        if ((now % 64u) != 0u) {
            k->cadence_bad = 1;
        }
        /* THE MIX PROOF: re-read the accessor at this same instant and sum
         * it by the accessor's OWN side map. It must equal what was
         * delivered (the sink adds and drops nothing, mixes by side - C3).
         *
         * R0498 (ADR-0045 Amendment A1, RATIFIED 2026-09-24) MOVES THE
         * INSTANT AT WHICH THAT IS EXACT, and the amendment is here rather
         * than beside it because this is where the assertion lives. What
         * the sink now receives is the machine's OUTPUT STAGE's pair - the
         * same side-map mix, through the A500's low-pass network - so the
         * delivered value trails the accessor's sum while the sum is
         * moving. C3's own subject is untouched (no channel dropped, no
         * side mis-assigned), and the filter has UNITY DC GAIN by
         * construction, so the equality is still exact and still checked -
         * at every tap where the accessor's sum has been UNCHANGED long
         * enough for the network to settle. A full-scale step is
         * permanently exact at tap 60 (measured on the shipped
         * coefficients, R0498); 256 is that with a margin.
         *
         * AND AT EVERY TAP, MOVING OR NOT, the mock runs the accessor's
         * sum through a SCRATCH machine's own output stage and requires
         * the delivered pair to equal it. That restores the dynamic check
         * this assertion had before A1 - the settled-tap equality alone
         * would only ever be read on a DC plateau - and it costs no
         * duplication of the arithmetic: the scratch machine IS the
         * implementation, stepped in parallel. */
        if (am_chipset_audio_output(&k->m->chipset, &out) == AM_OK) {
            for (x = 0u; x < 4u; x++) {
                if (out.side[x] == (uint8_t)AM_AUDIO_SIDE_LEFT) {
                    exp_left += (int32_t)out.sample[x];
                } else {
                    exp_right += (int32_t)out.sample[x];
                }
            }
            if (exp_left == k->last_sum_l && exp_right == k->last_sum_r) {
                if (k->steady < 0xFFFFFFFFu) { k->steady++; }
            } else {
                k->steady = 0u;
                k->last_sum_l = exp_left;
                k->last_sum_r = exp_right;
            }
            if (k->steady >= 256u
                    && ((int16_t)exp_left != left || (int16_t)exp_right != right)) {
                k->mix_mismatch = 1;
            }
            {
                int16_t ref_l = 0;
                int16_t ref_r = 0;

                if (am_chipset_audio_filter(&k->shadow, (int16_t)exp_left,
                                            (int16_t)exp_right,
                                            &ref_l, &ref_r) != AM_OK
                        || ref_l != left || ref_r != right) {
                    k->shadow_mismatch = 1;
                }
            }
            /*
             * The two-channel same-side sum, verified HERE at the tap
             * instant: channels 0 and 3 are both LEFT (SRC-4). When both
             * carry a non-zero sample and the delivered left equals their
             * sum, neither was dropped - the genuine two-channel add
             * (F-AS3). Recorded so the two-channel test can require it.
             */
            if (out.side[0] == (uint8_t)AM_AUDIO_SIDE_LEFT
                    && out.side[3] == (uint8_t)AM_AUDIO_SIDE_LEFT
                    && out.sample[0] != 0 && out.sample[3] != 0
                    && k->steady >= 256u
                    && (int16_t)((int32_t)out.sample[0]
                                 + (int32_t)out.sample[3]) == left) {
                k->taps_two_left_nonzero++;   /* R0498: at a SETTLED tap */
            }
        }
        if (k->count < CAP_SAMPLES) {
            k->cck[k->count] = now;
        }
    }

    if (k->count >= CAP_SAMPLES) {
        k->overflow = 1;
        return;
    }
    k->left[k->count] = left;
    k->right[k->count] = right;
    k->count++;
}

static am_audio_sink_t make_sink(audio_mock_t *k)
{
    am_audio_sink_t s;
    /* R0498: the shadow output stage the per-tap check runs (see the mock's
     * own fields). am_chipset_init leaves the filter's state zeroed, which
     * is the same state the machine's own starts from. */
    (void)am_chipset_init(&k->shadow);
    s.on_sample = mock_on_sample;
    s.ctx = k;
    return s;
}

/* ---- machine drive + Paula setup helpers (R0437 idiom) ---- */

static int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}

static void chip_write(am_machine_t *m, uint8_t sel, uint16_t value)
{
    (void)am_chipset_custom_write(&m->chipset, sel, value);
}

static void put(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

#define SINE_DATA   0x00002000u
#define SINE_DATA_2 0x00002400u
#define COPPER_PARK 0x00002800u

/* The Copper parked on a WAIT that never wakes (R0437 idiom): a Copper
 * running from PC 0 could reach the registers under test. */
static void park_the_copper(am_machine_t *m)
{
    put(m, COPPER_PARK, 0xFFFFu);
    put(m, COPPER_PARK + 2u, 0xFFFEu);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_PARK & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
}

static void set_channel(am_machine_t *m, unsigned x, uint32_t lc,
                        uint16_t len, uint16_t per, uint16_t vol)
{
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 6u * x),
               (uint16_t)((lc >> 16) & 0x0007u));
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCL + 6u * x),
               (uint16_t)(lc & 0xFFFEu));
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LEN + 6u * x), len);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0PER + 6u * x), per);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0VOL + 6u * x), vol);
}

static void enable_audio(am_machine_t *m, uint16_t chan_bits)
{
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(0x8000u | 0x0200u | chan_bits));
}

/* node02D9's own eight samples (0, 90, 127, 90, 0, -90, -127, -90). */
static const uint16_t k_sinewave[4] = { 0x005Au, 0x7F5Au, 0x00A6u, 0x81A6u };

static void lay_out_sinewave(am_machine_t *m, uint32_t at)
{
    unsigned i;
    for (i = 0u; i < 4u; i++) {
        put(m, at + 2u * i, k_sinewave[i]);
    }
}

/* chipset/cpu/timing equality - the bus (and the huge memory) EXCLUDED,
 * the R0427-R0436 machine_state_equal idiom: the tap must perturb none of
 * these, which is what off-by-default bit-identity means at the struct
 * level. */
static int machine_state_equal(const am_machine_t *a, const am_machine_t *b)
{
    return memcmp(&a->chipset, &b->chipset, sizeof(a->chipset)) == 0
        && memcmp(&a->cpu, &b->cpu, sizeof(a->cpu)) == 0
        && memcmp(&a->timing, &b->timing, sizeof(a->timing)) == 0;
}

/* --------------------------------------------------------------------- */

static void test_off_by_default(void)
{
    am_machine_t m = {0};

    printf("test_off_by_default\n");
    CHECK(am_machine_init(&m) == AM_OK, "a machine composes");
    CHECK(m.bus.audio == NULL,
          "*** a freshly composed machine has NO audio sink - which is why "
          "every suite written before R0438 runs in exactly its old configuration");
    (void)am_machine_reset(&m);
    CHECK(elapse(&m, FIELD_CCK), "it drives a whole field with no sink attached");
    CHECK(m.bus.audio == NULL, "and driving it does not attach one");
    (void)am_machine_shutdown(&m);
}

static void test_attach_detach_api(void)
{
    am_machine_t m = {0};
    audio_mock_t *k;
    am_audio_sink_t sink;

    printf("test_attach_detach_api\n");
    k = (audio_mock_t *)calloc(1u, sizeof(*k));
    CHECK(k != NULL, "the mock allocates (host-only test scaffolding)");
    if (k == NULL) { return; }
    sink = make_sink(k);

    CHECK(am_machine_attach_audio_sink(NULL, &sink) == AM_ERROR_INVALID_ARGUMENT,
          "attach rejects a NULL machine");
    CHECK(am_machine_attach_audio_sink(&m, &sink) == AM_ERROR_NOT_INITIALIZED,
          "attach rejects a machine not yet composed");
    CHECK(am_bus_audio_attach(NULL, &sink) == AM_ERROR_INVALID_ARGUMENT,
          "the bus attach rejects a NULL bus");

    CHECK(am_machine_init(&m) == AM_OK, "a machine composes");
    CHECK(am_machine_attach_audio_sink(&m, &sink) == AM_OK,
          "the sink attaches to a composed machine");
    CHECK(m.bus.audio == &sink,
          "*** and it is wired onto the bus - the E3 site forwards to the bus's "
          "own private field");
    CHECK(am_machine_detach_audio_sink(&m) == AM_OK, "the sink detaches");
    CHECK(m.bus.audio == NULL, "*** detach returns the bus to off-by-default");
    CHECK(am_machine_attach_audio_sink(&m, NULL) == AM_OK && m.bus.audio == NULL,
          "attaching NULL is exactly detach");

    (void)am_machine_shutdown(&m);
    free(k);
}

static void test_off_by_default_bit_identity(void)
{
    am_machine_t *a;
    am_machine_t *b;
    audio_mock_t *k;
    am_audio_sink_t sink;

    printf("test_off_by_default_bit_identity\n");
    a = (am_machine_t *)calloc(1u, sizeof(*a));
    b = (am_machine_t *)calloc(1u, sizeof(*b));
    k = (audio_mock_t *)calloc(1u, sizeof(*k));
    if (a == NULL || b == NULL || k == NULL) {
        CHECK(0, "the machines and mock allocate");
        free(a); free(b); free(k);
        return;
    }

    /* A: a sink attached. B: none. Same guest, same drive. */
    CHECK(am_machine_init(a) == AM_OK, "machine A composes");
    CHECK(am_machine_init(b) == AM_OK, "machine B composes");
    k->m = a;
    sink = make_sink(k);
    CHECK(am_machine_attach_audio_sink(a, &sink) == AM_OK, "A gets the sink");

    park_the_copper(a);
    park_the_copper(b);
    lay_out_sinewave(a, SINE_DATA);
    lay_out_sinewave(b, SINE_DATA);
    set_channel(a, 0u, SINE_DATA, 4u, 447u, 64u);
    set_channel(b, 0u, SINE_DATA, 4u, 447u, 64u);
    enable_audio(a, 0x0001u);
    enable_audio(b, 0x0001u);

    CHECK(elapse(a, FIELD_CCK), "A drives a field with the sink attached");
    CHECK(elapse(b, FIELD_CCK), "B drives the same field with no sink");

    CHECK(k->count > 0u, "*** the sink actually fired during the drive");
    CHECK(machine_state_equal(a, b),
          "*** the chipset/cpu/timing state is BYTE-IDENTICAL with and without "
          "the sink - and since ADR-0045 A1 that holds because the machine's "
          "audio output stage advances in BOTH, not because nothing is "
          "mutated: only the sink CALL is behind the NULL guard, so the "
          "machine's state does not depend on who is listening (D2 as "
          "annotated)");

    (void)am_machine_shutdown(a);
    (void)am_machine_shutdown(b);
    free(a); free(b); free(k);
}

static void test_cadence(void)
{
    am_machine_t *m;
    audio_mock_t *k;
    am_audio_sink_t sink;
    uint32_t i;
    int step_is_64 = 1;

    printf("test_cadence\n");
    m = (am_machine_t *)calloc(1u, sizeof(*m));
    k = (audio_mock_t *)calloc(1u, sizeof(*k));
    if (m == NULL || k == NULL) { CHECK(0, "allocate"); free(m); free(k); return; }

    CHECK(am_machine_init(m) == AM_OK, "a machine composes");
    k->m = m;
    sink = make_sink(k);
    CHECK(am_machine_attach_audio_sink(m, &sink) == AM_OK, "the mock attaches");
    (void)am_machine_reset(m);

    /* Drive a known number of colour clocks; count expected taps. A tap
     * fires on every cck that is a multiple of 64. */
    CHECK(elapse(m, FIELD_CCK), "it drives one PAL field");

    CHECK(k->count > 0u, "*** the sink received samples");
    CHECK(!k->overflow, "the recorder did not overflow");
    CHECK(!k->null_ctx, "on_sample always received the mock ctx");
    CHECK(!k->cadence_bad,
          "*** every tap landed on cck % 64 == 0 - the stateless predicate (C2)");

    for (i = 1u; i < k->count; i++) {
        if (k->cck[i] != k->cck[i - 1u] + 64u) { step_is_64 = 0; }
    }
    CHECK(step_is_64,
          "*** consecutive taps are exactly 64 CCK apart - no skips, no doubles "
          "(K = 64 oversampling, D2/C4)");

    (void)am_machine_shutdown(m);
    free(m); free(k);
}

static void test_mix_matches_accessor(void)
{
    am_machine_t *m;
    audio_mock_t *k;
    am_audio_sink_t sink;
    int saw_nonzero = 0;
    uint32_t i;

    printf("test_mix_matches_accessor\n");
    m = (am_machine_t *)calloc(1u, sizeof(*m));
    k = (audio_mock_t *)calloc(1u, sizeof(*k));
    if (m == NULL || k == NULL) { CHECK(0, "allocate"); free(m); free(k); return; }

    CHECK(am_machine_init(m) == AM_OK, "a machine composes");
    k->m = m;
    sink = make_sink(k);
    CHECK(am_machine_attach_audio_sink(m, &sink) == AM_OK, "the mock attaches");

    /* A single channel (0, a LEFT channel) playing node02D9's sinewave. */
    park_the_copper(m);
    lay_out_sinewave(m, SINE_DATA);
    set_channel(m, 0u, SINE_DATA, 4u, 447u, 64u);
    enable_audio(m, 0x0001u);

    /* Enough for many word periods, so the DAC output moves through the
     * whole sinewave and the sink sees a real, changing signal. */
    CHECK(elapse(m, 20u * 2u * 447u), "it plays the sinewave for ~20 word periods");

    /*
     * R0498's SETTLING TAIL. The equality the two assertions below state
     * is exact only where the machine's output stage has settled, because
     * since ADR-0045 A1 the sink receives the mix THROUGH the A500's
     * low-pass network (unity DC gain, so a constant sum comes out
     * unchanged). Stopping audio DMA leaves each channel holding its last
     * byte times its live volume - ADR-0045 D3's own disclosed behaviour,
     * which makes a constant, non-zero, two-channel sum - and 300 taps is
     * past the 256 the mock requires and the ~200 the filter's own suite
     * measures.
     */
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON, 0x000Fu);   /* CLR every AUDxEN */
    CHECK(elapse(m, 300u * 64u), "the held samples settle the output stage");

    CHECK(k->count > 0u, "*** the sink received samples");
    CHECK(!k->mix_mismatch,
          "*** at every SETTLED tap the delivered (left,right) equals "
          "am_chipset_audio_output summed by the accessor's own side map - the "
          "sink adds and drops nothing, and the output stage's DC gain is one "
          "(C3, as ADR-0045 A1 leaves it)");
    CHECK(!k->shadow_mismatch,
          "*** and at EVERY tap, moving or settled, the delivered pair equals "
          "that same sum run through a scratch machine's output stage - the "
          "dynamic form of C3, which the filter would otherwise have left "
          "checkable only on a DC plateau");

    /* Channel 0 is LEFT: a non-silent playback puts signal on left and
     * leaves right (channels 1,2) silent for this single-channel case. */
    for (i = 0u; i < k->count; i++) {
        if (k->left[i] != 0) { saw_nonzero = 1; }
        if (k->right[i] != 0) {
            /* right must stay 0 - only channel 0 is playing, and it is LEFT */
            CHECK(0, "right stayed silent for a single LEFT-channel playback");
            break;
        }
    }
    CHECK(saw_nonzero,
          "*** a real, non-zero LEFT signal reached the sink (channel 0 = LEFT)");

    (void)am_machine_shutdown(m);
    free(m); free(k);
}

static void test_two_channel_same_side_sum(void)
{
    am_machine_t *m;
    audio_mock_t *k;
    am_audio_sink_t sink;
    uint32_t i;
    int right_silent = 1;

    printf("test_two_channel_same_side_sum\n");
    m = (am_machine_t *)calloc(1u, sizeof(*m));
    k = (audio_mock_t *)calloc(1u, sizeof(*k));
    if (m == NULL || k == NULL) { CHECK(0, "allocate"); free(m); free(k); return; }

    CHECK(am_machine_init(m) == AM_OK, "a machine composes");
    k->m = m;
    sink = make_sink(k);
    CHECK(am_machine_attach_audio_sink(m, &sink) == AM_OK, "the mock attaches");

    /* Channels 0 AND 3 - BOTH LEFT (SRC-4) - playing the sinewave at
     * different periods, so they generally hold different samples: their
     * LEFT sum is a genuine two-channel add, not a doubled single. Only
     * LEFT channels play, so RIGHT (channels 1,2) stays silent. */
    park_the_copper(m);
    lay_out_sinewave(m, SINE_DATA);
    lay_out_sinewave(m, SINE_DATA_2);
    set_channel(m, 0u, SINE_DATA, 4u, 447u, 64u);
    set_channel(m, 3u, SINE_DATA_2, 4u, 631u, 48u);
    enable_audio(m, (uint16_t)(0x0001u | 0x0008u));   /* AUD0 + AUD3 */

    CHECK(elapse(m, 30u * 2u * 631u), "it plays both LEFT channels for a while");

    /*
     * R0498's SETTLING TAIL. The equality the two assertions below state
     * is exact only where the machine's output stage has settled, because
     * since ADR-0045 A1 the sink receives the mix THROUGH the A500's
     * low-pass network (unity DC gain, so a constant sum comes out
     * unchanged). Stopping audio DMA leaves each channel holding its last
     * byte times its live volume - ADR-0045 D3's own disclosed behaviour,
     * which makes a constant, non-zero, two-channel sum - and 300 taps is
     * past the 256 the mock requires and the ~200 the filter's own suite
     * measures.
     */
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON, 0x000Fu);   /* CLR every AUDxEN */
    CHECK(elapse(m, 300u * 64u), "the held samples settle the output stage");

    CHECK(k->count > 0u, "*** the sink received samples");
    CHECK(!k->mix_mismatch,
          "*** every SETTLED tap's (left,right) matches the accessor summed by "
          "side with two LEFT channels active (C3)");
    CHECK(!k->shadow_mismatch,
          "...and every tap's matches it through the scratch output stage");
    CHECK(k->taps_two_left_nonzero > 0u,
          "*** at >=1 tap BOTH LEFT channels carried a non-zero sample and the "
          "delivered left equalled sample[0] + sample[3] - the genuine two-"
          "channel same-side sum, checked AT the tap instant (F-AS3)");

    for (i = 0u; i < k->count; i++) {
        if (k->right[i] != 0) { right_silent = 0; }
    }
    CHECK(right_silent,
          "*** RIGHT stayed silent throughout - only the two LEFT channels "
          "played, so nothing leaked to the other side");

    (void)am_machine_shutdown(m);
    free(m); free(k);
}

/* ================================================================== *
 * THE UNDERRUN-HOLD - a PLATFORM OUTPUT convention, not machine state
 * (ratification condition R1). This is a self-contained host model of
 * the device-side single-producer/single-consumer ring the Pi 4 device
 * drains (ADR-0046 D4): on empty, the consumer REPEATS THE LAST DELIVERED
 * SAMPLE (a hold), avoiding the click a forced-silence gap makes. It is
 * tested HERE, decoupled from am_machine_t, because that is where the
 * policy lives - the machine never sees it and it carries no
 * Historical-Fidelity claim about Paula.
 * ================================================================== */

#define RING_CAP 8u   /* power-of-two, like the device's; small for the test */

typedef struct sample_pair { int16_t l, r; } sample_pair_t;

typedef struct ring {
    sample_pair_t buf[RING_CAP];
    uint32_t head;          /* producer writes here */
    uint32_t tail;          /* consumer reads here  */
    sample_pair_t last;     /* the last sample the consumer delivered (the hold) */
} ring_t;

static void ring_init(ring_t *r)
{
    memset(r, 0, sizeof(*r));
}

/* producer: write one sample if there is room; drop if full (a full ring
 * is the OVER-run case, not this test's concern). */
static int ring_push(ring_t *r, int16_t l, int16_t rr)
{
    uint32_t next = (r->head + 1u) & (RING_CAP - 1u);
    if (next == r->tail) {
        return 0;   /* full */
    }
    r->buf[r->head].l = l;
    r->buf[r->head].r = rr;
    r->head = next;
    return 1;
}

/* consumer: drain one sample. On UNDERRUN (empty) repeat the last
 * delivered sample - the hold (ADR-0046 D4/C6, R1). */
static sample_pair_t ring_pop(ring_t *r)
{
    if (r->tail == r->head) {
        return r->last;   /* underrun: hold last */
    }
    r->last = r->buf[r->tail];
    r->tail = (r->tail + 1u) & (RING_CAP - 1u);
    return r->last;
}

static void test_underrun_hold_is_output_policy(void)
{
    ring_t r;
    sample_pair_t s;

    printf("test_underrun_hold_is_output_policy\n");
    ring_init(&r);

    (void)ring_push(&r, 100, -100);
    (void)ring_push(&r, 200, -200);

    s = ring_pop(&r);
    CHECK(s.l == 100 && s.r == -100, "the consumer drains the first sample");
    s = ring_pop(&r);
    CHECK(s.l == 200 && s.r == -200, "and the second");

    /* Now empty: the next pops UNDERRUN and must HOLD the last (200,-200),
     * never emit forced silence (0,0). */
    s = ring_pop(&r);
    CHECK(s.l == 200 && s.r == -200,
          "*** on underrun the device HOLDS the last delivered sample - a "
          "Platform Output convention (R1/C6), not a forced-silence click");
    s = ring_pop(&r);
    CHECK(s.l == 200 && s.r == -200, "the hold persists across repeated underruns");

    /* A fresh push resumes normal drain. */
    (void)ring_push(&r, 300, -300);
    s = ring_pop(&r);
    CHECK(s.l == 300 && s.r == -300, "a fresh sample resumes normal drain");

    printf("  [note] this policy lives in the device/mock, NOT in am_machine_t: "
           "the machine model never sees underrun (R1)\n");
}

int main(void)
{
    printf("=== R0438 HAL audio sink - host mock (ADR-0046 D6) ===\n");
    test_off_by_default();
    test_attach_detach_api();
    test_off_by_default_bit_identity();
    test_cadence();
    test_mix_matches_accessor();
    test_two_channel_same_side_sum();
    test_underrun_hold_is_output_policy();

    if (g_failures == 0) {
        printf("\nAll audio-sink host checks passed.\n");
        return 0;
    }
    printf("\n%d audio-sink host check(s) FAILED.\n", g_failures);
    return 1;
}
