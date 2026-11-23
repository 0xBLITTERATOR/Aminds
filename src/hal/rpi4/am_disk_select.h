/*
 * am_disk_select.h - R0479: WHICH DISKETTE IS IN THE DRIVE, AT RUN TIME.
 *
 * R0478 made the diskette a build option, which closed A2-R3 and left R-DS1
 * open: a demo that asks for disk 2 still could not be given one, because
 * nothing could change the diskette while the machine ran.
 *
 * THIS UNIT IS THE DECISION, NOT THE ACTION. It watches the keyboard event
 * stream, recognises the platform gesture, and answers "the guest should now
 * be given catalogue entry N". It performs no I/O, touches no MMIO and knows
 * nothing about FAT, DMA or the machine - which is exactly why it is a unit of
 * its own: `am_storage_rpi4.c` is host-tested by R0463 for the same reason
 * (CMakeLists.txt:1198, "no MMIO, so it is compiled twice"), and this follows
 * that precedent rather than inventing one.
 *
 * THE GESTURE, DECLARED (Platform Input convention, NOT machine behaviour):
 *
 *     Ctrl + Left-Amiga + Left-Alt  ->  the NEXT diskette in the catalogue
 *
 * Owner: Francesco. Reversible with one word, and the cost of each alternative
 * is written in the release document rather than left to be guessed.
 *
 * WHY THESE THREE KEYS. Their raw codes are the ones this project has already
 * sourced and already uses - AM_MOD_CTRL $63, AM_MOD_LAMIGA $66, AM_MOD_LALT
 * $64 in the firmware's own keymap - so the gesture needs no key code this
 * repository cannot already account for. It is deliberately DISTINCT from the
 * reset trio (Ctrl + Left-Amiga + Right-Amiga), and it is one gesture family
 * with it rather than a second.
 *
 * THE KEYS ARE NOT SWALLOWED. The guest sees them exactly as typed. A real
 * A500 has no host hotkeys at all, so forwarding is the more faithful of the
 * two options and it costs nothing: Ctrl+Left-Amiga+Left-Alt is not a
 * documented Amiga combination. *
 * > [Superseded in part by declaration, R0564 (ADR-0086, RATIFIED by Francesco
 * > 2026-11-17; Amends row 16).] "THE KEYS ARE NOT SWALLOWED" holds while the
 * > disk menu is CLOSED: the gesture is still the observer after the model.
 * > While the menu is open no key reaches the model (ADR-0086 D2), so the
 * > gesture cannot fire then. The catalogue's bound now has a reason (below),
 * > its order is SORTED and printed once at boot (am_disk_select_sort), and
 * > `current` names what ADR-0086 D7.6 says: the diskette in the drive, or the
 * > incoming one, exactly when main.c's drive word is CATALOGUED.
 */
#ifndef AMINDS_AM_DISK_SELECT_H
#define AMINDS_AM_DISK_SELECT_H

#include <stdint.h>
#include "aminds/am_kbd_model.h"

/* The Amiga raw codes of the gesture, from the project's own keymap. */
#define AM_DISK_SELECT_CTRL    0x63u
#define AM_DISK_SELECT_LALT    0x64u
#define AM_DISK_SELECT_LAMIGA  0x66u

/* How many diskettes the catalogue can hold, and how long a name may be.
 * R0569 (ADR-0086 Amendment A2.1, Francesco's D1 (a)): AM_DISK_SELECT_NAME is
 * 256 = FF_LFN_BUF + 1 = sizeof the FILINFO.fname FatFs fills (third_party/fatfs
 * ffconf.h:172, ff.h:271), so a name of up to 255 characters, the longest the
 * boot's listing walk can hand over, fits and no file on the card is refused for
 * its name. R0479's reason for 64 ("that bound's own order") did not hold. The
 * tie to FF_LFN_BUF is a _Static_assert in R0569's T-LN-CAT, not an include here.
 *
 * R0564 (ADR-0086 D6.1, C-DM1 = 256, Francesco's Question 6 (a)): the bound was
 * 16 with no reason. The reason now: memory is not the limit (256 x 64 B =
 * 16,384 B against 6.9 MB of framebuffers - since R0569, 256 x 256 = 65,536 B,
 * ADR-0086 A2.4); the boot's listing walk lists every
 * entry whatever the bound; the sorted print adds about 2.0 s of UART at 256 (6.2 s for 256 names of 255 characters, A2.5)
 * entries (computed); the menu pages (10 rows a page, 26 pages); the card has
 * one directory, so the bound is set so that a collection, not one title,
 * fits. The number itself is a convention (C-DM1, owner Francesco). */
#define AM_DISK_SELECT_MAX     256u
#define AM_DISK_SELECT_NAME    256u

typedef struct {
    /* The three modifiers, as the event stream last reported them. */
    uint8_t  ctrl;
    uint8_t  lalt;
    uint8_t  lamiga;
    /* Raised when the gesture completes; cleared by am_disk_select_take. */
    uint8_t  pending;
    /* The catalogue, filled by the caller from the directory listing. */
    uint32_t count;
    uint32_t current;
    char     name[AM_DISK_SELECT_MAX][AM_DISK_SELECT_NAME];
} am_disk_select_t;

/* Zero the unit. The catalogue is empty until entries are added. */
void am_disk_select_init(am_disk_select_t *s);

/* Add one diskette to the catalogue, in the order the boot listing printed it
 * so that what a capture shows and what the gesture cycles through agree.
 * (R0564: the boot then sorts the catalogue and prints the sorted order once,
 * so the capture and the gesture still agree; ADR-0086 D6.4.)
 * Returns 1 if it was added, 0 if the catalogue is full or the name does not
 * fit - a refusal, never a truncation, because a truncated name would name a
 * file that does not exist. */
int am_disk_select_add(am_disk_select_t *s, const char *name);

/* R0564 (ADR-0086 D6.4): sort the catalogue in place, an insertion sort by
 * case-insensitive ASCII order (bytes compared as unsigned; only A-Z folded to
 * a-z; no locale), ties broken by byte-exact comparison so the order is total
 * and stable. Leaves `current` at 0 and `pending` untouched. A separate
 * function, not folded into am_disk_select_add, so R0479's tests keep their
 * directory order. The boot calls it right after the walk, before the boot's
 * lookup, because `current` is an index. */
void am_disk_select_sort(am_disk_select_t *s);

/* R0564 (ADR-0086 D6.2): why am_disk_select_add would refuse `name`: 0 if it
 * would be accepted, AM_DS_REFUSE_FULL if the catalogue is full (tested first,
 * as add does), AM_DS_REFUSE_LONG if the name is 256 characters or more
 * (64 or more until R0569, ADR-0086 A2.1). */
#define AM_DS_REFUSE_FULL  1
#define AM_DS_REFUSE_LONG  2
int am_disk_select_refusal(const am_disk_select_t *s, const char *name);

/* Tell the unit which entry is in the drive now, so the FIRST gesture moves to
 * the next one rather than re-inserting what is already there. Returns 1 if the
 * name was found. */
int am_disk_select_set_current(am_disk_select_t *s, const char *name);

/* Feed one keyboard event. Returns 1 when THIS event completed the gesture.
 * MAKE and BREAK maintain the modifier state; STATUS with code 0 (detach)
 * releases all three, because a detached keyboard cannot be holding anything -
 * the same release-all rule ADR-0034's packet contract 3 gives the model. */
int am_disk_select_event(am_disk_select_t *s, am_kbd_event_t ev);

/* Take the pending request, if any. On 1, *out_name points into the catalogue
 * and names the diskette to insert; the request is cleared. Returns 0 when
 * nothing is pending, or when the catalogue holds fewer than two entries -
 * cycling one diskette to itself would eject and reload for no reason, and an
 * eject is not free. */
int am_disk_select_take(am_disk_select_t *s, const char **out_name);

#endif /* AMINDS_AM_DISK_SELECT_H */
