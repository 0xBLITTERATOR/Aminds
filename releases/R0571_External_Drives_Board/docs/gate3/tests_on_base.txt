R0571 Gate 3 - the tests on the pre-code tree (B = f7e2a83e, git archive into /home/francesco/aminds-build/tmp/r0571-base; the release's test files from the working tree)
date: 2026-11-25T11:30Z
(Each block shows the output itself; the C tests do not compile against B, the extraction finds no XD block in B, and check_xd_boot fails ten rows.)

== T-BOOT, check_xd_boot.sh with AMINDS_CHECK_ROOT=B:
=== R0571 T-BOOT: the boot order O1 (spec 13.3) ===
  [FAIL] B1 ks_xd_boot_stop called once, from kernel_main, after am_fb_rpi4_init and am_audio_rpi4_init, before guest_set_present_log and guest_run_kickstart (XD view)
  [PASS] B1 the default view neither defines nor calls the boot stop
  [FAIL] B2 in the boot stop: the read-backs, the dump, am_sd_rpi4_init, the configuration's read, its parse, the setter - once each, in that order
  [FAIL] B3 guest.c XD view: guest_run_kickstart composes with the set profile, no am_machine_init(m)
  [PASS] B3 guest.c default view: today's am_machine_init(m), no profile word
  [FAIL] B3 g_ks_profile is written only by guest_set_machine_profile, which sets nothing else
  [FAIL] B4 ks_storage_load's first part (read-backs, dump, am_sd_rpi4_init) is absent in the XD view
  [PASS] B4 ... and present, in that order, in the default view
  [FAIL] B4 XD view: the stop's time is taken at the first remaining statement, and a failed boot-stop init returns at once
  [FAIL] B5 am_disk_io_insert( only in ks_storage_load, ks_xd_poweron and ks_swap_boundary (got ['ks_storage_load', 'ks_swap_boundary'])
  [FAIL] B5 ks_xd_poweron called only from ks_storage_load (got [])
  [PASS] B5 ks_storage_load called only from ks_on_start (both views)
  [PASS] B5 in ks_on_start the load precedes gov_prime and fc_start
  [FAIL] B5 guest_run_kickstart: the composition, then the reset, then on_start (the inserts' window)
  [PASS] B6 fc_start( called only from ks_on_start (both views)
  [FAIL] B6 the boot stop's mailbox calls precede guest_run_kickstart, inside which ks_on_start runs fc_start (M4)
check_xd_boot: FAIL (B1, B2, B3, B3, B4, B4, B5, B5, B5, B6)

== test_xd_config compiled against B (gcc -fsyntax-only):
releases/R0571_External_Drives_Board/tests/host/test_xd_config.c:10:10: fatal error: aminds/am_xd_config.h: File o directory non esistente

== test_xd_storage compiled against B (gcc -fsyntax-only):
releases/R0571_External_Drives_Board/tests/host/test_xd_storage.c:85:13: error: implicit declaration of function ‘am_storage_load_rec’; did you mean ‘am_storage_load’? [-Wimplicit-function-declaration]
releases/R0571_External_Drives_Board/tests/host/test_xd_storage.c:90:13: error: implicit declaration of function ‘am_storage_write_sectors_rec’; did you mean ‘am_storage_write_sectors’? [-Wimplicit-function-declaration]
releases/R0571_External_Drives_Board/tests/host/test_xd_storage.c:128:13: error: implicit declaration of function ‘am_storage_identify’; did you mean ‘am_storage_status’? [-Wimplicit-function-declaration]
releases/R0571_External_Drives_Board/tests/host/test_xd_storage.c:134:13: error: implicit declaration of function ‘am_storage_rec_identity’ [-Wimplicit-function-declaration]

== test_xd_driver: its extraction from B's main.c:
extract_xd_driver.sh: the XD statics block not found in <B>/src/hal/rpi4/main.c
