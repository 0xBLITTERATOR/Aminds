/*
 * R0525 Gate 1 SCRATCH: a transcription of specs/disk_io.md section 1.5 (A2 REVISION 2, with the retry cadence
 * keyed on a PUBLISHED copy of the machine's field count, pub_frame, written by the machine half) and of
 * section 2's ks_persist / ks_card_* / ks_disk_swap, so that the revision-2 DESIGN can be run
 * against HEAD's code before ratification. It is NOT Gate 3's implementation and is not part of any
 * build: Gate 3 writes the unit from the specification, and test_disk_io_diff.c is what then shows
 * it equal to HEAD. Variants (-DVAR_*) are seeded defects used to show the harness can see the
 * corners the revision exists to close.
 */
#define DIO_SECTORS NSEC
#define DIO_RETRY_FIELDS 50u
enum { DIO_OK = 0, DIO_ERR_NOT_LENT = -1 };

typedef struct dio_card {
    int      (*write)(void *ctx, const uint8_t *bytes, uint32_t first_sector, uint32_t count);
    int      (*load)(void *ctx, const char *name, uint8_t *dst, uint64_t stop_start_us);
    uint64_t (*now_us)(void *ctx);
    void      *ctx;
} dio_card_t;

typedef struct dio {
    /* [host] */      dio_card_t card;
    /* [host] */      uint64_t   long_stop_us;
    /* [host] */      uint32_t   card_gen[DIO_SECTORS];
    /* [host] */      uint8_t    card_img[AM_DISK_MEDIUM_BYTES];      /* revision 2 (C1) */
    /* [host] */      uint32_t   card_seq;
    /* [host] */      uint8_t    retry;
    /* [host] */      uint32_t   commits, sectors, failures, long_stops;
    /* [host] */      uint64_t   max_stop_us, first_stop_us, last_stop_us;
    /* [machine] */   am_disk_medium_t *medium;
    /* [machine] */   uint8_t    armed;
    /* [machine] */   uint32_t   pub_mark;
    /* [published] */ uint8_t    mirror[AM_DISK_MEDIUM_BYTES];
    /* [published] */ uint32_t   pub_gen[DIO_SECTORS];
    /* [published] */ uint32_t   pub_seq;
    /* [published] */ uint32_t   pub_frame;                          /* the machine's timing.frame at the last publish step */
    /* [published] */ uint8_t   *lent;
} dio_t;

static int dio_differs(const uint8_t *a, const uint8_t *b)
{
    uint32_t k;
    for (k = 0u; k < 512u; k++) { if (a[k] != b[k]) { return 1; } }
    return 0;
}

void dio_init(dio_t *io, am_disk_medium_t *medium, const dio_card_t *card, uint64_t long_stop_us)
{
    memset(io, 0, sizeof *io);
    io->medium = medium; io->card = *card; io->long_stop_us = long_stop_us;
    io->lent = medium->bytes;
}

/* ---- machine half ---- */
static void dio_reseed(dio_t *io)
{
    memcpy(io->mirror, io->medium->bytes, AM_DISK_MEDIUM_BYTES);
    memset(io->pub_gen, 0, sizeof io->pub_gen);
    io->pub_mark = io->medium->generation;
    io->armed = 1u;
}

am_status_t dio_insert(dio_t *io, am_machine_t *m)
{
    am_status_t st = am_machine_disk_insert(m, io->medium);
    if (st != AM_OK) { return st; }
    io->lent = NULL;
    dio_reseed(io);
    return AM_OK;
}

am_status_t dio_reinsert(dio_t *io, am_machine_t *m)
{
    am_status_t st = am_machine_disk_insert(m, io->medium);
    if (st == AM_OK) {
        io->lent = NULL;
#ifdef VAR_REINSERT_RESEEDS
        dio_reseed(io);
#endif
    }
    return st;
}

#ifdef VAR_FIELDCOUNT
static uint32_t field_no;            /* the harness's own count (the old design's driver count) */
#endif
static void dio_publish_step(dio_t *io, am_machine_t *m)
{
    uint32_t gen, s; int changed = 0;
#ifdef VAR_FIELDCOUNT
    io->pub_frame = field_no;
#elif defined(VAR_FRAME_ONLY_WHEN_HELD)
    if (io->armed && io->lent == NULL) { io->pub_frame = m->timing.frame; }
#else
    io->pub_frame = m->timing.frame;   /* barrier state, read by the machine half, BEFORE any early return */
#endif
    if (!io->armed || io->lent != NULL) { return; }
    gen = io->medium->generation;
    if (gen == io->pub_mark) { return; }
    for (s = 0u; s < DIO_SECTORS; s++) {
        uint32_t off = s * 512u;
        if (dio_differs(io->medium->bytes + off, io->mirror + off)) {
            memcpy(io->mirror + off, io->medium->bytes + off, 512u);
            io->pub_gen[s]++;
            changed = 1;
        }
    }
#ifdef VAR_SEQ_NETCHANGE          /* revision 1: pub_seq moves only on a net change */
    if (changed) { io->pub_seq++; }
#else                             /* revision 2 (C2): on ANY generation move, as HEAD retries whenever it moves */
    (void)changed; io->pub_seq++;
#endif
    io->pub_mark = gen;
}

void dio_publish(dio_t *io, am_machine_t *m) { dio_publish_step(io, m); }

am_status_t dio_eject(dio_t *io, am_machine_t *m)
{
    am_status_t st = am_machine_disk_eject(m);
    if (st != AM_OK) { return st; }
    dio_publish_step(io, m);
    if (io->medium != NULL) { io->lent = io->medium->bytes; }
    return AM_OK;
}

uint32_t dio_published_generation(const dio_t *io) { return io->pub_mark; }

/* ---- host half ---- */
uint64_t dio_persist(dio_t *io)
{
    uint32_t i, seq, run_first = 0u, run_len = 0u;
    uint64_t t_start = 0u;
    int wrote = 0, failed = 0;

#ifdef VAR_NO_CADENCE
    if (io->card_seq == io->pub_seq) { return 0u; }
#else
    if (io->card_seq == io->pub_seq && !(io->retry && (io->pub_frame % DIO_RETRY_FIELDS) == 0u)) { return 0u; }
#endif
    seq = io->pub_seq;
    for (i = 0u; i <= DIO_SECTORS; i++) {
        int changed = 0;
        if (i < DIO_SECTORS && io->pub_gen[i] != io->card_gen[i]) {
#ifdef VAR_REV1_PREDICATE        /* revision 1: pending means "to be written" */
            changed = 1;
#else
            if (dio_differs(io->mirror + i * 512u, io->card_img + i * 512u)) {
                changed = 1;
            } else {
  #ifndef VAR_EQUAL_NO_ADVANCE
                io->card_gen[i] = io->pub_gen[i];      /* the guest restored the card's content: nothing to write */
  #endif
            }
#endif
        }
        if (changed) { if (run_len == 0u) { run_first = i; } run_len++; continue; }
        if (run_len == 0u) { continue; }
        if (!wrote && !failed) { t_start = io->card.now_us(io->card.ctx); }
        if (io->card.write(io->card.ctx, io->mirror, run_first, run_len) == 0) {
            uint32_t k;
            for (k = run_first; k < run_first + run_len; k++) {
#ifndef VAR_NO_CARDIMG_COPY
                memcpy(io->card_img + k * 512u, io->mirror + k * 512u, 512u);
#endif
                io->card_gen[k] = io->pub_gen[k];
            }
            io->sectors += run_len;
            wrote = 1;
        } else {
#ifdef VAR_CARDGEN_ON_FAIL
            uint32_t k;
            for (k = run_first; k < run_first + run_len; k++) { io->card_gen[k] = io->pub_gen[k]; }
#endif
            io->failures++;
            failed = 1;
        }
        run_len = 0u;
    }
    io->retry = (uint8_t)failed;
    io->card_seq = seq;
    if (wrote || failed) {
        uint64_t stop_us = io->card.now_us(io->card.ctx) - t_start;
        io->commits++;
        if (io->commits == 1u) { io->first_stop_us = stop_us; }
        io->last_stop_us = stop_us;
        if (stop_us > io->max_stop_us) { io->max_stop_us = stop_us; }
        if (stop_us >= io->long_stop_us) { io->long_stops++; }
        return stop_us;
    }
    return 0u;
}

int dio_load(dio_t *io, const char *name, uint64_t stop_start_us)
{
    int rc;
    if (io->lent == NULL) { return DIO_ERR_NOT_LENT; }
    rc = io->card.load(io->card.ctx, name, io->lent, stop_start_us);
    if (rc != 0) { return rc; }
#ifndef VAR_LOAD_NO_CARDIMG
    memcpy(io->card_img, io->lent, AM_DISK_MEDIUM_BYTES);      /* revision 2 (C1): the card's content as loaded */
#endif
    memset(io->card_gen, 0, sizeof io->card_gen);
    io->card_seq = io->pub_seq;
    io->retry = 0u;
    return 0;
}

int dio_retry_pending(const dio_t *io) { return io->retry; }

/* ---- the driver (specs/disk_io.md section 2) ---- */
static dio_t g_dio;

static int ks_card_write(void *ctx, const uint8_t *bytes, uint32_t first, uint32_t count)
{   am_storage_medium_view_t v = { (uint8_t *)bytes, NULL, NULL, NULL };  (void)ctx;
    return am_storage_write_sectors(&g_ks_bd, &v, first, count);
}
static int ks_card_load(void *ctx, const char *name, uint8_t *dst, uint64_t stop_start_us)
{   am_storage_medium_view_t v = { dst, NULL, NULL, NULL };  (void)ctx;
    return am_storage_load(&g_ks_bd, &g_ks_env, name, &v, stop_start_us);
}
static void ks_persist(void)
{   uint64_t stop_us = dio_persist(&g_dio);
    if (stop_us >= (uint64_t)AM_KS_FIELD_US) { gov_prime(); }
}

static void ks_disk_swap(am_machine_t *m, const char *name)
{
    am_status_t st; int rc;
    if (g_d8_window_open != 0) { g_d8_window_swaps++; }
    uart0_puts("\n[R0479] disk change requested: "); uart0_puts(name); uart0_puts("\n");
    st = dio_eject(&g_dio, m);
    if (st != AM_OK) { uart0_puts("[R0479] eject refused - the diskette stays in\n"); return; }
    ks_persist();
    if (dio_retry_pending(&g_dio)) {
        uart0_puts("[R0479] WARNING: the outgoing diskette has sectors that did NOT reach the card - the swap is REFUSED so they are not lost; the diskette goes back in\n");
        (void)dio_reinsert(&g_dio, m);
        return;
    }
    rc = dio_load(&g_dio, name, ks_now_us(NULL));
    if (rc != 0) {
        uart0_puts("[R0479] load failed - the drive is left EMPTY rather than holding a zeroed image\n");
        if (g_sd.last_error.code != AM_SD_OK) { ks_sd_error("io"); }
        return;
    }
    st = dio_insert(&g_dio, m);
    if (st != AM_OK) { uart0_puts("[R0479] insert refused\n"); return; }
    (void)am_disk_select_set_current(kbd_input_disk_select(), name);
    uart0_puts("[R0479] inserted: "); uart0_puts(name); uart0_puts(" - DSKCHANGE stays low until the guest steps the heads (Table 8-5)\n");
    gov_prime();
}
