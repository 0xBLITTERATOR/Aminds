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

    st = am_disk_io_eject(&g_disk_io, m);   /* decodes the dirty track, publishes it, lends the buffer */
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
    ks_persist();
    if (am_disk_io_retry_pending(&g_disk_io)) {
        uart0_puts("[R0479] WARNING: the outgoing diskette has sectors that did "
                   "NOT reach the card - the swap is REFUSED so they are not "
                   "lost; the diskette goes back in\n");
        (void)am_disk_io_reinsert(&g_disk_io, m);
        return;
    }

    rc = am_disk_io_load(&g_disk_io, name, ks_now_us(NULL));
    if (rc != 0) {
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

    st = am_disk_io_insert(&g_disk_io, m);   /* R0480: the new diskette is the new baseline (the mirror is seeded) */
    if (st != AM_OK) {
        uart0_puts("[R0479] insert refused\n");
        return;
    }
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
