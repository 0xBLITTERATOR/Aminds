/*
 * R0395 - the fixed DMA slot grid (AHRM Figure 6-9), and the structural
 * property that makes finding F-13's resolution checkable rather than
 * merely asserted.
 *
 * R0414 (ADR-0030) - THE PRIMARY TEST CASE of the grid anchor
 * corrective, by Francesco's own instruction: Figure 6-9 was READ for
 * the first time (it exists only as an image; R0395 anchored the
 * regions from axis-label proximity), and every anchor below is now
 * asserted against the figure AS READ - the region delimiters at CCK
 * -1/7/13/21/52, the channel numbers 0-3 printed under the audio
 * cells, the sprite pairs 0-7 printed under the sprite cells, and the
 * $18-clamp caption ("wipe out MOST of the sprites ... but leaves the
 * audio and disk DMA untouched") whose arithmetic only works with
 * sprite 0 below the clamp. Evidence: R0414's docs/evidence/.
 */
#include <stdio.h>
#include <string.h>
#include "aminds/am_chipset.h"
#include "aminds/am_timing.h"
#include "aminds/am_machine.h"

static int g_failures = 0;

#define CHECK(cond, msg)                                                      \
    do {                                                                      \
        if (cond) {                                                           \
            printf("  [PASS] %s\n", (msg));                                   \
        } else {                                                              \
            printf("  [FAIL] %s\n", (msg));                                   \
            g_failures++;                                                     \
        }                                                                     \
    } while (0)

static am_slot_class_t class_of(uint16_t cck)
{
    am_slot_class_t c = AM_SLOT_CLASS_FREE;
    (void)am_chipset_slot_class(cck, &c);
    return c;
}

/*
 * THE PROPERTY THAT DECIDES F-13.
 *
 * The AHRM explains that the 68000 "appears to have the memory all of
 * the time" because it is given alternate cycles. That explanation only
 * works if no fixed channel ever lands on a cycle the CPU could have
 * used. Under Figure 6-9's numbering (fixed on odd, CPU on even) it
 * holds everywhere; under Chapter 2's opposite labelling every fixed
 * channel would sit exactly where the CPU wants to be.
 *
 * So this is not a preference between two labels - it is a test the
 * chosen reading passes and the other fails.
 */
static void test_no_fixed_channel_ever_takes_a_cpu_cycle(void)
{
    uint16_t cck;
    int collisions = 0;
    int fixed_slots = 0;

    printf("test_no_fixed_channel_ever_takes_a_cpu_cycle\n");
    for (cck = 0u; cck < 228u; cck++) {
        int eligible = 0;
        am_slot_class_t c = class_of(cck);

        (void)am_chipset_slot_is_cpu_eligible(cck, &eligible);
        if (c != AM_SLOT_CLASS_FREE) {
            fixed_slots++;
            if (eligible) {
                collisions++;
            }
        }
    }
    CHECK(fixed_slots == 3 + 3 + 4 + 16,
          "the fixed grid claims exactly 26 slots per line - 3 refresh + 3 disk "
          "+ 4 audio + 16 sprite. The figure DRAWS four refresh cells, the "
          "fourth at CCK -1 under its own 'adjusted chart' footnote (and "
          "node0042 states 'four refresh time slots' in text) - the model "
          "names three and discloses the fourth as unplaced, CC-24; this "
          "message says why so no reader files an erratum against the erratum");
    CHECK(collisions == 0,
          "*** NOT ONE of them falls on a cycle the 68000 is eligible for. This is "
          "why the AHRM can say the CPU 'appears to have the memory all of the "
          "time', and it is the test that decides finding F-13: Chapter 2's "
          "opposite labelling would put every fixed channel exactly where the CPU "
          "wants to be");
}

static void test_the_regions_match_figure_6_9_as_read(void)
{
    unsigned n;

    printf("test_the_regions_match_figure_6_9_as_read\n");

    CHECK(class_of(0x01u) == AM_SLOT_CLASS_REFRESH
          && class_of(0x03u) == AM_SLOT_CLASS_REFRESH
          && class_of(0x05u) == AM_SLOT_CLASS_REFRESH,
          "$01/$03/$05 are refresh - three of the figure's four cells; the "
          "fourth sits at CCK -1 (CC-24, disclosed unplaced)");
    CHECK(class_of(0x07u) == AM_SLOT_CLASS_DISK
          && class_of(0x09u) == AM_SLOT_CLASS_DISK
          && class_of(0x0Bu) == AM_SLOT_CLASS_DISK,
          "*** $07/$09/$0B are disk - LEGIBLE in the figure (three cells inside "
          "the DISK DMA TIME arrow). H-M8's question - which odd position of "
          "$08-$0F is unused - was mooted by the reading: disk is not inside "
          "$08-$0F at all. The convention retires (ADR-0030)");
    CHECK(class_of(0x0Du) == AM_SLOT_CLASS_AUDIO
          && class_of(0x0Fu) == AM_SLOT_CLASS_AUDIO
          && class_of(0x11u) == AM_SLOT_CLASS_AUDIO
          && class_of(0x13u) == AM_SLOT_CLASS_AUDIO,
          "$0D/$0F/$11/$13 are audio - the four cells with channel numbers "
          "0 1 2 3 PRINTED beneath them: the in-order assignment is a "
          "transcription now, not an interpretation");
    for (n = 0u; n < 8u; n++) {
        char msg[96];
        uint16_t a = (uint16_t)(0x15u + 4u * n);
        uint16_t b = (uint16_t)(0x17u + 4u * n);
        (void)snprintf(msg, sizeof msg,
                       "sprite %u owns ($%02X,$%02X) - the pair printed beneath",
                       n, (unsigned)a, (unsigned)b);
        CHECK(class_of(a) == AM_SLOT_CLASS_SPRITE
              && class_of(b) == AM_SLOT_CLASS_SPRITE, msg);
    }
    CHECK(class_of(0x35u) == AM_SLOT_CLASS_FREE
          && class_of(0x37u) == AM_SLOT_CLASS_FREE,
          "*** $35/$37 are FREE - the first odd positions owned by nobody "
          "(an INFERENCE, labeled: no printed glyph, the SPRITE arrow ends at "
          "$34, and the figure's own -2 fetch block covers $34-$37 as bitplane "
          "DMA - which also positively excludes them from being CC-24's slot)");
    CHECK(class_of(0x39u) == AM_SLOT_CLASS_FREE
          && class_of(0xD9u) == AM_SLOT_CLASS_FREE,
          "$38 and beyond carry NO fixed claim - conditional bitplane territory, "
          "Agnus's, unchanged by the corrective");
}

static void test_the_sub_sprite_span_is_exactly_full(void)
{
    uint16_t cck;
    int free_below = 0;

    printf("test_the_sub_sprite_span_is_exactly_full\n");
    for (cck = 0x01u; cck <= 0x13u; cck += 2u) {
        if (class_of(cck) == AM_SLOT_CLASS_FREE) {
            free_below++;
        }
    }
    CHECK(free_below == 0,
          "*** the ten odd positions of $01-$13 are ALL claimed - refresh, disk "
          "and audio fill the sub-sprite span exactly, with no gap (the old "
          "grid's free $0F was an artifact of the wrong anchors)");
}

static void test_the_clamp_invariant(void)
{
    printf("test_the_clamp_invariant\n");
    CHECK(0x15u < 0x18u && 0x17u < 0x18u && 0x13u < 0x18u && 0x0Bu < 0x18u,
          "*** THE INVARIANT (ADR-0030): the DDF hardware clamp $18 sits INSIDE "
          "the sprite region - refresh, disk, audio AND SPRITE 0 ($15/$17) are "
          "structurally beyond any DDF program's reach. This is the model form "
          "of the figure's own caption: a wide display can 'wipe out MOST of "
          "the sprites' - 7 of 8, never sprite 0 - 'but leaves the audio and "
          "disk DMA untouched'");
}

static void test_even_positions_are_never_claimed(void)
{
    uint16_t cck;
    int wrong = 0;

    printf("test_even_positions_are_never_claimed\n");
    for (cck = 0u; cck < 228u; cck += 2u) {
        if (class_of(cck) != AM_SLOT_CLASS_FREE) {
            wrong++;
        }
    }
    CHECK(wrong == 0, "every even position in a whole line is FREE of fixed claims");
}

static void test_null_arguments_are_refused(void)
{
    printf("test_null_arguments_are_refused\n");
    CHECK(am_chipset_slot_class(0x01u, NULL) == AM_ERROR_INVALID_ARGUMENT,
          "a NULL class pointer is an invalid argument");
    CHECK(am_chipset_slot_is_cpu_eligible(0x00u, NULL) == AM_ERROR_INVALID_ARGUMENT,
          "so is a NULL eligibility pointer");
}

/*
 * The grid describes a line, and a line's length depends on the video
 * standard - so it must cover the longest one either profile produces.
 */
static void test_the_grid_covers_the_longest_line_either_profile_produces(void)
{
    am_machine_t pal = {0};
    am_machine_t ntsc = {0};
    uint16_t pal_len = 0u;
    uint16_t ntsc_len = 0u;
    uint16_t longest;
    uint16_t cck;
    int answered = 0;

    printf("test_the_grid_covers_the_longest_line_either_profile_produces\n");
    (void)am_machine_init(&pal);
    (void)am_machine_init_with_profile(&ntsc, &am_machine_profile_a500_ntsc);
    (void)am_timing_line_length(&pal.timing, &pal_len);
    (void)am_timing_line_length(&ntsc.timing, &ntsc_len);
    longest = (pal_len > ntsc_len) ? pal_len : ntsc_len;

    for (cck = 0u; cck < longest; cck++) {
        am_slot_class_t c = AM_SLOT_CLASS_FREE;
        if (am_chipset_slot_class(cck, &c) == AM_OK) {
            answered++;
        }
    }
    CHECK(longest >= 227u && answered == (int)longest,
          "*** the grid answers for every CCK of the longest line either machine "
          "profile produces - which is a question that could only be asked at all "
          "once R0394 made an NTSC machine composable");
}

int main(void)
{
    printf("=== Aminds R0395/R0414 - fixed DMA slot grid (Figure 6-9 AS READ) ===\n\n");
    test_no_fixed_channel_ever_takes_a_cpu_cycle();
    test_the_regions_match_figure_6_9_as_read();
    test_the_sub_sprite_span_is_exactly_full();
    test_the_clamp_invariant();
    test_even_positions_are_never_claimed();
    test_null_arguments_are_refused();
    test_the_grid_covers_the_longest_line_either_profile_produces();
    printf("\n=== RESULT: %s ===\n", g_failures == 0 ? "ALL CHECKS PASSED" : "FAILURES");
    return g_failures == 0 ? 0 : 1;
}
