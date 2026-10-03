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
 * R0519 (ADR-0067, R-PA2): the sample is now computed by Paula's output
 * process and delivered after its tap (by the end of the step, at a line
 * close, a reset or an attach/detach); the accessor and the chipset's filter
 * are retired. The assertions above are unchanged in subject and re-homed
 * in the mock below: the cadence from the sample's stamps, the mix from the
 * tap's recorded inputs, the dynamic check through a scratch Paula.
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
 * R0519 (ADR-0067, R-PA2) RE-HOMES THIS MOCK'S ASSERTIONS. Before R0519 the
 * bus called on_sample AT the tap clock, so the mock could read the machine
 * there: the cadence from timing->cck, the mix from the accessor
 * am_chipset_audio_output, the filter from a scratch chipset. Since R0519
 * the sample is computed by Paula's output process from the TAP entry the
 * bus records at the cadence clock and is DELIVERED LATER - by the end of the
 * step, at a line close, at a reset or at an attach/detach (ADR-0067 D3) -
 * and the accessor and the chipset's filter are retired (D1). So each
 * assertion moves to where its fact now is:
 *
 *   - THE CADENCE is read from the delivered sample's own stamps (serial,
 *     hpos), which Paula's ring carries (R-PA1): the tap clock is
 *     (serial - s_base) x 227 + hpos, s_base being the record open at the
 *     timing's origin (227-clock PAL lines, no reset between). A white-box
 *     read of the ring slot just delivered (the bus advances its read count
 *     before the call), as the old mock read timing->cck.
 *   - THE MIX is checked against the stage's INPUTS recorded at the tap
 *     clock: the driver (elapse_tapped) steps the bus one clock at a time
 *     and, at every clock with cck % 64 == 0, reads am_chipset_audio_inputs
 *     - the eight raw values the TAP entry records - and the mock sums
 *     them by ADR-0045 D2/D4 (the clamp min(v & 0x7F, 64), 0,3 LEFT and 1,2
 *     RIGHT), transcribed here as the oracle. Samples are delivered in tap
 *     order, so delivered sample i belongs to recorded tap i.
 *   - THE DYNAMIC CHECK runs each tap's recorded inputs through a SCRATCH
 *     Paula (one record per tap, processed at once) - R0498's "the scratch
 *     machine IS the implementation, stepped in parallel", with Paula's
 *     process in place of the chipset's retired filter.
 */

#define CAP_SAMPLES 65536u

typedef struct audio_mock {
    const am_machine_t *m;      /* to read the delivered sample's stamps   */
    int16_t  left[CAP_SAMPLES];
    int16_t  right[CAP_SAMPLES];
    uint64_t cck[CAP_SAMPLES];  /* the tap clock, from the sample's stamps  */
    uint32_t count;
    int      overflow;          /* the recorder ran out of room               */
    int      mix_mismatch;      /* R0498: delivered != inputs-summed-by-side,
                                 * counted only where the output stage has
                                 * SETTLED on a constant sum (must be 0) */
    int32_t  last_sum_l, last_sum_r;
    uint32_t steady;            /* consecutive taps with an unchanged sum */
    /* R0519: the stage's inputs at each tap clock, recorded by the driver */
    int8_t   in_os[CAP_SAMPLES][4];
    uint16_t in_vol[CAP_SAMPLES][4];
    uint32_t n_in;
    uint64_t s_base;            /* the record serial open at cck 0            */
    /* R0519: the scratch Paula the per-tap dynamic check runs */
    am_paula_t shadow;
    am_den_record_t shadow_rec;
    int      shadow_mismatch;
    int      cadence_bad;       /* a tap landed off cck % 64 == 0 (must be 0)  */
    int      null_ctx;          /* on_sample was handed a NULL ctx (must be 0) */
    /*
     * A tap at which BOTH LEFT channels (0 and 3, SRC-4) carried a
     * non-zero sample AND the delivered left equalled their sum: the
     * two-channel same-side sum, checked AT the tap's own inputs (robust,
     * not post-hoc). Counted, so the test can require it actually happened.
     */
    uint32_t taps_two_left_nonzero;
} audio_mock_t;

/* ADR-0045 D2's clamp and product, transcribed: the oracle, not the code */
static int32_t channel_out(int8_t byte, uint16_t raw_vol)
{
    uint16_t masked = (uint16_t)(raw_vol & 0x7Fu);
    int32_t vol = (masked > 64u) ? 64 : (int32_t)masked;
    return (int32_t)byte * vol;
}

/* one tap's inputs through the scratch Paula: its own record, processed at once */
static int shadow_step(audio_mock_t *k, const int8_t os[4], const uint16_t vol[4],
                       int16_t *l, int16_t *r)
{
    am_pa_sample_t s;
    am_den_record_open(&k->shadow_rec, k->shadow.cursor.serial, 0u, 0u, 0u);
    if (am_paula_test_append(&k->shadow_rec, (uint8_t)AM_PA_KIND_TAP, 0u, os, vol) != AM_OK) {
        return 0;
    }
    am_den_record_close(&k->shadow_rec);
    if (am_paula_process(&k->shadow, &k->shadow_rec, k->shadow_rec.pa_n, 1u) != AM_OK
            || !am_paula_sample_at(&k->shadow, k->shadow.samples_produced - 1u, &s)) {
        return 0;
    }
    *l = s.left;
    *r = s.right;
    return 1;
}

static void mock_on_sample(void *ctx, int16_t left, int16_t right)
{
    audio_mock_t *k = (audio_mock_t *)ctx;

    if (k == NULL) {
        return;   /* cannot record; the ctx-null flag below never gets set */
    }
    if (k->m == NULL) {
        k->null_ctx = 1;
    }

    /* THE CADENCE: the tap must have fired only on cck % 64 == 0 (D2/C2/C4),
     * read from the delivered sample's stamps (see the header above). */
    if (k->m != NULL) {
        am_pa_sample_t st;
        if (k->m->bus.paula_ring_r != 0u
                && am_paula_sample_at(&k->m->paula, k->m->bus.paula_ring_r - 1u, &st)) {
            uint64_t now = (st.serial - k->s_base) * LINE_CCK + st.hpos;
            if ((now % 64u) != 0u) {
                k->cadence_bad = 1;
            }
            if (k->count < CAP_SAMPLES) {
                k->cck[k->count] = now;
            }
        } else {
            k->cadence_bad = 1;   /* a delivery with no produced sample behind it */
        }
    }

    /* THE MIX PROOF, against the inputs recorded at this sample's tap.
     *
     * R0498 (ADR-0045 Amendment A1) put the A500's low-pass network between
     * the mix and the sink, so the delivered value trails the inputs' sum
     * while the sum is moving; the filter has UNITY DC GAIN, so the equality
     * is still exact and still checked at every tap where the sum has been
     * UNCHANGED long enough for the network to settle (a full-scale step is
     * permanently exact at tap 60; 256 is that with a margin). AND AT EVERY
     * TAP the scratch Paula's output for the same inputs must equal the
     * delivered pair - the dynamic form. */
    if (k->count < k->n_in) {
        const int8_t *os = k->in_os[k->count];
        const uint16_t *vol = k->in_vol[k->count];
        int32_t c0 = channel_out(os[0], vol[0]);
        int32_t c1 = channel_out(os[1], vol[1]);
        int32_t c2 = channel_out(os[2], vol[2]);
        int32_t c3 = channel_out(os[3], vol[3]);
        int32_t exp_left = c0 + c3;     /* SRC-4: 0 and 3 LEFT  */
        int32_t exp_right = c1 + c2;    /*        1 and 2 RIGHT */
        int16_t ref_l = 0;
        int16_t ref_r = 0;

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
        if (!shadow_step(k, os, vol, &ref_l, &ref_r) || ref_l != left || ref_r != right) {
            k->shadow_mismatch = 1;
        }
        /* The two-channel same-side sum, at the tap's own inputs: channels
         * 0 and 3 are both LEFT (SRC-4). When both carry a non-zero sample
         * and the delivered left equals their sum at a settled tap, neither
         * was dropped - the genuine two-channel add (F-AS3). */
        if (c0 != 0 && c3 != 0 && k->steady >= 256u && (int16_t)(c0 + c3) == left) {
            k->taps_two_left_nonzero++;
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
    /* R0519: the scratch Paula the per-tap check runs; am_paula_init leaves
     * the filter zeroed, the state the machine's own starts from. s_base is
     * serial 1, the record a composed machine opens at the timing's origin;
     * a test that resets the machine afterwards sets it again. */
    (void)am_paula_init(&k->shadow);
    k->s_base = 1u;
    s.on_sample = mock_on_sample;
    s.ctx = k;
    return s;
}

/* ---- machine drive + Paula setup helpers (R0437 idiom) ---- */

static int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}

/* R0519: the same drive one colour clock at a time, recording the stage's
 * inputs at every cadence clock (what the TAP entry records) for the mock */
static int elapse_tapped(am_machine_t *m, audio_mock_t *k, uint32_t cck)
{
    uint32_t i;
    for (i = 0u; i < cck; i++) {
        if (am_bus_elapse(&m->bus, 1u, &m->memory) != AM_OK) {
            return 0;
        }
        if ((m->timing.cck % 64u) == 0u && k->n_in < CAP_SAMPLES) {
            if (am_chipset_audio_inputs(&m->chipset, k->in_os[k->n_in], k->in_vol[k->n_in]) != AM_OK) {
                return 0;
            }
            k->n_in++;
        }
    }
    return 1;
}

/* R0519 (ADR-0067 D3 (iii)): re-attaching the attached sink delivers every
 * tap appended so far - am_bus_elapse does not step, so the open line's taps
 * wait for its close otherwise */
static int flush(am_machine_t *m)
{
    return am_bus_audio_attach(&m->bus, m->bus.audio) == AM_OK;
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
    return am_chipset_state_equal(&a->chipset, &b->chipset)
        && am_paula_state_equal(&a->paula, &b->paula)   /* R0519: the filter left the chipset */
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
    uint64_t start_cck;

    printf("test_cadence\n");
    m = (am_machine_t *)calloc(1u, sizeof(*m));
    k = (audio_mock_t *)calloc(1u, sizeof(*k));
    if (m == NULL || k == NULL) { CHECK(0, "allocate"); free(m); free(k); return; }

    CHECK(am_machine_init(m) == AM_OK, "a machine composes");
    k->m = m;
    sink = make_sink(k);
    CHECK(am_machine_attach_audio_sink(m, &sink) == AM_OK, "the mock attaches");
    (void)am_machine_reset(m);
    k->s_base = m->bus.den_serial;   /* R0519: the record open at cck 0 after the reset */
    start_cck = m->timing.cck;

    /* Drive a known number of colour clocks; count expected taps. A tap
     * fires on every cck that is a multiple of 64. */
    CHECK(elapse(m, FIELD_CCK), "it drives one PAL field");
    CHECK(flush(m), "R0519: the open line's taps delivered (re-attach, ADR-0067 D3 (iii))");

    CHECK(k->count > 0u, "*** the sink received samples");
    CHECK(k->count == (uint32_t)(m->timing.cck / 64u - start_cck / 64u),
          "*** R0519: exactly one sample per multiple of 64 in the field - every "
          "tap delivered, none twice, the open line's included once flushed");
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
    CHECK(elapse_tapped(m, k, 20u * 2u * 447u), "it plays the sinewave for ~20 word periods");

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
    CHECK(elapse_tapped(m, k, 300u * 64u), "the held samples settle the output stage");
    CHECK(flush(m) && k->count == k->n_in,
          "R0519: every recorded tap's sample delivered (the open line's by re-attach)");

    CHECK(k->count > 0u, "*** the sink received samples");
    CHECK(!k->mix_mismatch,
          "*** at every SETTLED tap the delivered (left,right) equals "
          "the tap's recorded inputs summed by ADR-0045 D2/D4 (R0519: the accessor's "
          "arithmetic, moved to Paula's output) - the "
          "sink adds and drops nothing, and the output stage's DC gain is one "
          "(C3, as ADR-0045 A1 leaves it)");
    CHECK(!k->shadow_mismatch,
          "*** and at EVERY tap, moving or settled, the delivered pair equals "
          "that tap's inputs run through a scratch Paula's output stage - the "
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

    CHECK(elapse_tapped(m, k, 30u * 2u * 631u), "it plays both LEFT channels for a while");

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
    CHECK(elapse_tapped(m, k, 300u * 64u), "the held samples settle the output stage");
    CHECK(flush(m) && k->count == k->n_in,
          "R0519: every recorded tap's sample delivered (the open line's by re-attach)");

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
