/*
 * am_hid_mount.c - see am_hid_mount.h for why interface mounts are
 * counted instead of being reported one for one.
 *
 * Freestanding: fixed storage, bounded loops, no allocation.
 */
#include "am_hid_mount.h"

void am_hid_mount_init(am_hid_mount_t *m)
{
    unsigned i;

    if (m == (void *)0) {
        return;
    }
    for (i = 0u; i < AM_HID_MOUNT_SLOTS; i++) {
        m->dev[i]  = 0u;
        m->inst[i] = 0u;
        m->used[i] = false;
    }
    m->count = 0u;
}

static int find_slot(const am_hid_mount_t *m, uint8_t dev_addr, uint8_t instance)
{
    unsigned i;

    for (i = 0u; i < AM_HID_MOUNT_SLOTS; i++) {
        if (m->used[i] && m->dev[i] == dev_addr && m->inst[i] == instance) {
            return (int)i;
        }
    }
    return -1;
}

bool am_hid_mount_has(const am_hid_mount_t *m, uint8_t dev_addr, uint8_t instance)
{
    if (m == (void *)0) {
        return false;
    }
    return find_slot(m, dev_addr, instance) >= 0;
}

uint8_t am_hid_mount_count(const am_hid_mount_t *m)
{
    return (m == (void *)0) ? 0u : m->count;
}

bool am_hid_mount_add(am_hid_mount_t *m, uint8_t dev_addr, uint8_t instance)
{
    unsigned i;

    if (m == (void *)0 || find_slot(m, dev_addr, instance) >= 0) {
        return false;    /* already tracked: not a second keyboard */
    }
    for (i = 0u; i < AM_HID_MOUNT_SLOTS; i++) {
        if (!m->used[i]) {
            m->used[i] = true;
            m->dev[i]  = dev_addr;
            m->inst[i] = instance;
            m->count++;
            /*
             * The attach edge. Full table: the interface is refused
             * rather than silently overwriting another, and because it
             * is not tracked, no edge is reported and its reports are
             * not parsed. Eight slots is two keyboards' worth, so this
             * is a bound, not a limit anyone reaches.
             */
            return m->count == 1u;
        }
    }
    return false;
}

bool am_hid_mount_remove(am_hid_mount_t *m, uint8_t dev_addr, uint8_t instance)
{
    int slot;

    if (m == (void *)0) {
        return false;
    }
    slot = find_slot(m, dev_addr, instance);
    if (slot < 0) {
        return false;    /* never tracked: nothing to report */
    }
    m->used[slot] = false;
    m->count--;
    return m->count == 0u;   /* the detach edge */
}
