/*
 * am_storage_rpi4.h - R0463 (ADR-0059 D4/D5/D6/D9, ADR-0060 S3;
 * specs/sd_storage_path.md §1.2, §5, §6, §7): the storage file. It mounts the
 * card's FAT32 boot partition through FatFs, loads one 901,120-byte disk image
 * from /aminds/disks/ into the machine's medium, and writes the guest's
 * changes back to that same file, in place, behind five guards.
 *
 * NO MMIO (ADR-0059 D8). The block device is injected, so this unit compiles
 * hosted unchanged and the host tests
 * (releases/R0463_SD_Storage_Path/tests/host/test_storage_rpi4.c) drive THIS
 * translation unit against real FAT images built by dosfstools and mtools.
 * Everything else it needs - the print, the clock, the medium, the
 * writes-quiet query - is caller-supplied too (spec §1.2, I-SD10).
 *
 * THE MEDIUM IS R0462'S, VIEWED (I-SD10). ADR-0061 is a draft at this Gate,
 * so this file names no src/machine/ type and includes no machine header: the
 * stage adapts am_disk_medium_t to am_storage_medium_view_t. Trigger:
 * ADR-0061 ratified with a different medium interface.
 *
 * FATFS IS CONFINED TO am_storage_rpi4.c (ADR-0060 S3.4): no ff.h here, so a
 * stage file that includes this header sees none of it. The call list,
 * the open modes and the one-file rule are tests/check_fatfs_call_sites.sh's;
 * src/machine/ sees nothing of this at all
 * (tests/check_storage_confinement.sh).
 *
 * NOT HARDWARE-VALIDATED (Manifest §34.5). ADR-0059 D8's two boots are
 * Francesco's.
 */
#ifndef AMINDS_HAL_RPI4_AM_STORAGE_RPI4_H
#define AMINDS_HAL_RPI4_AM_STORAGE_RPI4_H

#include <stddef.h>
#include <stdint.h>

/* ==================================================================== */
/* Constants (spelled once)                                             */
/* ==================================================================== */

/* ADR-0059 Context item 5: "A whole Amiga DD image is 901,120 bytes." */
#define AM_STORAGE_DD_BYTES 901120u

/* ADR-0059 D6: the directory, spelled once, in am_storage_rpi4.c. */

/*
 * Spec §6: "Every line starts with [R0463]". THE PREFIX IS SPELLED ONCE, and
 * this is that once (spec §1.2, I-SD12, Gate 3 part 3).
 *
 * §6 makes the prefix the STAGE's, and the stage does not exist yet - this
 * part builds the unit into the image and wires nothing. Authoring the
 * spelling in a stage that has still to be written would mean either a second
 * spelling when it is, or a line tools/check_r0463_line_spelling.sh cannot
 * pin today. So the header publishes it and the stage prepends it; the unit
 * itself still hands print() a line WITHOUT it, exactly as §1.2 says.
 */
#define AM_STORAGE_LINE_PREFIX "[R0463] "

/* 901,120 / 512 - the most sectors a DD image can occupy, and (at a
 * 512-byte cluster) the most clusters too (spec §1.2's table). */
#define AM_STORAGE_MAX_SECTORS  1760u
#define AM_STORAGE_MAX_CLUSTERS 1760u
#ifdef AM_EXT_DRIVES
/* R0571 (ADR-0092 D4.1): the load records, one per drive, DF0's first */
#define AM_STORAGE_RECS 4u
#endif

/* ==================================================================== */
/* Return codes: a closed, named set (spec §1.2, §6)                     */
/* ==================================================================== */

enum {
    AM_STORAGE_OK = 0,
    AM_STORAGE_ERR_ARGUMENT,           /* NULL, a bad name, no callbacks     */
    AM_STORAGE_ERR_MOUNT,              /* f_mount failed                     */
    AM_STORAGE_ERR_NOT_FAT32,          /* mounted, but not FAT32 (D4)        */
    AM_STORAGE_ERR_NO_DIRECTORY,       /* /aminds/disks/ absent (D6)         */
    AM_STORAGE_ERR_DIRECTORY,          /* f_readdir / f_closedir failed      */
    AM_STORAGE_ERR_OPEN,               /* f_open failed                      */
    AM_STORAGE_ERR_SIZE,               /* the file is not 901,120 bytes      */
    AM_STORAGE_ERR_READ,               /* f_read failed or read short: a
                                        * bad-cluster mark or a short chain  */
    AM_STORAGE_ERR_DUPLICATE_CLUSTER,  /* a cluster twice: a cycle (D5)      */
    AM_STORAGE_ERR_DUPLICATE_SECTOR,   /* a data sector twice (D5)           */
    AM_STORAGE_ERR_LIST_BOUND,         /* more entries than §1.2's bound     */
    AM_STORAGE_ERR_NOT_LOADED,         /* write-back with nothing loaded     */
    AM_STORAGE_ERR_NOT_DUE,            /* guards 3 and 4 (CONV-SD8)          */
    AM_STORAGE_ERR_GUARD1_SIZE,        /* size changed since the load        */
    AM_STORAGE_ERR_GUARD1_DIR_SECT,    /* directory entry relocated          */
    AM_STORAGE_ERR_GUARD1_SEQUENCE,    /* the chain changed                  */
    AM_STORAGE_ERR_GUARD1_WALK,        /* f_lseek failed inside the walk     */
    AM_STORAGE_ERR_GUARD2_DIR_SECT,    /* write object's dir_sect differs    */
    AM_STORAGE_ERR_GUARD2_DIR_CLUSTER, /* the chain holds the dir's cluster  */
    AM_STORAGE_ERR_GUARD2_LBA,         /* the seam refused an LBA            */
    AM_STORAGE_ERR_WRITE,              /* f_write failed                     */
    AM_STORAGE_ERR_SHORT_WRITE,        /* guard 5: fewer bytes written       */
    AM_STORAGE_ERR_SYNC,               /* guard 5: f_sync                    */
    AM_STORAGE_ERR_CLOSE,              /* guard 5: f_close, or a read close  */
#if defined(AM_EXT_DRIVES) || defined(AMINDS_KICKSTART)   /* R0592: the images without the ROM and without the drives keep the unit as it was (KS-5.3(d)) */
    AM_STORAGE_ERR_ABSENT,             /* R0571: /aminds/drives.txt is not there; R0592: also the Kickstart ROM (outside AM_EXT_DRIVES) */
#endif
#ifdef AM_EXT_DRIVES
    AM_STORAGE_ERR_NO_IDENTITY,        /* R0571: a file with no data cluster */
#endif
    AM_STORAGE_ERR_COUNT
};

/* ==================================================================== */
/* What the caller supplies                                              */
/* ==================================================================== */

/* The block device (ADR-0059 D8). 0 = success; any other value is printed
 * as "dev=" and is am_sd_rpi4's own closed set on the board.
 *
 * R0466 (spec §4.4, I-lba): failed_lba reports the LBA the device actually
 * failed at, so the refusal line's lba= names the failing block rather than
 * the first block of a run of up to 1,760. It MAY BE NULL, which means "the
 * run's first LBA" - a caller with no such notion is not obliged to invent
 * one, and the hosted tests drive both. This unit still includes no
 * am_sd_rpi4.h (ADR-0059 D9): the stage implements the callback over
 * last_error.lba, as it already implements read and write. */
typedef struct am_storage_blockdev {
    int (*read)(void *dev, uint32_t lba, uint8_t *buf, uint32_t count);
    int (*write)(void *dev, uint32_t lba, const uint8_t *buf, uint32_t count);
    uint32_t (*failed_lba)(void *dev);   /* R0466: may be NULL */
    void *dev;
} am_storage_blockdev_t;

/* The stage's print and clock (spec §6, I-SD10). print receives one finished
 * line WITHOUT AM_STORAGE_LINE_PREFIX and without a newline; the stage
 * prepends the prefix, which is spelled once above (I-SD12). now_us is the
 * same generic timer the driver uses, and may be NULL (durations then print
 * as 0). */
typedef struct am_storage_env {
    void     (*print)(void *ctx, const char *line);
    uint64_t (*now_us)(void *ctx);
    void      *ctx;
} am_storage_env_t;

/* R0462's writes-quiet query, as this unit needs it (ADR-0059 D10, D5 guards
 * 3 and 4; CONV-SD8). quiet is 1 when no guest write is in flight;
 * last_write_cck is the colour clock of the last guest write, carried for the
 * stage's own line; generation is the change indicator. */
typedef struct am_storage_quiet {
    int      quiet;
    uint64_t last_write_cck;
    uint32_t generation;
} am_storage_quiet_t;

/* R0462's medium, viewed (I-SD10): AM_STORAGE_DD_BYTES bytes this unit fills
 * and writes back but does not own (ADR-0059 D9), the change indicator, and
 * the writes-quiet query. */
typedef struct am_storage_medium_view {
    uint8_t  *bytes;
    uint32_t *generation;
    void    (*quiet)(void *ctx, am_storage_quiet_t *out);
    void     *quiet_ctx;
} am_storage_medium_view_t;

/* ==================================================================== */
/* Interface (spec §1.2, §5)                                             */
/* ==================================================================== */

/*
 * List /aminds/disks/: one line per entry, then the entry count (spec §5.1).
 * Boot 1 does this before the load (ADR-0059 D8).
 */
int am_storage_list(const am_storage_blockdev_t *bd,
                    const am_storage_env_t *env);

/*
 * R0479: the SAME walk, with each entry also handed to a callback so a caller
 * can build a catalogue of the diskettes on the card. `am_storage_list` is
 * this function with a NULL callback, so there is exactly ONE directory walk
 * in this unit - a second one would drift from the first, and the printed
 * listing and the catalogue MUST agree or the gesture cycles through
 * something the capture never showed.
 *
 * `is_dir` is passed so the caller can skip directories; `name` is valid only
 * for the duration of the call.
 */
int am_storage_list_each(const am_storage_blockdev_t *bd,
                         const am_storage_env_t *env,
                         void (*entry)(void *ctx, const char *name, int is_dir),
                         void *ctx);

/*
 * Load /aminds/disks/<name> into medium->bytes, one cluster at a time,
 * recording the cluster sequence and the data-sector list and refusing any
 * repeat (ADR-0059 D5). A refused load leaves the bytes zeroed (I-SD11).
 * stop_start_us is when the stop began - before the card was touched - so the
 * printed duration includes the driver's identification (spec §3.7).
 */
int am_storage_load(const am_storage_blockdev_t *bd,
                    const am_storage_env_t *env,
                    const char *name,
                    const am_storage_medium_view_t *medium,
                    uint64_t stop_start_us);

#ifdef AM_EXT_DRIVES
/*
 * R0571 (ADR-0092 D4, D2.2, RATIFIED by Francesco 2026-11-24, "a: ratifico (Recommended)"; spec 2.2, 4.2-4.4) - THE RECORDS, THE IDENTITY,
 * THE CONFIGURATION. am_storage_load_rec and am_storage_write_sectors_rec take a load record 0..3 (outside: AM_STORAGE_ERR_ARGUMENT); the
 * unit-less am_storage_load and am_storage_write_sectors are record 0. A load into record u discards record u only; CONV-SD8's words are
 * set and reset only by a load into record 0. am_storage_writeback and _span have no record variant and are record 0's.
 * am_storage_identify: the file's first data cluster (its identity), read from its directory entry; no data read, no record touched.
 * am_storage_rec_identity: a record's first recorded cluster while it is loaded, else 0.
 * am_storage_read_config: /aminds/drives.txt, at most `cap` bytes, into buf (AM_STORAGE_ERR_ABSENT when the file is not there,
 * AM_STORAGE_ERR_SIZE above cap, nothing read).
 */
int am_storage_load_rec(const am_storage_blockdev_t *bd, const am_storage_env_t *env, unsigned rec,
                        const char *name, const am_storage_medium_view_t *medium, uint64_t stop_start_us);
int am_storage_write_sectors_rec(const am_storage_blockdev_t *bd, unsigned rec,
                                 const am_storage_medium_view_t *medium, uint32_t first_sector, uint32_t count);
int am_storage_identify(const am_storage_blockdev_t *bd, const am_storage_env_t *env, const char *name, uint32_t *out_cluster);
uint32_t am_storage_rec_identity(unsigned rec);
int am_storage_read_config(const am_storage_blockdev_t *bd, const am_storage_env_t *env,
                           uint8_t *buf, uint32_t cap, uint32_t *out_len);
#endif
/* R0592 (ADR-0097 D1, KS-1.1): the Kickstart ROM's path, spelled ONCE, here (the reader and main.c's `[KSROM] path=` line use it). Not under AM_EXT_DRIVES. */
#define AM_STORAGE_KS_ROM "/aminds/ROM/Kickstart_A500.ROM"

#ifdef AMINDS_KICKSTART   /* R0592: only the Kickstart images carry the ROM reader (the images without the ROM are byte for byte what they were, KS-5.3(d)) */
/* R0592: the FatFs result of the last refusal (FR_NO_FILE 4, FR_NO_PATH 5, ...), for the UART detail line; 0 when none. */
uint32_t am_storage_last_fr(void);

/*
 * R0592 (ADR-0097 D3, KS-2.1, KS-2.2): /aminds/ROM/Kickstart_A500.ROM, exactly `want` bytes (a file of another size is refused
 * AM_STORAGE_ERR_SIZE WITHOUT READING A BYTE, *out_len = the file's own size), at most `cap`, ONE f_read into buf; ABSENT when the file, the
 * folder or /aminds is not there or the name is a directory. In every image (not under AM_EXT_DRIVES). The unit hashes nothing.
 */
int am_storage_read_rom(const am_storage_blockdev_t *bd, const am_storage_env_t *env,
                        uint8_t *buf, uint32_t cap, uint32_t want, uint32_t *out_len);
#endif /* AMINDS_KICKSTART */
/*
 * Sample the writes-quiet query at a 5 s status and answer whether a
 * write-back is due (CONV-SD8, spec §5.2). window_open is the stage's
 * statement that this status is at t >= 65 s (ADR-0059 D3). Returns 1 when
 * every part of CONV-SD8 holds, else 0. It touches no card.
 */
int am_storage_status(const am_storage_medium_view_t *medium, int window_open);

/*
 * Write the medium back to the same file, in place (ADR-0059 D5): guards
 * 1-5, one f_write of AM_STORAGE_DD_BYTES, f_sync, f_close. It re-checks
 * CONV-SD8 itself and refuses `not-due` without touching the card.
 */
/*
 * R0480 - WRITE ONLY WHAT CHANGED.
 *
 * The same call as am_storage_writeback with every guard, the whitelist, the
 * seam and the ordering unchanged, but bounded to [span_off, span_off+span_len)
 * of the medium. R0466's run coalescing sits BELOW FatFs at the disk_write
 * seam, so a short span's sectors merge into runs with no new code.
 *
 * It exists so a guest's track can reach the card within one field of the guest
 * committing it, instead of waiting for a periodic whole-image stop - which is
 * what makes powering Aminds off as safe as powering off a real Amiga.
 *
 * A span outside the image, or an empty one, is refused rather than ignored.
 */
int am_storage_writeback_span(const am_storage_blockdev_t *bd,
                              const am_storage_env_t *env,
                              const am_storage_medium_view_t *medium,
                              uint32_t span_off, uint32_t span_len,
                              uint64_t stop_start_us);

/*
 * R0482 - WRITE THE CHANGED SECTORS STRAIGHT TO THEIR LBAs.
 *
 * R0480's write-through went through FatFs and the board measured a single
 * 512-byte commit at 35 ms. A host count of what stood behind it: 25 block
 * reads (the mount, the /aminds/disks walk, guard 2, the FAT walk for the
 * seek - ALL REPEATED AT EVERY COMMIT) and 2 block writes, one of them a
 * directory entry whose contents cannot have changed, because an in-place
 * write alters neither the file's size nor its chain.
 *
 * The load already records the LBA of every one of the file's sectors, in file
 * order, and that list IS guard 2's whitelist. So this writes sectors
 * [first, first+count) of the medium to the LBAs the load recorded for them,
 * merging LBA-contiguous sectors into one device write, and touches nothing
 * else: no mount, no open, no FAT, no directory, no print, no hash.
 *
 * WHAT IT RELIES ON, stated rather than assumed:
 *   - the file's chain cannot change while the machine runs: this unit is the
 *     card's only writer and never extends, truncates or creates;
 *   - a card physically swapped under power is not silently corrupted: a
 *     re-inserted card is in its idle state and answers no write until it has
 *     been re-initialised, which this driver never does, so the write fails
 *     and is COUNTED rather than landing on a stranger's sectors.
 *
 * Returns AM_STORAGE_OK, AM_STORAGE_ERR_NOT_LOADED, AM_STORAGE_ERR_ARGUMENT
 * for a range outside the recorded list, or AM_STORAGE_ERR_WRITE with the
 * device's own code left in the block device for the caller to report.
 */
int am_storage_write_sectors(const am_storage_blockdev_t *bd,
                             const am_storage_medium_view_t *medium,
                             uint32_t first_sector, uint32_t count);

int am_storage_writeback(const am_storage_blockdev_t *bd,
                         const am_storage_env_t *env,
                         const am_storage_medium_view_t *medium,
                         uint64_t stop_start_us);

/* The spelling of a code, for the stage's line (spec §6); "?" outside the
 * set. */
const char *am_storage_error_name(int code);

#endif /* AMINDS_HAL_RPI4_AM_STORAGE_RPI4_H */
