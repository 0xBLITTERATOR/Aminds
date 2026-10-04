#define AM_WT_SECTOR_BYTES 512u
#define AM_WT_SECTORS      (AM_STORAGE_DD_BYTES / AM_WT_SECTOR_BYTES)   /* 1760 */

static uint8_t  g_disk_shadow[AM_STORAGE_DD_BYTES];
static uint32_t g_wt_generation;      /* the generation the shadow matches */
static uint32_t g_wt_commits;         /* write-through stops so far        */
static uint32_t g_wt_sectors;         /* sectors written by them           */
static uint32_t g_wt_failures;        /* stops that did not reach the card */
static int      g_wt_armed;           /* a diskette is in and the shadow matches it */
static int      g_wt_retry;           /* a span failed: compare again without waiting
                                       * for the guest to write once more            */
static uint64_t g_wt_max_stop_us;     /* the longest write-through stop so far       */
static uint64_t g_wt_first_stop_us;   /* the FIRST commit's stop, kept apart: on the
                                       * board it read 333,018 us where the next
                                       * sixteen stayed under one field, and a
                                       * maximum alone cannot tell "one slow first
                                       * write" from "every write slow"           */
static uint64_t g_wt_last_stop_us;    /* the most recent commit's stop             */
static uint32_t g_wt_long_stops;      /* commits at or over one field (re-anchored) */

static void ks_write_through_arm(void)
{
    uint32_t i;

    for (i = 0u; i < AM_STORAGE_DD_BYTES; i++) {
        g_disk_shadow[i] = g_disk_medium.bytes[i];
    }
    g_wt_generation = g_disk_medium.generation;
    g_wt_armed = 1;
}

static int ks_sector_differs(uint32_t off)
{
    uint32_t k;

    for (k = 0u; k < AM_WT_SECTOR_BYTES; k++) {
        if (g_disk_shadow[off + k] != g_disk_medium.bytes[off + k]) {
            return 1;
        }
    }
    return 0;
}

static void ks_write_through(void)
{
    uint32_t gen;
    uint32_t i;
    uint32_t run_first = 0u;
    uint32_t run_len = 0u;
    uint64_t t_start = 0u;
    int wrote = 0;
    int failed = 0;

    if (!g_wt_armed || g_ks_view.bytes == NULL) {
        return;
    }
    gen = g_disk_medium.generation;
    /*
     * R0482: A FAILED SPAN IS RETRIED WITHOUT WAITING FOR THE GUEST. R0480
     * retried only when the generation moved again, so a write that failed
     * after the guest's LAST write would never have reached the card - the
     * periodic backstop was the only thing covering that, and it is retired
     * here. The retry runs once a second, not every field: a card that is
     * failing should not also cost a comparison fifty times a second.
     */
    if (gen == g_wt_generation
            && !(g_wt_retry && (g_machine.timing.frame % 50u) == 0u)) {
        return;
    }

    for (i = 0u; i <= AM_WT_SECTORS; i++) {
        int changed = (i < AM_WT_SECTORS)
                   && ks_sector_differs(i * AM_WT_SECTOR_BYTES);

        if (changed) {
            if (run_len == 0u) {
                run_first = i;
            }
            run_len++;
            continue;
        }
        if (run_len == 0u) {
            continue;
        }
        if (!wrote && !failed) {
            t_start = ks_now_us(NULL);
        }
        /*
         * R0482 - BY LBA, THROUGH THE SECTOR MAP THE LOAD RECORDED. R0480
         * went through FatFs and the board measured 35 ms for 512 bytes: 25
         * block reads and 2 writes per commit, a ~15 ms UART line printed
         * with the machine stopped, and a SHA-256 over the whole 880 KB
         * image. This is one device write per LBA-contiguous run and nothing
         * else - no line is printed here AT ALL, because the 5-second status
         * carries the counters and a line per commit was itself a third of
         * the cost it reported.
         */
        if (am_storage_write_sectors(&g_ks_bd, &g_ks_view, run_first, run_len)
                == AM_STORAGE_OK) {
            uint32_t off = run_first * AM_WT_SECTOR_BYTES;
            uint32_t len = run_len * AM_WT_SECTOR_BYTES;
            uint32_t k;

            for (k = 0u; k < len; k++) {
                g_disk_shadow[off + k] = g_disk_medium.bytes[off + k];
            }
            g_wt_sectors += run_len;
            wrote = 1;
        } else {
            /* the shadow is NOT advanced: the retry above finds it again */
            g_wt_failures++;
            failed = 1;
        }
        run_len = 0u;
    }

    g_wt_retry = failed;
    g_wt_generation = gen;
    if (wrote || failed) {
        uint64_t stop_us = ks_now_us(NULL) - t_start;

        g_wt_commits++;
        if (g_wt_commits == 1u) {
            g_wt_first_stop_us = stop_us;
        }
        g_wt_last_stop_us = stop_us;
        if (stop_us > g_wt_max_stop_us) {
            g_wt_max_stop_us = stop_us;
        }
        if (stop_us >= (uint64_t)AM_KS_FIELD_US) {
            g_wt_long_stops++;
        }
        /*
         * R0482 (ADR-0059 Amendment A3, PROPOSED): A STOP SHORTER THAN ONE
         * FIELD DOES NOT RE-ANCHOR. gov_prime() DISCARDS the stop's wall
         * time, so a few-millisecond commit showed as `ratio=99` for ever
         * after - the machine was made to look slow in order to forgive a
         * delay it could simply have absorbed. The governor's deadline is
         * absolute: a stop that fits inside one field's slack is repaid by
         * the following fields and `ratio` reads exactly 100. A LONGER stop
         * still re-anchors, as ADR-0059 D3 requires, rather than sprinting.
         */
        if (stop_us >= (uint64_t)AM_KS_FIELD_US) {
            gov_prime();
        }
    }
}

static void ks_disk_swap(am_machine_t *m, const char *name)
{
    am_status_t st;
    int rc;

    if (g_d8_window_open != 0) {
        /* Counted, not refused: see the note on g_d8_window_open. A demo that
         * wants disk 2 in its first minute must be able to have it. */
        g_d8_window_swaps++;
    }
    uart0_puts("\n[R0479] disk change requested: ");
    uart0_puts(name);
    uart0_puts("\n");

    st = am_machine_disk_eject(m);          /* decodes the dirty track first */
    if (st != AM_OK) {
        uart0_puts("[R0479] eject refused - the diskette stays in\n");
        return;
    }

    /*
     * R0482: THE WRITE-THROUGH IS THE SWAP'S WRITE-BACK. R0479 called the
     * whole-image write-back here, and on the board it printed `refused
     * not-due` - it carries the PERIODIC policy's guards, which a swap can
     * never satisfy. It is also no longer needed: everything the guest
     * committed is already on the card, and the one thing that may not be -
     * a track the EJECT just decoded - moves `generation`, so one comparison
     * now writes exactly those sectors. The order is unchanged and still
     * normative: eject first, THEN the card.
     */
    ks_write_through();
    if (g_wt_retry) {
        uart0_puts("[R0479] WARNING: the outgoing diskette has sectors that did "
                   "NOT reach the card - the swap is REFUSED so they are not "
                   "lost; the diskette goes back in\n");
        (void)am_machine_disk_insert(m, &g_disk_medium);
        return;
    }

    rc = am_storage_load(&g_ks_bd, &g_ks_env, name, &g_ks_view,
                         ks_now_us(NULL));
    if (rc != AM_STORAGE_OK) {
        /*
         * A REFUSED LOAD LEAVES THE BYTES ZEROED (I-SD11), so re-inserting
         * would hand the guest a blank diskette that looks like a formatted
         * one. The drive is left EMPTY instead, which is what a real drive
         * with no diskette is, and the guest sees DSKCHANGE exactly as it
         * would.
         */
        uart0_puts("[R0479] load failed - the drive is left EMPTY rather than "
                   "holding a zeroed image\n");
        if (g_sd.last_error.code != AM_SD_OK) {
            ks_sd_error("io");
        }
        return;
    }

    st = am_machine_disk_insert(m, &g_disk_medium);
    if (st != AM_OK) {
        uart0_puts("[R0479] insert refused\n");
        return;
    }
    ks_write_through_arm();   /* R0480: the new diskette is the new baseline */
    (void)am_disk_select_set_current(kbd_input_disk_select(), name);
    uart0_puts("[R0479] inserted: ");
    uart0_puts(name);
    uart0_puts(" - DSKCHANGE stays low until the guest steps the heads "
               "(Table 8-5)\n");

    /* ADR-0059 D3's resume, exactly as the periodic write-back stop does it:
     * the governor re-anchors instead of racing to recover the stop's wall
     * time. Without it the loop free-runs to catch up, which is the defect
     * R0475's Gate 4 found on the reset path. */
    gov_prime();
}
