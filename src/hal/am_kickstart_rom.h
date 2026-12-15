/*
 * am_kickstart_rom.h - R0592 (ADR-0097 D4, D6, RATIFIED by Francesco 2026-12-15, "a: ratifico (Recommended)"; spec KS-3, KS-8.5):
 * THE KNOWN LIST OF KICKSTART ROMS and the refusal messages, a portable HAL unit. Bytes and numbers in, a result out: it calls nothing,
 * prints nothing, allocates nothing, includes no HAL header (the am_xd_config shape). HAL-only: the machine never includes it. It lives
 * beside its unit under src/hal/, not in include/aminds/ (Gate 2 F3: R0541's CS7 preprocesses every header under include/aminds/).
 *
 * A file is accepted iff its size equals an entry's size AND its SHA-256 equals that entry's digest. NOTHING ELSE is read from the file:
 * no header, no checksum word, no version word (his decision: no heuristics; Manifest 6.4). The list is in SOURCE: a file on the card
 * can add nothing. It grows only by a later release, on a file he supplies, after a PC proof (KS-3.4).
 */
#ifndef AMINDS_AM_KICKSTART_ROM_H
#define AMINDS_AM_KICKSTART_ROM_H

#include <stdint.h>

#define AM_KSROM_SIZE         262144u   /* AM_MEMORY_ROM_SIZE: the 256 KiB window (include/aminds/am_memory.h) */
#define AM_KSROM_MAX_ENTRIES  8u        /* the UNKNOWN message lists every entry: 3 + 8 lines fit every rung (AT-5) */
#define AM_KSROM_LINE_MAX     40u       /* 38 characters and a NUL: the STD rung's 640 pixels are 40 cells at 2x */
#define AM_KSROM_TEXT_MAX     38u
#define AM_KSROM_MAX_LINES    (3u + AM_KSROM_MAX_ENTRIES)

enum { AM_KSROM_OK = 0, AM_KSROM_BADSIZE, AM_KSROM_UNKNOWN };

/* The five refusals (KS-8.1) */
enum { AM_KSROM_MSG_CARD = 0, AM_KSROM_MSG_ABSENT, AM_KSROM_MSG_SIZE, AM_KSROM_MSG_UNKNOWN, AM_KSROM_MSG_READ, AM_KSROM_MSG_COUNT };

/* KS-3.5: OK (with *index the entry's), BADSIZE (the size is no entry's: unreachable in the board's flow, where the reader refused a wrong size
 * first - a documented defence for other callers), UNKNOWN (the size is an entry's, no entry's digest equals). `index` may be NULL. */
int am_ksrom_check(uint32_t size, const uint8_t digest[32], unsigned *index);
unsigned am_ksrom_count(void);
const char *am_ksrom_name(unsigned i);       /* NULL outside the list */
const char *am_ksrom_evidence(unsigned i);   /* NULL outside the list */
uint32_t am_ksrom_entry_size(unsigned i);    /* 0 outside the list */
const uint8_t *am_ksrom_entry_digest(unsigned i);   /* NULL outside the list */
/* 64 lower-case hex characters and a NUL */
void am_ksrom_hex(const uint8_t digest[32], char out[65]);

/*
 * KS-8.5: the message of one refusal. Fills `lines` (each at most AM_KSROM_TEXT_MAX characters and a NUL) and returns the number of lines.
 * Line 0 is the headline. `n` is the file's size in decimal for the SIZE message (0..4294967295), ignored by the others.
 */
unsigned am_ksrom_message(unsigned kind, uint32_t n, char lines[][AM_KSROM_LINE_MAX]);

#endif /* AMINDS_AM_KICKSTART_ROM_H */
