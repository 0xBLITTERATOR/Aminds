/*
 * am_paula.c - Paula's output process (ADR-0067, R0519, ratified by
 * Francesco 2026-10-03; Manifest v2.1 Sec 17.3).
 *
 * WHAT MOVED HERE (ADR-0067 D1): the audio output stage - the volume clamp
 * and the side map of ADR-0045 D2-D4 (the Reference's
 * am_chipset_audio_output), the mix of ADR-0046 D2 (the Reference's bus tap)
 * and ADR-0045 Amendment A1's low-pass filter with its coefficient table, its
 * _Static_assert and its state (the Reference's am_chipset_audio_filter and
 * am_chipset_t.aud_flt_*). The arithmetic is MOVED, NOT REWRITTEN: the same
 * expressions in the same order, applied to the raw values the bus process
 * recorded at the cadence clock, so every sample is the Reference's. The two
 * functions are retired for the new machine and stay in reference/.
 *
 * WHAT STAYED: the channel state machines (ADR-0063 D1 (4)); the cadence,
 * which the bus owns (enter_one_cck's TAP append); and the sink call, which
 * the bus makes from the ring (am_bus_deliver_samples, ADR-0067 D3).
 *
 * WHAT IT READS: am_paula_process reads only am_paula_t, the const record and
 * the values passed to it - ADR-0063 D5's "a debug build asserts no other
 * read" met structurally, as ADR-0066 met it for Denise. Paula's output
 * publishes nothing the bus process reads (no merge); delivery to the sink is
 * presentation.
 */
#include "aminds/am_paula.h"
#include "aminds/am_denise.h"    /* am_den_record_t: Paula's list rides in it */
#include "aminds/am_chipset.h"   /* the cadence, am_chipset_audio_output_t, the sides */
#include "aminds/am_timing.h"    /* AM_TIMING_CCK_HZ_PAL, the filter's rate */
#include <stddef.h>
#include <string.h>
/* R0583 (ADR-0094 D3, NP-4.2, NP-5.8 (c)): the filter's numbers, ONE text read by this file's tables and by am_pa_neon.S's pool */
#include "am_pa_coef.h"
#ifdef AM_SIMD_NEON
/* R0583: the tap kernel's interface and the _Static_asserts that pin every offset it uses */
#include "am_pa_neon_layout.h"
#endif
#if defined(AM_PAULA_TAP_SELFTEST) && !defined(AM_SIMD_NEON)
#error "AM_PAULA_TAP_SELFTEST keeps the scalar text beside the kernel: it needs AM_SIMD_NEON"
#endif

/*
 * THE AUDIO OUTPUT'S LOW-PASS FILTER (ADR-0045 Amendment A1, R0498,
 * RATIFIED by Francesco 2026-09-24).
 *
 * WHAT IT IS, FROM THE SOURCE. node00ED, describing Figure 5-5: "Figure
 * 5-5 shows a frequency domain plot of the anti-aliasing low-pass filter
 * used in the system", whose caption reads "filter passes all frequences
 * below about 5kHz". node00EE: "The system includes a low-pass filter
 * that eliminates aliasing distortion ... This filter becomes active
 * around 4 KHz and gradually begins to attenuate (cut off) the signal.
 * Generally, you cannot clearly hear frequencies higher than 7 KHz."
 * node00F0: "the Amiga's 7 KHz cut-off filter".
 *
 * THE CORPUS BEARS A KNEE AND A CUT-OFF, AND NO ORDER. Figure 5-5 is
 * ASCII: calibrated on its own tick columns the 0 dB top ends at about
 * 4 kHz and the diagonal meets the -30 dB FLOOR at about 7 kHz, and the
 * diagonal's run is six columns because there are six text rows between
 * `0db` and `-30db`. It states no slope. (The first draft of A1 read
 * "-30 dB at 10 kHz" off it and derived five poles; the blind Gate 2
 * refuted that and the session confirmed it at source - R0498's record
 * Sec 3b.)
 *
 * WHY FIVE POLES IS THEREFORE A CONVENTION, C-AU2: Francesco chose it by
 * ear on 2026-09-24 ("filtro a 5 poli") from three renderings of the
 * same 72 seconds - no filter, one pole, five poles - which is the only
 * instrument that can choose an order the manual does not state. Owner:
 * the Custom Chipset track. Trigger: an admitted A500 schematic or a
 * measured response of the real network; his ear may also revise it.
 * Realised as the standard pair of Butterworth quadratic sections,
 * Q = 0.6180 and Q = 1.6180, plus the real pole, each bilinear-
 * transformed at the output stage's rate.
 *
 * THE RATE IS THE MACHINE'S, AND IT IS SHARED WITH ADR-0046 D2 (A1.D1;
 * Sec 16.3). The coefficients below are a function of fs = the colour
 * clock / 64, the cadence the bus taps on - a constant ADR-0046 D2 chose
 * as a tap OVERSAMPLING figure. Since A1 it is also the machine's output
 * stage's own clock, so it may no longer be changed as a Platform Output
 * parameter alone: changing it retunes this filter and the coefficients
 * must be re-derived with it. The static assertion under the table is
 * what makes that impossible to do silently.
 *
 * THE NUMBERS ARE DERIVED, NOT CHOSEN (Sec 7.2). fs is the output
 * stage's rate, 3,546,895 / 64 = 55,420.234375 Hz (am_timing.h's PAL
 * colour clock over ADR-0046 D2's cadence); fc = 5,000 Hz; w0 = 2*pi*fc/fs =
 * 0.566867443 rad. For each quadratic section the RBJ low-pass with
 * that w0 and Q gives, before the Q30 scaling:
 *
 *   Q = 0.6180339887: a1 = -1.176193883591, a2 = 0.394276473219
 *   Q = 1.6180339887: a1 = -1.447051301971, a2 = 0.715354597594
 *
 * and the real pole, bilinear with K = tan(w0/2):
 *
 *   a1 = (K-1)/(K+1) = -0.548855956159
 *
 * The numerators are not rounded from their own real values but derived
 * from the rounded denominators, for unity DC gain - see the table.
 *
 * The cascade's magnitude, computed from these same numbers: -0.00 dB at
 * 1 kHz, -0.02 at 3 kHz, -0.40 at 4 kHz ("becomes active around 4 KHz"),
 * -3.01 at 5 kHz ("passes all frequences below about 5kHz"), -15.91 at
 * 7 kHz ("you cannot clearly hear frequencies higher than 7 KHz"),
 * and -33.96 at 10 kHz. Each of the manual's THREE statements about this
 * filter - the 4 kHz knee, the "below about 5kHz" caption and the 7 kHz
 * cut-off - is met by the same coefficients. The figure states no order
 * and no slope, so nothing here is derived from it: the order is C-AU2
 * (above), and there is no fourth statement to meet.
 *
 * FIXED POINT (A1.D4). Coefficients Q30 - the largest, |a1| = 1.447,
 * scales to 1.55e9, inside int32 - state and signal Q12, products
 * accumulated in int64 and shifted back by 30 with round-to-nearest.
 *
 * THE OVERFLOW MARGIN IS THE INTERMEDIATE NODE'S, NOT THE INPUT'S. The
 * mixed input is at most +-16,384 (ADR-0046 D2's C1 bound), but a
 * five-pole cascade OVERSHOOTS - measured, a full-scale step peaks at
 * 18,588, +13.45%, which an analog network does too and which is why the
 * output is deliberately not clamped below int16. The l1 bound of the
 * worst intermediate node is about 1.14e8 in Q12, giving a widest
 * product of about 1.8e17 against int64's 9.2e18: 52 times over. No
 * floating point runs on the machine path, so host and target compute
 * the same bits.
 *
 * THERE IS NO BYPASS ON THIS MACHINE, and that is a configuration
 * decision rather than an omission (A1.D3 as re-decided, Francesco
 * 2026-09-24: "amiga early, filtro sempre attivo"). node00EE qualifies
 * the bypass bit explicitly - "In A2000's with 2 layer motherboards and
 * LATER A500 MODELS there is a control bit that allows the audio output
 * to bypass the low pass filter" - and the reference machine is an EARLY
 * A500, so the control bit does not exist and the network is always in
 * circuit. CIA-A PA1 therefore drives the power LED's brightness in this
 * model and nothing else, which is what node0117's "led light
 * (0=bright)/audio filter control (A500 & A2000)" describes for the
 * machines that have it.
 *
 * The first draft made the polarity a convention (C-AU1) and engaged the
 * filter on PA1 = 0. Measured, that left the demo that motivated this
 * release entirely unfiltered - it dims the LED at t = 11.1 s and the
 * music starts at t = 19 s - which contradicted the machine's own
 * admitted evidence (the same demo plays clean on Francesco's A500). The
 * board revision is what reconciled it, and C-AU1 is withdrawn: nothing
 * in this path reads the CIA.
 *
 * A LATER-A500 OR A2000 PROFILE would restore the bit, and with it the
 * polarity question the corpus does not answer. Residual R-AU1, owner
 * Custom Chipset; trigger: a Roadmap revision admitting another machine
 * profile (ADR-0020's subject), which is also when the polarity must be
 * sourced.
 */
/* R0583 (Gate 3 D-3): AUD_FLT_Q (30) and AUD_FLT_SHIFT (12) are am_pa_coef.h's, moved there unchanged so that the assembler reads them too */
#define AUD_FLT_RND    (((int64_t)1) << (AUD_FLT_Q - 1))

/*
 * Q30 renderings. THE DENOMINATORS ARE THE ROUNDED TRANSFORM; THE
 * NUMERATORS ARE THEN DERIVED FROM THEM so the DC gain is exactly one,
 * which is what the analog network has and what rounding each
 * coefficient independently does NOT give (that rendering settled a
 * 16,384 step at 16,398 - a 14-LSB error nobody could trace to a
 * source, Sec 7.2). For a quadratic section unity DC means
 * b0 + b1 + b2 = 2^30 + a1 + a2 exactly, so b0 = b2 = floor(sum/4) and
 * b1 carries the remainder; for the real pole, b(first) + b = 2^30 + a1.
 * A 16,384 step now settles at exactly 16,384 and an impulse decays to
 * exactly 0 - no limit cycle, no DC offset.
 */
/*
 * R0498 (A1.D1, Sec 16.3): the coefficients below were derived at
 * fs = AM_TIMING_CCK_HZ_PAL / AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK =
 * 55,420.234375 Hz. Changing either constant retunes this filter, so the
 * two are pinned together here rather than in prose.
 */
_Static_assert(AM_TIMING_CCK_HZ_PAL == 3546895u
                   && AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK == 64u,
               "ADR-0045 A1: the output filter's coefficients are a function of "
               "the colour clock over the output stage's cadence - re-derive "
               "k_aud_flt_bq/k_aud_flt_op before changing either");

/* R0583 (Gate 3 D-3): THE NUMBERS ARE am_pa_coef.h's (R0498's, unchanged, moved there as integer literals so that am_pa_neon.S's pool is
 * written from the same text); the tables are written from those macros here, beside the arithmetic that reads them. Compiled where the
 * scalar text is (below). */
#if !defined(AM_SIMD_NEON) || defined(AM_PAULA_TAP_SELFTEST)
static const int32_t k_aud_flt_bq[2][5] = {
    /* Q = 0.6180339887: b0, b1, b2, a1, a2 */
    { AM_PA_K_BQ0_B0, AM_PA_K_BQ0_B1, AM_PA_K_BQ0_B2, AM_PA_K_BQ0_A1, AM_PA_K_BQ0_A2 },
    /* Q = 1.6180339887 */
    { AM_PA_K_BQ1_B0, AM_PA_K_BQ1_B1, AM_PA_K_BQ1_B2, AM_PA_K_BQ1_A1, AM_PA_K_BQ1_A2 }
};
/* the real pole: b of the CURRENT input, b of the PREVIOUS input, a1 */
static const int32_t k_aud_flt_op[3] = {
    AM_PA_K_OP_B0, AM_PA_K_OP_B1, AM_PA_K_OP_A1
};

static int32_t aud_flt_bq_step(int32_t *st, const int32_t *k, int32_t x)
{
    int64_t acc = (int64_t)k[0] * (int64_t)x
                + (int64_t)k[1] * (int64_t)st[0]
                + (int64_t)k[2] * (int64_t)st[1]
                - (int64_t)k[3] * (int64_t)st[2]
                - (int64_t)k[4] * (int64_t)st[3];
    int32_t y = (int32_t)((acc + AUD_FLT_RND) >> AUD_FLT_Q);

    st[1] = st[0];
    st[0] = x;
    st[3] = st[2];
    st[2] = y;
    return y;
}

/*
 * R0519 (ADR-0067 D1): am_chipset_audio_filter, moved. The arithmetic below
 * is the Reference's expression for expression, in the same order; the
 * state is Paula's (p->aud_flt_*, formerly chipset->aud_flt_*). The
 * Reference's two argument checks have no counterpart: the function is
 * static and its one caller, am_paula_process, passes Paula's own state and
 * two locals - which is also why it returns nothing, where the Reference's
 * bus tap gated on its AM_OK.
 */
static void pa_filter(am_paula_t *p,
                      int16_t in_left, int16_t in_right,
                      int16_t *out_left, int16_t *out_right)
{
    const int16_t in[2] = { in_left, in_right };
    int16_t out[2];
    unsigned side;

    for (side = 0u; side < 2u; side++) {
        int32_t x = (int32_t)in[side] << AUD_FLT_SHIFT;
        int32_t y;
        int64_t acc;

        x = aud_flt_bq_step(p->aud_flt_bq[side][0], k_aud_flt_bq[0], x);
        x = aud_flt_bq_step(p->aud_flt_bq[side][1], k_aud_flt_bq[1], x);

        acc = (int64_t)k_aud_flt_op[0] * (int64_t)x
            + (int64_t)k_aud_flt_op[1] * (int64_t)p->aud_flt_op[side][0]
            - (int64_t)k_aud_flt_op[2] * (int64_t)p->aud_flt_op[side][1];
        y = (int32_t)((acc + AUD_FLT_RND) >> AUD_FLT_Q);
        p->aud_flt_op[side][0] = x;
        p->aud_flt_op[side][1] = y;

        y = (y + (1 << (AUD_FLT_SHIFT - 1))) >> AUD_FLT_SHIFT;
        /* A DEFENSIVE SATURATION THAT CANNOT FIRE, and the bound is why:
         * the cascade's l1 gain is 1.42595, so a mix inside D2/C1's
         * +-16,384 cannot exceed +-23,363 - a bound that is ATTAINED, not
         * merely bounding: an input of 16,384 x sign(h[N-1-k]) drives this
         * code to 23,363. Under C1's real, asymmetric -16,384..+16,256 the
         * reachable extremes are +23,207 and -23,335. It is kept because
         * "cannot" is an arithmetic claim about a coefficient set, and the
         * set is C-AU2's - a future order would have to re-derive it. */
        if (y > 32767) { y = 32767; }
        if (y < -32768) { y = -32768; }
        out[side] = (int16_t)y;
    }

    *out_left = out[0];
    *out_right = out[1];
}

/*
 * R0437 (ADR-0045) - PAULA'S AUDIO OUTPUT REPRESENTATION. See the
 * am_chipset_audio_output_t declaration in am_chipset.h for the full
 * derivation. A PURE READ, the display_line "READS the fact"
 * discipline: no state is mutated and no arc is recomputed.
 */
/*
 * R0519 (ADR-0067 D1, ADR-0045 D3 as amended): am_chipset_audio_output,
 * moved. The same expressions in the same order, applied to the TAP entry's
 * recorded raw values - which are aud_outsample[x] and aud_vol[x] as the
 * chipset held them at the tap clock, so "read LIVE" below still describes
 * the value the stage sees. The Reference's argument checks have no
 * counterpart: the function is static and its one caller passes a recorded
 * entry and a local.
 */
static void pa_stage_output(const am_pa_entry_t *e,
                            am_chipset_audio_output_t *out)
{
    /*
     * SRC-4 (ADR-0045 D4, node00D9 as adjudicated on Historical
     * Fidelity): the FIXED per-channel side - 0 and 3 LEFT, 1 and 2
     * RIGHT. The printed manual and real hardware win over the web
     * edition's R-L-L-R.
     */
    static const uint8_t k_side[4] = {
        (uint8_t)AM_AUDIO_SIDE_LEFT,   /* channel 0 */
        (uint8_t)AM_AUDIO_SIDE_RIGHT,  /* channel 1 */
        (uint8_t)AM_AUDIO_SIDE_RIGHT,  /* channel 2 */
        (uint8_t)AM_AUDIO_SIDE_LEFT    /* channel 3 */
    };
    unsigned x;

    for (x = 0u; x < 4u; x++) {
        /*
         * The volume is read LIVE (ADR-0045 D2/D3): AUDxVOL is not a
         * DAC-side value latch, so a mid-playback write or an
         * attach-volume delivery is visible here at once. The clamp
         * min(v & 0x7F, 64) IS node0017's bit-6 decode (bit 6 forces
         * 64, bits 5-0 give 0..63) - equal for every input, so either
         * spelling is faithful (No Magic Sec 7.2).
         */
        uint16_t masked = (uint16_t)(e->vol[x] & 0x7Fu);
        int vol = (masked > 64u) ? 64 : (int)masked;

        out->sample[x] = (int16_t)((int)e->outsample[x] * vol);
        out->side[x] = k_side[x];
    }
}

/*
 * R0583 (ADR-0094 D3, RATIFIED by Francesco 2026-12-08; specs/neon_paths.md revision 4, NP-2.1, NP-4.1) - THE TAP, as am_paula_process
 * did it in its TAP branch: the stage's per-channel output, the mix by the published side map (ADR-0046 D2/C3), then the output stage's
 * filter - MOVED VERBATIM into a function of its own (the statements and their order are the branch's; only the locals moved with them).
 * THIS TEXT IS THE CONTRACT of am_pa_tap_neon (src/machine/am_pa_neon.S): the kernel must give the same two outputs and leave the same
 * filter state for every state and entry on which this text is defined (NP-2.1). Compiled where the kernel is not, and beside it under
 * AM_PAULA_TAP_SELFTEST (T-PA-DIFF).
 */
static void pa_tap_scalar(am_paula_t *p, const am_pa_entry_t *e, int16_t *fl, int16_t *fr)
{
    am_chipset_audio_output_t out;
    int32_t left = 0;
    int32_t right = 0;
    unsigned x;

    pa_stage_output(e, &out);
    for (x = 0u; x < 4u; x++) {
        if (out.side[x] == (uint8_t)AM_AUDIO_SIDE_LEFT) {
            left += (int32_t)out.sample[x];
        } else {
            right += (int32_t)out.sample[x];
        }
    }
    pa_filter(p, (int16_t)left, (int16_t)right, fl, fr);
}
#endif /* !AM_SIMD_NEON || AM_PAULA_TAP_SELFTEST */

/* ------------------------------------------------------------------------
 * The process (ADR-0067 D3)
 * ------------------------------------------------------------------------ */

static void pa_filter_zero(am_paula_t *p)
{
    unsigned side, sec, i;
    for (side = 0u; side < 2u; side++) {
        for (sec = 0u; sec < 2u; sec++) {
            for (i = 0u; i < 4u; i++) {
                p->aud_flt_bq[side][sec][i] = 0;
            }
        }
        p->aud_flt_op[side][0] = 0;
        p->aud_flt_op[side][1] = 0;
    }
}

am_status_t am_paula_init(am_paula_t *p)
{
    if (p == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    memset(p, 0, sizeof(*p));
    pa_filter_zero(p);              /* a discharged network (ADR-0045 A1.D4) */
    p->cursor.serial = 1u;          /* the bus opens serial 1 at the timing's origin */
    p->cursor.entry = 0u;
    p->ring_cap = AM_PA_RING;
    p->initialized = 1u;
    return AM_OK;
}

am_status_t am_paula_process(am_paula_t *p, const am_den_record_t *rec,
                             unsigned upto, unsigned free_slots)
{
    if (p == NULL || rec == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!p->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (rec->serial < p->cursor.serial) {
        return AM_OK;                    /* already processed: no entry twice */
    }
    if (rec->serial > p->cursor.serial) {
        return AM_ERROR_INVALID_ARGUMENT;   /* ahead of an unfinished record */
    }
    if (upto > rec->pa_n) {
        upto = rec->pa_n;
    }
    while (p->cursor.entry < upto) {
        const am_pa_entry_t *e = &rec->pa[p->cursor.entry];

        if (e->kind == (uint8_t)AM_PA_KIND_TAP) {
            int16_t fl = 0;
            int16_t fr = 0;
            am_pa_sample_t *s;

            if (free_slots == 0u) {
                /* stop BEFORE the entry: cursor not advanced, filter untouched */
                p->ring_overflow = 1u;
                return AM_ERROR_CAPACITY;
            }
            /* the Reference's tap, in its order: the stage's per-channel
             * output, the mix by the published side map (ADR-0046 D2/C3),
             * then the output stage's filter - R0583 (ADR-0094 D3): in
             * the kernel, or in pa_tap_scalar, its contract; after the
             * stop above, so a refused entry never touches the filter */
#ifdef AM_SIMD_NEON
            am_pa_tap_neon(&p->aud_flt_bq[0][0][0], &e->outsample[0], &fl, &fr);
#else
            pa_tap_scalar(p, e, &fl, &fr);
#endif
            s = &p->ring[p->ring_w];
            s->serial = rec->serial;
            s->frame = rec->frame;
            s->vpos = rec->vpos;
            s->hpos = e->hpos;
            s->left = fl;
            s->right = fr;
            p->ring_w = (p->ring_w + 1u) % p->ring_cap;
            p->samples_produced++;
            free_slots--;
        } else if (e->kind == (uint8_t)AM_PA_KIND_RESET) {
            pa_filter_zero(p);           /* ADR-0045 A1.D4 as amended: the RESET entry */
        } else {
            return AM_ERROR_INVALID_ARGUMENT;   /* unreachable: the append validates the kind */
        }
        p->cursor.entry++;
    }
    if (rec->closed && p->cursor.entry >= rec->pa_n) {
        p->cursor.serial = rec->serial + 1u;
        p->cursor.entry = 0u;
    }
    return AM_OK;
}

int am_paula_state_equal(const am_paula_t *a, const am_paula_t *b)
{
    if (a == NULL || b == NULL) {
        return 0;
    }
    return memcmp(a->aud_flt_bq, b->aud_flt_bq, sizeof(a->aud_flt_bq)) == 0
        && memcmp(a->aud_flt_op, b->aud_flt_op, sizeof(a->aud_flt_op)) == 0;
}

unsigned am_paula_ring_free(const am_paula_t *p, uint64_t read_index)
{
    uint64_t pending;
    if (p == NULL || read_index > p->samples_produced) {
        return 0u;
    }
    pending = p->samples_produced - read_index;
    return pending >= p->ring_cap ? 0u : (unsigned)(p->ring_cap - pending);
}

int am_paula_sample_at(const am_paula_t *p, uint64_t read_index, am_pa_sample_t *out)
{
    if (p == NULL || out == NULL || read_index >= p->samples_produced) {
        return 0;
    }
    *out = p->ring[read_index % p->ring_cap];
    return 1;
}

/* ------------------------------------------------------------------------
 * The bus's duties on the record (ADR-0067 D2, D4)
 * ------------------------------------------------------------------------ */

am_status_t am_pa_record_append(am_den_record_t *rec, uint8_t kind, uint8_t hpos,
                                const int8_t *outsample4, const uint16_t *vol4)
{
    am_pa_entry_t *e;
    unsigned x;

    if (rec == NULL || rec->closed) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (kind != (uint8_t)AM_PA_KIND_TAP && kind != (uint8_t)AM_PA_KIND_RESET) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (kind == (uint8_t)AM_PA_KIND_TAP && (outsample4 == NULL || vol4 == NULL)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (rec->pa_n >= AM_PA_ENTRY_CAP) {
        return AM_ERROR_CAPACITY;        /* the caller raises the overflow flag */
    }
    e = &rec->pa[rec->pa_n];
    e->kind = kind;
    e->hpos = hpos;
    for (x = 0u; x < 4u; x++) {
        e->outsample[x] = (kind == (uint8_t)AM_PA_KIND_TAP) ? outsample4[x] : 0;
        e->vol[x] = (kind == (uint8_t)AM_PA_KIND_TAP) ? vol4[x] : 0u;
    }
    rec->pa_n++;
    return AM_OK;
}

static uint64_t pa_fnv(uint64_t h, const void *v, size_t n)
{
    const uint8_t *b = (const uint8_t *)v;
    size_t i;
    for (i = 0; i < n; i++) {
        h ^= b[i];
        h *= 0x100000001b3ull;
    }
    return h;
}

/* FNV-1a 64 in the host's native byte order, as am_den_record_close computes
 * Denise's: pa_n, then per entry kind, hpos, outsample[0..3], vol[0..3]
 * (ADR-0067 D4). The cursor is not part of the record. */
void am_pa_record_close(am_den_record_t *rec)
{
    uint64_t h = 0xcbf29ce484222325ull;
    unsigned i;

    if (rec == NULL) {
        return;
    }
    h = pa_fnv(h, &rec->pa_n, sizeof rec->pa_n);
    for (i = 0u; i < rec->pa_n; i++) {
        const am_pa_entry_t *e = &rec->pa[i];
        h = pa_fnv(h, &e->kind, 1);
        h = pa_fnv(h, &e->hpos, 1);
        h = pa_fnv(h, e->outsample, 4);
        h = pa_fnv(h, &e->vol[0], 2);
        h = pa_fnv(h, &e->vol[1], 2);
        h = pa_fnv(h, &e->vol[2], 2);
        h = pa_fnv(h, &e->vol[3], 2);
    }
    rec->pa_digest = h;
}

/* ------------------------------------------------------------------------
 * TEST ONLY (ADR-0067 D5)
 * ------------------------------------------------------------------------ */

am_status_t am_paula_test_append(am_den_record_t *rec, uint8_t kind, uint8_t hpos,
                                 const int8_t outsample[4], const uint16_t vol[4])
{
    return am_pa_record_append(rec, kind, hpos, outsample, vol);
}

am_status_t am_paula_test_shrink_ring(am_paula_t *p, unsigned cap)
{
    if (p == NULL || cap == 0u || cap > AM_PA_RING) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (p->samples_produced != 0u) {
        return AM_ERROR_INVALID_ARGUMENT;   /* the slot arithmetic assumes an empty ring */
    }
    p->ring_cap = (uint32_t)cap;
    p->ring_w = 0u;
    return AM_OK;
}
