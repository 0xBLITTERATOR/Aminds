/*
 * R0395 - the fixed DMA slot grid (AHRM Figure 6-9), and the structural
 * property that makes finding F-13's resolution checkable rather than
 * merely asserted.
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
    CHECK(fixed_slots == 4 + 3 + 4 + 16,
          "the fixed grid claims exactly 27 slots per line - 4 refresh + 3 disk "
          "+ 4 audio + 16 sprite, the counts Figure 6-9 states");
    CHECK(collisions == 0,
          "*** NOT ONE of them falls on a cycle the 68000 is eligible for. This is "
          "why the AHRM can say the CPU 'appears to have the memory all of the "
          "time', and it is the test that decides finding F-13: Chapter 2's "
          "opposite labelling would put every fixed channel exactly where the CPU "
          "wants to be");
}

static void test_the_regions_match_figure_6_9(void)
{
    printf("test_the_regions_match_figure_6_9\n");

    CHECK(class_of(0x01u) == AM_SLOT_CLASS_REFRESH
          && class_of(0x07u) == AM_SLOT_CLASS_REFRESH,
          "$01 and $07 are refresh - four slots in $00-$07, four odd positions, so "
          "hypothesis H-5's indices fall out of arithmetic rather than a re-reading");
    CHECK(class_of(0x09u) == AM_SLOT_CLASS_DISK
          && class_of(0x0Du) == AM_SLOT_CLASS_DISK,
          "$09 and $0D are disk");
    CHECK(class_of(0x0Fu) == AM_SLOT_CLASS_FREE,
          "*** but $0F is FREE - the disk region has THREE slots among FOUR odd "
          "positions, and parity does not say which is unused. Convention H-M8 "
          "picks the three lowest; it is labelled a convention, not a reading");
    CHECK(class_of(0x11u) == AM_SLOT_CLASS_AUDIO
          && class_of(0x17u) == AM_SLOT_CLASS_AUDIO,
          "$11-$17 odd are audio - four slots, channels 0-3 in order");
    CHECK(class_of(0x19u) == AM_SLOT_CLASS_SPRITE
          && class_of(0x37u) == AM_SLOT_CLASS_SPRITE,
          "$18-$37 odd are sprite - sixteen slots, sprites 0-7, two words each");
    CHECK(class_of(0x39u) == AM_SLOT_CLASS_FREE
          && class_of(0xD9u) == AM_SLOT_CLASS_FREE,
          "*** $38 and beyond carry NO fixed claim. Bitplane DMA lives there but is "
          "conditional on the display window and resolution, so it is Agnus's and "
          "this table deliberately does not pretend to know it");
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
    printf("=== Aminds R0395 - fixed DMA slot grid (AHRM Figure 6-9) ===\n\n");
    test_no_fixed_channel_ever_takes_a_cpu_cycle();
    test_the_regions_match_figure_6_9();
    test_even_positions_are_never_claimed();
    test_null_arguments_are_refused();
    test_the_grid_covers_the_longest_line_either_profile_produces();
    printf("\n=== RESULT: %s ===\n", g_failures == 0 ? "ALL CHECKS PASSED" : "FAILURES");
    return g_failures == 0 ? 0 : 1;
}
