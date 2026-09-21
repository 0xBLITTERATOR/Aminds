/*
 * R0479 - the disk-selection gesture, on the HOST.
 *
 * WHY A HOST TEST EXISTS AT ALL, when main.c and kbd_input.c do not have one:
 * am_disk_select.c has no MMIO and no I/O, so it compiles twice - exactly the
 * reason R0463 host-tests am_storage_rpi4.c (CMakeLists.txt:1198). The DECISION
 * is testable here; only the ACTION (write-back, eject, load, insert) is
 * cross-only, and that carries a structural guard instead.
 */
#include <stdio.h>
#include <string.h>
#include "am_disk_select.h"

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

static am_kbd_event_t make(uint8_t code)
{
    am_kbd_event_t e; e.kind = AM_KBD_EV_MAKE; e.code = code; return e;
}
static am_kbd_event_t brk(uint8_t code)
{
    am_kbd_event_t e; e.kind = AM_KBD_EV_BREAK; e.code = code; return e;
}
static am_kbd_event_t status(uint8_t attached)
{
    am_kbd_event_t e; e.kind = AM_KBD_EV_STATUS; e.code = attached; return e;
}

static void two_disks(am_disk_select_t *s)
{
    am_disk_select_init(s);
    (void)am_disk_select_add(s, "Wb13_1.adf");
    (void)am_disk_select_add(s, "demo.adf");
}

static void test_the_gesture_fires_once_on_completion(void)
{
    am_disk_select_t s;
    const char *name = NULL;

    printf("the gesture fires on the key-down that completes it, and once\n");
    two_disks(&s);

    CHECK(am_disk_select_event(&s, make(AM_DISK_SELECT_CTRL)) == 0
              && am_disk_select_event(&s, make(AM_DISK_SELECT_LAMIGA)) == 0,
          "two of the three held: nothing fires yet");
    CHECK(am_disk_select_event(&s, make(AM_DISK_SELECT_LALT)) == 1,
          "*** the THIRD key-down completes the gesture");
    CHECK(am_disk_select_take(&s, &name) == 1 && name != NULL
              && strcmp(name, "demo.adf") == 0,
          "*** and it asks for the NEXT diskette, by name");
    CHECK(am_disk_select_take(&s, &name) == 0,
          "*** taking twice yields nothing - the latch is cleared, so one "
          "gesture is one disk change and not one per field");
}

static void test_a_held_combination_does_not_shred_the_catalogue(void)
{
    am_disk_select_t s;
    const char *name = NULL;
    int fired = 0;
    int i;

    printf("a HELD combination does not cycle for ever\n");
    two_disks(&s);
    (void)am_disk_select_event(&s, make(AM_DISK_SELECT_CTRL));
    (void)am_disk_select_event(&s, make(AM_DISK_SELECT_LAMIGA));
    (void)am_disk_select_event(&s, make(AM_DISK_SELECT_LALT));
    (void)am_disk_select_take(&s, &name);

    for (i = 0; i < 50; i++) {
        /* the keyboard repeats the key-down while it is held */
        fired += am_disk_select_event(&s, make(AM_DISK_SELECT_LALT));
    }
    CHECK(fired == 0,
          "*** fifty repeats of the completing key fire NOTHING - a held "
          "combination that cycled every repeat would eject and reload the "
          "whole catalogue in under a second, with a write-back each time");
    CHECK(am_disk_select_event(&s, brk(AM_DISK_SELECT_LALT)) == 0
              && am_disk_select_event(&s, make(AM_DISK_SELECT_LALT)) == 1,
          "*** releasing and pressing it again DOES fire - the gesture is "
          "repeatable, it just is not automatic");
}

static void test_a_detached_keyboard_holds_nothing(void)
{
    am_disk_select_t s;

    printf("a keyboard unplugged mid-gesture releases its modifiers\n");
    two_disks(&s);
    (void)am_disk_select_event(&s, make(AM_DISK_SELECT_CTRL));
    (void)am_disk_select_event(&s, make(AM_DISK_SELECT_LAMIGA));

    CHECK(am_disk_select_event(&s, status(0u)) == 0, "the detach itself fires nothing");
    CHECK(am_disk_select_event(&s, make(AM_DISK_SELECT_LALT)) == 0,
          "*** and ONE key afterwards does not complete a gesture nobody made. "
          "Without the release-all a detach would leave two modifiers latched "
          "for ever, and the next Left-Alt would eject the diskette");
}

static void test_the_reset_trio_is_not_this_gesture(void)
{
    am_disk_select_t s;

    printf("Ctrl + Left-Amiga + RIGHT-Amiga is the RESET, not a disk change\n");
    two_disks(&s);
    CHECK(am_disk_select_event(&s, make(AM_DISK_SELECT_CTRL)) == 0
              && am_disk_select_event(&s, make(AM_DISK_SELECT_LAMIGA)) == 0
              && am_disk_select_event(&s, make(0x67u)) == 0,
          "*** the reset trio fires nothing here - Right-Amiga is not one of "
          "this gesture's keys, and the two families must not overlap");
}

static void test_the_catalogue(void)
{
    am_disk_select_t s;
    const char *name = NULL;
    char toolong[AM_DISK_SELECT_NAME + 8];
    unsigned i;

    printf("the catalogue: order, wrap, the current entry, and refusals\n");

    am_disk_select_init(&s);
    (void)am_disk_select_add(&s, "only.adf");
    (void)am_disk_select_event(&s, make(AM_DISK_SELECT_CTRL));
    (void)am_disk_select_event(&s, make(AM_DISK_SELECT_LAMIGA));
    (void)am_disk_select_event(&s, make(AM_DISK_SELECT_LALT));
    CHECK(am_disk_select_take(&s, &name) == 0,
          "*** with ONE diskette the request is refused - cycling to the disk "
          "already in the drive would cost a write-back and an eject for no "
          "change");

    am_disk_select_init(&s);
    (void)am_disk_select_add(&s, "a.adf");
    (void)am_disk_select_add(&s, "b.adf");
    (void)am_disk_select_add(&s, "c.adf");
    CHECK(am_disk_select_set_current(&s, "b.adf") == 1,
          "the drive's current diskette is found in the catalogue");
    (void)am_disk_select_event(&s, make(AM_DISK_SELECT_CTRL));
    (void)am_disk_select_event(&s, make(AM_DISK_SELECT_LAMIGA));
    (void)am_disk_select_event(&s, make(AM_DISK_SELECT_LALT));
    CHECK(am_disk_select_take(&s, &name) == 1 && strcmp(name, "c.adf") == 0,
          "*** the first gesture moves on from what is ALREADY IN THE DRIVE, "
          "not from the top of the list");

    (void)am_disk_select_event(&s, brk(AM_DISK_SELECT_LALT));
    (void)am_disk_select_event(&s, make(AM_DISK_SELECT_LALT));
    CHECK(am_disk_select_take(&s, &name) == 1 && strcmp(name, "a.adf") == 0,
          "*** and it wraps round to the first");

    for (i = 0; i < sizeof toolong - 1u; i++) {
        toolong[i] = 'x';
    }
    toolong[sizeof toolong - 1u] = '\0';
    am_disk_select_init(&s);
    CHECK(am_disk_select_add(&s, toolong) == 0 && s.count == 0u,
          "*** a name too long is REFUSED, not truncated - a truncated name "
          "would name a file that does not exist, and the failure would read "
          "as a broken card rather than a long name");

    am_disk_select_init(&s);
    for (i = 0; i < AM_DISK_SELECT_MAX + 4u; i++) {
        char n[8];
        n[0] = (char)('a' + (int)(i % 26u)); n[1] = '.'; n[2] = 'a';
        n[3] = 'd'; n[4] = 'f'; n[5] = '\0';
        (void)am_disk_select_add(&s, n);
    }
    CHECK(s.count == AM_DISK_SELECT_MAX,
          "*** the catalogue stops at its bound instead of running past it");
}

int main(void)
{
    printf("=== R0479: the disk-selection gesture ===\n");
    test_the_gesture_fires_once_on_completion();
    test_a_held_combination_does_not_shred_the_catalogue();
    test_a_detached_keyboard_holds_nothing();
    test_the_reset_trio_is_not_this_gesture();
    test_the_catalogue();

    if (g_failures == 0) {
        printf("\nALL TESTS PASSED\n");
        return 0;
    }
    printf("\n%d FAILURE(S)\n", g_failures);
    return 1;
}
