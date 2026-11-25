/*
 * am_xd_config.h - R0571 (ADR-0092 D2, RATIFIED by Francesco 2026-11-24, "a: ratifico (Recommended)"; specs/external_drives_board.txt 2.3-2.6):
 * THE PARSER OF /aminds/drives.txt, a portable HAL unit. Bytes and a length in, a result out: it calls nothing, prints nothing, allocates
 * nothing (the am_disk_swap pattern, include/aminds/am_disk_swap.h). The card's read is am_storage_rpi4.c's (am_storage_read_config); the
 * printing is main.c's boot stop. Compiled into a board image only with AMINDS_EXT_DRIVES; the host compiles it for its tests.
 *
 * THE GRAMMAR (ADR-0092 D2.4, as ratified):
 *   - ASCII bytes (0x09, 0x0A, 0x0D, 0x20-0x7E); lines end with LF; one CR immediately before an LF is ignored; a last line without LF is a
 *     line. A UTF-8 byte order mark is outside the accepted bytes (R-ASCII at line 1).
 *   - Leading and trailing blanks (space, tab) of a line are ignored; an empty line, or one whose first non-blank byte is '#', is ignored.
 *   - One or more blanks separate a keyword from its argument. Keywords are lowercase and exact.
 *   - `external N`, N one digit 0-3, exactly once: 0 a500_pal, 1 a500_pal_df1, 2 a500_pal_df1_df2, 3 a500_pal_df1_df3.
 *   - `dfK NAME`, K in 1-3, at most once per K, K at most N: DFK's power-on diskette. NAME is the rest of the line after the blanks that
 *     follow `dfK`, trailing blanks removed; 1-255 bytes. DF0 cannot be named.
 * THE REFUSALS (D2.5): one bad line refuses the whole file, and every refusal gives the DF0-only profile (a500_pal). The order in which a
 * file's faults are found [CONV, Gate 3, spec 2.4's codes unchanged]: the length first; then each line in order (its bytes, then its form),
 * the first faulty line deciding; then, over the whole file, `external` absent; then the first `dfK` line (in line order) with K > N.
 */
#ifndef AMINDS_AM_XD_CONFIG_H
#define AMINDS_AM_XD_CONFIG_H
#ifdef AM_EXT_DRIVES   /* compiled only with the option (ADR-0092 D10.1): an image or a library without it sees nothing here */

#include <stdint.h>
#include "aminds/am_machine.h"

#define AM_XD_CFG_MAX   4096u   /* ADR-0092 D2.2: the most bytes read; a longer file is refused whole */
#define AM_XD_NAME_MAX  255u    /* ADR-0092 D2.3: AM_DISK_SELECT_NAME - 1 */

/* spec 2.4's codes, in its order; AM_XD_R_ABSENT and AM_XD_R_UNREAD come from the card's read (spec 2.2), never from the parser */
enum {
    AM_XD_OK = 0,
    AM_XD_R_ABSENT,   /* "absent" */
    AM_XD_R_UNREAD,   /* "unreadable" */
    AM_XD_R_LONG,     /* "too long" */
    AM_XD_R_ASCII,    /* "not ASCII at line L" */
    AM_XD_R_KEY,      /* "line L: unknown keyword" */
    AM_XD_R_ARG,      /* "line L: malformed" */
    AM_XD_R_RANGE,    /* "line L: out of range" */
    AM_XD_R_NOEXT,    /* "no external line" */
    AM_XD_R_DUPEXT,   /* "line L: external repeated" */
    AM_XD_R_DUPDF,    /* "line L: df<K> repeated" */
    AM_XD_R_DFGTN,    /* "line L: df<K> but external <N>" */
    AM_XD_R_NAME,     /* "line L: name" */
    AM_XD_R_COUNT
};

typedef struct am_xd_config {
    uint8_t  ext;                              /* 0..3 when accepted; 0 on a refusal */
    char     name[3][AM_XD_NAME_MAX + 1u];     /* DF1..DF3's power-on names; "" = not named */
    int      reason;                           /* AM_XD_OK or a refusal code */
    uint32_t line;                             /* the refusal's line, 1-based; 0 when it has none */
    uint8_t  k;                                /* R-DUPDF, R-DFGTN: the drive the line names */
    uint8_t  n;                                /* R-DFGTN: the file's N */
} am_xd_config_t;

/* Parse `len` bytes. Returns out->reason: AM_XD_OK (accepted) or a refusal code; on a refusal ext is 0 and every name empty. */
int am_xd_config_parse(const uint8_t *bytes, uint32_t len, am_xd_config_t *out);

/* spec 2.5: the profile object: ext 0..3 when accepted, am_machine_profile_a500_pal on any refusal */
const am_machine_profile_t *am_xd_config_profile(const am_xd_config_t *c);

/* the profile object's name as spec 2.6 prints it (a500_pal, a500_pal_df1, a500_pal_df1_df2, a500_pal_df1_df3) */
const char *am_xd_config_profile_name(const am_xd_config_t *c);

/* spec 2.4's text of c's refusal (or of `reason` when c is NULL: R-ABSENT, R-UNREAD, R-LONG), NUL-terminated in buf (cap >= 48); "" for OK */
void am_xd_config_reason_text(const am_xd_config_t *c, int reason, char *buf, uint32_t cap);

#endif /* AM_EXT_DRIVES */
#endif /* AMINDS_AM_XD_CONFIG_H */
