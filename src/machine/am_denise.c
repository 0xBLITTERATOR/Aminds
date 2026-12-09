/*
 * am_denise.c - Denise's process (ADR-0066, R0518, ratified 2026-10-03).
 *
 * The composition is the Frozen Reference's `den_*` code of am_chipset.c
 * (ADR-0037 playfield, ADR-0038 sprites, ADR-0039/0051 collisions, ADR-0042
 * quiescence flags, ADR-0053 hoists, ADR-0054 D2 quiet runs), moved here
 * MECHANICALLY: every `chipset->X` became `den->X`, where X is either
 * Denise's own state or her PRIVATE IMAGE of the registers the bus process
 * records for her (ADR-0066 D2). Nothing of am_chipset_t is reachable from
 * these functions (ADR-0063 D5's assertion, met structurally). The pending
 * run, the flush and am_chipset_denise_sync of ADR-0054 D1/D4 do not exist
 * here: the LINE RECORD (ADR-0066 D1) is the run and the close of the line
 * is its one trigger. The line's collisions go to a working delta with
 * per-bit order keys (D4), never to a live register.
 *
 * Phase within a clock (D1/D2): ENGINE entries (Copper, sprite DMA, the
 * landing) are applied before den_tick(h), CPU entries and resets after.
 */
#include "aminds/am_denise.h"
#include "aminds/am_engine_profile.h"
#include <string.h>
#include <stddef.h>
#ifdef AM_SIMD_NEON
/* R0583 (ADR-0094 D2, NP-5.8): the sprite kernel's interface and the _Static_asserts that pin every offset it uses, compiled in every
 * configuration this unit is built in with the kernel */
#include "am_den_neon_layout.h"
#endif
#if defined(AM_DENISE_SPR_NEON_SELFTEST) && !defined(AM_SIMD_NEON)
#error "AM_DENISE_SPR_NEON_SELFTEST compares the kernel with the scalar text: it needs AM_SIMD_NEON"
#endif

static void den_load_words(am_denise_t *den, const uint16_t *words)
{
    unsigned i;

    /*
     * R0433 (ADR-0042 D2) - THE PLAYFIELD QUIESCENCE FLAG IS CLEARED
     * HERE, INSIDE THE CALLEE, AND THAT PLACEMENT IS THE WHOLE POINT.
     *
     * This function has exactly TWO callers by D6's rule above, and
     * BOTH end quiescence: the BPL1DAT register case, which a CPU write
     * and a Copper MOVE reach, and bpl_tick's plane-1 landing, which
     * the fetch engine reaches. Clearing at the register case alone -
     * ADR-0042's own Gate 1 draft - would have left every DMA-FED
     * DISPLAY GATED, i.e. blank, which is the defect Gate 2 attempt 1's
     * B-1 found. One line in the callee covers both writers, keeps the
     * call count at two (check 3) and adds no third cross-engine call.
     *
     * It is unconditional and needs no test: the assignment below sets
     * den_sr_left to 16, so the predicate is false the moment this
     * function returns, whatever it was before.
     *
     * R0551 (ADR-0037 Amendment A1, RATIFIED 2026-11-02): the last
     * sentence now reads "the append below leaves a word pending, so the
     * predicate (whose third term is 'no word pending', D7-A1) is false
     * the moment this function returns". The clear, its placement and
     * the two callers are unchanged.
     */
    unsigned j;

    den->den_pf_quiet = 0u;
    /* R0580 (ADR-0037 A3, D-A3.9, C-DN16; his answer to B1, "a: come gli emulatori (Recommended)"): EVERY BPL1DAT LOAD OPENS THE PICTURE
     * LINE'S GATE - here in the callee, so both callers (the register case and the plane-1 landing) do, and no call site is added */
    den->den_pgate = 1u;

    /*
     * R0551 (ADR-0037 A1, D1-A1, R1 of specs/scroll_delayed_load.md):
     * THE TRIGGER QUEUES, IT NO LONGER LOADS. The six words become a
     * pending entry, age 0 in the first period this engine runs after
     * the landing (a DMA landing or a Copper MOVE before this clock's
     * den_tick, a CPU write after it - C-DN1, unchanged), pending for
     * both parities; den_shift_cck loads it per parity at its compare
     * point. A FOURTH LANDING DISCARDS THE OLDEST, whose words never
     * display - an invention (C-DN11): one writer lands at most every
     * four colour clocks (a 68000 MOVE.W Dn,(An) is 8 CPU clocks = 4
     * colour clocks, a Copper MOVE 4, hires DMA 4), so three entries
     * hold any single writer (D2-A1) and only two writers reach this.
     */
    if (den->den_dl.n == AM_DEN_DL_DEPTH) {
        for (j = 1u; j < AM_DEN_DL_DEPTH; j++) {
            for (i = 0u; i < 6u; i++) {
                den->den_dl.w[j - 1u][i] = den->den_dl.w[j][i];
            }
            den->den_dl.age[j - 1u] = den->den_dl.age[j];
            den->den_dl.pend[j - 1u] = den->den_dl.pend[j];
        }
        den->den_dl.n--;
    }
    for (i = 0u; i < 6u; i++) {
        den->den_dl.w[den->den_dl.n][i] = words[i];
    }
    den->den_dl.age[den->den_dl.n] = 0u;
    den->den_dl.pend[den->den_dl.n] = 3u;           /* bit 0 parity 0 (planes 1, 3, 5), bit 1 parity 1 (planes 2, 4, 6) */
    den->den_dl.n++;
}

static uint16_t den_colour(const am_denise_t *den, uint8_t b, uint8_t cpath,
                           int pf2_in_front, uint8_t *out_code,
                           uint8_t *out_pf1, uint8_t *out_pf2)
{
    uint8_t code = (uint8_t)(b & 0x3Fu);

    *out_code = code;
    *out_pf1 = 0u;
    *out_pf2 = 0u;

    if (cpath == 1u) {   /* DUAL PLAYFIELD */
        /*
         * DUAL PLAYFIELD (F-DN10, node007A/node007C, Tables 3-10/3-11).
         * "All odd-numbered bitplanes are grouped together and all
         * even-numbered bitplanes are grouped together", PF1 = planes
         * 1, 3, 5 with plane 5 most significant, PF2 = planes 2, 4, 6
         * with plane 6 most significant.
         *
         * Code 000 is "Transparent mode" in BOTH tables; PF2's 001-111
         * select COLOR9-COLOR15, which is the +8 below and is the
         * table's own numbering, not an offset invented here. Figure
         * 3-12's legend supplies the both-transparent case: "The
         * background color shows through where there are transparent
         * sections of both playfields."
         *
         * PF2PRI (BPLCON2 bit 6) decides which one is in front of the
         * other, and the rule here is front-then-back-then-background:
         * it is the PLAYFIELD PATH's answer alone. Since R0428 the
         * sprite merge follows, in den_sprites, and it may override this
         * colour with a sprite's, with one playfield's OWN colour, or
         * with nothing at all - node0159's worked case is cyclic, so
         * "the combined colour" is not always the right answer once a
         * sprite is present (ADR-0038 D4). Which is why the two codes
         * leave this function beside the colour.
         */
        uint8_t pf1 = (uint8_t)((b & 1u) | (((b >> 2) & 1u) << 1) | (((b >> 4) & 1u) << 2));
        uint8_t pf2 = (uint8_t)(((b >> 1) & 1u) | (((b >> 3) & 1u) << 1) | (((b >> 5) & 1u) << 2));
        uint8_t front = pf2_in_front ? pf2 : pf1;
        uint8_t back = pf2_in_front ? pf1 : pf2;
        unsigned front_base = pf2_in_front ? 8u : 0u;
        unsigned back_base = pf2_in_front ? 0u : 8u;

        *out_pf1 = pf1;
        *out_pf2 = pf2;
        if (front != 0u) {
            return den->colour[front_base + front];
        }
        if (back != 0u) {
            return den->colour[back_base + back];
        }
        return den->colour[0];
    }

    if (cpath == 2u) {   /* HOLD-AND-MODIFY: HOMOD, !DBLPF, !HIRES, BPU >= 5 (7 admitted; it
                          * masks every plane, so ctrl = 0 and COLOR00 results) - per CCK */
        /*
         * HOLD-AND-MODIFY (F-DN11, node008F's four bullets, Table
         * 3-19). All four conditions are tested and none is assumed:
         * HOMOD = 1, DBLPF = 0 (the branch above returned), HIRES = 0,
         * and BPU 101 or 110.
         *
         * "If the 6-5 bit combination from planes 6 and 5 for any given
         * pixel is 00, normal color selection procedure is followed" -
         * the bits from planes 4-1 choose one of registers 0-15. "If
         * only five bitplanes are used, the data from the sixth plane is
         * automatically supplied with the value as 0", which the caller's
         * BPU masking has already done. 01 replaces the four BLUE bits
         * of the pixel to the left, 10 the four RED bits, 11 the four
         * GREEN bits.
         *
         * `den_hold` IS THE PREVIOUS EMITTED COLOUR, border and line
         * boundaries included, never reset - convention C-DN2 over the
         * corpus's silence about the first pixel after a border. It is
         * the rule that needs no reset AND gives COLOR00 anyway wherever
         * the border precedes the window, which is every standard
         * display.
         */
        uint8_t ctrl = (uint8_t)((((b >> 5) & 1u) << 1) | ((b >> 4) & 1u));
        uint16_t data = (uint16_t)(code & 0x0Fu);

        switch (ctrl) {
        case 0u:
            return den->colour[data];
        case 1u:
            return (uint16_t)((den->den_hold & 0x0FF0u) | data);
        case 2u:
            return (uint16_t)((den->den_hold & 0x00FFu) | (uint16_t)(data << 8));
        default:
            return (uint16_t)((den->den_hold & 0x0F0Fu) | (uint16_t)(data << 4));
        }
    }

    if (cpath == 3u) {   /* EXTRA HALF-BRITE: !HOMOD, !DBLPF, BPU 6 - decoded per CCK */
        /*
         * EXTRA HALF-BRITE (F-DN12, node0098): "Set HOMOD=0 (bit 11)
         * and DBLPF=0 (bit 10) ... the information in bitplane 6
         * controls an intensity reduction in the other 5 bitplanes. The
         * color register output selected by the first five bitplanes is
         * shifted to half-intensity by the sixth bitplane."
         *
         * NO HIRES CONDITION IS TESTED, and none is invented: node0098
         * states BPU = 6, HOMOD = 0, DBLPF = 0 and nothing about
         * resolution. EHB cannot ARISE in hires because the fetch
         * pattern has no cells for planes 5 and 6 (F-DN9/F-BP12) - an
         * emergent fact, not a rule of Denise's, and modelling it as a
         * rule would be inventing one.
         *
         * "SHIFTED TO HALF-INTENSITY" IS ONE RIGHT SHIFT PER 4-BIT
         * COMPONENT - convention C-DN4 over unprinted arithmetic; the
         * $0777 mask is what keeps each component's shifted-out bit from
         * landing in the next component down. Trigger: a hardware
         * measurement of an EHB colour.
         */
        uint16_t rgb = den->colour[code & 31u];

        if (((b >> 5) & 1u) != 0u) {
            rgb = (uint16_t)((rgb >> 1) & 0x0777u);
        }
        return rgb;
    }

    /*
     * ORDINARY SELECTION (F-DN9, Table 3-17). "Values in the highest
     * numbered bitplane have the highest significance", the bits form
     * the register number, and a plane above BPU contributes 0 because
     * the caller masked it.
     *
     * `code & 31` DROPS PLANE 6'S BIT, and that is convention C-DN3
     * rather than arithmetic: Table 3-17 is a FIVE-BIT table and the
     * corpus never says what a sixth bit does outside dual playfield,
     * HAM and EHB. This branch is also where HOMOD lands when its own
     * conditions are unmet (HIRES set, or BPU < 5) - "normal selection
     * applies", the same convention's other half. Trigger: a hardware
     * result for HOMOD with HIRES, or for BPU 4.
     *
     * Hires is limited to 16 colours by the same emergent fetch-cell
     * fact as dual playfield's, not by a rule here.
     */
    return den->colour[code & 31u];
}

#ifdef AM_DENISE_HOISTS_SELFTEST
/*
 * R0445 (ADR-0053 D3.ii) - THE PRESERVED PRE-CHANGE den_colour, the
 * oracle of test_denise_hoists (C-M2). Copied WHOLESALE from
 * main:src/machine/am_chipset.c at 1826cc62, lines 6792-6934; the ONE
 * edit is the function's name (the diff is in the test's header). It
 * re-derives the colour path from bplcon0/bplcon2 per call, exactly as
 * the pre-R0445 code did. Compiled into NO shipped or host build.
 */
static uint16_t den_colour_reference(const am_denise_t *den, uint8_t b, uint8_t *out_code,
                           uint8_t *out_pf1, uint8_t *out_pf2)
{
    uint8_t code = (uint8_t)(b & 0x3Fu);
    int hires = (den->bplcon0 & AM_CHIPSET_BPLCON0_HIRES) != 0u;
    int homod = (den->bplcon0 & AM_CHIPSET_BPLCON0_HOMOD) != 0u;
    int dblpf = (den->bplcon0 & AM_CHIPSET_BPLCON0_DBLPF) != 0u;
    uint8_t bpu = (uint8_t)((den->bplcon0 >> AM_CHIPSET_BPLCON0_BPU_SHIFT) & 7u);

    *out_code = code;
    *out_pf1 = 0u;
    *out_pf2 = 0u;

    if (dblpf) {
        /*
         * DUAL PLAYFIELD (F-DN10, node007A/node007C, Tables 3-10/3-11).
         * "All odd-numbered bitplanes are grouped together and all
         * even-numbered bitplanes are grouped together", PF1 = planes
         * 1, 3, 5 with plane 5 most significant, PF2 = planes 2, 4, 6
         * with plane 6 most significant.
         *
         * Code 000 is "Transparent mode" in BOTH tables; PF2's 001-111
         * select COLOR9-COLOR15, which is the +8 below and is the
         * table's own numbering, not an offset invented here. Figure
         * 3-12's legend supplies the both-transparent case: "The
         * background color shows through where there are transparent
         * sections of both playfields."
         *
         * PF2PRI (BPLCON2 bit 6) decides which one is in front of the
         * other, and the rule here is front-then-back-then-background:
         * it is the PLAYFIELD PATH's answer alone. Since R0428 the
         * sprite merge follows, in den_sprites, and it may override this
         * colour with a sprite's, with one playfield's OWN colour, or
         * with nothing at all - node0159's worked case is cyclic, so
         * "the combined colour" is not always the right answer once a
         * sprite is present (ADR-0038 D4). Which is why the two codes
         * leave this function beside the colour.
         */
        uint8_t pf1 = (uint8_t)((b & 1u) | (((b >> 2) & 1u) << 1) | (((b >> 4) & 1u) << 2));
        uint8_t pf2 = (uint8_t)(((b >> 1) & 1u) | (((b >> 3) & 1u) << 1) | (((b >> 5) & 1u) << 2));
        int pf2_in_front = (den->bplcon2 & AM_CHIPSET_BPLCON2_PF2PRI) != 0u;
        uint8_t front = pf2_in_front ? pf2 : pf1;
        uint8_t back = pf2_in_front ? pf1 : pf2;
        unsigned front_base = pf2_in_front ? 8u : 0u;
        unsigned back_base = pf2_in_front ? 0u : 8u;

        *out_pf1 = pf1;
        *out_pf2 = pf2;
        if (front != 0u) {
            return den->colour[front_base + front];
        }
        if (back != 0u) {
            return den->colour[back_base + back];
        }
        return den->colour[0];
    }

    if (homod && !hires && bpu >= 5u) {
        /*
         * HOLD-AND-MODIFY (F-DN11, node008F's four bullets, Table
         * 3-19). All four conditions are tested and none is assumed:
         * HOMOD = 1, DBLPF = 0 (the branch above returned), HIRES = 0,
         * and BPU 101 or 110.
         *
         * "If the 6-5 bit combination from planes 6 and 5 for any given
         * pixel is 00, normal color selection procedure is followed" -
         * the bits from planes 4-1 choose one of registers 0-15. "If
         * only five bitplanes are used, the data from the sixth plane is
         * automatically supplied with the value as 0", which the caller's
         * BPU masking has already done. 01 replaces the four BLUE bits
         * of the pixel to the left, 10 the four RED bits, 11 the four
         * GREEN bits.
         *
         * `den_hold` IS THE PREVIOUS EMITTED COLOUR, border and line
         * boundaries included, never reset - convention C-DN2 over the
         * corpus's silence about the first pixel after a border. It is
         * the rule that needs no reset AND gives COLOR00 anyway wherever
         * the border precedes the window, which is every standard
         * display.
         */
        uint8_t ctrl = (uint8_t)((((b >> 5) & 1u) << 1) | ((b >> 4) & 1u));
        uint16_t data = (uint16_t)(code & 0x0Fu);

        switch (ctrl) {
        case 0u:
            return den->colour[data];
        case 1u:
            return (uint16_t)((den->den_hold & 0x0FF0u) | data);
        case 2u:
            return (uint16_t)((den->den_hold & 0x00FFu) | (uint16_t)(data << 8));
        default:
            return (uint16_t)((den->den_hold & 0x0F0Fu) | (uint16_t)(data << 4));
        }
    }

    /* R0556 / ADR-0037 Amendment A2 (D-A2 item 3): EHB also with BPU = 7
     * in lores, where Denise decodes six planes - the same rule as
     * den_cpath's, in this self-test copy. */
    if (!homod && (bpu == 6u || (bpu == 7u && !hires))) {
        /*
         * EXTRA HALF-BRITE (F-DN12, node0098): "Set HOMOD=0 (bit 11)
         * and DBLPF=0 (bit 10) ... the information in bitplane 6
         * controls an intensity reduction in the other 5 bitplanes. The
         * color register output selected by the first five bitplanes is
         * shifted to half-intensity by the sixth bitplane."
         *
         * NO HIRES CONDITION IS TESTED, and none is invented: node0098
         * states BPU = 6, HOMOD = 0, DBLPF = 0 and nothing about
         * resolution. EHB cannot ARISE in hires because the fetch
         * pattern has no cells for planes 5 and 6 (F-DN9/F-BP12) - an
         * emergent fact, not a rule of Denise's, and modelling it as a
         * rule would be inventing one.
         *
         * "SHIFTED TO HALF-INTENSITY" IS ONE RIGHT SHIFT PER 4-BIT
         * COMPONENT - convention C-DN4 over unprinted arithmetic; the
         * $0777 mask is what keeps each component's shifted-out bit from
         * landing in the next component down. Trigger: a hardware
         * measurement of an EHB colour.
         */
        uint16_t rgb = den->colour[code & 31u];

        if (((b >> 5) & 1u) != 0u) {
            rgb = (uint16_t)((rgb >> 1) & 0x0777u);
        }
        return rgb;
    }

    /*
     * ORDINARY SELECTION (F-DN9, Table 3-17). "Values in the highest
     * numbered bitplane have the highest significance", the bits form
     * the register number, and a plane above BPU contributes 0 because
     * the caller masked it.
     *
     * `code & 31` DROPS PLANE 6'S BIT, and that is convention C-DN3
     * rather than arithmetic: Table 3-17 is a FIVE-BIT table and the
     * corpus never says what a sixth bit does outside dual playfield,
     * HAM and EHB. This branch is also where HOMOD lands when its own
     * conditions are unmet (HIRES set, or BPU < 5) - "normal selection
     * applies", the same convention's other half. Trigger: a hardware
     * result for HOMOD with HIRES, or for BPU 4.
     *
     * Hires is limited to 16 colours by the same emergent fetch-cell
     * fact as dual playfield's, not by a rule here.
     */
    return den->colour[code & 31u];
}
#endif /* AM_DENISE_HOISTS_SELFTEST */

/*
 * R0553 (ADR-0042 Amendment A1, D3-A1) - THE COMPARATOR'S SWITCH, compiled only
 * by releases/R0553_Denise_Replay/tests/host/test_denise_sprq.c, which
 * #includes this file. That file defines AM_DENISE_SPRQ_UNGATED, an expression
 * over its OWN state, before the #include: this unit declares no object for it
 * (Denise has no mutable file-scope state, check_component_observation.sh (7)
 * R3, which reads both branches of every #if). While the expression is
 * non-zero the sprite skip in den_sprites and the quiet run's admission in
 * den_replay_range ignore den_spr_quiet, so the instance being driven runs the
 * ungated path; the flag is still computed (its inputs are equal in both
 * machines) and compared. The default build does not contain it.
 */
#if defined(AM_DENISE_SPRQ_SELFTEST) && !defined(AM_DENISE_SPRQ_UNGATED)
#error "AM_DENISE_SPRQ_SELFTEST needs AM_DENISE_SPRQ_UNGATED, the comparator's switch expression"
#endif

#if !defined(AM_SIMD_NEON) || defined(AM_DENISE_SPR_NEON_SELFTEST)
/*
 * R0583 (ADR-0094 D2, RATIFIED by Francesco 2026-12-08; specs/neon_paths.md revision 4, NP-2.1, NP-3.1) - den_sprites' STEP 1 AND STEP 2,
 * MOVED VERBATIM into a function of their own (the comments are their own; "den_sprites" in them names the phase this function is part
 * of). It returns the presence byte STEP 2 forms. THIS TEXT IS THE CONTRACT of am_den_spr_step_neon (src/machine/am_den_neon.S): the
 * kernel must leave the same bytes and return the same byte for EVERY state and argument, reachable or not. It is compiled where the
 * kernel is not (an x86 host, an AMINDS_SMP=OFF image, the single-TU harnesses, the -DAMINDS_SIMD_NEON=OFF host build) and beside it
 * under AM_DENISE_SPR_NEON_SELFTEST (the comparator in den_sprites, T-DEN-DIFF, T-REPLAY). It reads spr_pos, spr_ctl, spr_data, spr_datb,
 * spr_armed and writes only spr_sr_a, spr_sr_b, spr_sr_left and spr_out (ADR-0038's list, unchanged).
 */
static uint8_t den_spr_step_scalar(am_denise_t *den, unsigned q, uint16_t c)
{
    unsigned n;
    uint8_t present = 0u;

    /*
     * STEP 1 - THE PIXEL BOUNDARY, AND ONLY ON AN EVEN q.
     *
     * A sprite pixel is a LOW RESOLUTION pixel whatever the playfield is
     * doing: "Sprite size is based on a pixel that is 1/320th of a
     * screen's width ... changing the resolution or interlace mode of
     * the playfield has no effect on the size or resolution of a
     * sprite" (F-DS9, node00B5). The colour clock's two lores positions
     * are its periods 0 and 2, and p = 2*hpos + (q >= 2) is exactly the
     * position of each - so the comparator and the shift run at q = 0
     * and q = 2, and on the odd periods spr_out simply HOLDS.
     *
     * NOTE THE DIFFERENCE FROM THE PLAYFIELD SERIALIZER one screenful
     * above: that one has a `hires ||` in the same test, because six
     * planes shift four times a colour clock in high resolution. This
     * one never does, and the absence of that term is the whole of
     * F-DS9 in the code.
     */
    if ((q & 1u) == 0u) {
        for (n = 0u; n < 8u; n++) {
            /*
             * THE MATCH. HSTART = SH8-1 (SPRxPOS bits 7-0) with SH0
             * (SPRxCTL bit 0) below them - nine bits, in LORES PIXELS,
             * because node00A5's ECS table calls SH0 the "140 ns
             * increment" and 140 ns is one lores pixel (F-SP3/F-DS4).
             *
             * COMPARED AGAINST p WITH NO OFFSET AT ALL, and that is the
             * release's central derivation rather than a simplification
             * (convention C-DS1, Gate 2 attempt 2's B1): the sprite
             * comparator and the display-window comparator read ONE beam
             * axis in ONE unit. node00B1 and node006F put sprites and
             * the window on the same (0,0) origin "as though the display
             * modes were low resolution and non-interlaced"; in that one
             * system DIWSTRT $81 is lores 129. Chapter 4's "add 64"
             * prose is the WINDOW REGISTER'S VALUE HALVED - node02D2's
             * own comment on DIWSTRT says "Horizontal start * 2 in low
             * byte" - added to an unhalved sprite axis, and it is a
             * RECORDED OUTLIER, not a rule. node02D3's sprite_move.asm
             * settles it: its POS bytes 64...215 are HSTART 128...430
             * against the 129...448 window, touching the left edge and
             * stopping three positions short of the right, which is what
             * "bounced around on the screen, changing direction whenever
             * it reaches an edge" means; under a +65 offset the ship
             * would run off a 454-position line. What stays conventional
             * is a +-1 pipeline offset the corpus cannot settle, and its
             * trigger is a hardware capture aligning a sprite's left
             * edge with the window's.
             *
             * AN EQUALITY, AT ONE POSITION PER LINE (F-DS13, node0040:
             * "whenever the beam counter equals the sprite horizontal
             * position value in the SPRxPOS register"), and only while
             * the channel is ARMED - "Writing to the SPRxCTL register
             * disables the sprite" (node0040). A match while the
             * converter is still shifting RELOADS it, unconditionally:
             * node00C8 states the reload without qualifying it and
             * convention C-DS2 declines to invent a qualification.
             */
            uint16_t hstart = (uint16_t)(((den->spr_pos[n] & 0x00FFu) << 1)
                                         | (den->spr_ctl[n] & 1u));

            /* R0580 (ADR-0038 Amendment A1, D-A1.1, RATIFIED 2026-12-04): THE MATCH READS DENISE'S COUNTER c, not p - D3's ONE lores beam
             * axis made explicit at the wrap: horizontal 0 and 1 never start a sprite, 454 and 455 start it in the next row's colour clock 0.
             * c = p everywhere else (den_tick's step 4). */
            if (den->spr_armed[n] != 0u && c == hstart) {
                den->spr_sr_a[n] = den->spr_data[n];
                den->spr_sr_b[n] = den->spr_datb[n];
                den->spr_sr_left[n] = 16u;
            }
            /*
             * THE SHIFT. "each parallel-to-serial converter begins
             * shifting the bits out of the converter, most significant
             * (leftmost) bit first. The shift occurs once during each
             * low resolution pixel time and continues until all 16 bits
             * have been transferred" (F-DS3). The MATCH'S OWN PIXEL
             * EMITS BIT 15 - "The most significant bit of the first data
             * word will be placed in this position on the screen"
             * (node00CD) - which is why the load above and this shift
             * are the same boundary's work, in this order.
             *
             * BIT 0 OF THE CODE IS SPRxDATA'S AND BIT 1 IS SPRxDATB'S,
             * the one thing here that is easy to get backwards: Table
             * 4-1 puts the LOW colour descriptor word first in memory,
             * node00C8 says "The first word is stored in SPRxDATA and
             * the second word in SPRxDATB", and node00BC says the HIGH
             * word "contribute[s] the leftmost digit" of the selector.
             *
             * A DRY CONVERTER EMITS 0, which is TRANSPARENT: Figure
             * 4-13 draws the shift-in grounded, and "The shifting and
             * data output does not begin again until the next time this
             * converter is loaded from the data registers".
             *
             * NOTHING RESETS ANY OF THIS AT THE LINE BOUNDARY
             * (convention C-DS7): den_tick's hpos-0 block leaves the
             * sprite converters alone exactly as it leaves the playfield
             * ones alone, so a sprite matched near the line's end spends
             * its remaining pixels at the next line's first positions.
             * node00C8's sixteen-bit run is unconditional and no source
             * mentions a clamp.
             */
            if (den->spr_sr_left[n] > 0u) {
                den->spr_out[n] =
                    (uint8_t)((uint8_t)(((den->spr_sr_b[n] >> 15) & 1u) << 1)
                              | (uint8_t)((den->spr_sr_a[n] >> 15) & 1u));
                den->spr_sr_a[n] = (uint16_t)(den->spr_sr_a[n] << 1);
                den->spr_sr_b[n] = (uint16_t)(den->spr_sr_b[n] << 1);
                den->spr_sr_left[n]--;
            } else {
                den->spr_out[n] = 0u;
            }
        }
    }

    /*
     * STEP 2 - PRESENCE, EVERY PERIOD, PER CHANNEL, WINDOW OR NOT.
     *
     * Bit n is set where sprite n's OWN two-bit code is non-zero -
     * attached or not (convention C-DS4). Presence by PAIR, ORed, would
     * foreclose CLXCON's own ENSPx choice ("Enable sprite 1 (ORed with
     * sprite 0)" is the collision logic's, per pair, under a control
     * bit), and that choice was MADE BY ADR-0039 D3: den_collide forms
     * the pair OR itself, from these per-channel bits, under ENSPx. It
     * is recorded before any early return below, so den_spr - and, since
     * R0429, den_collide's own operand - always receives it.
     */
    for (n = 0u; n < 8u; n++) {
        if (den->spr_out[n] != 0u) {
            present = (uint8_t)(present | (uint8_t)(1u << n));
        }
    }
    return present;
}
#endif

#ifdef AM_DENISE_SPR_NEON_SELFTEST
/* R0583 T-REPLAY / T-DEN-DIFF (NP-10.3): the comparator's report, DEFINED BY THE HARNESS that defines the selftest macro (no file-scope state
 * here: check_component_observation.sh (7) R3) */
void am_den_spr_neon_selftest_fail(const am_denise_t *den, unsigned q, uint16_t c, uint8_t present_neon, uint8_t present_scalar);
#endif

/*
 * ====================================================================
 * R0428 - THE SPRITE PHASE OF ONE HIRES PERIOD (ADR-0038 Decisions 3
 * and 4). ONE CALL SITE, inside den_tick, between ADR-0037 D3's step 5
 * and its step 6 - and the count is a constraint, not an observation:
 * tests/check_denise_structure.sh check (10) asserts it.
 *
 * WHAT IT READS: spr_pos, spr_ctl, spr_data, spr_datb, spr_armed - all
 * R0412's, consumed as stored - plus bplcon0's DBLPF, bplcon2's PF2P
 * and PF1P, and den_color[16..31]. THAT IT READS THE SPRITE REGISTERS
 * DIRECTLY IS LICENSED BY THE CHIP COLUMNS and is not one engine
 * reaching into another's state (Manifest Sec 14.2, Sec 15.6): node0060
 * gives SPRxDATA/SPRxDATB column D and SPRxPOS/SPRxCTL columns A D, so
 * these are DENISE'S OWN REGISTERS which Agnus's DMA merely writes.
 * spr_tick reads their vertical half, den_tick reads their horizontal
 * half, and that division is the hardware's own (ADR-0038 D3, O7).
 *
 * WHAT IT WRITES: only spr_sr_a, spr_sr_b, spr_sr_left and spr_out.
 * The presence byte and the merged colour leave through the return
 * value and *out_present; den_tick does the emitting. SINCE R0433
 * (ADR-0042 D3) IT MAY ALSO WRITE NONE OF THEM: the skip at the head of
 * the function returns the playfield colour with presence 0 when
 * den_spr_quiet says every converter holds no code, has both shifters
 * empty, and is unarmed or armed with both data words 0 (R0553, ADR-0042
 * Amendment A1, D1-A1). The ungated body would have left every field as
 * it is but one: the counter spr_sr_left of a zero-shifter channel,
 * which it would count down or reload and which nothing can read until
 * the next match reloads it or a reset zeroes it (D2-A1). The skip is
 * inside this function and not at its call site, so check (10)'s
 * single-call-site count is untouched.
 *
 * WHY A HELPER AND NOT A SECOND ENGINE AFTER den_tick (ADR-0038's
 * Alternatives): a separate pass would walk 908 periods a second time
 * and would need its own copy of the window and priority state. The
 * merge is one pass with one owner.
 * ====================================================================
 */
static uint16_t den_sprites(am_denise_t *den, unsigned q, uint16_t c,
                            int in_window, uint16_t rgb, uint8_t code,
                            uint8_t pf1, uint8_t pf2, uint8_t *out_present)
{
    unsigned k;
    unsigned group = 0u;
    uint8_t present = 0u;
    uint16_t sprite_rgb = 0u;
    int found = 0;
    uint8_t v1;
    uint8_t v2;
    int pf1_blocks;
    int pf2_blocks;

    /*
     * R0433 (ADR-0042 D3) - THE SPRITE SKIP, AS THE FIRST STATEMENT OF
     * THE FUNCTION, INSIDE THE ONE CALL SITE'S CALLEE.
     *
     * By D1's predicate no converter could RELOAD (none armed), SHIFT
     * (none loaded) or HOLD a stale code. R0553 (ADR-0042 Amendment A1,
     * D1-A1): an armed channel with both data words 0 is admitted too, so
     * a converter CAN reload and shift here - but only zeros: a match
     * loads 0 into both shifters, a shift of 0-valued shifters emits 0,
     * and every spr_out is 0 by the predicate. So step 1 would write only
     * the counter spr_sr_left of a zero-shifter channel (unobservable,
     * D2-A1), step 2's presence byte is 0, step 3 finds no object and
     * step 4's resolver is never reached. The ungated function returns
     * `rgb` with *out_present 0 - and that is exactly what these lines do.
     *
     * IT RETURNS `rgb` AND NOT `sprite_rgb`, and the distinction is a
     * mutation ADR-0042 D5 obligation 10 names: `sprite_rgb` is the
     * local's initial 0 here, and returning it would paint black over
     * every idle line. *out_present is written BEFORE the return, so
     * the period's presence still reaches den_collide and the den_spr
     * buffer, carrying the 0 the ungated loop would have carried
     * (ADR-0038 D5, C-DS4).
     *
     * The eight spr_out stay 0, which is what the ungated loop would
     * have left them.
     */
    if (den->den_spr_quiet != 0u
#ifdef AM_DENISE_SPRQ_SELFTEST
            && !(AM_DENISE_SPRQ_UNGATED)
#endif
            ) {
        *out_present = 0u;
        return rgb;
    }

#ifdef AM_SIMD_NEON
    /*
     * R0583 (ADR-0094 D2, RATIFIED by Francesco 2026-12-08; specs/neon_paths.md revision 4, NP-3.4) - STEP 1 AND STEP 2 IN THE KERNEL.
     * am_den_spr_step_neon (am_den_neon.S) does den_spr_step_scalar's work for the eight converters at once and returns the same presence
     * byte; the scalar text below IS its contract (NP-2.1), proved by T-DEN-DIFF and, inside the replay, by the selftest comparator here.
     * The two base addresses are the two contiguous blocks of am_den_neon_layout.h, whose offsets are pinned against this structure.
     *
     * THE EARLY EXIT IS EXACT (NP-3.4): STEP 3's four branches each need a non-zero spr_out of the pair, so present == 0 means found stays
     * 0 and the scalar text's `if (!found || !in_window) return rgb;` is taken with *out_present 0 - the same rgb, NOT sprite_rgb (ADR-0042
     * D5 obligation 10; mutant MD15), and *out_present written BEFORE the return (MD16).
     */
#ifdef AM_DENISE_SPR_NEON_SELFTEST
    /* the comparator (T-REPLAY, NP-10.3): the scalar text on the saved state, the state restored, then the kernel; any difference in the
     * presence byte or in the four written arrays is reported to the harness's hook. The kernel's result is the state left behind. */
    uint16_t st_a0[8], st_b0[8], st_a1[8], st_b1[8];
    uint8_t st_l0[8], st_o0[8], st_l1[8], st_o1[8];
    uint8_t st_ps;
    memcpy(st_a0, den->spr_sr_a, sizeof st_a0);
    memcpy(st_b0, den->spr_sr_b, sizeof st_b0);
    memcpy(st_l0, den->spr_sr_left, sizeof st_l0);
    memcpy(st_o0, den->spr_out, sizeof st_o0);
    st_ps = den_spr_step_scalar(den, q, c);
    memcpy(st_a1, den->spr_sr_a, sizeof st_a1);
    memcpy(st_b1, den->spr_sr_b, sizeof st_b1);
    memcpy(st_l1, den->spr_sr_left, sizeof st_l1);
    memcpy(st_o1, den->spr_out, sizeof st_o1);
    memcpy(den->spr_sr_a, st_a0, sizeof st_a0);
    memcpy(den->spr_sr_b, st_b0, sizeof st_b0);
    memcpy(den->spr_sr_left, st_l0, sizeof st_l0);
    memcpy(den->spr_out, st_o0, sizeof st_o0);
#endif
    present = am_den_spr_step_neon(&den->spr_pos[0], &den->spr_sr_a[0], q, c);
#ifdef AM_DENISE_SPR_NEON_SELFTEST
    if (present != st_ps || memcmp(st_a1, den->spr_sr_a, sizeof st_a1) != 0 || memcmp(st_b1, den->spr_sr_b, sizeof st_b1) != 0
        || memcmp(st_l1, den->spr_sr_left, sizeof st_l1) != 0 || memcmp(st_o1, den->spr_out, sizeof st_o1) != 0) {
        am_den_spr_neon_selftest_fail(den, q, c, present, st_ps);   /* the period: den_line_vpos, c (the lores position), q */
    }
#endif
    *out_present = present;
    if (present == 0u) {
        return rgb;
    }
#else
    present = den_spr_step_scalar(den, q, c);
    *out_present = present;
#endif

    /*
     * STEP 3 - THE WINNING OBJECT: "the lower-numbered sprites appearing
     * in front of (having higher screen priority than) the
     * higher-numbered sprites" (node0156), which cannot be changed by
     * any register. Scanning the four PAIRS in order, and inside a pair
     * the even channel before the odd, IS that ordering - an attached
     * pair is ONE object carrying its even channel's number.
     *
     * THE GROUP IS channel / 2 IN EVERY CASE ("For playfield priority
     * and collision purposes only, sprites are treated as four groups of
     * two sprites each" - node0157), which is the loop index k, so there
     * is one expression here and not two.
     *
     * ATTACHED (F-DS5): code4 = odd << 2 | even, colour COLOR16 + code4,
     * 0 transparent (Tables 4-5/4-7). The partner-absent cases need NO
     * OVERLAP TEST and none is written: with the absent channel's bits
     * zero the same arithmetic gives 1-3 for the even channel alone and
     * 4, 8, 12 for the odd - which is node00C6's own revert sentence,
     * "color registers 17-19" and "color registers 20, 24, and 28"
     * (convention C-DS3).
     *
     * UNATTACHED (Table 4-6): each channel is its own object, colour
     * COLOR16 + 4k + code, so pair 0 selects 17-19, pair 1 21-23, pair 2
     * 25-27 and pair 3 29-31, the first register of each four being the
     * one that "is ignored by sprites" (node00B7).
     *
     * ATT IS READ FROM THE ODD CHANNEL'S CONTROL WORD ONLY: "Attachment
     * is in effect only when the ATTACH bit ... is set to 1 in the data
     * structure for the odd-numbered sprite" (node00C6), and node003F
     * prints the row as "odd sprites". Bit 7 of an even channel's CTL
     * is stored and read by nobody.
     */
    for (k = 0u; k < 4u && !found; k++) {
        unsigned even = 2u * k;
        unsigned odd = even + 1u;

        if ((den->spr_ctl[odd] & AM_CHIPSET_SPRCTL_ATT) != 0u) {
            uint8_t code4 = (uint8_t)((uint8_t)(den->spr_out[odd] << 2)
                                      | den->spr_out[even]);

            if (code4 != 0u) {
                sprite_rgb = den->colour[16u + code4];
                group = k;
                found = 1;
            }
        } else if (den->spr_out[even] != 0u) {
            sprite_rgb = den->colour[16u + 4u * k + den->spr_out[even]];
            group = k;
            found = 1;
        } else if (den->spr_out[odd] != 0u) {
            sprite_rgb = den->colour[16u + 4u * k + den->spr_out[odd]];
            group = k;
            found = 1;
        }
    }

    /*
     * NO OBJECT, OR OUTSIDE THE WINDOW: the playfield path's colour
     * stands and the resolver is skipped. The border hides sprites
     * exactly as it hides the playfield - "Adjustment of display window
     * size affects the entire display area, including the border and the
     * sprites, not just the playfield. You cannot display objects
     * outside of the defined display window" (F-DS7, node006F) - and it
     * hides them without disturbing a single converter, which is why
     * the presence byte above was written first.
     */
    if (!found || !in_window) {
        return rgb;
    }

    /*
     * STEP 4 - THE VIDEO PRIORITY RESOLVER (ADR-0038 Decision 4).
     *
     * A SPRITE GROUP g IS IN FRONT OF PLAYFIELD PFn IF AND ONLY IF
     * g < PFnP. That single relation is what Table 7-2 IS: its first row
     * "000  PF1 SP01 SP23 SP45 SP67" puts the playfield in front of
     * every group and its last "100  SP01 SP23 SP45 SP46 PF1" behind
     * every one, and no other rule admits both.
     *
     * THE RESOLUTION IS NOT "front, then back": node0159's own worked
     * case is CYCLIC. With PF2PRI = 1, PF2P = 010 and PF1P = 000,
     * "playfield 1 is in front of sprite 0 or 1; and sprites 0 through 3
     * are in front of playfield 2. However, playfield 2 is in front of
     * playfield 1 in any area where they overlap and where playfield 2
     * is not blocked by sprites 0 through 3" - Figure 7-3's sprite
     * vanishing behind PF1 while it flies over PF2. So the question is
     * which playfields BLOCK the sprite, and the answer decides:
     *
     *   neither blocks  -> the sprite;
     *   only PFn blocks -> THAT PLAYFIELD'S OWN COLOUR, which is NOT
     *                      R0427's combined rgb, because the other
     *                      playfield may be in front of it by PF2PRI
     *                      and yet behind the sprite;
     *   both block      -> R0427's rgb, PF2PRI's order between the two
     *                      unchanged.
     */
    v1 = (uint8_t)(den->bplcon2 & AM_CHIPSET_BPLCON2_PF1P_MASK);
    v2 = (uint8_t)((den->bplcon2 & AM_CHIPSET_BPLCON2_PF2P_MASK)
                   >> AM_CHIPSET_BPLCON2_PF2P_SHIFT);

    if ((den->bplcon0 & AM_CHIPSET_BPLCON0_DBLPF) != 0u) {
        /*
         * DUAL PLAYFIELD. Presence is transparency: code 000 is
         * "Transparent mode" in both Tables 3-10 and 3-11, so PF1 is
         * present iff pf1 != 0 and PF2 iff pf2 != 0. The codes come from
         * den_colour and are NOT re-derived here (ADR-0038 D8's C2).
         */
        pf1_blocks = (pf1 != 0u) && !(group < (unsigned)v1);
        pf2_blocks = (pf2 != 0u) && !(group < (unsigned)v2);
        if (!pf1_blocks && !pf2_blocks) {
            return sprite_rgb;
        }
        if (pf1_blocks && !pf2_blocks) {
            return den->colour[pf1];
        }
        if (!pf1_blocks && pf2_blocks) {
            return den->colour[8u + pf2];
        }
        return rgb;
    }

    /*
     * SINGLE PLAYFIELD. The playfield is present iff R0427's planar code
     * is non-zero, and its placement is PF2P - node0159's own "Be
     * careful" box, verbatim: "PF2P2 - PF2P0, bits 5-3, are the priority
     * bits for normal (non-dual) playfields". PF1P IS NOT CONSULTED, and
     * the omission is the source's rather than an oversight.
     *
     * When the playfield wins, R0427's rgb is returned WHOLE - HAM and
     * EHB included, because in single-playfield mode the combined colour
     * IS the playfield's own.
     */
    if (code == 0u || group < (unsigned)v2) {
        return sprite_rgb;
    }
    return rgb;
}

/*
 * ====================================================================
 * R0429 - THE COLLISION PHASE OF ONE HIRES PERIOD (ADR-0039 Decision
 * 3). ONE CALL SITE, inside den_tick, IMMEDIATELY AFTER den_sprites -
 * and the count and the position are both constraints, not
 * observations: tests/check_denise_structure.sh check (12) asserts
 * them. The position is what makes the period's sprite presence
 * available at all, den_sprites being the one site that computes it
 * (ADR-0038 D6).
 *
 * WHAT IT READS: clxcon, and the THREE VALUES THE PERIOD ALREADY
 * COMPUTED - the planar `code` (R0427), the `present` byte (R0428) and
 * the window flag. It reads NO buffer: den_code and den_spr keep the
 * Sec 21.3 publication role their own releases gave them and gain no
 * in-machine reader (ADR-0039 D1's C6). WHAT IT WRITES: clxdat, and
 * nothing else. The phase is PURE in every other respect - it cannot
 * change a pixel, and two machines differing only in CLXCON emit
 * identical lines.
 *
 * IT IS PRE-PRIORITY BY CONSTRUCTION (ADR-0039 D3's O1): a sprite
 * hidden behind a playfield still collides, because node015B says
 * objects "attempt to overlap" and not that they are displayed - and
 * `present` is written before den_sprites' resolver runs, so no rule
 * has to be written for it.
 *
 * NO EARLY-OUT ON THE CONTINUOUS PATH, deliberately (ADR-0039's
 * Consequences): with CLXCON = 0 every in-window period sets bit 0, and
 * that is a fidelity requirement rather than a degenerate case to
 * optimise away. Recorded here so nobody later "improves" it.
 *
 * R0433 (ADR-0042 D3, amending ADR-0039 D3 and D4's "no early-out"
 * register row IN PLACE) SHARPENS THAT SENTENCE TO WHAT IT ACTUALLY
 * PROTECTS, WHICH IS THE WRITE.
 *
 * The bit is still set on EVERY in-window period, gated or not; that
 * has not moved and is what must never be "improved" away. What HAS
 * gone is the six-plane loop that computed a constant: when `code` is 0
 * and `present` is 0 - which is every period of a quiescent engine, and
 * a great many periods of a busy one - the fifteen-bit evaluation
 * reduces to three operations, and the closed form below computes the
 * SAME answer the loop computed. It is a simplification of the
 * function, not a gate on it: it runs whether or not either quiescence
 * flag is set, and the golden covers it on every scenario.
 *
 * The derivation, spelled because Manifest Sec 7.2 forbids an
 * unexplained constant: with code = 0 every plane's bit is 0, so the
 * loop clears cpf1/cpf2 exactly for the ENABLED planes whose MVBP bit
 * is 1; cpf1 && cpf2 is therefore true iff no CLXCON-enabled plane has
 * its match value set. With present = 0 every sp[k] is false, so the
 * four sprite-playfield rows and the six sprite-sprite rows contribute
 * nothing and no sprite bit can appear. hits is PF1_PF2 or 0.
 * ====================================================================
 */
/*
 * R0443 (ADR-0051) - COLLISION DETECTION IS TABLE-DRIVEN. `hits` is a pure
 * function of (code, present, clxcon); clxcon changes rarely (reset + the
 * CLXCON register write), so the two clxcon-dependent tables
 * (den->clx_cpf_lut, den->clx_sp_lut) are rebuilt eagerly on every
 * clxcon change by den_collide_rebuild, and the clxcon-INDEPENDENT combination
 * table g_clx_hits_lut is a constant expression. den_collide then does one indexed OR.
 * The arithmetic in build/rebuild is EXACTLY ADR-0039 steps 2-4 (the same the
 * pre-R0443 per-pixel den_collide ran), lifted to a per-clxcon build; CLXDAT
 * is bit-identical every period. The window rule (C-CX1), the OR-accumulation
 * (C-CX2) and every convention (C-CX6/7/8, F-CX2..F-CX5) are unchanged - see
 * ADR-0039 and den_collide_reference (the preserved monolithic form, kept as
 * the exhaustive host oracle, compiled out of the shipped image).
 */
/* The combination table is a CONSTANT EXPRESSION (ADR-0066 Amendment A1, A1.D5):
 * (cpf<<4)|sp -> CLXDAT bits, clxcon-independent, from ADR-0039 step 4's bit
 * rule and ADR-0051's index (cpf1<<5)|(cpf2<<4)|sp, written with the
 * AM_CHIPSET_CLXDAT_* constants by name and no hand-typed value (Manifest 7.2).
 * Bit 0 of the index is sp[0] ... bit 3 is sp[3]; bit 4 is cpf2, bit 5 cpf1.
 * It is never written, so two machines initialised on two threads share it
 * without a race (Manifest 16.3: no global mutable state). */
#define DEN_CLX_BIT(i, k)    (((i) >> (k)) & 1u)
#define DEN_CLX_PAIR(i, a, b, m) ((DEN_CLX_BIT(i, a) && DEN_CLX_BIT(i, b)) ? (m) : 0u)
#define DEN_CLX_SPK(i, k)    ((DEN_CLX_BIT(i, k) && DEN_CLX_BIT(i, 5)) ? (AM_CHIPSET_CLXDAT_PF1_SP01 << (k)) : 0u) | \
                             ((DEN_CLX_BIT(i, k) && DEN_CLX_BIT(i, 4)) ? (AM_CHIPSET_CLXDAT_PF2_SP01 << (k)) : 0u)
#define DEN_CLX_HITS(i) ((uint16_t)( \
      DEN_CLX_PAIR(i, 5, 4, AM_CHIPSET_CLXDAT_PF1_PF2) \
    | (DEN_CLX_SPK(i, 0)) | (DEN_CLX_SPK(i, 1)) | (DEN_CLX_SPK(i, 2)) | (DEN_CLX_SPK(i, 3)) \
    | DEN_CLX_PAIR(i, 0, 1, AM_CHIPSET_CLXDAT_SP01_SP23) | DEN_CLX_PAIR(i, 0, 2, AM_CHIPSET_CLXDAT_SP01_SP45) \
    | DEN_CLX_PAIR(i, 0, 3, AM_CHIPSET_CLXDAT_SP01_SP67) | DEN_CLX_PAIR(i, 1, 2, AM_CHIPSET_CLXDAT_SP23_SP45) \
    | DEN_CLX_PAIR(i, 1, 3, AM_CHIPSET_CLXDAT_SP23_SP67) | DEN_CLX_PAIR(i, 2, 3, AM_CHIPSET_CLXDAT_SP45_SP67)))
#define DEN_CLX_ROW4(n)  DEN_CLX_HITS(n), DEN_CLX_HITS((n) + 1), DEN_CLX_HITS((n) + 2), DEN_CLX_HITS((n) + 3)
#define DEN_CLX_ROW16(n) DEN_CLX_ROW4(n), DEN_CLX_ROW4((n) + 4), DEN_CLX_ROW4((n) + 8), DEN_CLX_ROW4((n) + 12)
static const uint16_t g_clx_hits_lut[64] = {
    DEN_CLX_ROW16(0), DEN_CLX_ROW16(16), DEN_CLX_ROW16(32), DEN_CLX_ROW16(48)
};
#undef DEN_CLX_ROW16
#undef DEN_CLX_ROW4
#undef DEN_CLX_HITS
#undef DEN_CLX_SPK
#undef DEN_CLX_PAIR
#undef DEN_CLX_BIT

/*
 * Rebuild the clxcon-dependent tables. Called after EVERY clxcon change - the
 * CLXCON register write (am_chipset.c CLXCON case) and reset (clxcon = 0). The
 * two loops are ADR-0039 steps 2 (playfield presence cpf1/cpf2 from code) and
 * 3 (sprite-group presence sp[0..3] from present), lifted from per-pixel to
 * per-clxcon. clx_cpf_lut packs (cpf1<<1)|cpf2; clx_sp_lut packs sp[k] in bit k
 * - together they index g_clx_hits_lut as ((cpf<<4)|sp).
 */
static void den_collide_rebuild(am_denise_t *den)
{
    uint16_t clxcon = den->clxcon;
    uint16_t mvbp = (uint16_t)(clxcon & AM_CHIPSET_CLXCON_MVBP_MASK);
    unsigned code;
    unsigned present;
    unsigned i;
    unsigned k;

    for (code = 0u; code < 64u; code++) {   /* ADR-0039 step 2 (C-CX6/C-CX8) */
        int cpf1 = 1;
        int cpf2 = 1;

        for (i = 1u; i <= 6u; i++) {
            unsigned bit = (unsigned)(i - 1u);

            if ((clxcon & (uint16_t)(1u << (AM_CHIPSET_CLXCON_ENBP_SHIFT + bit))) == 0u) {
                continue;
            }
            if (((code >> bit) & 1u) != ((unsigned)(mvbp >> bit) & 1u)) {
                if ((i & 1u) != 0u) {
                    cpf1 = 0;
                } else {
                    cpf2 = 0;
                }
            }
        }
        den->clx_cpf_lut[code] =
            (uint8_t)(((unsigned)cpf1 << 1) | (unsigned)cpf2);
    }

    for (present = 0u; present < 256u; present++) {   /* ADR-0039 step 3 (C-CX7) */
        unsigned sp = 0u;

        for (k = 0u; k < 4u; k++) {
            unsigned even = (present >> (2u * k)) & 1u;
            unsigned odd = (present >> (2u * k + 1u)) & 1u;
            unsigned ensp = (unsigned)(clxcon >> (AM_CHIPSET_CLXCON_ENSP_SHIFT + k)) & 1u;

            if (even != 0u || (odd != 0u && ensp != 0u)) {
                sp |= (1u << k);
            }
        }
        den->clx_sp_lut[present] = (uint8_t)sp;
    }
}

#ifdef AM_COLLISION_LUT_SELFTEST
/*
 * The pre-R0443 monolithic den_collide computation, preserved VERBATIM as the
 * exhaustive host-equivalence oracle (ADR-0051 D2, C-M2 - the oracle is the
 * preserved function, never a re-typed copy). Compiled out of the shipped
 * image (AM_COLLISION_LUT_SELFTEST is defined only by test_collision_lut.c).
 */
static uint16_t den_collide_reference(const am_denise_t *den, uint8_t code,
                                      uint8_t present)
{
    uint16_t clxcon = den->clxcon;
    uint16_t mvbp = (uint16_t)(clxcon & AM_CHIPSET_CLXCON_MVBP_MASK);
    uint16_t hits = 0u;
    unsigned i;
    unsigned k;
    int cpf1 = 1;
    int cpf2 = 1;
    int sp[4];

    if (code == 0u && present == 0u) {
        hits = (((clxcon >> AM_CHIPSET_CLXCON_ENBP_SHIFT) & clxcon
                 & AM_CHIPSET_CLXCON_MVBP_MASK) == 0u)
               ? AM_CHIPSET_CLXDAT_PF1_PF2 : 0u;
    } else {
        for (i = 1u; i <= 6u; i++) {
            unsigned bit = (unsigned)(i - 1u);

            if ((clxcon & (uint16_t)(1u << (AM_CHIPSET_CLXCON_ENBP_SHIFT + bit))) == 0u) {
                continue;
            }
            if (((unsigned)(code >> bit) & 1u) != ((unsigned)(mvbp >> bit) & 1u)) {
                if ((i & 1u) != 0u) { cpf1 = 0; } else { cpf2 = 0; }
            }
        }
        for (k = 0u; k < 4u; k++) {
            unsigned even = (unsigned)(present >> (2u * k)) & 1u;
            unsigned odd = (unsigned)(present >> (2u * k + 1u)) & 1u;
            unsigned ensp = (unsigned)(clxcon >> (AM_CHIPSET_CLXCON_ENSP_SHIFT + k)) & 1u;

            sp[k] = (even != 0u) || (odd != 0u && ensp != 0u);
        }
        if (cpf1 && cpf2) { hits = (uint16_t)(hits | AM_CHIPSET_CLXDAT_PF1_PF2); }
        for (k = 0u; k < 4u; k++) {
            if (sp[k]) {
                if (cpf1) { hits = (uint16_t)(hits | (uint16_t)(AM_CHIPSET_CLXDAT_PF1_SP01 << k)); }
                if (cpf2) { hits = (uint16_t)(hits | (uint16_t)(AM_CHIPSET_CLXDAT_PF2_SP01 << k)); }
            }
        }
        if (sp[0] && sp[1]) { hits = (uint16_t)(hits | AM_CHIPSET_CLXDAT_SP01_SP23); }
        if (sp[0] && sp[2]) { hits = (uint16_t)(hits | AM_CHIPSET_CLXDAT_SP01_SP45); }
        if (sp[0] && sp[3]) { hits = (uint16_t)(hits | AM_CHIPSET_CLXDAT_SP01_SP67); }
        if (sp[1] && sp[2]) { hits = (uint16_t)(hits | AM_CHIPSET_CLXDAT_SP23_SP45); }
        if (sp[1] && sp[3]) { hits = (uint16_t)(hits | AM_CHIPSET_CLXDAT_SP23_SP67); }
        if (sp[2] && sp[3]) { hits = (uint16_t)(hits | AM_CHIPSET_CLXDAT_SP45_SP67); }
    }
    return hits;
}
#endif /* AM_COLLISION_LUT_SELFTEST */

static void den_collide(am_denise_t *den, uint8_t code, uint8_t present,
                        int in_window)
{
    /*
     * STEP 1 - ONLY INSIDE THE WINDOW, convention C-CX1 (unchanged). Outside
     * the window the playfield operands are structurally absent and nothing
     * is displayed; collision is not evaluated.
     */
    if (!in_window) {
        return;
    }
    /*
     * One indexed OR replacing the per-pixel branchy computation (ADR-0051).
     * clx_cpf_lut/clx_sp_lut are kept current by den_collide_rebuild on every
     * clxcon change, so this is bit-identical to the pre-R0443 den_collide
     * every period. clxdat is ORed and never assigned (C-CX2). The & 0x3F is
     * defensive - code is already 6-bit (b & 0x3F at den_colour) - and bounds
     * the index into the 64-entry cpf table.
     */
    {
        /* R0553 (ADR-0042 A1's A1.3, not an amendment): the set bits only. hm & (0u - hm) isolates the lowest set bit and the
         * 32-entry de Bruijn table (multiplier 0x077CB531) gives its index, in ISO C17 with no compiler builtin; proved on all 32
         * single bits and all 65,535 non-zero 16-bit masks (docs/research/r0553_denise_replay/evidence/debruijn_check.c). The
         * same stores of the same value to the same indices as the 16-step loop it replaces; order is immaterial. */
        static const uint8_t k_db[32] = { 0u, 1u, 28u, 2u, 29u, 14u, 24u, 3u, 30u, 22u, 20u, 15u, 25u, 17u, 4u, 8u,
                                          31u, 27u, 13u, 23u, 21u, 19u, 16u, 7u, 26u, 12u, 18u, 6u, 11u, 5u, 10u, 9u };
        uint16_t hits = g_clx_hits_lut[((unsigned)den->clx_cpf_lut[code & 0x3Fu] << 4)
                                       | (unsigned)den->clx_sp_lut[present]];
        uint32_t hm = hits;
        den->clx_work = (uint16_t)(den->clx_work | hits);
        while (hm != 0u) {                    /* each bit's LAST production (ADR-0066 D4) */
            den->work_key[k_db[(uint32_t)((hm & (0u - hm)) * 0x077CB531u) >> 27]] = den->cur_key;
            hm &= hm - 1u;
        }
    }
}

/*
 * ONE COLOUR CLOCK OF DENISE (ADR-0037 Decision 3).
 *
 * FOUR HIRES PIXEL PERIODS, q = 0..3, because a colour clock is
 * "approximately 280 ns" and a hires pixel is 70 ns (F-DN6). The period
 * is the model's unit of video time in BOTH resolutions: a lores pixel
 * is two identical periods, which is what makes the sixteenth lores
 * pixel of a word exactly as long as the other fifteen (ADR-0037 D3
 * step 1, Gate 2 attempt 1's B3).
 *
 * THE LINE BOUNDARY IS AT hpos 0, BEFORE PERIOD 0, and it publishes by
 * SWAPPING, never by copying: the finished buffer becomes the one the
 * accessor hands out and the other becomes the one being built. What is
 * published with it is COUNTED, not queried - den_units is the number
 * of periods this engine actually emitted, and den_line_vpos is the
 * vpos latched when the finished line STARTED, so the last line of a
 * frame is published as its own number and not as the new frame's 0,
 * and NTSC's alternating 227/228-colour-clock lines need no special
 * case at all.
 *
 * THE FIRST PUBLISHED LINE IS 904 PERIODS AND NOT 908, on PAL and on
 * NTSC alike, and it is an INHERITED structural fact rather than a
 * Denise rule: am_bus's enter_one_cck ticks the TIMING before it calls
 * the den, so hpos 0 of line 0 is the one colour clock no engine
 * ever observes. den_tick therefore runs from hpos 1 - including the
 * twenty ticks am_machine_reset itself performs, which is why den_units
 * is 80 when reset returns - and line 0 emits 226 colour clocks. It is
 * the same fact the VERTB first-frame gap rests on, stated at the level
 * where it is visible.
 *
 * NOTHING ELSE HAPPENS TO THE PIXEL PIPELINE AT THE BOUNDARY: the
 * serializers keep draining, den_hist keeps shifting, den_hold keeps
 * the last colour and den_out holds. (R0551, ADR-0037 A1: den_hist is
 * retired; the pending words keep ageing across the boundary instead -
 * an entry may stand across hpos 0, T-ACROSS-HPOS0.) A scan line is not an event in
 * Denise; it is where the beam happens to be.
 *
 * R0433 (ADR-0042 D3, amending this rendering of ADR-0037 D3 IN PLACE -
 * Gate 2 attempt 2's C-5) ADDS THE ONE THING THAT NOW DOES HAPPEN
 * THERE, and states it so the sentence above stays exact rather than
 * becoming folklore: at the END of the hpos == 0 tick, and nowhere
 * else, den_spr_quiet is re-derived. NO PIXEL DEPENDS ON IT. It reads
 * (R0553, ADR-0042 Amendment A1, D1-A1) eight held codes, sixteen
 * shifters, eight arm flags and sixteen data words, and writes one byte
 * no register read can see; it cannot change a colour,
 * a planar code, a presence bit, the hold or CLXDAT, and it runs after
 * the four periods have already emitted. The boundary is still not an
 * event for the PIPELINE - it is now the one place a derived flag about
 * the pipeline is refreshed, which is a different claim and is made
 * here rather than left to be discovered.
 */
/*
 * R0445 (ADR-0053 D2): THE COLOUR PATH, decoded once per colour clock.
 * ADR-0037 D4's four cases are tried in THIS order because the sources
 * make them exclusive in this order - dual playfield, then hold-and-
 * modify, then extra half-brite, then ordinary selection (which is also
 * the fall-through for HOMOD set with its own conditions unmet, C-DN3).
 * This helper is the ONE spelling of that precedence; den_colour tests
 * its result where it re-derived the conditions per period. Every
 * branch of the old chain returned, so no fall-through changes.
 */
static uint8_t den_cpath(uint16_t bplcon0)
{
    int hires = (bplcon0 & AM_CHIPSET_BPLCON0_HIRES) != 0u;
    int homod = (bplcon0 & AM_CHIPSET_BPLCON0_HOMOD) != 0u;
    int dblpf = (bplcon0 & AM_CHIPSET_BPLCON0_DBLPF) != 0u;
    uint8_t bpu = (uint8_t)((bplcon0 >> AM_CHIPSET_BPLCON0_BPU_SHIFT) & 7u);

    if (dblpf) {
        return 1u;                              /* DUAL PLAYFIELD */
    }
    if (homod && !hires && bpu >= 5u) {
        return 2u;                              /* HOLD-AND-MODIFY */
    }
    /* R0556 / ADR-0037 Amendment A2 (D-A2 items 2-3, C-DN3 re-decided):
     * lores BPU = 7 is decoded as six planes, so EHB's six-plane rule
     * applies there too (HAM's `bpu >= 5u` above already admits 7). The
     * AHRM states EHB over BPU = 6 (node0092, node0098) and calls 111
     * "Value not used" (node0068); D-A2 rests on the hypothesis that in
     * lores Denise decodes 111 as 110, which the one original-hardware
     * photograph (EHB with BPU = 7, ECS Agnus) supports (A2.1). */
    if (!homod && (bpu == 6u || (bpu == 7u && !hires))) {
        return 3u;                              /* EXTRA HALF-BRITE */
    }
    return 0u;                                  /* ordinary selection */
}

/*
 * R0445 (ADR-0053 D1, an IMPLEMENTATION-ONLY amendment of ADR-0037 D3
 * and of ADR-0042 D3's placement sentence): STEPS 1, 2 AND 3 ARE
 * COMPUTED FOR THE COLOUR CLOCK'S FOUR PERIODS AT ONCE, HERE, ABOVE
 * THE PER-PERIOD LOOP. What each step computes is unchanged; how many
 * times the two six-plane shift registers are touched is not.
 *
 * WHY IT IS EXACT. hires, bpu, pf1h and pf2h are sampled once above
 * and are constant within the colour clock (register writes land at
 * colour-clock granularity). Steps 1-3 are two SHIFT REGISTERS per
 * plane fed by those constants, and a shift register advanced four
 * times by one is the same register advanced once by four: the six
 * serialisers shift by the k bits the four periods would have spent,
 * the six histories take the four periods' bits in one 4-bit push,
 * and period q's tap is read back as bit (3 - q) of the 4-bit field
 * at its tap position. den_out and den_sr_left end the colour clock
 * with the values the four single steps would have left, and the
 * denise_state_* goldens record BOTH every colour clock.
 *
 * WHAT DOES NOT MOVE. The per-period tail - the window compare, the
 * colour selection, the sprite merge, the collision, the three buffer
 * writes and the hold - stays inside the loop below, per period,
 * consuming bq[q] exactly where it consumed b. This is therefore NOT
 * ADR-0042's rejected alternative (G): there is still one spelling of
 * node0071's rule, bpl_vertical_open still has two callers (check 6),
 * den_spr one guarded assignment (check 8), den_sprites and den_collide
 * one call site each (checks 10, 12), den_hold one site (check 11),
 * clxdat two writers (check 14) - all fifteen structural checks are
 * unchanged. ADR-0042 D3's "nothing moves above the loop" is amended
 * to: nothing of the per-period TAIL moves above the loop.
 *
 * THE R0433 SKIP (ADR-0042 D3), ONE GUARD OVER STEPS 1, 2 AND 3, NOW
 * TAKEN ONCE PER COLOUR CLOCK. den_pf_quiet is cleared only inside
 * den_load (check 15), whose two callers - bpl_tick's plane-1 landing
 * and the BPL1DAT write case - both run outside den_tick, and den_tick
 * itself only SETS the flag, after this loop; so the flag one guard
 * reads here is the flag four guards read per period. Under the
 * predicate every value this block would write is the value it
 * already holds (den_sr_left 0 spends nothing, den_out is 0, every
 * history is 0 so every tap and every bq[q] is 0), which is exactly
 * why the block is skipped and bq stays at its zero initialisation.
 */
/*
 * R0484 - THE SAME THREE STEPS, IN ONE PASS OVER THE SIX PLANES AND WITH
 * NO PER-BIT ASSEMBLY. The profile of the demo's heaviest phase put a third
 * of Denise's time in this function, most of it in the six-plane loop below
 * as it stood after R0445: per plane, a 4-bit push built from four separate
 * extractions of outq[0..3], then the tap's 4-bit field taken apart bit by
 * bit into bq[0..3]. What each step computes is UNCHANGED - the state after
 * the call (den_sr, den_sr_left, den_out, den_hist) and bq are the same for
 * every input, which test_denise_hoists proves against the preserved
 * pre-R0445 reference and R0484's own test proves on the cases that matter
 * here. Only the arithmetic differs:
 *
 *   THE PUSH IS READ STRAIGHT OFF THE SERIALIZER. Period j's output bit is
 *   bit (15 - j) of the PRE-shift serializer (step 1), so in hires the four
 *   periods' bits are the serializer's top nibble, oldest highest -
 *   (sr >> 12) & 0xF - which is exactly the push's own layout. In lores the
 *   periods pair up (q odd repeats q even, the latch holds), so the push is
 *   b15 b15 b14 b14: k_lores_push[(sr >> 14) & 3]. The periods that have
 *   run dry (j >= k) are masked to 0, earliest periods kept: k_hires_mask[k]
 *   keeps the top k of the four, k_lores_mask[k] the top 2k.
 *
 *   den_out IS THE LAST PERIOD'S OUTPUT, which is bit 0 of every plane's
 *   push - period 3 in hires, or period 2 repeated in lores.
 *
 *   THE FIELD IS SPREAD, NOT DISASSEMBLED. bq[q] takes bit (3 - q) of the
 *   tap's 4-bit field in plane i's bit position, so k_spread[field] puts
 *   field bit (3 - q) into byte lane q at bit 0, and one shift by i and one
 *   OR place all four periods at once; bq is unpacked from the four lanes
 *   after the loop. k_spread[f] = ((f>>3)&1) | ((f>>2)&1)<<8 | ((f>>1)&1)<<16
 *   | (f&1)<<24, written out so a reader can check any entry.
 *
 *   A PLANE WHOSE SERIALIZER AND HISTORY ARE BOTH ZERO IS LEFT ALONE. Its
 *   push is 0 whatever k is, so shifting the serializer leaves 0, pushing
 *   into the history leaves 0, its tap field is 0 and contributes nothing
 *   to bq, and its den_out bit is 0 - exactly what the ungated arithmetic
 *   writes back. On a two-plane display four of the six planes are in that
 *   state on every colour clock, and this test is where most of the saving
 *   comes from; it is data-dependent and never changes a value.
 *
 * NOTHING ABOVE THIS FUNCTION MOVES: one call site (den_tick), the same
 * signature, the same guard on den_pf_quiet, den_sr_left spent by the same
 * k. tests/check_denise_structure.sh's writer counts for den_sr, den_sr_left,
 * den_out and den_hist are unchanged. Measured on the host at identical guest
 * workload: the demo's heaviest phase -5.7 %, whole run -5.0 %
 * (releases/R0484_Denise_Serializer_Step).
 */
/*
 * R0551 (ADR-0037 Amendment A1, RATIFIED by Francesco 2026-11-02, "R0551:
 * «R0551 A1: D1 a, D2 a, D3 a; sì") - STEPS 1-3 RE-DERIVED: THE SCROLL IS A
 * DELAYED LOAD, AND THE HISTORY AND ITS TAP ARE GONE. The two headers above
 * (R0445, R0484) are kept as the record of the form this replaces; where
 * they speak of den_hist, the push into it or the tap at 6 + 2*d, A1
 * supersedes them. The rule (specs/scroll_delayed_load.md R2, per hires
 * period u, parity P, d_P as BPLCON1 stands in this clock):
 *
 *   T = 6 + 2*d (C-DN10 as rewritten; in hires d := d & 7, C-DN12),
 *   W = 16 (hires) or 32 (lores) periods per word;
 *   an entry pending for P whose age a satisfies a >= T and (a - T) mod W
 *   == 0 LOADS: the planes of P take its words, left[P] := 16, and every
 *   OLDER entry still pending for P is dropped (the oldest-first loop does
 *   not stop at a match: the youngest wins) - C-DN11's drop-older rule, an
 *   invention, declared;
 *   then Case A / Case B exactly as D3 step 1 (a dry serializer emits 0,
 *   C-DN5), and b_i := out_i - the pixel appears in the load's own period,
 *   there is no delay line after it;
 *   every age += 1; an entry with nothing pending is removed wherever it
 *   is, and one whose age is now above 68 is dropped (AM_DEN_DL_STALE).
 *
 * WHY THE FOUR PERIODS CAN STILL BE COMPUTED AT ONCE (ADR-0053's hoist,
 * kept). hires, bpu, pf1h and pf2h are constant within the colour clock
 * (writes land at colour-clock granularity), and every entry is created
 * at a colour clock's first period with age 0, so in period q of a clock
 * every age is congruent to q modulo 4. T is even and W is a multiple of
 * 4, so (a - T) mod W == 0 needs a == T modulo 4: for each parity a load
 * can happen in ONE period of the clock only, q0 = T mod 4 (0 or 2 - a
 * pixel boundary in lores too). The decision is therefore taken once per
 * parity per clock, on a + q0, and the serializer of that parity is the
 * old one for the periods before q0 and the loaded word from q0 on. An
 * entry dropped at the end of q = 0 (age 68 there) cannot load at q0 = 2:
 * that is the "a + q0 <= 68" term, the per-period removal written as the
 * condition it imposes. Removals done at the clock's end instead of the
 * period's change nothing, because nothing reads the queue between two
 * periods of one clock (a landing arrives only before a clock's first
 * period). test_denise_hoists compares this function with the per-period
 * model (den_shift_reference below), and R0551's T-SWEEP compares the
 * whole engine with a model written from the specification.
 *
 * THE COST BOUND (A1.6): with nothing pending (n == 0) the clock is the
 * R0484 arithmetic without the history push and the tap - the path for a
 * constant delay with nothing pending costs no more than before. A plane
 * whose serializer is 0 and loads nothing is left alone (R0484's gate).
 *
 * den_sr_left IS KEPT AND WRITTEN AS max(left[0], left[1]) - Gate 3's
 * choice among D7-A1's three options (option 1; the reason is recorded in
 * releases/R0551_Scroll_Delayed_Load/docs/gate3_implementation_notes.md):
 * the quiescence predicate reads it unchanged, "both parities dry" being
 * "the larger count is 0", and no size, offset or field count moves.
 */
static void den_shift_cck(am_denise_t *den, int hires, uint8_t bpu,
                          uint8_t pf1h, uint8_t pf2h, uint8_t bq[4])
{
    /* field (4 bits, oldest period highest) -> one bit per period byte lane:
     * lane q carries field bit (3 - q). Entry f is listed in binary order. */
    static const uint32_t k_spread[16] = {
        0x00000000u, 0x01000000u, 0x00010000u, 0x01010000u,
        0x00000100u, 0x01000100u, 0x00010100u, 0x01010100u,
        0x00000001u, 0x01000001u, 0x00010001u, 0x01010001u,
        0x00000101u, 0x01000101u, 0x00010101u, 0x01010101u
    };
    /* lores: (b15 << 1 | b14) -> the four periods' push b15 b15 b14 b14 */
    static const uint8_t k_lores_push[4] = { 0x0u, 0x3u, 0xCu, 0xFu };
    /* the periods that still shift, k of them, the earliest first */
    static const uint8_t k_hires_mask[5] = { 0x0u, 0x8u, 0xCu, 0xEu, 0xFu };
    static const uint8_t k_lores_mask[3] = { 0x0u, 0xCu, 0xFu };
    uint32_t lanes = 0u;

    if (den->den_pf_quiet == 0u) {
        /* BPU masking (C-DN3). R0556 / ADR-0037 Amendment A2 re-decides its
         * BPU = 7 clause: in lores six planes are shown, planes 5 and 6
         * carrying whatever BPL5DAT/BPL6DAT held at the load (any writer:
         * the CPU, the Copper, or the last DMA fetch before BPU became 7);
         * in hires none, as before. */
        unsigned shown = (bpu == 7u) ? (hires ? 0u : 6u) : (unsigned)bpu;
        unsigned W = hires ? 16u : 32u;                       /* periods per word (16 pixels) */
        unsigned load[2] = { AM_DEN_DL_DEPTH, AM_DEN_DL_DEPTH };   /* the entry loading for P, or none */
        unsigned q0[2] = { 0u, 0u };
        uint8_t out = 0u;
        unsigned P, i, j, r;

        /* THE LOAD DECISIONS, one per parity (see the header for why one suffices) */
        if (den->den_dl.n != 0u) {
            for (P = 0u; P < 2u; P++) {
                unsigned d = (P == 0u) ? (unsigned)pf1h : (unsigned)pf2h;
                unsigned T;

                if (hires) {
                    d &= 7u;                                  /* C-DN12 (D2 a): in hires only bits 2-0 act */
                }
                T = AM_DEN_DL_OFFSET + 2u * d;
                q0[P] = T & 3u;
                for (j = 0u; j < (unsigned)den->den_dl.n; j++) {      /* oldest first; the youngest match wins */
                    unsigned a = (unsigned)den->den_dl.age[j] + q0[P];

                    if (((den->den_dl.pend[j] >> P) & 1u) != 0u && a <= AM_DEN_DL_STALE
                            && a >= T && ((a - T) & (W - 1u)) == 0u) {
                        load[P] = j;
                    }
                }
                if (load[P] != AM_DEN_DL_DEPTH) {
                    for (j = 0u; j <= load[P]; j++) {         /* the loader and every older entry: no longer pending for P */
                        den->den_dl.pend[j] = (uint8_t)(den->den_dl.pend[j] & (uint8_t)~(1u << P));
                    }
                }
            }
        }

        /* STEP 1 - THE SERIALIZERS, per parity, for the four periods at once */
        for (P = 0u; P < 2u; P++) {
            unsigned left = (unsigned)den->den_dl.left[P];

            if (load[P] == AM_DEN_DL_DEPTH) {
                /* no load: R0484's arithmetic - k shifting periods, the earliest first */
                unsigned nshift = hires ? 4u : 2u;
                unsigned k = (left < nshift) ? left : nshift;
                unsigned live = hires ? (unsigned)k_hires_mask[k] : (unsigned)k_lores_mask[k];

                for (i = P; i < 6u; i += 2u) {
                    uint16_t sr = den->den_sr[i];
                    unsigned push;

                    if (sr == 0u) {
                        continue;                             /* pushes 0 and stays 0 */
                    }
                    push = hires ? ((unsigned)(sr >> 12) & 0xFu)
                                 : (unsigned)k_lores_push[(sr >> 14) & 3u];
                    push &= live;
                    den->den_sr[i] = (uint16_t)(sr << k);
                    out = (uint8_t)(out | (uint8_t)((push & 1u) << i));
                    if (i < shown) {
                        lanes |= k_spread[push] << i;
                    }
                }
                den->den_dl.left[P] = (uint8_t)(left - k);
            } else {
                /* a load at period q0: the old serializer for the periods before it, the new word from it on */
                unsigned s1 = (q0[P] == 0u) ? 0u : (hires ? 2u : 1u);         /* shifting periods before q0 */
                unsigned k1 = (left < s1) ? left : s1;
                unsigned s2 = hires ? (4u - q0[P]) : ((q0[P] == 0u) ? 2u : 1u); /* shifting periods from q0 on */
                unsigned live1 = hires ? (unsigned)k_hires_mask[k1] : (unsigned)k_lores_mask[k1];

                for (i = P; i < 6u; i += 2u) {
                    uint16_t sr = den->den_sr[i];
                    uint16_t w = den->den_dl.w[load[P]][i];
                    unsigned push_old = hires ? ((unsigned)(sr >> 12) & 0xFu)
                                              : (unsigned)k_lores_push[(sr >> 14) & 3u];
                    unsigned push_new = hires ? ((unsigned)w >> (16u - s2))
                                              : ((unsigned)k_lores_push[(w >> 14) & 3u] >> (4u - 2u * s2));
                    unsigned push = (push_old & live1) | push_new;

                    den->den_sr[i] = (uint16_t)(w << s2);
                    out = (uint8_t)(out | (uint8_t)((push & 1u) << i));
                    if (i < shown) {
                        lanes |= k_spread[push] << i;
                    }
                }
                den->den_dl.left[P] = (uint8_t)(16u - s2);
            }
        }
        den->den_out = out;                                   /* the last period's latch */
        den->den_sr_left = (den->den_dl.left[0] > den->den_dl.left[1]) ? den->den_dl.left[0] : den->den_dl.left[1];

        /* THE AGES, and the removals: nothing pending, or dropped at the end of the period of age 68 */
        for (j = 0u, r = 0u; j < (unsigned)den->den_dl.n; j++) {
            unsigned a = (unsigned)den->den_dl.age[j] + 4u;

            if (den->den_dl.pend[j] != 0u && a <= AM_DEN_DL_STALE) {
                if (r != j) {
                    for (i = 0u; i < 6u; i++) {
                        den->den_dl.w[r][i] = den->den_dl.w[j][i];
                    }
                    den->den_dl.pend[r] = den->den_dl.pend[j];
                }
                den->den_dl.age[r] = (uint8_t)a;
                r++;
            }
        }
        den->den_dl.n = (uint8_t)r;
    }
    bq[0] = (uint8_t)(lanes & 0xFFu);
    bq[1] = (uint8_t)((lanes >> 8) & 0xFFu);
    bq[2] = (uint8_t)((lanes >> 16) & 0xFFu);
    bq[3] = (uint8_t)((lanes >> 24) & 0xFFu);
}

#ifdef AM_DENISE_HOISTS_SELFTEST
/*
 * R0445 (ADR-0053 D3.ii) - THE ORACLE OF test_denise_hoists, compiled into
 * NO shipped or host build (the self-test TU only).
 *
 * R0551 (ADR-0037 Amendment A1, his Q4 (a)): RE-DERIVED WHERE IT LIVES.
 * Until R0551 this was the pre-R0445 per-period block, extracted
 * mechanically from main:src/machine/am_chipset.c @ 1826cc62 (the history
 * and its tap); A1 retires both, so the preserved computation can no
 * longer be the oracle. It is now the SPECIFICATION's own per-period model
 * (specs/scroll_delayed_load.md R2), written from its text and sharing no
 * code with den_shift_cck above: per period, the loads oldest first with
 * the drop-older rule and no early exit, Case A / Case B, b_i = out_i under
 * BPU masking, every age + 1, removal of dead entries WHEREVER they stand
 * and of entries above age 68. test_denise_hoists and R0484's
 * test_denise_serializer_step compare den_shift_cck with it.
 */
static void den_shift_reference(am_denise_t *den, int hires, uint8_t bpu,
                                uint8_t pf1h, uint8_t pf2h, uint8_t ref_bq[4])
{
    unsigned q;

    for (q = 0u; q < 4u; q++) {
        unsigned i, j, P;
        uint8_t b = 0u;

        if (den->den_pf_quiet == 0u) {
            unsigned W = hires ? 16u : 32u;

            for (P = 0u; P < 2u; P++) {
                unsigned d = (P == 0u) ? (unsigned)pf1h : (unsigned)pf2h;
                unsigned T;

                if (hires) {
                    d &= 7u;
                }
                T = AM_DEN_DL_OFFSET + 2u * d;
                for (j = 0u; j < (unsigned)den->den_dl.n; j++) {
                    unsigned a = (unsigned)den->den_dl.age[j];

                    if (((den->den_dl.pend[j] >> P) & 1u) != 0u && a >= T && ((a - T) % W) == 0u) {
                        unsigned o;

                        for (i = P; i < 6u; i += 2u) {
                            den->den_sr[i] = den->den_dl.w[j][i];
                        }
                        den->den_dl.left[P] = 16u;
                        den->den_dl.pend[j] = (uint8_t)(den->den_dl.pend[j] & (uint8_t)~(1u << P));
                        for (o = 0u; o < j; o++) {
                            den->den_dl.pend[o] = (uint8_t)(den->den_dl.pend[o] & (uint8_t)~(1u << P));
                        }
                    }
                }
            }
            if (hires || (q & 1u) == 0u) {
                uint8_t out = 0u;

                for (i = 0u; i < 6u; i++) {
                    P = i & 1u;
                    if (den->den_dl.left[P] > 0u) {
                        out = (uint8_t)(out | (uint8_t)(((den->den_sr[i] >> 15) & 1u) << i));
                        den->den_sr[i] = (uint16_t)(den->den_sr[i] << 1);
                    }
                }
                for (P = 0u; P < 2u; P++) {
                    if (den->den_dl.left[P] > 0u) {
                        den->den_dl.left[P]--;
                    }
                }
                den->den_out = out;
            }
            for (i = 0u; i < 6u; i++) {
                /* R0556 / ADR-0037 A2: the same mask as den_shift_cck's `shown` */
                if ((unsigned)(i + 1u) <= ((bpu == 7u) ? (hires ? 0u : 6u) : (unsigned)bpu)) {
                    b = (uint8_t)(b | (uint8_t)(((den->den_out >> i) & 1u) << i));
                }
            }
            {
                unsigned r = 0u;

                for (j = 0u; j < (unsigned)den->den_dl.n; j++) {
                    den->den_dl.age[j]++;
                    if (den->den_dl.pend[j] != 0u && den->den_dl.age[j] <= AM_DEN_DL_STALE) {
                        if (r != j) {
                            for (i = 0u; i < 6u; i++) {
                                den->den_dl.w[r][i] = den->den_dl.w[j][i];
                            }
                            den->den_dl.age[r] = den->den_dl.age[j];
                            den->den_dl.pend[r] = den->den_dl.pend[j];
                        }
                        r++;
                    }
                }
                den->den_dl.n = (uint8_t)r;
            }
            den->den_sr_left = (den->den_dl.left[0] > den->den_dl.left[1]) ? den->den_dl.left[0] : den->den_dl.left[1];
        }
        ref_bq[q] = b;
    }
}
#endif /* AM_DENISE_HOISTS_SELFTEST */

/*
 * R0446 (ADR-0054 D3) - THE DISPLAY WINDOW, ONE SPELLING, and DENISE'S
 * ONE CALLER OF bpl_vertical_open.
 *
 * The arithmetic below was den_tick's alone until the quiet run needed
 * it too; extracting it rather than repeating it is what keeps check 6
 * reading "defined once, TWO callers" - bpl_tick and this helper - and
 * keeps node0071's V8 = /V7 complement rule at its single spelling. The
 * body is R0427's, moved and not rewritten.
 *
 * THE WINDOW IS RECOMPUTED EVERY COLOUR CLOCK from the registers as they
 * stand (C-DN1): a Copper MOVE to DIWSTRT moves the border mid-line,
 * which is one of the effects the publication boundary's option (b)
 * exists to reproduce.
 *
 * HSTART is DIWSTRT bits 7-0 with H8 = 0 and HSTOP is DIWSTOP bits 7-0
 * with H8 = 1 - "the HSTOP value you write is the actual value minus
 * 256" (F-DN8, node0071) - in LORES PIXEL POSITIONS, the window's own
 * documented resolution ("one low resolution pixel", node006F; "always
 * interpreted in low resolution, non-interlaced mode", node0070).
 *
 * THE VERTICAL HALF IS bpl_vertical_open'S, CALLED AND NOT COPIED.
 * ADR-0037 D8 forbids a second spelling, and R0410's fetch-gate helper
 * is correct here for the source's own reason: node002C, "the vertical
 * bitplane DMA timing is identical to the display windows".
 *
 * A window may legally extend to lores position 511, past the 454
 * positions a 227-colour-clock line has (F-DN8's ranges). Nothing clamps
 * it. [AMENDMENT A3 (R0580), ADR-0037 A3, RATIFIED by Francesco
 * 2026-12-04, "a: ratifico (Recommended)": the rest of this paragraph
 * said "the positions that exist are the line's, and the window simply
 * stays open to the line's end. It also cannot degenerate - hstart <= 255
 * < 256 <= hstop by construction - which is what lets den_quiet_run
 * reduce the per-period compare to one interval overlap". This helper
 * still returns the two comparison values and the vertical state; the
 * window is now a FLIP-FLOP on Denise's own counter c (2..455, restarting
 * each line), set at c == hstart and cleared at c == hstop, so a window
 * past the line's end stays open across the wrap (den_tick's step 4,
 * C-DN13), and the quiet run applies the same events in closed form
 * (ADR-0054 A2, den_quiet_run). hstart <= 255 < 256 <= hstop still holds
 * by construction: the two equalities never fall on one position.]
 */
static void den_window(const am_denise_t *den, unsigned vpos,
                       uint16_t *out_hstart, uint16_t *out_hstop,
                       int *out_vertical_open)
{
    *out_hstart = (uint16_t)(den->diwstrt & 0x00FFu);
    *out_hstop = (uint16_t)((den->diwstop & 0x00FFu) + 256u);
    *out_vertical_open = am_den_vertical_open(den->diwstrt, den->diwstop, (uint16_t)vpos);
}

/*
 * R0446 (ADR-0054 D3) - THE EMIT, ONE SPELLING (ADR-0037 D3 step 6).
 *
 * den_tick's per-period tail and den_quiet_run's loop both end here, so
 * the three buffer stores and den_units++ keep the ONE site inside the
 * AM_CHIPSET_DEN_LINE_PERIODS bound that check 8 asserts, and den_hold
 * keeps the ONE assignment from `rgb` that check 11 asserts. The body is
 * den_tick's own, moved and not rewritten - including the fact that the
 * hold is OUTSIDE the bound.
 *
 * THE BOUND IS DEFENSIVE AND UNREACHABLE, named as such rather than
 * presented as a rule (Manifest Sec 7.2): AM_CHIPSET_DEN_LINE_PERIODS is
 * 4 x 228, the longest line either timing profile produces, and the
 * boundary resets den_units at every hpos 0. It is a GUARD and not an
 * abort because the chipset tick is infallible by ADR-0015's contract -
 * a colour clock may not be lost - the same shape bpl_tick's own
 * unreachable hpos == 0 backstop has.
 *
 * den_hold IS UPDATED UNCONDITIONALLY, OUTSIDE THE BOUND, because it is
 * the pixel's colour and not a buffer index: HAM's "pixel immediately to
 * the left" is what the PLAYFIELD PATH produced, border included, across
 * lines (C-DN2 as refined by ADR-0038's C-DS9). Moving it under the
 * bound would change behaviour on a saturated line - and check 11, being
 * a site count, would not catch it.
 *
 * AND IT TAKES `rgb`, NOT `merged`, WHICH IS THE ONE PLACE THIS MODEL
 * OVERRIDES A LITERAL SENTENCE OF THE MANUAL. node008F's own words are
 * "the color of the pixel immediately to the left of this pixel is
 * duplicated and then modified", and read literally "the color of the
 * pixel" is the DISPLAYED, merged one. The discriminator is the same
 * node's placement of the hold - "the value in the color output
 * circuitry is held, and one of the three components ... is modified by
 * bits coming from certain preselected bitplanes", the circuitry that
 * FOLLOWS the bitplanes - together with Figure 4-13, which sends the
 * sprite converters' output "to video priority", downstream of the value
 * being held. The literal reading would also make a HAM picture change
 * to the right of EVERY sprite, which no source describes. A convention
 * over an OVERRIDDEN sentence rather than over a silence (C-DS9), with a
 * hardware trigger; the structural check pins this single assignment
 * site, because the difference is invisible whenever no sprite is armed.
 *
 * [AMENDMENT A1, 2026-09-10 - ADR-0054 "D3 - Amendment A1", RATIFIED by
 * Francesco. THE SECOND PARAGRAPH ABOVE IS SUPERSEDED IN TWO PLACES, and
 * annotated here rather than rewritten because the BODY of this function
 * is unchanged. den_quiet_run no longer ends here: it calls den_emit_run
 * (below), which emits n identical periods in ONE bounded loop, and
 * den_tick's per-period tail is now den_emit's ONLY caller. Checks 8 and
 * 11 are therefore re-decided to TWO NAMED SITES - den_emit and
 * den_emit_run - and check 8's -A4 "inside the guard" sub-check covers
 * THIS function alone, den_emit_run's bound being pinned by its own
 * normative spellings instead. Everything else this header argues - the
 * bound's defensive-and-unreachable status, the hold OUTSIDE it, and
 * `rgb` rather than `merged` - holds unchanged at both sites, and
 * den_emit_run's header states each of them again for its own body.]
 */
static void den_emit(am_denise_t *den, uint16_t merged, uint8_t code,
                     uint8_t present, uint16_t rgb)
{
    if (den->den_units < AM_CHIPSET_DEN_LINE_PERIODS) {
        den->den_line[den->den_cur][den->den_units] = merged;
        den->den_code[den->den_cur][den->den_units] = code;
        den->den_spr[den->den_cur][den->den_units] = present;
        den->den_units++;
    }
    den->den_hold = rgb;
}

/*
 * R0446 (ADR-0054 D1): the signature is NARROWED to what this function
 * reads - it read nothing else from `timing` - because under the
 * deferral it is replayed for a clock that is no longer the machine's
 * current one. Passing the two scalars is what makes "replay clock
 * hpos0 + k of line vpos" expressible at all.
 */
/*
 * R0580 ROUND 2 (specs/right_edge.txt revision 5.3, RE-L.5; his answer of 2026-12-05, "ok a alleggerisci", docs/gate4/risposte_costo.md) -
 * THE WINDOW'S SPAN. A replay range's own memory of the window, kept by den_replay_range in two locals and handed to den_tick: from colour
 * clock hpos to *ws_until - 1 every period's in_window is *ws_pair (0, or 3: both period pairs), and no window input moves. It is DERIVED,
 * never stored in Denise's state: born invalid (until 0) at every den_replay_range call, it lives inside one record's replay and dies
 * with it, so neither the Frozen Reference, nor a reset, nor the cores' hand-over ever sees it. It is made invalid (until 0) by every
 * write that can move a window input: a DIWSTRT or DIWSTOP write and a reset (den_apply_entry), and a BPL1DAT load while the gate is closed
 * (the load opens it; with the gate already open the load leaves every window input as it was). The window's other inputs move only at
 * the events of step 4 - HSTART's, HSTOP's and AM_DEN_PICTURE_END_P's colour clocks - and *ws_until never passes the next one (den_tick).
 * A quiet run needs no end of its own: its closed form (den_quiet_run, ADR-0054 A2) moves the state only at those same events, so a quiet
 * run inside a span moves nothing the span claims, and the latch it writes is the value the span's clocks hold (T-REPLAY-EQ drives both).
 * ws_until: the first colour clock the span does not cover, 0 = invalid; ws_pair: the covered clocks' window, two bits (the period pairs
 * q 0-1 and q 2-3), 0 or 3. Two scalar words, not a struct: R0524's observation check (row 7, R2; ADR-0068 A1.D4) admits only the
 * receivers den, rec, row, e and out in this file, and a span struct would be a sixth (R0580 Gate 3 round 2, F-R2-9; R0551's precedent).
 */
static void den_tick(am_denise_t *den, unsigned hpos, unsigned vpos, unsigned *ws_until, unsigned *ws_pair)
{
    int hires = (den->bplcon0 & AM_CHIPSET_BPLCON0_HIRES) != 0u;
    uint8_t bpu = (uint8_t)((den->bplcon0 >> AM_CHIPSET_BPLCON0_BPU_SHIFT) & 7u);
    uint8_t pf1h = (uint8_t)(den->bplcon1 & AM_CHIPSET_BPLCON1_PF1H_MASK);
    uint8_t pf2h = (uint8_t)((den->bplcon1 >> AM_CHIPSET_BPLCON1_PF2H_SHIFT)
                             & AM_CHIPSET_BPLCON1_PF1H_MASK);
    /* R0445 (ADR-0053 D2): den_colour's path, decoded once per colour
     * clock beside HIRES and BPU by den_cpath - the ONE spelling of
     * ADR-0037 D4's precedence (see den_colour's own header). */
    uint8_t cpath = den_cpath(den->bplcon0);
    int pf2_in_front = (den->bplcon2 & AM_CHIPSET_BPLCON2_PF2PRI) != 0u;
    uint16_t hstart;
    uint16_t hstop;
    int vertical_open;
    unsigned q;
    uint8_t bq[4];
    unsigned win_pair;
    unsigned koff;

    if (hpos == 0u) {
        den->den_done_units = den->den_units;
        den->den_done_vpos = den->den_line_vpos;
        den->den_cur ^= 1u;
        den->den_units = 0u;
        den->den_line_vpos = (uint16_t)vpos;
        /* R0580 (ADR-0037 A3, D-A3.3, C-DN14): THE ROTATION COPY. Line v's vertical state, latched at its last colour clock, is what row
         * v+1's periods below AM_DEN_PICTURE_END_P read (step 4): the picture line ends at blanking, not at the wrap (node004C). Taken
         * here, before this clock's den_window, so a DIWSTRT/DIWSTOP write that acts from row v+1 does not reach back into line v's tail. */
        den->den_vprev = den->den_vlast;
    }

    /*
     * STEPS 1, 2 AND 3 FOR THE COLOUR CLOCK'S FOUR PERIODS AT ONCE -
     * R0445 (ADR-0053 D1): den_shift_cck, the ONE call site. See the
     * helper's own header for why it is exact and what does not move.
     */
    den_shift_cck(den, hires, bpu, pf1h, pf2h, bq);

    /*
     * R0580 ROUND 2 (specs/right_edge.txt revision 5.3, RE-L.5: RE-L.4's remedy 2, "the per-period select form", as Gate 3 round 2 defines
     * it; his answer of 2026-12-05, "ok a alleggerisci", docs/gate4/risposte_costo.md). The cost, not the rule: what the four periods below
     * read is the per-period rule's in_window, in every colour clock (T-STEP-EQ, tests/host/test_right_edge_step.c, and T-REPLAY-EQ,
     * tests/host/test_right_edge_replay.c). Two forms of it.
     *
     * (1) INSIDE THE WINDOW'S SPAN (the header above: hpos < *ws_until) nothing of the window moves - no event of step 4 falls in the clocks
     * the span covers, and every write that could move an input has ended it - so the clock reads the span's two bits and does nothing else.
     * The window's registers are not even read: den_window and the latch below run only in (2). The latch is still exact: inside a span the
     * registers and vpos are those of the clock that opened it, so den_vlast already holds what this clock's den_window would give.
     *
     * (2) OTHERWISE (the replay's first clock, the clock after a write or a quiet run, and the events: HSTART's, HSTOP's and
     * AM_DEN_PICTURE_END_P's colour clocks) the clock runs the window as the per-period rule spells it, ONCE PER PERIOD PAIR, then opens the
     * next span. A colour clock's four periods are two pairs with ONE p each: q = 0, 1 at p = 2 hpos and q = 2, 3 at p = 2 hpos + 1 (and
     * one c each). Step 4 below is the per-period text unchanged; it runs for the FIRST period of each pair (q = 0 and q = 2, both even, so
     * the gate's clear is read where the per-period form reads it). The SECOND period of a pair (q = 1, 3) has the same p and c and an odd
     * q: no clear; an HSTART equality sets again what the first period set; an HSTOP equality clears again what it cleared (HSTART and HSTOP
     * are never equal, 255 < 256). So step 4 leaves den_hdiw and den_pgate where the first period left them, and its in_window is the first
     * period's. The pair's decision is kept in a bit of win_pair; the period loop selects it. THE NEXT SPAN runs from hpos + 1 to the next
     * event clock (the first of HSTART >> 1, HSTOP >> 1, AM_DEN_PICTURE_END_P >> 1 after hpos; else past the range's end): in those clocks
     * p and c differ (hpos > 0), no equality and no clear can hold (each needs its own event clock), and the periods lie on one side of
     * AM_DEN_PICTURE_END_P (2 h < B <= 2 h + 1 would make h == B >> 1), so in_window is one value for all of them: vert && den_hdiw &&
     * den_pgate as this clock leaves them, vert taken on hpos + 1's side. The Frozen Reference keeps the per-period form; T-TEXT (2)
     * compares its step 4 with the text below, word for word.
     */
    koff = (hpos == 0u) ? 454u : 0u;   /* c = p + koff: c is 454 + (q >= 2) in hpos 0 and p elsewhere (step 4's own spelling, below) */
    if (hpos < *ws_until) {
        win_pair = *ws_pair;
    } else {
        /*
         * THE WINDOW, at ITS ONE SPELLING since R0446 (ADR-0054 D3): see
         * den_window's own header for the arithmetic and its sources.
         */
        den_window(den, vpos, &hstart, &hstop, &vertical_open);
        /* R0580 (ADR-0037 A3, D-A3.3): THE LATCH, after den_window - the vertical state this clock's registers give; at hpos 226 it is
         * line v's last, the value the next row rotation copies (round 2: written where den_window runs; inside a span it is unchanged). */
        den->den_vlast = (uint8_t)vertical_open;
        win_pair = 0u;
        for (q = 0u; q < 4u; q += 2u) {
            uint16_t p;
            uint16_t c;
            int vert;
            int in_window;

            p = (uint16_t)(2u * hpos + ((q >= 2u) ? 1u : 0u));
            /*
             * R0580 (ADR-0037 Amendment A3, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; specs/right_edge.txt section 0,
             * RE-1..RE-3, RE-2.6) - THE WINDOW IS A FLIP-FLOP ON DENISE'S OWN COUNTER. It replaces "vertical_open && p >= hstart && p < hstop".
             *
             * c, Denise's counter, is DERIVED, never stored (D-A3.1, C-DN13): 2..455 in a line, restarting each line, c = p wherever both
             * exist; its last two values, 454 and 455, are the previous Denise line's last two lores positions and fall in hpos 0 of the
             * next Agnus row [ADOPTED range and restart, his "a: adotto come ipotesi (Recommended)" of 2026-12-04 on R0579's D3, the
             * emulators' explanation; the alignment c = p DECIDED, UNSETTLED U-A].
             *
             * THE GATE'S CLEAR comes first in the period (D-A3.9, C-DN16): at the FIRST period of the row whose p is AM_DEN_PICTURE_END_P, the
             * picture line's start, den_pgate is cleared; a BPL1DAT load (den_load_words) or the HSTART equality below opens it again
             * (his answer to B1, "a: come gli emulatori (Recommended)"). THEN THE TWO EQUALITIES (D-A3.2): c == hstart sets the flip-flop
             * and opens the gate, c == hstop clears the flip-flop; hstart <= 255 < 256 <= hstop, so never both. Registers as they stand
             * (C-DN1): a write that moves a value behind the beam acts from the next line's match. THEN THE VERTICAL HALF (D-A3.3, C-DN14):
             * a period whose p is below AM_DEN_PICTURE_END_P takes line v's latched state (den_vprev), every other its own line's.
             */
            c = (hpos == 0u) ? (uint16_t)(454u + ((q >= 2u) ? 1u : 0u)) : p;
            if (p == AM_DEN_PICTURE_END_P && (q & 1u) == 0u) {
                den->den_pgate = 0u;
            }
            if (c == hstart) {
                den->den_hdiw = 1u;
                den->den_pgate = 1u;
            }
            if (c == hstop) {
                den->den_hdiw = 0u;
            }
            vert = (p < AM_DEN_PICTURE_END_P) ? (int)den->den_vprev : vertical_open;
            in_window = (vert && den->den_hdiw != 0u && den->den_pgate != 0u);
            win_pair |= (in_window ? 1u : 0u) << (q >> 1);
        }
        {
            unsigned h1 = hpos + 1u;
            unsigned e = ~0u;   /* no event after hpos in this line: the span runs to the range's end */
            unsigned x;
            int vnext;

            x = (unsigned)(hstart >> 1);
            if (x >= h1 && x < e) e = x;
            x = (unsigned)(hstop >> 1);
            if (x >= h1 && x < e) e = x;
            x = (unsigned)(AM_DEN_PICTURE_END_P >> 1);
            if (x >= h1 && x < e) e = x;
            vnext = (2u * h1 < AM_DEN_PICTURE_END_P) ? (int)den->den_vprev : vertical_open;
            *ws_pair = (vnext && den->den_hdiw != 0u && den->den_pgate != 0u) ? 3u : 0u;
            *ws_until = e;
        }
    }

    for (q = 0u; q < 4u; q++) {
        uint8_t b = bq[q];
        uint8_t code = 0u;
        uint8_t pf1 = 0u;
        uint8_t pf2 = 0u;
        uint8_t present = 0u;
        uint16_t rgb;
        uint16_t merged;
        uint16_t p;
        uint16_t c;
        int in_window;

        /*
         * STEP 4 - THE WINDOW COMPARE, at THIS period's lores position.
         *
         * p = 2*hpos + (q >= 2): the colour clock's two lores pixels are
         * its first two periods and its last two (F-DN6 - the lores
         * pixel is half a colour clock). An ODD HSTART therefore opens
         * the window at the second period PAIR of a colour clock, which
         * is exactly what the standard $81 does: it opens at lores 129,
         * the first pixel of the first fetched word (DDFSTRT $38's unit
         * plus F-DN7's 8.5 colour clocks).
         *
         * OUTSIDE THE WINDOW THE BORDER IS COLOR00 and the planar code
         * is 0 - "COLOR00 is always reserved for the background color
         * ... and is also displayed outside the defined display window,
         * in the border area" (F-DN4, node0067). No serializer state is
         * disturbed: the border hides the pixels, it does not stop them.
         */
        p = (uint16_t)(2u * hpos + ((q >= 2u) ? 1u : 0u));
        /* R0580: c, Denise's counter, as in step 4 above (the sprite match reads it, ADR-0038 A1); the window is the period pair's (round 2). */
        c = (uint16_t)(p + koff);
        in_window = (int)((win_pair >> (q >> 1)) & 1u);
        if (in_window) {
            /*
             * R0433 (ADR-0042 D3) - THE COLOUR SKIP. With b = 0 -
             * which is what the guard above guarantees - den_colour
             * returns den_color[0] in ALL FOUR of its paths: dual
             * playfield (both three-bit codes 0, "transparent mode" in
             * Tables 3-10 and 3-11, so the background), hold-and-modify
             * (control bits 00 selects a register and the register is
             * 0), extra half-brite (bit 5 of code 0 is clear, so full
             * intensity of register 0) and ordinary selection
             * (den_color[0]). It also writes *out_code = 0 and
             * *out_pf1 = *out_pf2 = 0, which are the values `code`,
             * `pf1` and `pf2` already hold from the top of this loop
             * body. So the skip is the same colour and the same three
             * operands, in one load instead of a selection - and
             * COLOR00 is read PER PERIOD, exactly as C-DN1 requires, so
             * a mid-line write still takes effect from the next period.
             */
            rgb = (den->den_pf_quiet != 0u)
                      ? den->colour[0]
                      : den_colour(den, b, cpath, pf2_in_front, &code, &pf1, &pf2);
        } else {
            code = 0u;
            rgb = den->colour[0];
        }

        /*
         * STEP 5b - THE SPRITE PHASE (R0428, ADR-0038 D3/D4), between
         * the playfield's colour selection and the emit, at ONE call
         * site.
         *
         * It runs on EVERY period, in the border as much as in the
         * window: the comparators and converters are the beam's, not the
         * window's, and the presence record is window-independent by
         * ADR-0038 D5. What the window decides is only whether the
         * merged colour may differ from the playfield's.
         */
        merged = den_sprites(den, q, c, in_window, rgb, code, pf1, pf2, &present);   /* R0580 (ADR-0038 A1): the match reads c */

        /*
         * STEP 5c - THE COLLISION PHASE (R0429, ADR-0039 D3), at ONE
         * call site, IMMEDIATELY AFTER the sprite phase and before the
         * emit.
         *
         * The order is a constraint and not a convenience: den_sprites
         * is the one place that computes the period's `present` byte
         * (ADR-0038 D6), so a collision phase placed before it would
         * silently evaluate the PREVIOUS period's sprites - a defect no
         * picture would ever show, because collisions are invisible on
         * screen. The two operands go in as the LOCAL values they are,
         * before step 6 stores them: nothing is read back out of a
         * buffer (ADR-0039 D1's C6).
         */
        AM_ENGINE_PROF_BEGIN(DENCOL, in_window ? 1u : 0u)
        den_collide(den, code, present, in_window);
        AM_ENGINE_PROF_END(DENCOL)

        /*
         * STEP 6 - EMIT, at its ONE SPELLING since R0446 (ADR-0054 D3):
         * one 12-bit colour, one six-bit planar code and one presence
         * byte per period into the buffer being built, under the bound,
         * plus the unconditional hold. See den_emit's own header for the
         * bound's status, for why the hold sits outside it, and for the
         * one sentence of the manual this model overrides.
         */
        den_emit(den, merged, code, present, rgb);
    }

    /*
     * R0433 (ADR-0042 D2) - THE TWO RE-DERIVATIONS, AT THE END OF THE
     * TICK, AND THEY DIFFER BY DESIGN.
     *
     * THE PLAYFIELD FLAG, while 0, is re-derived at the END of EVERY
     * tick from its definition - eight operations - so it EQUALS its
     * predicate at every inter-tick instant and is a pure function of
     * current state. The cost on a busy display is about one per cent
     * of a clock that already spends four periods on six serializer
     * taps, a colour selection, eight converter steps, a merge and a
     * fifteen-bit test; and this is the half that gates under
     * Intuition - a mouse pointer keeps the sprite half ungated for
     * good, while the playfield half gates whenever no bitplane data
     * flows - so exactness is worth paying for here.
     *
     * THE SPRITE FLAG, while 0, is re-derived at the END of the
     * hpos == 0 tick ONLY: twenty-four compares per line rather than
     * per clock (R0553, ADR-0042 Amendment A1: about forty, D1-A1's five
     * terms per channel; the placement is unchanged). AT THE END and not at the top, because the tick's own
     * q = 0 must first have cleared any spr_out that the previous
     * clock's SIXTEENTH SHIFT latched in the same period it zeroed the
     * counter (Gate 2 attempt 1's B-2); a re-derivation at the top
     * would read that stale code and hold the flag down for a whole
     * extra line. What the placement gives up is stated rather than
     * hidden: liveness late by at most one line - after the last
     * converter finishes mid-line the flag stays 0 until the next
     * boundary - and never safety.
     *
     * BOTH ONLY EVER SET. The guard on the current value is not an
     * optimisation: it is what keeps this function a SETTER of the two
     * flags and never a clearer, so that each flag has exactly one
     * clearing site (den_load and the SPRx write case) and
     * tests/check_denise_structure.sh check (15) can say so.
     *
     * While a flag is 1 nothing but its own write site can change its
     * inputs, so no check is needed then; while it is 0 the ungated
     * path runs, which is always safe.
     */
    /* R0551 (ADR-0037 A1, D7-A1): the history term is retired with the history; its place is "no word pending" (den_dl.n == 0), and
     * den_sr_left (the larger of the two parities' counts) == 0 reads "both parities dry". */
    if (den->den_pf_quiet == 0u
            && den->den_sr_left == 0u
            && den->den_out == 0u
            && den->den_dl.n == 0u) {
        den->den_pf_quiet = 1u;
    }
    if (hpos == 0u && den->den_spr_quiet == 0u) {
        unsigned n;
        int quiet = 1;

        /* R0553 (ADR-0042 Amendment A1, D1-A1, RATIFIED 2026-11-08): a channel is quiet when it holds no code and both shifters
         * are empty, and it is either unarmed or armed with both data words 0 - a converter that can only ever load and shift
         * zeros. The counter is not read: both shifters 0 is implied by D1's counter 0 (C-3), and a zero-shifter channel's
         * counter is the one field a skipped period may leave different, unobservably (D2-A1). */
        for (n = 0u; n < 8u; n++) {
            if (den->spr_out[n] != 0u || den->spr_sr_a[n] != 0u || den->spr_sr_b[n] != 0u
                    || (den->spr_armed[n] != 0u && (den->spr_data[n] != 0u || den->spr_datb[n] != 0u))) {
                quiet = 0;
            }
        }
        if (quiet) {
            den->den_spr_quiet = 1u;
        }
    }
}

/*
 * ====================================================================
 * R0446 - THE DEFERRED DENISE AND THE QUIET RUN (ADR-0054 D1/D2).
 *
 * den_tick above is no longer called at its own colour clock except at
 * hpos 0. Every other clock is APPENDED to the pending run declared in
 * am_chipset.h - one contiguous span inside one line - and the run is
 * REPLAYED, in order, one den_tick per clock, at the first of the five
 * flush sites D1 names: an input write through am_chipset_custom_write,
 * a landing overflow, a CLXDAT read, the line boundary, and
 * am_chipset_denise_sync.
 *
 * WHY IT IS EXACT. den_tick reads only its own Denise state, the
 * registers den_input_select lists, and (hpos, vpos). No input changes
 * between a deferred clock and its replay, because every input write
 * flushes first and the plane-1 landing - the one input that does NOT
 * flush - is logged with the words it saw and replayed in its own place
 * in the run. Each replayed den_tick therefore sees exactly the inputs
 * it would have seen at its own clock. What changes is only WHEN the
 * work is done.
 *
 * WHY IT IS WORTH DOING, which is D2 rather than D1: knowing a run's
 * EXTENT in advance is what allows the idle part of Denise's work - the
 * border and the vertical blank, 37-42 % of a busy guest's clocks and
 * 100 % of an idle display's - to be emitted per RUN instead of per
 * period. R0439 tried the same saving per CLOCK and lost on the A72
 * because its predicate taxed the in-window periods; one predicate per
 * run taxes nothing.
 * ====================================================================
 */

/*
 * R0446 (ADR-0054 "D3 - Amendment A1", RATIFIED 2026-09-10) - THE RUN
 * EMIT: n identical periods appended to the line being built, in ONE
 * bounded loop. A fill of n identical periods and a per-period emit are
 * TWO OPERATIONS, NOT TWO SPELLINGS OF ONE, and the amendment names both:
 * den_emit above is den_tick's per-period tail, this is den_quiet_run's
 * whole emit, and they are the two - and only two - sites checks 8 and 11
 * now license.
 *
 * WHY IT EXISTS, in the measurement's own terms. Gate 4 read the
 * per-period form (den_quiet_run calling den_emit 4*cnt times) at
 * busy_real +1.05 % against the prototype's +4.98 % on the same host, and
 * attributed essentially the whole gap to that call: per period it puts
 * the den_units bound test and three stores reached THROUGH `chipset`
 * back inside the very loop the quiet run exists to collapse, and the
 * compiler may not hoist den_units/den_cur out of it because the buffer
 * stores (uint16_t, uint8_t) may alias them. This form reads +4.77 %,
 * within noise of the prototype's own +4.49 % in the same interleaved
 * run (ADR-0054 D5's host floor, re-based to that structural intent by
 * Francesco's one-time recorded disposition).
 *
 * EQUIVALENCE: den_emit_run(..., n) leaves the machine in exactly the
 * state N CALLS OF den_emit with the same arguments would, for every
 * n >= 1. With units = den_units and room = the space left under the
 * bound, the first m = min(n, room) of those calls take the guarded
 * branch and write indices units ... units+m-1; the remaining n-m fall
 * through; and EVERY ONE of them writes den_hold = rgb, because the hold
 * is outside the bound. This loop writes the same m indices, the same
 * den_units = units + m, and the hold once - which is the same state.
 *
 * IT IS NOT EQUIVALENT TO m CALLS, and the difference is exactly the
 * point den_emit's own header argues: when m < n - a SATURATED line - m
 * calls (possibly none) would leave den_hold UNWRITTEN, and the hold is
 * the pixel's colour, not a buffer index. The run keeps it, unconditional
 * and outside the bound, for node008F's reason.
 *
 * n = 0 CANNOT OCCUR: den_quiet_run passes 4u * cnt, and den_flush admits
 * the quiet run only under `next_load > k`, so cnt >= 1 and n >= 4. (At
 * n = 0 the two would differ: zero calls of den_emit write nothing at
 * all, this function would still write the hold.)
 *
 * THE BOUND IS DEFENSIVE AND UNREACHABLE, exactly as den_emit's is: a
 * 227-colour-clock line emits 4 periods at hpos 0 plus 4 x 226 replayed =
 * 908 <= AM_CHIPSET_DEN_LINE_PERIODS (912), so m == n always. It is a
 * guard and not an abort because the chipset tick is infallible by
 * ADR-0015's contract.
 *
 * CACHING units AND cur ACROSS THE LOOP IS SOUND, and this is the hidden
 * coupling this header owes (Manifest Sec 16.3): nothing in the loop
 * writes either - the three buffers are distinct objects from the two
 * counters - and den_cur FLIPS ONLY AT hpos 0, which coupling (b) of
 * ADR-0054 D1 (am_chipset.h's declarations) keeps OUTSIDE every run,
 * because the append is strictly the `else` of the boundary branch. So
 * the row a run fills cannot change under it.
 *
 * THE HOLD TAKES `rgb`, NEVER `merged` (ADR-0038 D4, convention C-DS9,
 * the node008F override den_emit's header states in full). The only
 * caller passes the same value for both, so the quiet run's emitted
 * colour is COLOR00 in both buffers exactly as the per-period form
 * produced - but the parameter that feeds the hold is `rgb`, and check 11
 * greps for that name.
 *
 * THE INDEXED-STORE SPELLING AND THE ANCHORED TERNARY ARE NORMATIVE, not
 * stylistic, because CHECK 8 READS THEM (tests/check_denise_structure.sh).
 * The three stores are written `den->den_(line|code|spr)[cur][units +
 * i] =` and not through pointer aliases - the alias form measured
 * marginally faster (+4.85 %) and was REJECTED ON PRINCIPLE, since it is
 * invisible to check 8's grep, and an evaded check is worse than an
 * amended one (ADR-0054 D5's own words). The room ternary is spelled
 * `? (AM_CHIPSET_DEN_LINE_PERIODS - units) : 0u;` so that the check can
 * anchor on it: an off-by-one mutation `- units + 1` fails the anchored
 * form, where a loose substring grep would pass it.
 */
static void den_emit_run(am_denise_t *den, uint16_t merged, uint8_t code,
                         uint8_t present, uint16_t rgb, unsigned n)
{
    unsigned units = den->den_units;
    unsigned cur = den->den_cur;
    unsigned room = (units < AM_CHIPSET_DEN_LINE_PERIODS)
                    ? (AM_CHIPSET_DEN_LINE_PERIODS - units) : 0u;
    unsigned m = (n < room) ? n : room;
    unsigned i;

    for (i = 0u; i < m; i++) {
        den->den_line[cur][units + i] = merged;
        den->den_code[cur][units + i] = code;
        den->den_spr[cur][units + i] = present;
    }
    den->den_units = (uint16_t)(units + m);
    den->den_hold = rgb;
}

/*
 * R0446 (ADR-0054 D2) - THE QUIET RUN: `cnt` colour clocks from `h` on
 * line `v`, both quiescence flags set and no landing inside, emitted as
 * ONE unit.
 *
 * Under the two flags EVERY PERIOD OF THOSE CLOCKS IS THE SAME PERIOD,
 * and each equality is ADR-0042 D3's or ADR-0038's, not a new claim:
 * b = 0 for all four periods (den_pf_quiet, so den_shift_cck is skipped
 * entirely - ADR-0053's own gate), colour COLOR00 both in and out of the
 * window (D3's colour skip in, node0067's border colour out), code 0,
 * present 0 (den_spr_quiet is exactly den_sprites' early-out
 * condition), den_hold = COLOR00, and the in-window collision
 * clxdat |= hits(0, 0) - an OR that is IDEMPOTENT and whose operand is
 * constant within the run, because a CLXCON write would have flushed.
 *
 * SO THE PER-PERIOD LOOP COLLAPSES TO: the window computed ONCE, one
 * interval overlap to decide whether ANY period is inside, 4*cnt emits,
 * and at most one den_collide.
 *
 * THE OVERLAP TEST IS EXACT, not conservative. The clocks [h, h+cnt)
 * produce p = 2*hpos + (q >= 2), i.e. the CONTIGUOUS set
 * {2h ... 2(h+cnt)-1}, so "some p with hstart <= p < hstop" is exactly
 * 2h < hstop && 2(h+cnt) > hstart - odd hstart and a run ending on the
 * edge included. It cannot degenerate into a false positive on an empty
 * window either: hstart <= 255 < 256 <= hstop by construction
 * (den_window's header).
 *
 * THE FLAGS ARE CONSTANT ACROSS THE RUN, which is what the caller
 * guarantees: den_pf_quiet is cleared only by den_load_words and the
 * next landing BOUNDS the run; den_spr_quiet is cleared only by an SPRx
 * write, which flushed first, and set only at the end of the hpos == 0
 * tick, never inside a run.
 *
 * NO SERIALISER, HISTORY, LATCH OR CONVERTER STATE IS TOUCHED - under
 * the predicate den_tick would not touch it either, with one named
 * exception (R0553, ADR-0042 Amendment A1, D2-A1): den_tick would count
 * down or reload the counter spr_sr_left of a zero-shifter channel, and
 * the run leaves it frozen; nothing reads it before the channel's next
 * match reloads it or a reset zeroes it. The two
 * end-of-tick re-derivations would both be no-ops (den_pf_quiet is
 * already 1; the sprite one runs at hpos 0 only, and hpos 0 is never
 * inside a run).
 *
 * ADR-0038 D6's SINGLE PRODUCER OF `present` IS LICENSED HERE, not
 * evaded: den_sprites is still the one place that COMPUTES a period's
 * presence, and this function produces present == 0 without it. The
 * second producer is licensed because its value is derived from the very
 * predicate (den_spr_quiet) that governs den_sprites' own early-out -
 * the same fact, read once per run instead of once per period. ADR-0038
 * D6 is annotated in place.
 *
 * [AMENDMENT A2 (R0580), ADR-0054 A2, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)": THE OVERLAP TEST ABOVE IS REPLACED.
 * "THE OVERLAP TEST IS EXACT ... It cannot degenerate" was a statement about an interval; under ADR-0037 A3 the window is a flip-flop with
 * a gate and a vertical state carried across the wrap, so whether a period of the run is in window depends on state at the run's start.
 * The run now advances that state by the at most three events that can fall inside its positions {2h .. 2(h+cnt)-1} (a run never contains
 * hpos 0, so c = p there): the gate's clear at AM_DEN_PICTURE_END_P, the HSTART equality (sets the flip-flop and the gate), the HSTOP
 * equality (clears the flip-flop) - in position order, the clear before a match at the same position, as in den_tick's step 4. No load
 * lands inside a run (a landing bounds it), so the gate is not set otherwise. any_in is true iff one of the at most four constant segments
 * has vert && den_hdiw && den_pgate, vert being den_vprev below AM_DEN_PICTURE_END_P and vertical_open from it (D-A2.1, D-A2.2, D-A2.2b);
 * den_vlast is vertical_open at the run's end (D-A2.3). O(1) in cnt, by straight-line code (D-A2.5; R0580's check_right_edge_text.sh
 * fails on a loop here outside den_emit_run). The per-period loop is T-QUIET-EQ's oracle, not this code. The rest - the emit, the one
 * den_collide, the flags - is unchanged (D-A2.4).]
 */
/* R0580 (ADR-0054 A2, D-A2.2): one constant segment [a, b) of a quiet run - in window somewhere iff it is non-empty and, with the state
 * it holds, vert && den_hdiw && den_pgate; vert is den_vprev below AM_DEN_PICTURE_END_P (a segment never straddles it: it is an event) */
static unsigned den_qr_seg(unsigned a, unsigned b, uint8_t hdiw, uint8_t pgate, uint8_t vprev, int vertical_open)
{
    int vert = (a < AM_DEN_PICTURE_END_P) ? (int)vprev : vertical_open;
    return (a < b && vert && hdiw != 0u && pgate != 0u) ? 1u : 0u;
}

static void den_quiet_run(am_denise_t *den, unsigned h, unsigned cnt,
                          unsigned v)
{
    uint16_t hstart;
    uint16_t hstop;
    int vertical_open;
    uint16_t rgb = den->colour[0];
    unsigned any_in;
    unsigned lo = 2u * h;              /* the run's first lores position */
    unsigned hi = 2u * (h + cnt);      /* one past its last              */
    unsigned e1, e2, cur;
    int hfirst;
    uint8_t hdiw = den->den_hdiw;
    uint8_t pgate = den->den_pgate;

    den_window(den, v, &hstart, &hstop, &vertical_open);
    /* R0580 (ADR-0054 A2): the events in position order. hstop >= 256 > 255 >= hstart and > AM_DEN_PICTURE_END_P, so it is last; the
     * clear and the HSTART match come first in their own order, the clear first when they coincide (den_tick's step 4). An event below
     * lo happened before the run (its effect is in the state), one at or above hi does not happen in it: each applies only inside. */
    hfirst = ((unsigned)hstart < AM_DEN_PICTURE_END_P);
    e1 = hfirst ? (unsigned)hstart : AM_DEN_PICTURE_END_P;
    e2 = hfirst ? AM_DEN_PICTURE_END_P : (unsigned)hstart;
    cur = lo;
    any_in = den_qr_seg(cur, (e1 < lo) ? lo : ((e1 > hi) ? hi : e1), hdiw, pgate, den->den_vprev, vertical_open);
    if (e1 >= lo && e1 < hi) {
        if (hfirst) { hdiw = 1u; pgate = 1u; } else { pgate = 0u; }
        cur = e1;
    } else if (e1 >= hi) {
        cur = hi;
    }
    any_in |= den_qr_seg(cur, (e2 < lo) ? lo : ((e2 > hi) ? hi : e2), hdiw, pgate, den->den_vprev, vertical_open);
    if (e2 >= lo && e2 < hi) {
        if (hfirst) { pgate = 0u; } else { hdiw = 1u; pgate = 1u; }
        cur = e2;
    } else if (e2 >= hi) {
        cur = hi;
    }
    any_in |= den_qr_seg(cur, ((unsigned)hstop > hi) ? hi : (unsigned)hstop, hdiw, pgate, den->den_vprev, vertical_open);
    if ((unsigned)hstop >= lo && (unsigned)hstop < hi) {
        hdiw = 0u;
        cur = hstop;
    } else if ((unsigned)hstop >= hi) {
        cur = hi;
    }
    any_in |= den_qr_seg(cur, hi, hdiw, pgate, den->den_vprev, vertical_open);
    den->den_hdiw = hdiw;
    den->den_pgate = pgate;
    den->den_vlast = (uint8_t)vertical_open;

    den_emit_run(den, rgb, 0u, 0u, rgb, 4u * cnt);
    if (any_in != 0u) {
        /*
         * ONE OR FOR THE WHOLE RUN. den_collide is reached with the same
         * two operands every in-window period would have given it -
         * code 0 and present 0 - and its effect on clxdat is a bitwise
         * OR of a value that depends only on clxcon, so n applications
         * and one application are the same state (ADR-0039 D3's own
         * accumulate-only rule). It goes THROUGH den_collide rather than
         * touching clxdat here, which is what keeps check 14's "clxdat
         * has exactly two writers" untouched; check 12 is re-decided to
         * name this second CALL SITE explicitly (ADR-0054 D3).
         */
        AM_ENGINE_PROF_BEGIN(DENCOL, 1u)
        den_collide(den, 0u, 0u, 1);
        AM_ENGINE_PROF_END(DENCOL)
    }
}

/*
 * R0446 (ADR-0054 D1) - THE FLUSH: replay the pending run, in order,
 * with each logged landing applied immediately before the clock it
 * precedes.
 *
 * The five call sites are D1's, and check 17 asserts that they are
 * exactly five. The quiet-run guard below is the ONE site D2 licenses,
 * and its three conjuncts are checked in that order: both flags, and
 * `next_load > k` - which is what makes "no landing inside the run"
 * true, since next_load is the index of the next logged landing (or n
 * when there is none).
 *
 * THE RE-TEST BEFORE EVERY CLOCK IS DELIBERATE. A run's clocks may turn
 * quiet mid-flush - the end-of-tick re-derivation sets den_pf_quiet when
 * the serialiser history drains - so the remaining clocks go quiet,
 * which is exactly what the per-clock engine produces.
 *
 * THE ORDER OF THE TWO REPLAY LOOPS. Landings logged AFTER the last
 * pending clock - typically this very colour clock's own landing, logged
 * before its den_tick was appended - are applied at the END, before
 * whatever triggered the flush. That is the real machine's order: a
 * same-clock Copper BPL1DAT MOVE is an input write, so it flushes, and
 * the flush replays the logged DMA landing before the MOVE applies its
 * own load - bpl_tick before cop_tick, coupling (a) in the header.
 */


/* ------------------------------------------------------------------------
 * The record (ADR-0066 D1)
 * ------------------------------------------------------------------------ */

int am_den_input_select(uint8_t reg)
{
    if (reg >= AM_CHIPSET_CUSTOM_SPR0POS && reg <= AM_CHIPSET_CUSTOM_SPR7DATB) return 1;
    if (reg >= AM_CHIPSET_CUSTOM_COLOR00 && reg <= AM_CHIPSET_CUSTOM_COLOR31) return 1;
    switch (reg) {
    case AM_CHIPSET_CUSTOM_DIWSTRT: case AM_CHIPSET_CUSTOM_DIWSTOP:
    case AM_CHIPSET_CUSTOM_BPLCON0: case AM_CHIPSET_CUSTOM_BPLCON1: case AM_CHIPSET_CUSTOM_BPLCON2:
    case AM_CHIPSET_CUSTOM_CLXCON:  case AM_CHIPSET_CUSTOM_BPL1DAT:
        return 1;
    default:
        return 0;
    }
}

void am_den_record_open(am_den_record_t *rec, uint64_t serial, uint32_t frame, uint16_t vpos, uint8_t first_hpos)
{
    rec->serial = serial; rec->frame = frame; rec->vpos = vpos; rec->first_hpos = first_hpos;
    rec->closed = 0u; rec->reset_only = 0u; rec->n = 0u; rec->n_reg = 0u; rec->n_land = 0u; rec->n_words = 0u;
#ifdef AM_CORES
    rec->eof = 0u;   /* R0541 (ADR-0080 D7.1): the mark is the bus's, at the close */
#endif
    rec->digest = 0u;
    rec->pa_n = 0u; rec->pa_digest = 0u;   /* R0519 (ADR-0067 D2): Paula's list, cleared at open */
}

am_status_t am_den_record_append(am_den_record_t *rec, uint8_t hpos, uint8_t phase, uint8_t kind, uint8_t select, uint16_t value, const uint16_t *words6)
{
    am_den_entry_t *e;
    if (rec == NULL || rec->closed) return AM_ERROR_INVALID_ARGUMENT;
    if (kind == AM_DEN_KIND_LANDING) { if (rec->n_land >= AM_DEN_LAND_CAP) return AM_ERROR_CAPACITY; }
    else { if (rec->n_reg >= AM_DEN_REG_CAP) return AM_ERROR_CAPACITY; }
    if (rec->n >= AM_DEN_ENTRY_CAP) return AM_ERROR_CAPACITY;
    e = &rec->e[rec->n];
    e->hpos = hpos; e->phase = phase; e->kind = kind; e->select = select; e->value = value; e->words = 0xFFFFu;
    if (words6 != NULL) {
        unsigned w;
        if (rec->n_words >= AM_DEN_WORDS_CAP) return AM_ERROR_CAPACITY;
        for (w = 0u; w < 6u; w++) rec->words[rec->n_words][w] = words6[w];
        e->words = rec->n_words++;
    }
    if (kind == AM_DEN_KIND_LANDING) rec->n_land++; else rec->n_reg++;
    rec->n++;
    return AM_OK;
}

static uint64_t den_fnv(uint64_t h, const void *p, size_t n)
{
    const uint8_t *b = (const uint8_t *)p; size_t i;
    for (i = 0; i < n; i++) { h ^= b[i]; h *= 0x100000001b3ull; }
    return h;
}

void am_den_record_close(am_den_record_t *rec)
{
    uint64_t h = 0xcbf29ce484222325ull; unsigned i;
    h = den_fnv(h, &rec->serial, sizeof rec->serial);
    h = den_fnv(h, &rec->first_hpos, 1);
    h = den_fnv(h, &rec->reset_only, 1);
    for (i = 0u; i < rec->n; i++) {
        const am_den_entry_t *e = &rec->e[i];
        h = den_fnv(h, &e->hpos, 1); h = den_fnv(h, &e->phase, 1); h = den_fnv(h, &e->kind, 1);
        h = den_fnv(h, &e->select, 1); h = den_fnv(h, &e->value, 2);
        if (e->words != 0xFFFFu) h = den_fnv(h, rec->words[e->words], 12);
    }
    rec->digest = h; rec->closed = 1u;
}

/* R0562 (ADR-0066 Amendment A2, proposal A, RATIFIED by Francesco 2026-11-15, "R0562 A: ratifico"; am_denise.h): the close of a record whose digests nobody will read - no line is
 * attached (bus->den_retain = 0), so neither the barrier nor the reset-digest list reads them. Set beside am_den_record_close's own write of `closed` so that the field keeps one owner file
 * (R12's writer list; check_r0562_digest_structure.sh D6). The digests stay 0, as am_den_record_open left them. */
void am_den_record_seal(am_den_record_t *rec)
{
    rec->closed = 1u;
}

/* ------------------------------------------------------------------------
 * The process (ADR-0066 D2-D4)
 * ------------------------------------------------------------------------ */

#ifdef AM_CORES
/* R0541 (ADR-0080 D5.2): the holder this core names in the lock word - 2 while the worker replays (am_cores_worker_run sets lock_me),
 * 1 (core 0) otherwise */
static uint32_t den_lock_me(const am_denise_t *den)
{
    return den->lock_me != 0u ? (uint32_t)den->lock_me : 1u;
}
#endif

/* R0551 (ADR-0037 A1, D7-A1): the pending-load state's reset value, every member 0 (static storage), assigned by name below */
static const am_den_dl_t k_den_dl_reset;

void am_denise_reset(am_denise_t *den)
{
    unsigned i;
    den->bplcon0 = 0u; den->bplcon1 = 0u; den->bplcon2 = 0u; den->diwstrt = 0u; den->diwstop = 0u;
    for (i = 0u; i < 32u; i++) den->colour[i] = 0u;
    den->clxcon = 0u;
    for (i = 0u; i < 8u; i++) { den->spr_pos[i] = 0u; den->spr_ctl[i] = 0u; den->spr_data[i] = 0u; den->spr_datb[i] = 0u; den->spr_armed[i] = 0u;
                                den->spr_sr_a[i] = 0u; den->spr_sr_b[i] = 0u; den->spr_sr_left[i] = 0u; den->spr_out[i] = 0u; }
    for (i = 0u; i < 6u; i++) { den->den_sr[i] = 0u; }
    den->den_dl = k_den_dl_reset;   /* R0551 (ADR-0037 A1, D7-A1): the queue, its ages and flags, both bits-left counts - all 0 (C-DN6) */
    den->den_sr_left = 0u; den->den_out = 0u; den->den_pf_quiet = 1u; den->den_spr_quiet = 1u;
    den->den_hold = 0u; den->den_line_vpos = 0u; den->den_cur = 0u; den->den_units = 0u; den->den_done_vpos = 0u; den->den_done_units = 0u;
    /* R0580 (ADR-0037 A3, D-A3.4, C-DN15): the window state resets to 0 - the reset window (DIWSTRT = DIWSTOP = 0) is CLOSED, HSTART 0 never
     * matches; on both RESET entry kinds too (a RESET instruction mid-replay) */
    den->den_hdiw = 0u; den->den_vlast = 0u; den->den_vprev = 0u; den->den_pgate = 0u;
    for (i = 0u; i < AM_DEN_PERIODS; i++) { den->den_line[0][i] = 0u; den->den_line[1][i] = 0u; den->den_code[0][i] = 0u; den->den_code[1][i] = 0u; den->den_spr[0][i] = 0u; den->den_spr[1][i] = 0u; }
    den_collide_rebuild(den);
#ifdef AM_CORES
    /* R0541 (ADR-0080 D5.1 (ii)): the accumulators' clear is a critical section of the collision lock (cell A), on whichever core runs it:
     * core 1 from a RESET entry mid-replay or a reset-only record, core 0 at init (quiescent, for uniformity) or in an S field */
    den->cur_key = 0u;
    den->clx_work = 0u;
    for (i = 0u; i < 16u; i++) den->work_key[i] = 0u;
    am_lock_take(&den->lock, den_lock_me(den));
    den->clx_due = 0u; den->clx_last = 0u; den->last_serial = 0u;
    for (i = 0u; i < 16u; i++) { den->due_key[i] = 0u; den->last_key[i] = 0u; }
    am_lock_drop(&den->lock);
#else
    den->cur_key = 0u;
    den->clx_work = 0u; den->clx_due = 0u; den->clx_last = 0u; den->last_serial = 0u;
    for (i = 0u; i < 16u; i++) { den->work_key[i] = 0u; den->due_key[i] = 0u; den->last_key[i] = 0u; }
#endif
    /* the row ring, its indices and overflow flag, and the continuation's cursor are NOT reset
     * (ADR-0066 D1 (c), D3; Amendment A1 A1.D1 (b), A1.D2 (d)): the progress of a replay is not a
     * register the guest can reset (a RESET entry calls this function in the middle of one) */
}

am_status_t am_denise_init(am_denise_t *den)
{
    if (den == NULL) return AM_ERROR_INVALID_ARGUMENT;
    memset(den, 0, sizeof *den);
    am_denise_reset(den);
#ifdef AM_CORES
    /* R0541 (ADR-0080 D4.2): the cell words by explicit stores - no worker exists yet (the start publishes after this) */
    den->cont_serial = 0u; den->cont_hpos = -1; den->cont_n = 0u; atomic_store_explicit(&den->ring_overflow, 0u, memory_order_relaxed);
    atomic_store_explicit(&den->ring_w, 0u, memory_order_relaxed); atomic_store_explicit(&den->ring_r, 0u, memory_order_relaxed);
    den->rows_produced = 0u; den->rows_dropped = 0u; den->lock_me = 0u;
    atomic_store_explicit(&den->replayed_serial, 0u, memory_order_relaxed);
#else
    den->cont_serial = 0u; den->cont_hpos = -1; den->cont_n = 0u; den->ring_overflow = 0u;   /* explicit although memset precedes: R13 reads the zero */
    den->ring_w = 0u; den->ring_r = 0u; den->rows_produced = 0u; den->rows_dropped = 0u;
    den->replayed_serial = 0u;
#endif
    den->initialized = 1;
    return AM_OK;
}

/* R0580 round 2 (RE-L.5): *ws_until is the caller's window span's end (den_tick's header); every write below that can move a window
 * input sets it to 0 (the span ends). Callers that keep no span pass a scratch word. */
static void den_apply_entry(am_denise_t *den, const am_den_record_t *rec, const am_den_entry_t *e, unsigned *ws_until)
{
    switch (e->kind) {
    case AM_DEN_KIND_LANDING:
        if (den->den_pgate == 0u) *ws_until = 0u;   /* R0580 round 2: the load opens the gate */
        den_load_words(den, rec->words[e->words]);
        return;
    case AM_DEN_KIND_RESET_INSTR:
        *ws_until = 0u;   /* R0580 round 2 */
        am_denise_reset(den);
        den->reset_instr_seen = 1u;   /* R0528 (ADR-0072 D7): this line's row carries the stamp bit; RESET_MACHINE does not set it */
        return;
    case AM_DEN_KIND_RESET_MACHINE:
        *ws_until = 0u;   /* R0580 round 2 */
        am_denise_reset(den);
        return;
    default:
        break;
    }
    if (e->select >= AM_CHIPSET_CUSTOM_SPR0POS && e->select <= AM_CHIPSET_CUSTOM_SPR7DATB) {
        unsigned index = (unsigned)e->select - (unsigned)AM_CHIPSET_CUSTOM_SPR0POS;
        unsigned channel = index >> 2;
        den->den_spr_quiet = 0u;
        switch (index & 3u) {
        case 0u: den->spr_pos[channel] = e->value; break;
        case 1u: den->spr_ctl[channel] = e->value; den->spr_armed[channel] = 0u; break;
        case 2u: den->spr_data[channel] = e->value; den->spr_armed[channel] = 1u; break;
        default: den->spr_datb[channel] = e->value; break;
        }
        return;
    }
    if (e->select >= AM_CHIPSET_CUSTOM_COLOR00 && e->select <= AM_CHIPSET_CUSTOM_COLOR31) {
        den->colour[(unsigned)e->select - (unsigned)AM_CHIPSET_CUSTOM_COLOR00] = (uint16_t)(e->value & AM_CHIPSET_COLOR_MASK);
        return;
    }
    switch (e->select) {
    case AM_CHIPSET_CUSTOM_BPLCON0: den->bplcon0 = e->value; break;
    case AM_CHIPSET_CUSTOM_BPLCON1: den->bplcon1 = e->value; break;
    case AM_CHIPSET_CUSTOM_BPLCON2: den->bplcon2 = e->value; break;
    case AM_CHIPSET_CUSTOM_DIWSTRT: den->diwstrt = e->value; *ws_until = 0u; break;   /* R0580 round 2: the span ends */
    case AM_CHIPSET_CUSTOM_DIWSTOP: den->diwstop = e->value; *ws_until = 0u; break;   /* R0580 round 2: the span ends */
    case AM_CHIPSET_CUSTOM_CLXCON:  den->clxcon = e->value; den_collide_rebuild(den); break;
    case AM_CHIPSET_CUSTOM_BPL1DAT: if (den->den_pgate == 0u) *ws_until = 0u; den_load_words(den, rec->words[e->words]); break;   /* R0580 round 2 */
    default: break;
    }
}

/* Replays clocks [from, upto] of a record, consuming its entries in key order.
 * The record is read-only here (ADR-0066 Amendment A1, A1.D1): the progress of a
 * replay - the entries consumed so far - is the caller's cursor, *cursor_n. */
static void den_replay_range(am_denise_t *den, const am_den_record_t *rec, unsigned from, unsigned upto, unsigned *cursor_n)
{
    unsigned h = from;
    unsigned i = *cursor_n;
    unsigned vpos = rec->vpos;
    unsigned ws_until = 0u, ws_pair = 0u;   /* R0580 round 2 (RE-L.5): the window's span, born invalid at every range */
    /* Entries stamped before `from` and not yet applied, in record order:
     * (a) in a record whose first executed clock is 1, the CPU entries
     *     stamped 0 (before clock 1, ADR-0066 D1);
     * (b) under the TEST-ONLY continuation, CPU entries appended at a clock
     *     the continuation had already replayed (a write made from outside
     *     a step, after that clock's tick). Applying them does not tick any
     *     clock twice. In the machine's own runs (b) cannot occur - the
     *     replay starts only at the line's close - so this is (a) exactly. */
    while (i < rec->n && rec->e[i].hpos < from) { den_apply_entry(den, rec, &rec->e[i], &ws_until); i++; }
    while (h <= upto) {
        /* ENGINE entries at h */
        while (i < rec->n && rec->e[i].hpos == h && rec->e[i].phase == AM_DEN_PHASE_ENGINE) { den_apply_entry(den, rec, &rec->e[i], &ws_until); i++; }
        /* a quiet run: no entry until the next entry's clock, h > 0, both flags set */
        if (h != 0u && den->den_pf_quiet != 0u && den->den_spr_quiet != 0u
#ifdef AM_DENISE_SPRQ_SELFTEST
                && !(AM_DENISE_SPRQ_UNGATED)
#endif
                ) {
            unsigned next = (i < rec->n) ? (unsigned)rec->e[i].hpos : (upto + 1u);
            if (next > upto + 1u) next = upto + 1u;
            if (next > h) {
                den->cur_key = AM_DEN_KEY(rec->serial, h, AM_DEN_PHASE_TICK);
                AM_ENGINE_PROF_BEGIN(DEN, 3u)
                den_quiet_run(den, h, next - h, vpos);
                AM_ENGINE_PROF_END(DEN)
#ifdef AM_ENGINE_PROFILE
                am_engine_prof_quiet_clocks += (uint64_t)(next - h);
#endif
                h = next;
                continue;
            }
        }
        den->cur_key = AM_DEN_KEY(rec->serial, h, AM_DEN_PHASE_TICK);
        AM_ENGINE_PROF_BEGIN(DEN, 0u)
        den_tick(den, h, vpos, &ws_until, &ws_pair);
        AM_ENGINE_PROF_END(DEN)
        /* CPU entries at h (the resets among them) */
        while (i < rec->n && rec->e[i].hpos == h && rec->e[i].phase == AM_DEN_PHASE_CPU) { den_apply_entry(den, rec, &rec->e[i], &ws_until); i++; }
        h++;
    }
    *cursor_n = i;
}

static void den_fold(am_denise_t *den, uint64_t serial)
{
    unsigned b;
#if defined(AM_CORES) && defined(AM_CORES_CHECK)
    /* R0541 (ADR-0080 D5.1, D9 P2; SPEC 11.3, the check build's shape refined at Gate 3): the fold is a critical section of the collision
     * lock - the check build asserts that this thread holds it (mutant 20: the lock released before the fold's last store) */
    if (am_cores_chk_locked == 0u) am_cores_check_fail("D5.1: den_fold runs outside the collision lock");
#endif
    for (b = 0u; b < 16u; b++) {
        if (den->clx_last & (1u << b)) { if (den->last_key[b] > den->due_key[b]) den->due_key[b] = den->last_key[b]; }
    }
    den->clx_due = (uint16_t)(den->clx_due | den->clx_last);
    den->clx_last = den->clx_work; den->last_serial = serial;
    for (b = 0u; b < 16u; b++) { den->last_key[b] = den->work_key[b]; den->work_key[b] = 0u; }
    den->clx_work = 0u;
}

/* The replay, one record at a time (ADR-0066 D2, D3; Amendment A1). The record is read-only
 * (A1.D1): the TEST-ONLY continuation's progress is Denise's own cursor, keyed by the
 * record's serial (Paula's precedent, am_pa_cursor_t); a cursor of another record is
 * ignored and left as it is. The machine's own schedule never leaves one. */
am_status_t am_denise_replay(am_denise_t *den, const am_den_record_t *rec)
{
    unsigned from;
    int ch = -1; unsigned cn = 0u;
    if (den == NULL || rec == NULL || !rec->closed) return AM_ERROR_INVALID_ARGUMENT;
    if (rec->reset_only) { am_denise_process_reset_only(den, rec); return AM_OK; }
    if (den->cont_serial == rec->serial) { ch = den->cont_hpos; cn = den->cont_n; }
    from = (ch < 0) ? (unsigned)rec->first_hpos : (unsigned)ch + 1u;
    if (from <= 226u) den_replay_range(den, rec, from, 226u, &cn);
    else {   /* the test-only continuation replayed clock 226 already: apply what was appended after it */
        unsigned i = cn;
        unsigned ws_none = 0u;   /* R0580 round 2: no span here (no clock is ticked) */
        while (i < rec->n && rec->e[i].hpos <= 226u) { den_apply_entry(den, rec, &rec->e[i], &ws_none); i++; }
        cn = i;
    }
    (void)cn;
    if (den->cont_serial == rec->serial) { den->cont_serial = 0u; den->cont_hpos = -1; den->cont_n = 0u; }   /* consumed: this record's own cursor only (A1.D1 (b)) */
    /* the row, from the current buffer, into the ring (D3). A full ring is a latched error, never a
     * dropped row (A1.D2 (d)): no row is produced, no slot is written (the slot at ring_r may be the
     * sink's), the flag is set and the bus reads it at one site. */
#ifdef AM_CORES
    /* R0541 (ADR-0080 D3.1, D4.6, D5.1 (i), D7.2): the same row with explicit ordering - the guard reads ring_r (cell R, core 0's) with
     * acquire, the row and its mark are written, ring_w is stored with release AFTER the row; the fold runs inside the collision lock;
     * replayed_serial is the LAST store, release (mutant 13 moves it before the row) */
    if (atomic_load_explicit(&den->ring_w, memory_order_relaxed) - atomic_load_explicit(&den->ring_r, memory_order_acquire) >= AM_DEN_RING) {
        den->rows_dropped++; atomic_store_explicit(&den->ring_overflow, 1u, memory_order_release);
    } else {
        uint32_t w = atomic_load_explicit(&den->ring_w, memory_order_relaxed);
        am_den_row_t *row = &den->ring[w % AM_DEN_RING];
        row->units = den->den_units; row->vpos = rec->vpos; row->frame = rec->frame; row->serial = rec->serial;
        memcpy(row->colour, den->den_line[den->den_cur], sizeof row->colour);
        memcpy(row->code, den->den_code[den->den_cur], sizeof row->code);
        memcpy(row->spr, den->den_spr[den->den_cur], sizeof row->spr);
        row->eof = rec->eof;
        row->flags = den->reset_instr_seen ? 1u : 0u;   /* R0528 (ADR-0072 D7): a RESET instruction executed in this line */
        atomic_store_explicit(&den->ring_w, w + 1u, memory_order_release); den->rows_produced++;
    }
    den->reset_instr_seen = 0u;
    am_lock_take(&den->lock, den_lock_me(den));
    den_fold(den, rec->serial);
    am_lock_drop(&den->lock);
    atomic_store_explicit(&den->replayed_serial, rec->serial, memory_order_release);
    return AM_OK;
#else
    if (den->ring_w - den->ring_r >= AM_DEN_RING) {
        den->rows_dropped++; den->ring_overflow = 1u;
    } else {
        am_den_row_t *row = &den->ring[den->ring_w % AM_DEN_RING];
        row->units = den->den_units; row->vpos = rec->vpos; row->frame = rec->frame; row->serial = rec->serial;
        memcpy(row->colour, den->den_line[den->den_cur], sizeof row->colour);
        memcpy(row->code, den->den_code[den->den_cur], sizeof row->code);
        memcpy(row->spr, den->den_spr[den->den_cur], sizeof row->spr);
        row->flags = den->reset_instr_seen ? 1u : 0u;   /* R0528 (ADR-0072 D7): a RESET instruction executed in this line */
        den->ring_w++; den->rows_produced++;
    }
    den->reset_instr_seen = 0u;   /* R0528: cleared at the replay's end, row produced or not (not by am_denise_reset: a RESET entry calls it mid-replay) */
    den_fold(den, rec->serial);
    den->replayed_serial = rec->serial;
    return AM_OK;
#endif
}

am_status_t am_denise_continue(am_denise_t *den, const am_den_record_t *rec, unsigned upto_hpos)
{
    unsigned from;
    int ch = -1; unsigned cn = 0u;
    if (den == NULL || rec == NULL || rec->closed) return AM_ERROR_INVALID_ARGUMENT;
    if (den->cont_serial == rec->serial) { ch = den->cont_hpos; cn = den->cont_n; }
    from = (ch < 0) ? (unsigned)rec->first_hpos : (unsigned)ch + 1u;
    if (upto_hpos > 226u) upto_hpos = 226u;
    if (from <= upto_hpos) { den_replay_range(den, rec, from, upto_hpos, &cn); ch = (int)upto_hpos; }
    else {   /* nothing new to tick: apply the entries stamped before the next clock to tick */
        unsigned i = cn;
        unsigned ws_none = 0u;   /* R0580 round 2: no span here (no clock is ticked) */
        while (i < rec->n && (unsigned)rec->e[i].hpos < from) { den_apply_entry(den, rec, &rec->e[i], &ws_none); i++; }
        cn = i;
    }
    den->cont_serial = rec->serial; den->cont_hpos = (int16_t)ch; den->cont_n = (uint16_t)cn;
    return AM_OK;
}

void am_denise_process_reset_only(am_denise_t *den, const am_den_record_t *rec)
{
    am_denise_reset(den);
    /* behaviour-neutral given the serial key (a stale cursor could never match a later record);
     * hygiene, with the same condition as the replay's (A1.D1 (b)) */
    if (den->cont_serial == rec->serial) { den->cont_serial = 0u; den->cont_hpos = -1; den->cont_n = 0u; }
#ifdef AM_CORES
    atomic_store_explicit(&den->replayed_serial, rec->serial, memory_order_release);   /* R0541 (ADR-0080 D3.1): the last store, release */
#else
    den->replayed_serial = rec->serial;
#endif
}

#ifdef AM_CORES
/* R0541 (ADR-0080 D5.1 (iii)): the merge's body is the lock's third critical section; it contains no wait */
static uint16_t den_take_merge_body(am_denise_t *den, uint64_t upto_serial, am_den_key_t keys_out[16])
{
    uint16_t mask = den->clx_due; unsigned b;
#ifdef AM_CORES_CHECK
    if (am_cores_chk_locked == 0u) am_cores_check_fail("D5.1: the merge's body runs outside the collision lock");   /* R0541: as den_fold */
#endif
    for (b = 0u; b < 16u; b++) keys_out[b] = den->due_key[b];
    den->clx_due = 0u;
    for (b = 0u; b < 16u; b++) den->due_key[b] = 0u;
    if (den->last_serial != 0u && den->last_serial <= upto_serial) {
        for (b = 0u; b < 16u; b++) if (den->clx_last & (1u << b)) { if (den->last_key[b] > keys_out[b]) keys_out[b] = den->last_key[b]; }
        mask = (uint16_t)(mask | den->clx_last);
        den->clx_last = 0u; den->last_serial = 0u;
        for (b = 0u; b < 16u; b++) den->last_key[b] = 0u;
    }
    return mask;
}

uint16_t am_denise_take_merge(am_denise_t *den, uint64_t upto_serial, am_den_key_t keys_out[16])
{
    uint16_t mask;
    am_lock_take(&den->lock, 1u);   /* core 0, uncontended: a machine whose cores are not running (a cores machine uses the _locked form) */
    mask = den_take_merge_body(den, upto_serial, keys_out);
    am_lock_drop(&den->lock);
    return mask;
}

uint16_t am_denise_take_merge_locked(am_denise_t *den, uint64_t upto_serial, am_den_key_t keys_out[16])
{
    return den_take_merge_body(den, upto_serial, keys_out);
}
#else
uint16_t am_denise_take_merge(am_denise_t *den, uint64_t upto_serial, am_den_key_t keys_out[16])
{
    uint16_t mask = den->clx_due; unsigned b;
    for (b = 0u; b < 16u; b++) keys_out[b] = den->due_key[b];
    den->clx_due = 0u;
    for (b = 0u; b < 16u; b++) den->due_key[b] = 0u;
    if (den->last_serial != 0u && den->last_serial <= upto_serial) {
        for (b = 0u; b < 16u; b++) if (den->clx_last & (1u << b)) { if (den->last_key[b] > keys_out[b]) keys_out[b] = den->last_key[b]; }
        mask = (uint16_t)(mask | den->clx_last);
        den->clx_last = 0u; den->last_serial = 0u;
        for (b = 0u; b < 16u; b++) den->last_key[b] = 0u;
    }
    return mask;
}
#endif

/* The row ring's two bus-side functions (A1.D2). A slot is the sink's, to read, from the bus's
 * call to on_line until it returns; peek writes nothing, release is the only writer of ring_r. */
int am_denise_ring_peek(const am_denise_t *den, am_display_line_t *out)
{
    const am_den_row_t *row;
#ifdef AM_CORES
    uint32_t r;
    if (den == NULL || out == NULL) return 0;
    r = atomic_load_explicit(&den->ring_r, memory_order_relaxed);                 /* core 0's own word */
    if (r == atomic_load_explicit(&den->ring_w, memory_order_acquire)) return 0;    /* acquire: the row's bytes are visible */
    row = &den->ring[r % AM_DEN_RING];
#else
    if (den == NULL || out == NULL || den->ring_r == den->ring_w) return 0;
    row = &den->ring[den->ring_r % AM_DEN_RING];
#endif
    out->colour = row->colour; out->code = row->code; out->sprites = row->spr;
    out->units = row->units; out->vpos = row->vpos; out->frame = row->frame; out->serial = row->serial;
    out->flags = row->flags;   /* R0528 (ADR-0072 D7) */
    return 1;
}

void am_denise_ring_release(am_denise_t *den)
{
#ifdef AM_CORES
    /* R0541 (ADR-0080 D3.1, D3.6): the release store of ring_r after the row was copied out: the one event that lets core 1 reuse the slot */
    uint32_t r;
    if (den == NULL) return;
    r = atomic_load_explicit(&den->ring_r, memory_order_relaxed);
    if (r != atomic_load_explicit(&den->ring_w, memory_order_acquire)) atomic_store_explicit(&den->ring_r, r + 1u, memory_order_release);
#else
    if (den != NULL && den->ring_r != den->ring_w) den->ring_r++;   /* a no-op on an empty ring: never underflows ring_w - ring_r */
#endif
}

#ifdef AM_CORES
int am_denise_ring_mark(const am_denise_t *den)
{
    uint32_t r;
    if (den == NULL) return 0;
    r = atomic_load_explicit(&den->ring_r, memory_order_relaxed);
    if (r == atomic_load_explicit(&den->ring_w, memory_order_acquire)) return 0;
    return den->ring[r % AM_DEN_RING].eof;
}
#endif

int am_denise_last_row(const am_denise_t *den, am_display_line_t *out)
{
    const am_den_row_t *row;
#ifdef AM_CORES
    uint32_t w;
    if (den == NULL || out == NULL) return 0;
    w = atomic_load_explicit(&den->ring_w, memory_order_acquire);
    if (w == 0u) return 0;
    row = &den->ring[(w - 1u) % AM_DEN_RING];
#else
    if (den == NULL || out == NULL || den->ring_w == 0u) return 0;
    row = &den->ring[(den->ring_w - 1u) % AM_DEN_RING];
#endif
    out->colour = row->colour; out->code = row->code; out->sprites = row->spr;
    out->units = row->units; out->vpos = row->vpos; out->frame = row->frame; out->serial = row->serial;
    out->flags = row->flags;   /* R0528 (ADR-0072 D7) */
    return 1;
}
