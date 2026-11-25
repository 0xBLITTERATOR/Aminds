R0571 Gate 3 - THE FULL VERIFY (spec 13.12)

ATTEMPT 1 - 110dedeb, a clean clone (git clone --no-local of the worktree, checkout 110dedeb) at /home/francesco/aminds-build/r0571-verify1
  QUEUED 2026-11-25 14:10:52
  START 2026-11-25 14:10:52
  VERIFY_EXIT=0
  END 2026-11-25 15:49:04
  cmake -B build-verify; cmake --build build-verify -j3 --target verify; nice -n 19, under flock -x /home/francesco/aminds-build/.timing.lock, alone (nothing else ran on the host).
  [PASS] lines: 34941; [FAIL] lines at a line start: 0 (the 68 inline occurrences are inside killed mutants' messages and [info] lines); [SKIP] lines: 2, by design:
      [SKIP] B14 (K-SMP ELF): BAR_KSMP_BUILD_DIR not set: 'none of the four in a K-SMP ELF' not checked
      [SKIP] S1 no wfe/wfi on core 0's path: only in park_loop, hang, smp_halt, smp_core0_fatal (and smp_idle, dw_loop on cores 1-3); the stage reaches no core-1 co
  Against R0570's freeze verify on main (34,908 [PASS]): +33 = R0571's own block 19 (T-CFG 1, T-STOR 1, the driver test 1, T-BOOT 16) + the amended checks 14 (board_compare.sh --selftest +10, check_fatfs_call_sites +1, check_r0463_line_spelling +1, check_component_observation row 19 +1, check_board_hash (10) +1). R0568's lines are not in this count (R0568 is not on main; D13.3 inverted).
  No flake to rerun (R0536 T10/T11, R0541 T-WAKE-LAT passed in the run). One attempt, VERIFY_EXIT=0.

  R0571's block, as printed:
    Running R0571 DF1-DF3 on the board - the drives.txt parser, the storage records and the identity on FAT images, ADR-0092 D2, D4...
      [PASS] R0571 T-CFG: the grammar, every refusal, the 4,096 boundary, a500_pal on refusal, a pure function
      [PASS] R0571 T-STOR: four records, the identity by first cluster, the configuration's read
    Running R0571 the board driver text with DF1-DF3 - the power-on diskettes, the swap per drive, the field tail, ADR-0092 D5-D7...
      [PASS] R0571 T-PON, T-SWAP-XD, T-W1: the board's driver text with DF1-DF3
    Running R0571 the boot order O1 in two views - the card before the composition, ADR-0092 D3...
      [PASS] B1 ks_xd_boot_stop called once, from kernel_main, after am_fb_rpi4_init and am_audio_rpi4_init, before guest_set_present_log and guest_run_kickstart (XD view)
      [PASS] B1 the default view neither defines nor calls the boot stop
      [PASS] B2 in the boot stop: the read-backs, the dump, am_sd_rpi4_init, the configuration's read, its parse, the setter - once each, in that order
      [PASS] B3 guest.c XD view: guest_run_kickstart composes with the set profile, no am_machine_init(m)
      [PASS] B3 guest.c default view: today's am_machine_init(m), no profile word
      [PASS] B3 g_ks_profile is written only by guest_set_machine_profile, which sets nothing else
      [PASS] B4 ks_storage_load's first part (read-backs, dump, am_sd_rpi4_init) is absent in the XD view
      [PASS] B4 ... and present, in that order, in the default view
      [PASS] B4 XD view: the stop's time is taken at the first remaining statement, and a failed boot-stop init returns at once
      [PASS] B5 am_disk_io_insert( only in ks_storage_load, ks_xd_poweron and ks_swap_boundary (got ['ks_storage_load', 'ks_swap_boundary', 'ks_xd_poweron'])
      [PASS] B5 ks_xd_poweron called only from ks_storage_load (got ['ks_storage_load'])
      [PASS] B5 ks_storage_load called only from ks_on_start (both views)
      [PASS] B5 in ks_on_start the load precedes gov_prime and fc_start
      [PASS] B5 guest_run_kickstart: the composition, then the reset, then on_start (the inserts' window)
      [PASS] B6 fc_start( called only from ks_on_start (both views)
      [PASS] B6 the boot stop's mailbox calls precede guest_run_kickstart, inside which ks_on_start runs fc_start (M4)
