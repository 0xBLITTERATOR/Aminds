/*
 * refexport.h - the Frozen Reference's golden-output exporter (R0508).
 *
 * Runs the cycle-exact machine on the host for a ROM, a disk image and an
 * input script, and writes a MANIFEST: one line per field at VBLANK with a
 * hash of the frame's colour rows and a hash of the field's audio samples,
 * the input events as applied (frame, line, colour clock), the declared
 * stage anchors with their frame hashes, and a footer hash over all of it.
 * Optionally it also writes every N-th frame as PPM and the whole audio
 * stream as s16le stereo. The manifest is what the Perceptual Oracle
 * (Manifest Sec 17.8) reads; raw output is reproducible from the manifest's
 * inputs because the machine is deterministic.
 */
#ifndef AMINDS_REFEXPORT_H
#define AMINDS_REFEXPORT_H

#include <stdio.h>
#include <stdint.h>

/* R0521 (ADR-0069 D9): three kinds appended, so the first eight keep their
 * values - RX_EV_KEY_RESET ("F[:L] key reset", am_kbd_post_reset; the
 * exporter takes /KBRST at the next field-closing boundary), RX_EV_KEY_STATUS
 * ("F[:L] key status 0|1", am_kbd_post_event with STATUS, a no-op in the
 * model, recorded for the grammar's completeness) and RX_EV_PAD_STATUS
 * ("F[:L] pad status N", am_pointing_post with DEV_STATUS, N the DEV_STATUS
 * byte: bit 0 attached, bit 1 0 = pointing, 1 = switch - ADR-0034 A1). */
typedef enum {
    RX_EV_KEY_MAKE, RX_EV_KEY_BREAK, RX_EV_MOUSE_DX, RX_EV_MOUSE_DY,
    RX_EV_MOUSE_BTN, RX_EV_JOY, RX_EV_DISK_INSERT, RX_EV_DISK_EJECT,
    RX_EV_KEY_RESET, RX_EV_KEY_STATUS, RX_EV_PAD_STATUS
} rx_event_kind_t;

typedef struct {
    uint32_t        frame;      /* field index at which it applies          */
    uint16_t        line;       /* scanline within the field (0 = top)      */
    rx_event_kind_t kind;
    int             arg;        /* key code, delta, mask, STATUS code (R0521) */
    char            path[256];  /* RX_EV_DISK_INSERT                        */
#ifdef AM_EXT_DRIVES
    unsigned        unit;       /* R0570 (ADR-0091 D8.2): the drive of a disk insert or eject, 0..3 (df0..df3; absent = 0) */
#endif
} rx_event_t;

/* R0522 (ADR-0070 D5): RX_MAX_EVENTS (4096) is gone - the script list grows
 * as needed in both builds. */
#define RX_MAX_STAGES 64

typedef struct {
    const char *title;          /* free text in the header                  */
    const char *rom_path;       /* NULL: machine runs without a ROM         */
    const char *adf_path;       /* NULL: no diskette at power-on            */
    const char *script_path;    /* NULL: no input                           */
    const char *stages_path;    /* NULL: no stage anchors                   */
    const char *frames_dir;     /* NULL: no PPM output                      */
    unsigned    frames_every;   /* PPM every N fields (0 = none)            */
    const char *audio_path;     /* NULL: no raw audio                       */
    uint32_t    fields;         /* how many fields to run                   */
    const char *machine_commit; /* recorded in the header, free text        */
    const char *profile_path;   /* R0512: host time per field, per stage    */
    const char *rows_path;
    const char *barriers_path; /* R0517: per-line barrier hashes (RX_NEW_MACHINE builds only; AMBAR1, R0521: AMBAR2) */      /* R0513: per-field row hashes (AMROWS1)    */
                                /* R0521 (ADR-0069 D8): AMBAR2 - an 8-byte magic, a 24-byte header
                                 * record, then little-endian records written field by field */
    int         barrier_groups; /* R0521: --barrier-groups, the eight group hashes after each record (88-byte records) */
#ifdef AM_EXT_DRIVES
    const char *machine_profile; /* R0570 (ADR-0091 D8.1): --machine-profile, refexport_xd only; NULL = a500_pal */
    const char *adf_df[3];       /* R0571 (ADR-0092 D8.5; spec 8.1): --adf-df1..3, DF1-DF3's power-on diskettes, refexport_xd only */
#endif
} rx_options_t;

/* Parses one script line into *ev. Returns 1 on an event, 0 on a blank or
 * comment line, -1 on a malformed line. Grammar in specs/export_format.md. */
int rx_parse_event(const char *line, rx_event_t *ev);

/* Runs the export. Writes the manifest to `out`, diagnostics to `log`
 * (may be NULL). Returns 0 on success. */
int rx_run(const rx_options_t *opt, FILE *out, FILE *log);

/* FNV-1a 64, the manifest's hash. Exposed for the test. */
uint64_t rx_fnv1a64(uint64_t h, const void *data, size_t len);
#define RX_FNV_INIT 1469598103934665603ULL

#endif
