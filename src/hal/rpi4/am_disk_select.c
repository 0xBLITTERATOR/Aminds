/*
 * am_disk_select.c - R0479. See am_disk_select.h for the gesture, why those
 * three keys, and why this is a unit of its own.
 *
 * NO MMIO, NO I/O, NO ALLOCATION. It decides; main.c acts.
 */
#include <stddef.h>   /* NULL - a FREESTANDING header, so the cross image keeps it */
#include "am_disk_select.h"

static void zero_name(char *dst)
{
    unsigned i;

    for (i = 0u; i < AM_DISK_SELECT_NAME; i++) {
        dst[i] = '\0';
    }
}

static int same(const char *a, const char *b)
{
    unsigned i;

    for (i = 0u; i < AM_DISK_SELECT_NAME; i++) {
        if (a[i] != b[i]) {
            return 0;
        }
        if (a[i] == '\0') {
            return 1;
        }
    }
    return 1;
}

void am_disk_select_init(am_disk_select_t *s)
{
    unsigned i;

    if (s == NULL) {
        return;
    }
    s->ctrl = 0u;
    s->lalt = 0u;
    s->lamiga = 0u;
    s->pending = 0u;
    s->count = 0u;
    s->current = 0u;
    for (i = 0u; i < AM_DISK_SELECT_MAX; i++) {
        zero_name(s->name[i]);
    }
}

int am_disk_select_add(am_disk_select_t *s, const char *name)
{
    unsigned i;

    if (s == NULL || name == NULL || s->count >= AM_DISK_SELECT_MAX) {
        return 0;
    }
    /*
     * A NAME THAT DOES NOT FIT IS REFUSED, NEVER TRUNCATED. A truncated name
     * would name a file that does not exist, and the failure would appear
     * later as "the card is broken" rather than "this name is too long" -
     * which is R0477's lesson one layer up, arriving the same week.
     */
    for (i = 0u; name[i] != '\0'; i++) {
        if (i >= (AM_DISK_SELECT_NAME - 1u)) {
            return 0;
        }
    }
    for (i = 0u; i < AM_DISK_SELECT_NAME; i++) {
        s->name[s->count][i] = name[i];
        if (name[i] == '\0') {
            break;
        }
    }
    s->count++;
    return 1;
}

/* R0564: ASCII order, only A-Z folded (no locale), bytes unsigned; ties by
 * byte-exact order (which a FAT directory can never need, N-13). */
static int fold(unsigned char c)
{
    return (c >= 'A' && c <= 'Z') ? (int)(c - 'A' + 'a') : (int)c;
}

static int order(const char *a, const char *b)
{
    unsigned i;

    for (i = 0u; i < AM_DISK_SELECT_NAME; i++) {
        int x = fold((unsigned char)a[i]), y = fold((unsigned char)b[i]);
        if (x != y) {
            return x - y;
        }
        if (a[i] == '\0') {
            break;
        }
    }
    for (i = 0u; i < AM_DISK_SELECT_NAME; i++) {
        if (a[i] != b[i]) {
            return (int)(unsigned char)a[i] - (int)(unsigned char)b[i];
        }
        if (a[i] == '\0') {
            break;
        }
    }
    return 0;
}

static void copy_name(char *dst, const char *src)
{
    unsigned i;

    for (i = 0u; i < AM_DISK_SELECT_NAME; i++) {
        dst[i] = src[i];
    }
}

void am_disk_select_sort(am_disk_select_t *s)
{
    char key[AM_DISK_SELECT_NAME];
    unsigned i, j;

    if (s == NULL) {
        return;
    }
    for (i = 1u; i < s->count; i++) {
        copy_name(key, s->name[i]);
        j = i;
        while (j > 0u && order(s->name[j - 1u], key) > 0) {
            copy_name(s->name[j], s->name[j - 1u]);
            j--;
        }
        copy_name(s->name[j], key);
    }
    s->current = 0u;
}

int am_disk_select_refusal(const am_disk_select_t *s, const char *name)
{
    unsigned i;

    if (s == NULL || name == NULL) {
        return 0;
    }
    if (s->count >= AM_DISK_SELECT_MAX) {
        return AM_DS_REFUSE_FULL;
    }
    for (i = 0u; name[i] != '\0'; i++) {
        if (i >= (AM_DISK_SELECT_NAME - 1u)) {
            return AM_DS_REFUSE_LONG;
        }
    }
    return 0;
}

int am_disk_select_set_current(am_disk_select_t *s, const char *name)
{
    unsigned i;

    if (s == NULL || name == NULL) {
        return 0;
    }
    for (i = 0u; i < s->count; i++) {
        if (same(s->name[i], name)) {
            s->current = i;
            return 1;
        }
    }
    return 0;
}

int am_disk_select_event(am_disk_select_t *s, am_kbd_event_t ev)
{
    uint8_t *held = NULL;

    if (s == NULL) {
        return 0;
    }
    /*
     * A DETACHED KEYBOARD IS HOLDING NOTHING. ADR-0034's packet contract 3
     * gives the model the same release-all rule, and without it a keyboard
     * unplugged mid-gesture would leave two modifiers latched here for ever -
     * so the next single key press would appear to complete a gesture nobody
     * made, and eject the diskette.
     */
    if (ev.kind == AM_KBD_EV_STATUS) {
        if (ev.code == 0u) {
            s->ctrl = 0u;
            s->lalt = 0u;
            s->lamiga = 0u;
        }
        return 0;
    }
    if (ev.kind != AM_KBD_EV_MAKE && ev.kind != AM_KBD_EV_BREAK) {
        return 0;              /* RESET is not ours; it is R0475's */
    }

    switch (ev.code) {
    case AM_DISK_SELECT_CTRL:   held = &s->ctrl;   break;
    case AM_DISK_SELECT_LALT:   held = &s->lalt;   break;
    case AM_DISK_SELECT_LAMIGA: held = &s->lamiga; break;
    default:                    return 0;
    }

    if (ev.kind == AM_KBD_EV_BREAK) {
        *held = 0u;
        return 0;
    }

    /*
     * THE GESTURE FIRES ON THE KEY-DOWN THAT COMPLETES IT, and only then -
     * not on every later key-down while the three are held. Without that a
     * held combination would cycle the whole catalogue in a few fields, which
     * is a diskette-shredder rather than a disk change. `pending` is the
     * latch, and it is cleared by take().
     */
    if (*held != 0u) {
        return 0;              /* already down: a repeat, not a completion */
    }
    *held = 1u;
    if (s->ctrl != 0u && s->lalt != 0u && s->lamiga != 0u) {
        s->pending = 1u;
        return 1;
    }
    return 0;
}

int am_disk_select_take(am_disk_select_t *s, const char **out_name)
{
    if (s == NULL || out_name == NULL || s->pending == 0u) {
        return 0;
    }
    s->pending = 0u;
    /*
     * FEWER THAN TWO DISKETTES AND THERE IS NOTHING TO CYCLE TO. Refusing
     * here rather than in the caller keeps the rule with the decision: an
     * eject costs a write-back and a track re-synthesis, and doing that to
     * arrive at the diskette already in the drive is a cost for no change.
     */
    if (s->count < 2u) {
        return 0;
    }
    s->current = (s->current + 1u) % s->count;
    *out_name = s->name[s->current];
    return 1;
}
