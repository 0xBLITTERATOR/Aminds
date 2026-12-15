/*
 * am_storage_rpi4.c - R0463 (ADR-0059 D4/D5/D6/D9, ADR-0060 S3;
 * specs/sd_storage_path.md §1.2, §5, §6, §7): the storage file.
 *
 * THE ONE FILE THAT CALLS FatFs (ADR-0060 S3.4: the module is not re-entrant
 * and its long-name buffer is static, so every f_* call lives here and every
 * entry point is called only at a stop point, ADR-0059 D3).
 * tests/check_fatfs_call_sites.sh enforces the file, the call list, the
 * counts and the open modes; tests/check_storage_confinement.sh keeps all of
 * it out of src/machine/.
 *
 * NO MMIO: the block device is injected, so the host test drives THIS
 * translation unit against real FAT images (spec §8.1 item 7, §8.2).
 *
 * WHAT IS AMINDS' OWN, and what is the library's (ADR-0060 S2): Aminds writes
 * no FAT code. The three things this file owns are
 *   (1) the disk_* seam, which is where the write guard lives;
 *   (2) the load's record of what FatFs read - the cluster sequence and the
 *       data-sector list - and the refusal of any repeat (ADR-0059 D5);
 *   (3) guards 1-5 around the write-back.
 * Everything about FAT layout is FatFs's; the whitelist is filled from what
 * FatFs read at load, which is why ADR-0060 S2 calls it independent of
 * FatFs's write path but NOT of its cluster-to-sector mapping.
 *
 * NOT HARDWARE-VALIDATED (Manifest §34.5). ADR-0059 D8's two boots are
 * Francesco's.
 */
#include "am_storage_rpi4.h"

#include "am_sha256.h"

#include "ff.h"
#include "diskio.h"

/*
 * 512 bytes, from two places that agree: PL §4.3.14 fixes an SDHC/SDXC block
 * at 512 bytes (spec §2 item 7), and the pinned ffconf.h sets
 * FF_MIN_SS = FF_MAX_SS = 512, so FatFs refuses any other sector size at
 * mount (ff.c, ADR-0059 D4).
 */
#define AM_STORAGE_SECTOR_BYTES 512u

/* ADR-0059 D6: the directory, spelled once. */
#define AM_STORAGE_DIR "/aminds/disks"
/* R0592 (ADR-0097 D1, KS-1.1): the Kickstart ROM's path AM_STORAGE_KS_ROM is spelled once, in am_storage_rpi4.h (main.c prints it); not under AM_EXT_DRIVES. */
#ifdef AM_EXT_DRIVES
/* R0571 (ADR-0092 D2.1; ADR-0059 Amendment A4, D6): the second path, spelled once, beside the directory and outside it */
#define AM_STORAGE_XD_CONFIG "/aminds/drives.txt"
#endif

/* "/aminds/disks" + '/' + a 255-character name + NUL. */
#define AM_STORAGE_PATH_MAX (sizeof(AM_STORAGE_DIR) + 1u + FF_MAX_LFN + 1u)

/* §6's longest line: "storage: loaded " + a 255-character name + the counts
 * and the 64-hex digest. */
#define AM_STORAGE_LINE_MAX 512u

_Static_assert(AM_STORAGE_DD_BYTES / AM_STORAGE_SECTOR_BYTES == AM_STORAGE_MAX_SECTORS,
               "spec §1.2: the sector list is sized 901,120 / 512");
_Static_assert(FF_MAX_SS == AM_STORAGE_SECTOR_BYTES && FF_MIN_SS == AM_STORAGE_SECTOR_BYTES,
               "ADR-0060 S3.2: 512-byte sectors only");

/* The seam's state (ADR-0059 D5). Outside a write-back every disk_write is
 * refused; during a load every disk_read into the medium is recorded. */
enum { SEAM_IDLE = 0, SEAM_LOAD, SEAM_WRITE };
#ifdef AM_EXT_DRIVES
/*
 * R0571 (ADR-0092 D4.1, RATIFIED by Francesco 2026-11-24, "a: ratifico (Recommended)"; spec 4.1): ONE LOAD RECORD PER DRIVE. With two
 * drives a single record would make one drive's write-through write its bytes into the file the other drive last loaded (ADR-0092
 * Context 3). Exactly the fields a load records; everything else in the context stays single, set by the call that uses it (ADR-0060
 * S3.4: the module is not re-entrant). Record 0 is DF0's and the write-backs'.
 */
struct am_storage_rec {
    uint32_t sectors[AM_STORAGE_MAX_SECTORS];
    uint32_t n_sectors;
    uint32_t clusters[AM_STORAGE_MAX_CLUSTERS];
    uint32_t n_clusters;
    uint32_t dir_sect;
    int      have_dir_sect;
    uint32_t cluster_bytes;
    int      loaded;
};
/* tools/check_rpi4_boot_image.sh's .bss bound adds three records for an XD image (ADR-0092 D9.1; spec 9.1): the figure it uses, asserted */
_Static_assert(sizeof(struct am_storage_rec) == 14104u, "struct am_storage_rec changed size: update XD_REC in tools/check_rpi4_boot_image.sh");
#endif

/*
 * The unit's whole state: ONE context (ADR-0059 D9, ADR-0060 S3.4). No
 * allocation anywhere (tests/check_no_dynamic_allocation.sh covers src/hal/).
 */
static struct {
    /* bound for the duration of one entry point */
    const am_storage_blockdev_t *bd;
    int      mode;                                  /* SEAM_*                */

    /* the seam's findings, read after every FatFs call */
    int      seam_error;                            /* AM_STORAGE_*          */
    uint32_t seam_lba;
    int      dev_rc;                                /* the block device's    */

    /*
     * R0466 (CONV-SD9, I-seam; spec §4.2): THE ONE PENDING RUN. A first LBA,
     * a block count and a POINTER INTO THE MEDIUM - never a copy. The
     * medium's bytes cannot change while a write-back runs: the machine is
     * stopped (ADR-0059 D3) and CONV-SD8's guard 4 requires the guest quiet
     * at two consecutive statuses, which is also why the printed SHA-256 can
     * be computed before the write. `runs` counts EVERY device write call
     * made during a write-back - runs and window writes alike - and is reset
     * when the whitelist is armed (spec §4.5).
     */
    uint32_t run_lba;
    uint32_t run_count;
    const uint8_t *run_buf;
    uint32_t runs;

    /* what the load recorded (ADR-0059 D5) */
    uintptr_t med_lo, med_hi;
#ifdef AM_EXT_DRIVES
    struct am_storage_rec rec[AM_STORAGE_RECS];     /* R0571 (ADR-0092 D4.1): one load record per drive */
    struct am_storage_rec *r;                       /* the record the running load or write names, set by its entry */
    uint32_t walk[AM_STORAGE_MAX_CLUSTERS];         /* guard 1's walk        */
#else
    uint32_t sectors[AM_STORAGE_MAX_SECTORS];
    uint32_t n_sectors;
    uint32_t clusters[AM_STORAGE_MAX_CLUSTERS];
    uint32_t n_clusters;
    uint32_t walk[AM_STORAGE_MAX_CLUSTERS];         /* guard 1's walk        */
    uint32_t dir_sect;
    int      have_dir_sect;
    uint32_t cluster_bytes;
    int      loaded;
#endif
    char     path[AM_STORAGE_PATH_MAX];

    /* CONV-SD8 (spec §5.2) */
    am_storage_quiet_t prev, cur;
    int      has_prev, has_cur;
    uint32_t mark;
    int      has_mark;

    /* FatFs's objects (ADR-0059 D9) */
    FATFS    fs;
    FIL      fil;
    DIR      dir;
    FILINFO  fno;

    /* §7 */
    am_sha256_t sha;
    uint8_t     digest[AM_SHA256_DIGEST_BYTES];

    /* §6 */
    char     line[AM_STORAGE_LINE_MAX];
    uint32_t n_line;
} g;

/* ==================================================================== */
/* Lines (spec §6). The unit formats; the stage prints.                  */
/* ==================================================================== */

static void ln_reset(void)
{
    g.n_line = 0u;
    g.line[0] = '\0';
}

static void ln_ch(char c)
{
    if ((size_t)g.n_line + 1u < sizeof g.line) {
        g.line[g.n_line++] = c;
        g.line[g.n_line] = '\0';
    }
}

static void ln_str(const char *s)
{
    while (*s != '\0') {
        ln_ch(*s++);
    }
}

/* ADR-0060 S3.7, CVE-2026-6688: every copy of a long name out of a FILINFO
 * is bounded. */
static void ln_strn(const char *s, size_t max)
{
    size_t i;

    for (i = 0u; i < max && s[i] != '\0'; i++) {
        ln_ch(s[i]);
    }
}

static void ln_u64(uint64_t v)
{
    char tmp[20];
    unsigned n = 0u;

    if (v == 0u) {
        ln_ch('0');
        return;
    }
    while (v != 0u && n < sizeof tmp) {
        tmp[n++] = (char)('0' + (unsigned)(v % 10u));
        v /= 10u;
    }
    while (n != 0u) {
        ln_ch(tmp[--n]);
    }
}

static void ln_i32(int v)
{
    if (v < 0) {
        ln_ch('-');
        ln_u64((uint64_t)(-(int64_t)v));
    } else {
        ln_u64((uint64_t)v);
    }
}

static void ln_hex(const uint8_t *b, size_t n)
{
    static const char digits[] = "0123456789abcdef";
    size_t i;

    for (i = 0u; i < n; i++) {
        ln_ch(digits[(b[i] >> 4) & 0x0Fu]);
        ln_ch(digits[b[i] & 0x0Fu]);
    }
}

static void ln_emit(const am_storage_env_t *env)
{
    if (env != NULL && env->print != NULL) {
        env->print(env->ctx, g.line);
    }
}

static uint64_t elapsed_us(const am_storage_env_t *env, uint64_t start_us)
{
    uint64_t now;

    if (env == NULL || env->now_us == NULL) {
        return 0u;
    }
    now = env->now_us(env->ctx);
    return (now >= start_us) ? (now - start_us) : 0u;
}

/* R0466: defined with the seam below, and used here - a refusal path must
 * discard the pending run rather than write it (spec §4.2). */
static void run_discard(void);

#ifdef AMINDS_KICKSTART
static uint32_t g_last_fr;   /* R0592: see fail() */
#endif

/* §6: "storage: <op> refused <code> fr=<n> dev=<n> lba=<n>". It also ends the
 * entry point: the block device is unbound and the seam disarmed. */
static int fail(const am_storage_env_t *env, const char *op, int code, FRESULT fr)
{
    ln_reset();
    ln_str("storage: ");
    ln_str(op);
    ln_str(" refused ");
    ln_str(am_storage_error_name(code));
    ln_str(" fr=");
    ln_u64((uint64_t)fr);
    ln_str(" dev=");
    ln_i32(g.dev_rc);
    ln_str(" lba=");
    ln_u64((uint64_t)g.seam_lba);
    ln_emit(env);

#ifdef AMINDS_KICKSTART
    g_last_fr = (uint32_t)fr;   /* R0592: the FatFs result of the last refusal, for main.c's `[KSROM] REFUSED absent fr=` line */
#endif
    g.mode = SEAM_IDLE;
    run_discard();            /* R0466: a refusal writes strictly less */
    g.bd = NULL;
    return code;
}

/* ==================================================================== */
/* The disk_* seam (ADR-0060 S3), where the write guard lives            */
/* ==================================================================== */

static int record_sector(uint32_t lba)
{
    uint32_t i;

#ifdef AM_EXT_DRIVES
    for (i = 0u; i < g.r->n_sectors; i++) {
        if (g.r->sectors[i] == lba) {             /* ADR-0059 D5: a cycle       */
            g.seam_error = AM_STORAGE_ERR_DUPLICATE_SECTOR;
            g.seam_lba = lba;
            return 0;
        }
    }
#else
    for (i = 0u; i < g.n_sectors; i++) {
        if (g.sectors[i] == lba) {             /* ADR-0059 D5: a cycle       */
            g.seam_error = AM_STORAGE_ERR_DUPLICATE_SECTOR;
            g.seam_lba = lba;
            return 0;
        }
    }
#endif
#ifdef AM_EXT_DRIVES
    if (g.r->n_sectors >= AM_STORAGE_MAX_SECTORS) {   /* spec §1.2's bound      */
        g.seam_error = AM_STORAGE_ERR_LIST_BOUND;
        g.seam_lba = lba;
        return 0;
    }
#else
    if (g.n_sectors >= AM_STORAGE_MAX_SECTORS) {   /* spec §1.2's bound      */
        g.seam_error = AM_STORAGE_ERR_LIST_BOUND;
        g.seam_lba = lba;
        return 0;
    }
#endif
#ifdef AM_EXT_DRIVES
    g.r->sectors[g.r->n_sectors++] = lba;
#else
    g.sectors[g.n_sectors++] = lba;
#endif
    return 1;
}

static int record_cluster(uint32_t clst)
{
    uint32_t i;

#ifdef AM_EXT_DRIVES
    for (i = 0u; i < g.r->n_clusters; i++) {
        if (g.r->clusters[i] == clst) {           /* ADR-0059 D5: a cycle       */
            g.seam_error = AM_STORAGE_ERR_DUPLICATE_CLUSTER;
            return 0;
        }
    }
#else
    for (i = 0u; i < g.n_clusters; i++) {
        if (g.clusters[i] == clst) {           /* ADR-0059 D5: a cycle       */
            g.seam_error = AM_STORAGE_ERR_DUPLICATE_CLUSTER;
            return 0;
        }
    }
#endif
#ifdef AM_EXT_DRIVES
    if (g.r->n_clusters >= AM_STORAGE_MAX_CLUSTERS) {
        g.seam_error = AM_STORAGE_ERR_LIST_BOUND;
        return 0;
    }
#else
    if (g.n_clusters >= AM_STORAGE_MAX_CLUSTERS) {
        g.seam_error = AM_STORAGE_ERR_LIST_BOUND;
        return 0;
    }
#endif
#ifdef AM_EXT_DRIVES
    g.r->clusters[g.r->n_clusters++] = clst;
#else
    g.clusters[g.n_clusters++] = clst;
#endif
    return 1;
}

/* ADR-0059 D5 guard 2: the load-time data sectors, plus the one directory
 * sector. */
static int whitelisted(uint32_t lba)
{
    uint32_t i;

#ifdef AM_EXT_DRIVES
    if (g.rec[0].have_dir_sect && lba == g.rec[0].dir_sect) {
        return 1;
    }
#else
    if (g.have_dir_sect && lba == g.dir_sect) {
        return 1;
    }
#endif
#ifdef AM_EXT_DRIVES
    for (i = 0u; i < g.rec[0].n_sectors; i++) {
        if (g.rec[0].sectors[i] == lba) {
            return 1;
        }
    }
#else
    for (i = 0u; i < g.n_sectors; i++) {
        if (g.sectors[i] == lba) {
            return 1;
        }
    }
#endif
    return 0;
}

/* ==================================================================== */
/* R0466: the pending run (I-seam, spec §4.2)                            */
/* ==================================================================== */

/* On a refusal path the pending run is DISCARDED, not written: the
 * write-back is abandoned, and writing more of it would be the opposite of
 * abandoning it (spec §4.2). */
static void run_discard(void)
{
    g.run_lba = 0u;
    g.run_count = 0u;
    g.run_buf = NULL;
}

/* One device write call, counted. On failure the LBA recorded is the one the
 * DEVICE failed at when it can say (I-lba); with failed_lba NULL it is the
 * call's first LBA, which is what a caller with no such notion means. */
static int dev_write_call(uint32_t lba, const uint8_t *buf, uint32_t count)
{
    int rc;

    g.runs++;
    rc = g.bd->write(g.bd->dev, lba, buf, count);
    if (rc != 0) {
        g.dev_rc = rc;
        g.seam_lba = (g.bd->failed_lba != NULL) ? g.bd->failed_lba(g.bd->dev) : lba;
        if (g.seam_error == AM_STORAGE_OK) {
            g.seam_error = AM_STORAGE_ERR_WRITE;
        }
        return 0;
    }
    return 1;
}

/*
 * A flush issues EXACTLY ONE am_sd_rpi4_write call for the whole run and
 * clears it. The run is discarded BEFORE the call, so a failure can never be
 * re-flushed by a later flush point. 1 = flushed (or nothing pending).
 */
static int run_flush(void)
{
    const uint32_t lba = g.run_lba;
    const uint32_t count = g.run_count;
    const uint8_t *buf = g.run_buf;

    if (count == 0u) {
        return 1;
    }
    run_discard();
    return dev_write_call(lba, buf, count);
}

DSTATUS disk_status(BYTE pdrv)
{
    if (pdrv != 0u || g.bd == NULL) {
        return STA_NOINIT;
    }
    return 0;
}

DSTATUS disk_initialize(BYTE pdrv)
{
    /* The card is initialised by am_sd_rpi4 before the stage calls this unit
     * (spec §3); there is nothing for FatFs to initialise. */
    return disk_status(pdrv);
}

DRESULT disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count)
{
    uintptr_t lo, hi;
    UINT i;
    int rc;

    if (pdrv != 0u || g.bd == NULL || g.bd->read == NULL || buff == NULL) {
        return RES_PARERR;
    }
    if (count == 0u) {
        return RES_OK;
    }

    /* R0466, FLUSH POINT 3 (spec §4.2): a read that overlaps the pending
     * run's LBA range must see the written bytes, so the run goes to the
     * card first. FatFs does exactly this inside f_write when it fills its
     * sector cache (ff.c:4191-4193). */
    if (g.run_count != 0u
        && (uint32_t)sector < g.run_lba + g.run_count
        && g.run_lba < (uint32_t)sector + (uint32_t)count) {
        if (!run_flush()) {
            return RES_ERROR;
        }
    }

    rc = g.bd->read(g.bd->dev, (uint32_t)sector, (uint8_t *)buff, (uint32_t)count);
    if (rc != 0) {
        g.dev_rc = rc;
        g.seam_lba = (uint32_t)sector;
        if (g.seam_error == AM_STORAGE_OK) {
            g.seam_error = AM_STORAGE_ERR_READ;
        }
        return RES_ERROR;
    }

    /* ADR-0059 D5: "every sector of every disk_read whose buffer lies inside
     * the medium's 901,120 bytes". Reads into FatFs's own window - the FAT,
     * the FSInfo, the boot and directory sectors - never enter the list. */
    if (g.mode == SEAM_LOAD && g.med_hi != 0u) {
        lo = (uintptr_t)buff;
        hi = lo + (uintptr_t)count * AM_STORAGE_SECTOR_BYTES;
        if (lo >= g.med_lo && hi <= g.med_hi) {
            for (i = 0u; i < count; i++) {
                if (!record_sector((uint32_t)sector + (uint32_t)i)) {
                    return RES_ERROR;
                }
            }
        }
    }
    return RES_OK;
}

DRESULT disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count)
{
    UINT i;

    if (pdrv != 0u || g.bd == NULL || g.bd->write == NULL || buff == NULL) {
        return RES_PARERR;
    }
    if (count == 0u) {
        return RES_OK;
    }

    /* ADR-0059 D5 guard 2. Outside an armed write-back nothing may be
     * written at all: not during the mount, the load, the walk, or the
     * cleanup close after a refusal. */
    if (g.mode != SEAM_WRITE) {
        g.seam_error = AM_STORAGE_ERR_GUARD2_LBA;
        g.seam_lba = (uint32_t)sector;
        return RES_ERROR;
    }
    for (i = 0u; i < count; i++) {          /* every sector of a multi-sector call */
        if (!whitelisted((uint32_t)sector + (uint32_t)i)) {
            g.seam_error = AM_STORAGE_ERR_GUARD2_LBA;
            g.seam_lba = (uint32_t)sector + (uint32_t)i;
            return RES_ERROR;
        }
    }

    /*
     * R0466 (spec §4.2, Gate 2 condition C-4): THE EXTENT MUST BE ARMED
     * WHENEVER THE MODE IS. am_storage_writeback derives it from its own
     * medium->bytes immediately before arming; a future path that armed the
     * mode without it would classify every data write as a window write,
     * coalesce nothing, and deliver runs=1761 - legible, harmless and worth
     * exactly nothing. That is refused loudly here rather than degraded
     * silently.
     */
    if (g.med_hi == 0u) {
        g.seam_lba = (uint32_t)sector;
        if (g.seam_error == AM_STORAGE_OK) {
            g.seam_error = AM_STORAGE_ERR_WRITE;
        }
        return RES_ERROR;
    }

    /*
     * The arrival rule (I-seam). A write whose buffer lies inside the medium
     * is a MEDIUM WRITE and may join the pending run; anything else - FatFs's
     * own window, which is the directory entry - is a WINDOW WRITE and is
     * flushed through, after the pending run, so the order the card sees is
     * the order FatFs asked for.
     */
    {
        const uintptr_t lo = (uintptr_t)buff;
        const uintptr_t hi = lo + (uintptr_t)count * AM_STORAGE_SECTOR_BYTES;

        if (lo >= g.med_lo && hi <= g.med_hi) {
            /* Append only when contiguous in BOTH LBA and address, and only
             * while the run can still grow: the whitelist holds at most
             * AM_STORAGE_MAX_SECTORS data sectors, and the directory sector
             * is neither contiguous with the data nor written from inside
             * the medium. */
            if (g.run_count != 0u
                && (uint32_t)sector == g.run_lba + g.run_count
                && (uintptr_t)buff == (uintptr_t)g.run_buf
                                    + (uintptr_t)g.run_count * AM_STORAGE_SECTOR_BYTES
                && g.run_count + (uint32_t)count <= AM_STORAGE_MAX_SECTORS) {
                g.run_count += (uint32_t)count;
                return RES_OK;
            }
            if (!run_flush()) {          /* FLUSH POINT 1: non-contiguous */
                return RES_ERROR;
            }
            g.run_lba = (uint32_t)sector;
            g.run_count = (uint32_t)count;
            g.run_buf = (const uint8_t *)buff;
            return RES_OK;
        }
    }

    if (!run_flush()) {                  /* FLUSH POINT 2: a window write */
        return RES_ERROR;
    }
    if (!dev_write_call((uint32_t)sector, (const uint8_t *)buff, (uint32_t)count)) {
        return RES_ERROR;
    }
    return RES_OK;
}

DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff)
{
    (void)buff;

    if (pdrv != 0u || g.bd == NULL) {
        return RES_NOTRDY;
    }
    if (cmd == CTRL_SYNC) {
        /*
         * R0466 (spec §4.3): THIS CALL INVERTED, BY DESIGN, and it is called
         * out here rather than edited quietly. Until CONV-SD9 the comment
         * read "Nothing is buffered below this seam" and the call was a
         * no-op. Something IS buffered below this seam now - the pending run
         * - so this is FLUSH POINT 4, and it is FatFs's own flush point for
         * a write-behind lower layer: sync_fs writes the directory window,
         * then calls it under the comment "Make sure that no pending write
         * process in the lower layer" (ff.c:1147-1148). A flush that fails
         * is reported, so the f_sync or f_close that asked for it fails too.
         */
        return run_flush() ? RES_OK : RES_ERROR;
    }
    /* GET_SECTOR_COUNT, GET_SECTOR_SIZE, GET_BLOCK_SIZE and CTRL_TRIM are
     * needed only by f_mkfs, multi-sector-size builds and FF_USE_TRIM, all of
     * which are off in the pinned ffconf.h (ADR-0060 S3.2). */
    return RES_PARERR;
}

/* ==================================================================== */
/* Small helpers                                                         */
/* ==================================================================== */

static size_t st_len(const char *s)
{
    size_t n = 0u;

    while (s[n] != '\0') {
        n++;
    }
    return n;
}

static int st_has_separator(const char *s)
{
    size_t i;

    for (i = 0u; s[i] != '\0'; i++) {
        if (s[i] == '/' || s[i] == '\\' || s[i] == ':') {
            return 1;
        }
    }
    return 0;
}

static void begin(const am_storage_blockdev_t *bd)
{
    g.bd = bd;
    g.mode = SEAM_IDLE;
    g.seam_error = AM_STORAGE_OK;
    g.seam_lba = 0u;
    g.dev_rc = 0;
}

/* ADR-0059 D4: FAT32 only. A volume FatFs reports as anything else is
 * refused with a printed message. */
static int mount_fat32(FRESULT *fr)
{
    *fr = f_mount(&g.fs, "", 1u);
    if (*fr != FR_OK) {
        return AM_STORAGE_ERR_MOUNT;
    }
    if (g.fs.fs_type != FS_FAT32) {
        return AM_STORAGE_ERR_NOT_FAT32;
    }
    return AM_STORAGE_OK;
}

/* The two open modes ADR-0060 S3.7 allows, each at one call site. */
static FRESULT open_read(void)
{
    return f_open(&g.fil, g.path, FA_READ);
}

static FRESULT open_write(void)
{
    return f_open(&g.fil, g.path, FA_OPEN_EXISTING | FA_WRITE);
}

static FRESULT close_file(void)
{
    return f_close(&g.fil);
}

/* A cleanup close on a refusal path must not overwrite what refused it: the
 * seam may well refuse the close's own write, which is the point. */
static void cleanup_close(void)
{
    int saved_error = g.seam_error;
    uint32_t saved_lba = g.seam_lba;
    int saved_dev = g.dev_rc;

    g.mode = SEAM_IDLE;
    run_discard();            /* R0466: nothing pending survives a refusal */
    (void)close_file();

    g.seam_error = saved_error;
    g.seam_lba = saved_lba;
    g.dev_rc = saved_dev;
}

/* I-SD11: "the medium left empty" (ADR-0059 D8) after a refused load - the
 * load writes into these bytes as it reads, and a partial image is not an
 * empty medium. */
static void zero_medium(const am_storage_medium_view_t *medium)
{
    size_t i;

    if (medium == NULL || medium->bytes == NULL) {
        return;
    }
    for (i = 0u; i < (size_t)AM_STORAGE_DD_BYTES; i++) {
        medium->bytes[i] = 0u;
    }
}

static int fail_load(const am_storage_env_t *env,
                     const am_storage_medium_view_t *medium,
                     int close_it, int code, FRESULT fr)
{
    if (close_it) {
        cleanup_close();
    }
    zero_medium(medium);
#ifdef AM_EXT_DRIVES
    g.r->loaded = 0;
    g.r->have_dir_sect = 0;
#else
    g.loaded = 0;
    g.have_dir_sect = 0;
#endif
    return fail(env, "load", code, fr);
}

/* CONV-SD8 (spec §5.2), evaluated from the last two samples. */
static int due(int window_open)
{
#ifdef AM_EXT_DRIVES
    if (!window_open || !g.rec[0].loaded || !g.has_prev || !g.has_cur || !g.has_mark) {
        return 0;
    }
#else
    if (!window_open || !g.loaded || !g.has_prev || !g.has_cur || !g.has_mark) {
        return 0;
    }
#endif
    if (!g.prev.quiet || !g.cur.quiet) {          /* guard 4 at BOTH samples */
        return 0;
    }
    if (g.prev.generation != g.cur.generation) {  /* the indicator is equal  */
        return 0;
    }
    if (g.cur.generation == g.mark) {             /* guard 3: only on change */
        return 0;
    }
    return 1;
}

/* ==================================================================== */
/* §5.1 - the listing                                                    */
/* ==================================================================== */

int am_storage_list(const am_storage_blockdev_t *bd, const am_storage_env_t *env)
{
    return am_storage_list_each(bd, env, NULL, NULL);
}

int am_storage_list_each(const am_storage_blockdev_t *bd,
                         const am_storage_env_t *env,
                         void (*entry)(void *ctx, const char *name, int is_dir),
                         void *ctx)
{
    FRESULT fr = FR_OK;
    FRESULT close_fr;
    int code;
    uint32_t n = 0u;

    if (env == NULL || env->print == NULL) {
        return AM_STORAGE_ERR_ARGUMENT;          /* nothing to print with */
    }
    if (bd == NULL || bd->read == NULL) {
        return fail(env, "list", AM_STORAGE_ERR_ARGUMENT, FR_OK);
    }

    begin(bd);
    code = mount_fat32(&fr);
    if (code != AM_STORAGE_OK) {
        return fail(env, "list", code, fr);
    }

    fr = f_opendir(&g.dir, AM_STORAGE_DIR);
    if (fr != FR_OK) {
        /* ADR-0059 D6: "A missing directory produces a printed message." */
        code = (fr == FR_NO_PATH || fr == FR_NO_FILE) ? AM_STORAGE_ERR_NO_DIRECTORY
                                                      : AM_STORAGE_ERR_DIRECTORY;
        return fail(env, "list", code, fr);
    }

    code = AM_STORAGE_OK;
    for (;;) {
        fr = f_readdir(&g.dir, &g.fno);
        if (fr != FR_OK) {
            code = AM_STORAGE_ERR_DIRECTORY;
            break;
        }
        if (g.fno.fname[0] == '\0') {
            break;                                /* the end of the directory */
        }
        n++;
        ln_reset();
        ln_str("storage: entry ");
        ln_strn(g.fno.fname, (size_t)FF_LFN_BUF);  /* bounded: CVE-2026-6688 */
        ln_ch(' ');
        if ((g.fno.fattrib & AM_DIR) != 0u) {
            ln_str("dir");
        } else {
            ln_u64((uint64_t)g.fno.fsize);
        }
        ln_emit(env);
        /* R0479: the catalogue is built from THIS walk, after the line that
         * printed the entry - so what a capture shows and what the gesture
         * cycles through cannot disagree. */
        if (entry != NULL) {
            entry(ctx, g.fno.fname, ((g.fno.fattrib & AM_DIR) != 0u) ? 1 : 0);
        }
    }

    close_fr = f_closedir(&g.dir);
    if (code == AM_STORAGE_OK && close_fr != FR_OK) {
        code = AM_STORAGE_ERR_DIRECTORY;
        fr = close_fr;
    }
    if (code != AM_STORAGE_OK) {
        return fail(env, "list", code, fr);
    }

    ln_reset();
    ln_str("storage: ");
    ln_u64((uint64_t)n);
    ln_str(" entries in ");
    ln_str(AM_STORAGE_DIR);
    ln_emit(env);

    g.bd = NULL;
    return AM_STORAGE_OK;
}

/* ==================================================================== */
/* §5.1 - the load                                                       */
/* ==================================================================== */

#ifdef AM_EXT_DRIVES
/* R0571 (ADR-0092 D4.2; spec 4.2): the load into record `rec` (0..3); the unit-less am_storage_load below is record 0 */
int am_storage_load_rec(const am_storage_blockdev_t *bd,
                        const am_storage_env_t *env,
                        unsigned rec,
                        const char *name,
                        const am_storage_medium_view_t *medium,
                        uint64_t stop_start_us)
#else
int am_storage_load(const am_storage_blockdev_t *bd,
                    const am_storage_env_t *env,
                    const char *name,
                    const am_storage_medium_view_t *medium,
                    uint64_t stop_start_us)
#endif
{
    FRESULT fr = FR_OK;
    UINT br;
    int code;
    size_t nlen, i, p;
    uint32_t off;

    if (env == NULL || env->print == NULL) {
        return AM_STORAGE_ERR_ARGUMENT;
    }
    if (bd == NULL || bd->read == NULL || name == NULL ||
        medium == NULL || medium->bytes == NULL) {
        return fail(env, "load", AM_STORAGE_ERR_ARGUMENT, FR_OK);
    }
#ifdef AM_EXT_DRIVES
    if (rec >= AM_STORAGE_RECS) {
        return fail(env, "load", AM_STORAGE_ERR_ARGUMENT, FR_OK);   /* spec 4.2: a record outside 0..3 */
    }
#endif
    nlen = st_len(name);
    if (nlen == 0u || nlen > (size_t)FF_MAX_LFN || st_has_separator(name)) {
        /* The caller names a file in AM_STORAGE_DIR, never a path. */
        return fail(env, "load", AM_STORAGE_ERR_ARGUMENT, FR_OK);
    }

    /* The path, composed here, from the one spelling of the directory. */
    p = 0u;
    for (i = 0u; AM_STORAGE_DIR[i] != '\0'; i++) {
        g.path[p++] = AM_STORAGE_DIR[i];
    }
    g.path[p++] = '/';
    for (i = 0u; i < nlen; i++) {
        g.path[p++] = name[i];
    }
    g.path[p] = '\0';

    /* A new load discards the old one's record and the old mark. */
#ifdef AM_EXT_DRIVES
    /* R0571 (spec 4.2): a load into record u discards record u only; the CONV-SD8 words are record 0's (review N2-3) */
    g.r = &g.rec[rec];
    g.r->loaded = 0;
    g.r->have_dir_sect = 0;
    g.r->n_sectors = 0u;
    g.r->n_clusters = 0u;
    if (rec == 0u) {
        g.has_prev = 0;
        g.has_cur = 0;
        g.has_mark = 0;
    }
#else
    g.loaded = 0;
    g.have_dir_sect = 0;
    g.n_sectors = 0u;
    g.n_clusters = 0u;
    g.has_prev = 0;
    g.has_cur = 0;
    g.has_mark = 0;
#endif
    g.med_lo = 0u;
    g.med_hi = 0u;

    begin(bd);
    code = mount_fat32(&fr);
    if (code != AM_STORAGE_OK) {
        return fail_load(env, medium, 0, code, fr);
    }

    fr = open_read();
    if (fr != FR_OK) {
        code = (fr == FR_NO_PATH) ? AM_STORAGE_ERR_NO_DIRECTORY : AM_STORAGE_ERR_OPEN;
        return fail_load(env, medium, 0, code, fr);
    }
    if (g.fil.obj.objsize != (FSIZE_t)AM_STORAGE_DD_BYTES) {
        /* ADR-0059's DD-images-only convention, checked before any data is
         * read. (f_size is not in D4's call list; the field is the macro.) */
        return fail_load(env, medium, 1, AM_STORAGE_ERR_SIZE, fr);
    }

#ifdef AM_EXT_DRIVES
    g.r->cluster_bytes = (uint32_t)g.fs.csize * AM_STORAGE_SECTOR_BYTES;
#else
    g.cluster_bytes = (uint32_t)g.fs.csize * AM_STORAGE_SECTOR_BYTES;
#endif
    g.med_lo = (uintptr_t)medium->bytes;
    g.med_hi = g.med_lo + (uintptr_t)AM_STORAGE_DD_BYTES;
    g.mode = SEAM_LOAD;

    /* ADR-0059 D5: "read ONE CLUSTER AT A TIME into the medium, with f_read
     * and a byte count of one cluster". On a cluster boundary f_read reads
     * the whole cluster straight into this buffer, in one disk_read. */
    for (off = 0u; off < AM_STORAGE_DD_BYTES; off += (uint32_t)br) {
#ifdef AM_EXT_DRIVES
        UINT want = (UINT)((AM_STORAGE_DD_BYTES - off < g.r->cluster_bytes)
                           ? (AM_STORAGE_DD_BYTES - off) : g.r->cluster_bytes);
#else
        UINT want = (UINT)((AM_STORAGE_DD_BYTES - off < g.cluster_bytes)
                           ? (AM_STORAGE_DD_BYTES - off) : g.cluster_bytes);
#endif

        fr = f_read(&g.fil, medium->bytes + off, want, &br);
        if (g.seam_error != AM_STORAGE_OK) {
            return fail_load(env, medium, 1, g.seam_error, fr);
        }
        if (fr != FR_OK || br != want) {
            /* A bad-cluster mark and a short chain land here: f_read itself
             * fails with FR_INT_ERR (ADR-0059 D5). */
            return fail_load(env, medium, 1, AM_STORAGE_ERR_READ, fr);
        }
        if (!record_cluster((uint32_t)g.fil.clust)) {
            return fail_load(env, medium, 1, g.seam_error, fr);
        }
    }

#ifdef AM_EXT_DRIVES
    g.r->dir_sect = (uint32_t)g.fil.dir_sect;
    g.r->have_dir_sect = 1;
#else
    g.dir_sect = (uint32_t)g.fil.dir_sect;
    g.have_dir_sect = 1;
#endif
    g.mode = SEAM_IDLE;

    fr = close_file();
    if (fr != FR_OK) {
        return fail_load(env, medium, 0, AM_STORAGE_ERR_CLOSE, fr);
    }

    /* §7: the medium is hashed in place, without a copy. */
    am_sha256_init(&g.sha);
    am_sha256_update(&g.sha, medium->bytes, (size_t)AM_STORAGE_DD_BYTES);
    am_sha256_final(&g.sha, g.digest);

#ifdef AM_EXT_DRIVES
    g.r->loaded = 1;
#else
    g.loaded = 1;
#endif
#ifdef AM_EXT_DRIVES
    if (rec == 0u) {                              /* R0571 (spec 4.2, N2-3): set by a load into record 0 only */
        g.mark = (medium->generation != NULL) ? *medium->generation : 0u;
        g.has_mark = 1;                           /* §5.2, I-SD11 */
    }
#else
    g.mark = (medium->generation != NULL) ? *medium->generation : 0u;
    g.has_mark = 1;                               /* §5.2, I-SD11 */
#endif
    g.bd = NULL;

    ln_reset();
    ln_str("storage: loaded ");
    ln_strn(name, (size_t)FF_MAX_LFN);
    ln_str(" bytes=");
    ln_u64((uint64_t)AM_STORAGE_DD_BYTES);
    ln_str(" clusters=");
#ifdef AM_EXT_DRIVES
    ln_u64((uint64_t)g.r->n_clusters);
#else
    ln_u64((uint64_t)g.n_clusters);
#endif
    ln_str(" sectors=");
#ifdef AM_EXT_DRIVES
    ln_u64((uint64_t)g.r->n_sectors);
#else
    ln_u64((uint64_t)g.n_sectors);
#endif
    ln_str(" stop=");
    ln_u64(elapsed_us(env, stop_start_us));
    ln_str("us sha256=");
    ln_hex(g.digest, sizeof g.digest);
    ln_emit(env);

    return AM_STORAGE_OK;
}

/* ==================================================================== */
/* §5.2 - CONV-SD8 and the write-back                                    */
/* ==================================================================== */

int am_storage_status(const am_storage_medium_view_t *medium, int window_open)
{
    am_storage_quiet_t s;

    if (medium == NULL || medium->quiet == NULL) {
        return 0;
    }
    s.quiet = 0;
    s.last_write_cck = 0u;
    s.generation = 0u;
    medium->quiet(medium->quiet_ctx, &s);

    g.prev = g.cur;
    g.has_prev = g.has_cur;
    g.cur = s;
    g.has_cur = 1;

    return due(window_open);
}

/*
 * R0480: the whole-image write-back is now ONE CASE of a span write-back.
 * Nothing about the guards, the whitelist, the seam or the ordering changes -
 * only how much of the medium is written and from where. The public
 * am_storage_writeback keeps its exact contract as the whole-span call, so
 * ADR-0059 D5's callers are untouched.
 */
#ifdef AM_EXT_DRIVES
/* R0571 (ADR-0092 D4.2; spec 4.2): the write through record `rec` (0..3); the unit-less am_storage_write_sectors below is record 0 */
int am_storage_write_sectors_rec(const am_storage_blockdev_t *bd,
                                 unsigned rec,
                                 const am_storage_medium_view_t *medium,
                                 uint32_t first_sector, uint32_t count)
#else
int am_storage_write_sectors(const am_storage_blockdev_t *bd,
                             const am_storage_medium_view_t *medium,
                             uint32_t first_sector, uint32_t count)
#endif
{
    uint32_t k;
    uint32_t run_first;
    uint32_t run_len;

    if (bd == NULL || bd->write == NULL || medium == NULL
            || medium->bytes == NULL) {
        return AM_STORAGE_ERR_ARGUMENT;
    }
#ifdef AM_EXT_DRIVES
    if (rec >= AM_STORAGE_RECS) {
        return AM_STORAGE_ERR_ARGUMENT;           /* spec 4.2 */
    }
    g.r = &g.rec[rec];
    if (!g.r->loaded) {
        return AM_STORAGE_ERR_NOT_LOADED;
    }
#else
    if (!g.loaded) {
        return AM_STORAGE_ERR_NOT_LOADED;
    }
#endif
    /* The recorded list is the WHITELIST: a range outside it is refused, so
     * no LBA this function writes can be one the load did not read the file
     * from. A load that recorded fewer sectors than the image holds refuses
     * everything past its end rather than guessing. */
#ifdef AM_EXT_DRIVES
    if (count == 0u || first_sector >= g.r->n_sectors
            || count > (g.r->n_sectors - first_sector)) {
        return AM_STORAGE_ERR_ARGUMENT;
    }
#else
    if (count == 0u || first_sector >= g.n_sectors
            || count > (g.n_sectors - first_sector)) {
        return AM_STORAGE_ERR_ARGUMENT;
    }
#endif

    run_first = first_sector;
    run_len = 1u;
    for (k = first_sector + 1u; k <= first_sector + count; k++) {
        int extends = (k < first_sector + count)
#ifdef AM_EXT_DRIVES
                   && (g.r->sectors[k] == g.r->sectors[k - 1u] + 1u);
#else
                   && (g.sectors[k] == g.sectors[k - 1u] + 1u);
#endif

        if (extends) {
            run_len++;
            continue;
        }
        /* one LBA-contiguous run: one device write (one CMD25 on the card) */
#ifdef AM_EXT_DRIVES
        if (bd->write(bd->dev, g.r->sectors[run_first],
#else
        if (bd->write(bd->dev, g.sectors[run_first],
#endif
                      medium->bytes + (size_t)run_first * 512u, run_len) != 0) {
            return AM_STORAGE_ERR_WRITE;
        }
        run_first = k;
        run_len = 1u;
    }
    return AM_STORAGE_OK;
}

static int writeback_body(const am_storage_blockdev_t *bd,
                          const am_storage_env_t *env,
                          const am_storage_medium_view_t *medium,
                          uint32_t span_off, uint32_t span_len,
                          int periodic, uint64_t stop_start_us);

int am_storage_writeback(const am_storage_blockdev_t *bd,
                         const am_storage_env_t *env,
                         const am_storage_medium_view_t *medium,
                         uint64_t stop_start_us)
{
    return writeback_body(bd, env, medium, 0u, AM_STORAGE_DD_BYTES, 1,
                          stop_start_us);
}

int am_storage_writeback_span(const am_storage_blockdev_t *bd,
                              const am_storage_env_t *env,
                              const am_storage_medium_view_t *medium,
                              uint32_t span_off, uint32_t span_len,
                              uint64_t stop_start_us)
{
    return writeback_body(bd, env, medium, span_off, span_len, 0,
                          stop_start_us);
}

static int writeback_body(const am_storage_blockdev_t *bd,
                          const am_storage_env_t *env,
                          const am_storage_medium_view_t *medium,
                          uint32_t span_off, uint32_t span_len,
                          int periodic, uint64_t stop_start_us)
{
    FRESULT fr = FR_OK;
    UINT bw = 0u;
    uint32_t database, csize, dir_cluster_first, k, i;
    int code;

    if (env == NULL || env->print == NULL) {
        return AM_STORAGE_ERR_ARGUMENT;
    }
    if (bd == NULL || bd->read == NULL || bd->write == NULL ||
        medium == NULL || medium->bytes == NULL) {
        return fail(env, "writeback", AM_STORAGE_ERR_ARGUMENT, FR_OK);
    }
#ifdef AM_EXT_DRIVES
    if (!g.rec[0].loaded) {
        return fail(env, "writeback", AM_STORAGE_ERR_NOT_LOADED, FR_OK);
    }
#else
    if (!g.loaded) {
        return fail(env, "writeback", AM_STORAGE_ERR_NOT_LOADED, FR_OK);
    }
#endif
    /* R0480: a span outside the image, or an empty one, is an argument
     * error and never a silent no-op - a caller that computed a bad span
     * must learn it here and not by finding the card unchanged. */
    if (span_len == 0u || span_off > AM_STORAGE_DD_BYTES
            || span_len > (AM_STORAGE_DD_BYTES - span_off)) {
        return fail(env, "writeback", AM_STORAGE_ERR_ARGUMENT, FR_OK);
    }

    /*
     * Guards 3 and 4 (CONV-SD8) before anything is touched. The caller does
     * not get to skip them by calling this directly.
     *
     * R0480 - AND THEY BELONG TO THE PERIODIC POLICY ALONE. `due()` requires
     * TWO consecutive quiet samples with an UNCHANGED generation: it is the
     * rule "write when the guest has stopped writing". Write-through's rule is
     * the opposite one - "write BECAUSE the guest just wrote" - so the two
     * cannot both hold, and a span call ran into a refusal it could never
     * satisfy. Found on the board, printing `writeback refused not-due` after
     * every committed track.
     *
     * The span path is NOT let past a weakened guard: it has its own, and it
     * is stronger where it matters. The caller has just COMPARED the medium
     * against a shadow of what is on the card, sector by sector, so it knows
     * these bytes differ - where `due()` only infers it from a counter. The
     * mark is left alone for the same reason: it is the periodic policy's
     * bookkeeping, and moving it here would tell that policy a whole-image
     * write had happened when one had not.
     */
    if (periodic) {
        if (!due(1)) {
            return fail(env, "writeback", AM_STORAGE_ERR_NOT_DUE, FR_OK);
        }
        if (medium->generation != NULL
                && *medium->generation != g.cur.generation) {
            /* The machine is stopped, so the indicator cannot have moved
             * since the status that decided this write-back. */
            return fail(env, "writeback", AM_STORAGE_ERR_NOT_DUE, FR_OK);
        }

        /* I-SD11: from here the mark moves, whether this attempt completes or
         * a guard refuses it. A refusal is not retried at the next status. */
        g.mark = g.cur.generation;
    }
    g.has_mark = 1;

    /* §7, before the write: the machine is stopped, so these bytes are the
     * bytes that will be written. */
    am_sha256_init(&g.sha);
    am_sha256_update(&g.sha, medium->bytes, (size_t)AM_STORAGE_DD_BYTES);
    am_sha256_final(&g.sha, g.digest);

    begin(bd);
    code = mount_fat32(&fr);
    if (code != AM_STORAGE_OK) {
        return fail(env, "writeback", code, fr);
    }

    /* ---- guard 1: the same file on the same volume, walked with a bound -- */
    fr = open_read();
    if (fr != FR_OK) {
        code = (fr == FR_NO_PATH) ? AM_STORAGE_ERR_NO_DIRECTORY : AM_STORAGE_ERR_OPEN;
        return fail(env, "writeback", code, fr);
    }
    if (g.fil.obj.objsize != (FSIZE_t)AM_STORAGE_DD_BYTES) {
        cleanup_close();
        return fail(env, "writeback", AM_STORAGE_ERR_GUARD1_SIZE, fr);
    }
#ifdef AM_EXT_DRIVES
    if ((uint32_t)g.fil.dir_sect != g.rec[0].dir_sect) {
        cleanup_close();
        return fail(env, "writeback", AM_STORAGE_ERR_GUARD1_DIR_SECT, fr);
    }
#else
    if ((uint32_t)g.fil.dir_sect != g.dir_sect) {
        cleanup_close();
        return fail(env, "writeback", AM_STORAGE_ERR_GUARD1_DIR_SECT, fr);
    }
#endif
#ifdef AM_EXT_DRIVES
    if ((uint32_t)g.fs.csize * AM_STORAGE_SECTOR_BYTES != g.rec[0].cluster_bytes) {
        /* A different volume geometry: the walk below would compare
         * sequences taken at two different cluster sizes. */
        cleanup_close();
        return fail(env, "writeback", AM_STORAGE_ERR_GUARD1_SEQUENCE, fr);
    }
#else
    if ((uint32_t)g.fs.csize * AM_STORAGE_SECTOR_BYTES != g.cluster_bytes) {
        /* A different volume geometry: the walk below would compare
         * sequences taken at two different cluster sizes. */
        cleanup_close();
        return fail(env, "writeback", AM_STORAGE_ERR_GUARD1_SEQUENCE, fr);
    }
#endif

#ifdef AM_EXT_DRIVES
    for (k = 1u; k <= g.rec[0].n_clusters; k++) {
        FSIZE_t ofs = (FSIZE_t)k * (FSIZE_t)g.rec[0].cluster_bytes;

        if (ofs > (FSIZE_t)AM_STORAGE_DD_BYTES) {
            ofs = (FSIZE_t)AM_STORAGE_DD_BYTES;   /* never past the size */
        }
        fr = f_lseek(&g.fil, ofs);
        if (fr != FR_OK || g.seam_error != AM_STORAGE_OK) {
            code = (g.seam_error != AM_STORAGE_OK) ? g.seam_error
                                                   : AM_STORAGE_ERR_GUARD1_WALK;
            cleanup_close();
            return fail(env, "writeback", code, fr);
        }
        /* After a seek to k * cluster bytes, fp->clust holds cluster k-1
         * (ADR-0059 D5), so the walk yields the load's sequence in order. */
        g.walk[k - 1u] = (uint32_t)g.fil.clust;
        if (g.walk[k - 1u] != g.rec[0].clusters[k - 1u]) {
            cleanup_close();
            return fail(env, "writeback", AM_STORAGE_ERR_GUARD1_SEQUENCE, fr);
        }
    }
#else
    for (k = 1u; k <= g.n_clusters; k++) {
        FSIZE_t ofs = (FSIZE_t)k * (FSIZE_t)g.cluster_bytes;

        if (ofs > (FSIZE_t)AM_STORAGE_DD_BYTES) {
            ofs = (FSIZE_t)AM_STORAGE_DD_BYTES;   /* never past the size */
        }
        fr = f_lseek(&g.fil, ofs);
        if (fr != FR_OK || g.seam_error != AM_STORAGE_OK) {
            code = (g.seam_error != AM_STORAGE_OK) ? g.seam_error
                                                   : AM_STORAGE_ERR_GUARD1_WALK;
            cleanup_close();
            return fail(env, "writeback", code, fr);
        }
        /* After a seek to k * cluster bytes, fp->clust holds cluster k-1
         * (ADR-0059 D5), so the walk yields the load's sequence in order. */
        g.walk[k - 1u] = (uint32_t)g.fil.clust;
        if (g.walk[k - 1u] != g.clusters[k - 1u]) {
            cleanup_close();
            return fail(env, "writeback", AM_STORAGE_ERR_GUARD1_SEQUENCE, fr);
        }
    }
#endif

    fr = close_file();
    if (fr != FR_OK) {
        return fail(env, "writeback", AM_STORAGE_ERR_CLOSE, fr);
    }

    /* ---- guard 2: the seam whitelist, built before the first byte ------- */
    fr = open_write();
    if (fr != FR_OK) {
        return fail(env, "writeback", AM_STORAGE_ERR_OPEN, fr);
    }
#ifdef AM_EXT_DRIVES
    if ((uint32_t)g.fil.dir_sect != g.rec[0].dir_sect) {
        cleanup_close();
        return fail(env, "writeback", AM_STORAGE_ERR_GUARD2_DIR_SECT, fr);
    }
#else
    if ((uint32_t)g.fil.dir_sect != g.dir_sect) {
        cleanup_close();
        return fail(env, "writeback", AM_STORAGE_ERR_GUARD2_DIR_SECT, fr);
    }
#endif

    database = (uint32_t)g.fs.database;
    csize = (uint32_t)g.fs.csize;
#ifdef AM_EXT_DRIVES
    if (g.rec[0].dir_sect < database || csize == 0u) {
        /* On FAT32 the root, and every directory, lies in the data area. */
        cleanup_close();
        return fail(env, "writeback", AM_STORAGE_ERR_GUARD2_DIR_CLUSTER, fr);
    }
#else
    if (g.dir_sect < database || csize == 0u) {
        /* On FAT32 the root, and every directory, lies in the data area. */
        cleanup_close();
        return fail(env, "writeback", AM_STORAGE_ERR_GUARD2_DIR_CLUSTER, fr);
    }
#endif
#ifdef AM_EXT_DRIVES
    dir_cluster_first = database + ((g.rec[0].dir_sect - database) / csize) * csize;
    for (i = 0u; i < g.rec[0].n_sectors; i++) {
        if (g.rec[0].sectors[i] >= dir_cluster_first &&
            g.rec[0].sectors[i] < dir_cluster_first + csize) {
            /* A chain cross-linked into the image's own directory cluster
             * (ADR-0059 D5 guard 2). */
            g.seam_lba = g.rec[0].sectors[i];
            cleanup_close();
            return fail(env, "writeback", AM_STORAGE_ERR_GUARD2_DIR_CLUSTER, fr);
        }
    }
#else
    dir_cluster_first = database + ((g.dir_sect - database) / csize) * csize;
    for (i = 0u; i < g.n_sectors; i++) {
        if (g.sectors[i] >= dir_cluster_first &&
            g.sectors[i] < dir_cluster_first + csize) {
            /* A chain cross-linked into the image's own directory cluster
             * (ADR-0059 D5 guard 2). */
            g.seam_lba = g.sectors[i];
            cleanup_close();
            return fail(env, "writeback", AM_STORAGE_ERR_GUARD2_DIR_CLUSTER, fr);
        }
    }
#endif

    /* ---- the write, then guard 5 ---------------------------------------- */
    /*
     * R0466 (spec §4.2, Gate 2 condition C-4): THE MEDIUM'S EXTENT IS
     * DERIVED HERE, from this call's own medium->bytes, BEFORE the seam is
     * armed. g.med_lo / g.med_hi are otherwise load-path only - set at
     * :668-669, cleared at every load start - and without this the arrival
     * rule would class every data write as a window write and the release
     * would deliver runs=1761: the whole gain, zero. disk_write refuses
     * loudly if the mode is ever armed without the extent.
     */
    g.med_lo = (uintptr_t)medium->bytes;
    g.med_hi = g.med_lo + (uintptr_t)AM_STORAGE_DD_BYTES;
    run_discard();
    g.runs = 0u;              /* spec §4.5: reset when the whitelist is armed */
    g.mode = SEAM_WRITE;

    /* R0480: the file position is the span's, and the seek happens AFTER the
     * seam is armed so the run-coalescing whitelist is in force for it. */
    fr = f_lseek(&g.fil, (FSIZE_t)span_off);
    if (fr != FR_OK) {
        cleanup_close();
        return fail(env, "writeback", AM_STORAGE_ERR_WRITE, fr);
    }
    fr = f_write(&g.fil, medium->bytes + span_off, (UINT)span_len, &bw);
    if (g.seam_error != AM_STORAGE_OK) {
        code = g.seam_error;
        cleanup_close();
        return fail(env, "writeback", code, fr);
    }
    if (fr != FR_OK) {
        cleanup_close();
        return fail(env, "writeback", AM_STORAGE_ERR_WRITE, fr);
    }
    if (bw != (UINT)span_len) {
        cleanup_close();
        return fail(env, "writeback", AM_STORAGE_ERR_SHORT_WRITE, fr);
    }

    /* Guard 5 names the PHASE that failed - "a short write, or an f_sync or
     * f_close failure" (ADR-0059 D5) - so a card error while f_sync writes
     * the directory entry is `sync`, not `write`; the block device's own code
     * is in the same line under dev=. A whitelist refusal keeps its own name
     * wherever it happens. */
    fr = f_sync(&g.fil);
    if (g.seam_error != AM_STORAGE_OK || fr != FR_OK) {
        code = (g.seam_error == AM_STORAGE_ERR_GUARD2_LBA) ? AM_STORAGE_ERR_GUARD2_LBA
                                                           : AM_STORAGE_ERR_SYNC;
        cleanup_close();
        return fail(env, "writeback", code, fr);
    }

    fr = close_file();
    /* R0466, FLUSH POINT 5: the disarm. Nothing may survive the write-back.
     * f_close's own f_sync has normally flushed through CTRL_SYNC already;
     * this is what makes "and no others" true whatever FatFs does. A failure
     * here is named by this phase - `close` - exactly as guard 5 already
     * names the phase that failed. */
    (void)run_flush();
    g.mode = SEAM_IDLE;
    if (g.seam_error != AM_STORAGE_OK || fr != FR_OK) {
        code = (g.seam_error == AM_STORAGE_ERR_GUARD2_LBA) ? AM_STORAGE_ERR_GUARD2_LBA
                                                           : AM_STORAGE_ERR_CLOSE;
        return fail(env, "writeback", code, fr);
    }

    g.bd = NULL;

    /* ADR-0059 D8's boot 2, in order: the stop, the bytes, f_sync's result,
     * the SHA-256 of the medium as written, and the change counter. */
    ln_reset();
    ln_str("storage: written stop=");
    ln_u64(elapsed_us(env, stop_start_us));
    ln_str("us bytes=");
    ln_u64((uint64_t)bw);
    ln_str(" fsync=");
    ln_u64((uint64_t)fr);
    ln_str(" sha256=");
    ln_hex(g.digest, sizeof g.digest);
    ln_str(" generation=");
    ln_u64((uint64_t)g.mark);
    /* R0466 (spec §5.1): one integer separates "the coalescing happened and
     * the card did not stream" from "the coalescing did not happen" - and
     * those two have different fallbacks. Pre-declared: 2 on the reference
     * card (one run of 1,760 data blocks, one directory-sector write at
     * f_sync), f + 1 for a working copy in f fragments, 1,761 without this
     * release. */
    ln_str(" runs=");
    ln_u64((uint64_t)g.runs);
    ln_emit(env);

    return AM_STORAGE_OK;
}

#ifdef AM_EXT_DRIVES
/* ==================================================================== */
/* R0571 (ADR-0092 D2.2, D4.2-D4.4; spec 2.2, 4.2-4.4): the records' unit-less entries, a file's identity, the configuration's read */
/* ==================================================================== */

/* spec 4.2: the unit-less entries are record 0 (DF0's), their contracts unchanged */
int am_storage_load(const am_storage_blockdev_t *bd,
                    const am_storage_env_t *env,
                    const char *name,
                    const am_storage_medium_view_t *medium,
                    uint64_t stop_start_us)
{
    return am_storage_load_rec(bd, env, 0u, name, medium, stop_start_us);
}

int am_storage_write_sectors(const am_storage_blockdev_t *bd,
                             const am_storage_medium_view_t *medium,
                             uint32_t first_sector, uint32_t count)
{
    return am_storage_write_sectors_rec(bd, 0u, medium, first_sector, count);
}

/*
 * spec 4.3 (ADR-0092 D4.3): THE IDENTITY OF A FILE is its first data cluster, FFOBJID.sclust (ff.h), the first entry the load records
 * (record_cluster) and the one guard 1 walks from. The file is opened with open_read(), its size checked, the cluster taken and the file
 * closed: no data is read and no record is touched. FatFs matches long names case-insensitively, so two names that differ only in case
 * open one file and give one identity (ADR-0092 Context 6, D4.4). On a consistent FAT volume one cluster starts one chain [INF]; a
 * cross-linked volume defeats it (R-XD-SAMEFILE).
 */
int am_storage_identify(const am_storage_blockdev_t *bd,
                        const am_storage_env_t *env,
                        const char *name,
                        uint32_t *out_cluster)
{
    FRESULT fr = FR_OK;
    int code;
    size_t nlen, i, p;
    uint32_t c;

    if (out_cluster != NULL) {
        *out_cluster = 0u;
    }
    if (env == NULL || env->print == NULL) {
        return AM_STORAGE_ERR_ARGUMENT;
    }
    if (bd == NULL || bd->read == NULL || name == NULL || out_cluster == NULL) {
        return fail(env, "identify", AM_STORAGE_ERR_ARGUMENT, FR_OK);
    }
    nlen = st_len(name);
    if (nlen == 0u || nlen > (size_t)FF_MAX_LFN || st_has_separator(name)) {
        return fail(env, "identify", AM_STORAGE_ERR_ARGUMENT, FR_OK);
    }
    p = 0u;
    for (i = 0u; AM_STORAGE_DIR[i] != '\0'; i++) {
        g.path[p++] = AM_STORAGE_DIR[i];
    }
    g.path[p++] = '/';
    for (i = 0u; i < nlen; i++) {
        g.path[p++] = name[i];
    }
    g.path[p] = '\0';

    begin(bd);
    code = mount_fat32(&fr);
    if (code != AM_STORAGE_OK) {
        return fail(env, "identify", code, fr);
    }
    fr = open_read();
    if (fr != FR_OK) {
        code = (fr == FR_NO_PATH) ? AM_STORAGE_ERR_NO_DIRECTORY : AM_STORAGE_ERR_OPEN;
        return fail(env, "identify", code, fr);
    }
    if (g.fil.obj.objsize != (FSIZE_t)AM_STORAGE_DD_BYTES) {
        cleanup_close();
        return fail(env, "identify", AM_STORAGE_ERR_SIZE, fr);
    }
    c = (uint32_t)g.fil.obj.sclust;
    if (c == 0u) {
        cleanup_close();
        return fail(env, "identify", AM_STORAGE_ERR_NO_IDENTITY, fr);   /* no data cluster: not an identity */
    }
    fr = close_file();
    if (fr != FR_OK) {
        return fail(env, "identify", AM_STORAGE_ERR_CLOSE, fr);
    }
    g.bd = NULL;
    *out_cluster = c;
    return AM_STORAGE_OK;
}

/* spec 4.4: the identity a record holds - its first recorded cluster while loaded, else 0 */
uint32_t am_storage_rec_identity(unsigned rec)
{
    if (rec >= AM_STORAGE_RECS || !g.rec[rec].loaded || g.rec[rec].n_clusters == 0u) {
        return 0u;
    }
    return g.rec[rec].clusters[0];
}

#endif /* AM_EXT_DRIVES */

#if defined(AM_EXT_DRIVES) || defined(AMINDS_KICKSTART)   /* R0592: an image with neither keeps the unit as it was (KS-5.3(d)) */
/*
 * R0592 (ADR-0097 D3, KS-2.1): THE ONE WHOLE-FILE READ of the card's two small files - /aminds/drives.txt (R0571, ADR-0092 D2.2) and the
 * Kickstart ROM /aminds/ROM/Kickstart_A500.ROM (R0592) -: the mount, the path in g.path, open_read() (FA_READ, the existing open site), the size
 * tested BEFORE any data is read (above `cap`, or, when `want` is not 0, not exactly `want`: AM_STORAGE_ERR_SIZE with *out_len = the file's own
 * size, nothing read), ONE f_read of the whole file into `buf`, close_file(). The seam is idle throughout, so nothing is recorded and nothing can
 * be written. A file that is not there (FR_NO_FILE, FR_NO_PATH; a directory of that name is FR_NO_FILE too) is AM_STORAGE_ERR_ABSENT, distinct
 * from a card that cannot be read. `want` 0 = any size up to cap (the configuration's call); non-zero = exactly that size (the ROM's call).
 */
static int read_whole(const am_storage_blockdev_t *bd, const am_storage_env_t *env, const char *path, const char *tag,
                      uint8_t *buf, uint32_t cap, uint32_t want, uint32_t *out_len)
{
    FRESULT fr = FR_OK;
    UINT br = 0u;
    int code;
    size_t i;
    uint32_t size;

    if (out_len != NULL) {
        *out_len = 0u;
    }
    if (env == NULL || env->print == NULL) {
        return AM_STORAGE_ERR_ARGUMENT;
    }
    if (bd == NULL || bd->read == NULL || buf == NULL || out_len == NULL) {
        return fail(env, tag, AM_STORAGE_ERR_ARGUMENT, FR_OK);
    }
    for (i = 0u; path[i] != '\0'; i++) {
        g.path[i] = path[i];
    }
    g.path[i] = '\0';

    begin(bd);
    code = mount_fat32(&fr);
    if (code != AM_STORAGE_OK) {
        return fail(env, tag, code, fr);
    }
    fr = open_read();
    if (fr != FR_OK) {
        code = (fr == FR_NO_FILE || fr == FR_NO_PATH) ? AM_STORAGE_ERR_ABSENT : AM_STORAGE_ERR_OPEN;
        return fail(env, tag, code, fr);
    }
    if (g.fil.obj.objsize > (FSIZE_t)cap || (want != 0u && g.fil.obj.objsize != (FSIZE_t)want)) {
        if (want != 0u) {   /* the ROM's refusal names the file's own size (KS-2.2); the configuration's keeps R0571's out_len 0 (nothing read) */
            *out_len = (g.fil.obj.objsize > (FSIZE_t)0xFFFFFFFFu) ? 0xFFFFFFFFu : (uint32_t)g.fil.obj.objsize;
        }
        cleanup_close();
        return fail(env, tag, AM_STORAGE_ERR_SIZE, fr);   /* refused whole, nothing read */
    }
    size = (uint32_t)g.fil.obj.objsize;
    fr = f_read(&g.fil, buf, (UINT)size, &br);
    if (g.seam_error != AM_STORAGE_OK || fr != FR_OK || br != (UINT)size) {
        code = (g.seam_error != AM_STORAGE_OK) ? g.seam_error : AM_STORAGE_ERR_READ;
        cleanup_close();
        return fail(env, tag, code, fr);
    }
    fr = close_file();
    if (fr != FR_OK) {
        return fail(env, tag, AM_STORAGE_ERR_CLOSE, fr);
    }
    g.bd = NULL;
    *out_len = size;
    return AM_STORAGE_OK;
}
#endif /* AM_EXT_DRIVES || AMINDS_KICKSTART */

#ifdef AMINDS_KICKSTART   /* R0592: the images without the ROM do not carry the ROM reader (KS-5.3(d)) */
uint32_t am_storage_last_fr(void)
{
    return g_last_fr;
}
#endif /* AMINDS_KICKSTART */

#ifdef AM_EXT_DRIVES
/* spec 2.2 (ADR-0092 D2.2): THE CONFIGURATION'S READ, at the card's first stop; any size up to `cap` (read_whole, want 0). */
int am_storage_read_config(const am_storage_blockdev_t *bd,
                           const am_storage_env_t *env,
                           uint8_t *buf, uint32_t cap, uint32_t *out_len)
{
    return read_whole(bd, env, AM_STORAGE_XD_CONFIG, "config", buf, cap, 0u, out_len);
}
#endif /* AM_EXT_DRIVES */

#ifdef AMINDS_KICKSTART
/* R0592 (ADR-0097 D3, KS-2.1, KS-2.2): THE KICKSTART ROM'S READ, before the machine is composed; exactly `want` bytes or AM_STORAGE_ERR_SIZE
 * with the file's own size in *out_len, nothing read. The unit hashes nothing and decides nothing about identity (am_kickstart_rom owns it). */
int am_storage_read_rom(const am_storage_blockdev_t *bd,
                        const am_storage_env_t *env,
                        uint8_t *buf, uint32_t cap, uint32_t want, uint32_t *out_len)
{
    return read_whole(bd, env, AM_STORAGE_KS_ROM, "rom", buf, cap, want, out_len);
}
#endif /* AMINDS_KICKSTART */
/* ==================================================================== */
/* §6: the spellings                                                     */
/* ==================================================================== */

const char *am_storage_error_name(int code)
{
    static const char *const names[AM_STORAGE_ERR_COUNT] = {
        "ok",
        "argument",
        "mount",
        "not-fat32",
        "no-directory",
        "directory",
        "open",
        "size",
        "read",
        "duplicate-cluster",
        "duplicate-sector",
        "list-bound",
        "not-loaded",
        "not-due",
        "guard1-size",
        "guard1-dir-sect",
        "guard1-sequence",
        "guard1-walk",
        "guard2-dir-sect",
        "guard2-dir-cluster",
        "guard2-lba",
        "write",
        "short-write",
        "sync",
        "close"
#if defined(AM_EXT_DRIVES) || defined(AMINDS_KICKSTART)
        ,
        "absent"      /* R0592: leaves the AM_EXT_DRIVES guard (the Kickstart ROM's refusal); its place in the enum is unchanged */
#endif
#ifdef AM_EXT_DRIVES
        ,
        "no-identity"
#endif
    };

    if (code < 0 || code >= (int)AM_STORAGE_ERR_COUNT) {
        return "?";
    }
    return names[code];
}
