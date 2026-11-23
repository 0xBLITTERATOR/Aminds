/*
 * test_am_hid_mount.c - host acceptance for the HID interface counting
 * that decides when STATUS attached and STATUS detached are sent.
 *
 * These cases exist because of a defect observed on real hardware
 * (Francesco, 2026-09-03): one USB keyboard plugged in produced THREE
 * STATUS attached packets and, unplugged, THREE STATUS detached. The
 * cause was counting HID interfaces as if each were a keyboard. Every
 * assertion below is that observation, turned into something that fails
 * a build rather than a bench session.
 */
#include "am_hid_mount.h"
#include <stdio.h>

static int g_failures = 0;
#define CHECK(cond, msg) do { \
    if (cond) { printf("  [PASS] %s\n", msg); } \
    else { printf("  [FAIL] %s\n", msg); g_failures++; } \
} while (0)

int main(void)
{
    am_hid_mount_t m;

    printf("=== R0424 (R-d) - HID interface mounts to keyboard STATUS ===\n\n");

    printf("test_one_keyboard_with_three_interfaces_is_one_attach\n");
    am_hid_mount_init(&m);
    CHECK(am_hid_mount_add(&m, 1u, 0u) == true,
          "the first interface reports the attach edge");
    CHECK(am_hid_mount_add(&m, 1u, 1u) == false,
          "*** the second interface of the SAME keyboard reports NOTHING");
    CHECK(am_hid_mount_add(&m, 1u, 2u) == false,
          "and neither does the third - this is the bug Francesco saw: "
          "three STATUS attached for one keyboard");
    CHECK(am_hid_mount_count(&m) == 3u, "all three are tracked");

    printf("\ntest_the_same_keyboard_unplugged_is_one_detach\n");
    CHECK(am_hid_mount_remove(&m, 1u, 2u) == false,
          "losing one interface of three reports nothing");
    CHECK(am_hid_mount_remove(&m, 1u, 0u) == false,
          "losing the second reports nothing");
    CHECK(am_hid_mount_remove(&m, 1u, 1u) == true,
          "*** only the LAST one reports the detach edge - which matters "
          "because every STATUS detached makes the Pi release all keys");
    CHECK(am_hid_mount_count(&m) == 0u, "nothing is tracked afterwards");

    printf("\ntest_the_order_interfaces_disappear_in_does_not_matter\n");
    am_hid_mount_init(&m);
    (void)am_hid_mount_add(&m, 2u, 0u);
    (void)am_hid_mount_add(&m, 2u, 1u);
    CHECK(am_hid_mount_remove(&m, 2u, 0u) == false
          && am_hid_mount_remove(&m, 2u, 1u) == true,
          "removing the first-added one first still ends on one detach");

    printf("\ntest_a_duplicate_mount_is_not_a_second_keyboard\n");
    am_hid_mount_init(&m);
    CHECK(am_hid_mount_add(&m, 1u, 0u) == true, "first mount is the attach edge");
    CHECK(am_hid_mount_add(&m, 1u, 0u) == false,
          "the SAME interface mounted twice reports nothing");
    CHECK(am_hid_mount_count(&m) == 1u,
          "and is stored once, so one unplug still ends the session");
    CHECK(am_hid_mount_remove(&m, 1u, 0u) == true, "one removal is the detach edge");

    printf("\ntest_two_devices_are_one_keyboard_presence\n");
    am_hid_mount_init(&m);
    CHECK(am_hid_mount_add(&m, 1u, 0u) == true, "the first device attaches");
    CHECK(am_hid_mount_add(&m, 2u, 0u) == false,
          "*** a SECOND keyboard on a hub does not re-announce presence - "
          "the contract's STATUS says whether a keyboard is there, not how many");
    CHECK(am_hid_mount_remove(&m, 1u, 0u) == false,
          "unplugging one of the two does not say 'detached' while the other is live");
    CHECK(am_hid_mount_remove(&m, 2u, 0u) == true, "unplugging the last one does");

    printf("\ntest_the_same_instance_number_on_different_devices_is_distinct\n");
    am_hid_mount_init(&m);
    (void)am_hid_mount_add(&m, 1u, 0u);
    (void)am_hid_mount_add(&m, 2u, 0u);
    CHECK(am_hid_mount_has(&m, 1u, 0u) && am_hid_mount_has(&m, 2u, 0u),
          "instance 0 of device 1 and of device 2 are two entries, not one");
    CHECK(am_hid_mount_count(&m) == 2u, "both are counted");

    printf("\ntest_an_untracked_interface_is_ignored_in_both_directions\n");
    am_hid_mount_init(&m);
    (void)am_hid_mount_add(&m, 1u, 0u);
    CHECK(am_hid_mount_has(&m, 1u, 3u) == false,
          "*** an interface we never accepted - a consumer-control one, say - "
          "is not ours, so its reports must not reach the boot-report parser");
    CHECK(am_hid_mount_remove(&m, 1u, 3u) == false,
          "and unmounting it reports no detach edge");
    CHECK(am_hid_mount_count(&m) == 1u, "the real keyboard is untouched");

    printf("\ntest_the_table_is_bounded_and_refuses_rather_than_overwrites\n");
    am_hid_mount_init(&m);
    {
        unsigned i; int edges = 0;
        for (i = 0u; i < AM_HID_MOUNT_SLOTS; i++) {
            if (am_hid_mount_add(&m, (uint8_t)(i + 1u), 0u)) { edges++; }
        }
        CHECK(edges == 1 && am_hid_mount_count(&m) == AM_HID_MOUNT_SLOTS,
              "filling every slot produces exactly one attach edge");
        CHECK(am_hid_mount_add(&m, 99u, 0u) == false
              && am_hid_mount_count(&m) == AM_HID_MOUNT_SLOTS,
              "one more is refused without evicting anything");
        CHECK(am_hid_mount_has(&m, 99u, 0u) == false,
              "and the refused interface is not tracked, so its reports are ignored");
    }

    printf("\ntest_null_is_refused_without_crashing\n");
    am_hid_mount_init(NULL);
    CHECK(am_hid_mount_add(NULL, 1u, 0u) == false
          && am_hid_mount_remove(NULL, 1u, 0u) == false
          && am_hid_mount_has(NULL, 1u, 0u) == false
          && am_hid_mount_count(NULL) == 0u,
          "every entry point tolerates a NULL tracker");

    printf("\n=== RESULT: %s ===\n",
           g_failures == 0 ? "ALL CHECKS PASSED" : "FAILURES PRESENT");
    return g_failures == 0 ? 0 : 1;
}
