R0570 GATE 3 - THE STRUCTURE CHECKS (spec 12.10), on the base clone (d305de85) and on the code commit's tree (c856156b; the work tree, git
status clean but for the records being written). Each check's [PASS]/[FAIL] lines, verbatim (cut at 220 columns).

=== tests/check_bus_discipline.sh on the base: exit 0, 19 PASS, 0 FAIL
=== tests/check_bus_discipline.sh on the tree: exit 0, 19 PASS, 0 FAIL
      [PASS] (c) the TAP append sits in enter_one_cck after the chipset tick, the
=== tests/check_hash_coverage.sh on the base: exit 0, 8 PASS, 0 FAIL
=== tests/check_hash_coverage.sh on the tree: exit 0, 8 PASS, 0 FAIL
      [PASS] (4) the track-write tap: in am_drive.c right after the guest's store into trk[] the XD branch's one track_taps call (g_track_tap for DF0 and g_track_tap_unit once, inside it) and the default branch's call; am_li
      [PASS] (5) fields_closed is written once: incremented in enter_one_cck's line-close block at the wrap, unless the closing record holds a RESET_INSTR stamped 226 (the scan back over the entries stamped 226), before the 
      [PASS] (6) refexport.c: the SKIPPED-late line, then /KBRST (the flag, the ask, the machine reset - on failure an ERROR line, the model reset, the end of the run - then the model reset), then model_hash, then the barrie
      [PASS] (7) line_barrier reads the four exact audio counters through am_chipset_aud_percnt (one call, in a loop over channels 0 to 3, into a local uint16_t[4]) and hashes them in the stored array's place (between aud_le
=== tests/check_drive_event_closure.sh on the base: exit 0, 6 PASS, 0 FAIL
=== tests/check_drive_event_closure.sh on the tree: exit 0, 8 PASS, 0 FAIL
      [PASS] (6) R0570: DF3's SEL3* is read LIVE once in enter_one_cck's unit loop (unit 3 only) and
      [PASS] (7) R0570: next_boundary_cck is assigned only in am_drive.c's own entries; every
=== tests/check_disk_sense_structure.sh on the base: exit 0, 4 PASS, 0 FAIL
=== tests/check_disk_sense_structure.sh on the tree: exit 0, 5 PASS, 0 FAIL
      [PASS] (5) am_chipset_disk_sense: under #ifdef AM_EXT_DRIVES the bus's composition taken as it comes
=== tests/check_component_observation.sh on the base: exit 0, 21 PASS, 0 FAIL
=== tests/check_component_observation.sh on the tree: exit 0, 21 PASS, 0 FAIL
      [PASS] (3) am_input_port.c, the machine half (am_input_port_boundary port_key port_pointing port_record port_reset): names no host-owned member (R4d), calls no host-group function but port_take (R4d), declares no alias
      [PASS] (4) am_input_bridge.c (the whole file): names no identifier of another process (R1); receivers only b and ev (R2); no file-scope state (R3), no bare global (R6), no function-local state (R7)
      [PASS] (5) kbd_input.c: every function is in a group (R4b); no host or machine function names a member of g_port (R4d); the host functions (kbd_input_poll sink_event sink_host sink_pointing sink_reset) name no identifi
      [PASS] (6) refexport.c, rx_parse_event (the exporter's host half): names no identifier of another process (R1), receiver only ev (R2), no bare global (R6), no function-local state (R7); the script loader, inline in rx_
      [PASS] (7) am_denise.c (prior art, R0526): names no identifier of another process but its own am_denise_* (R1); receivers within [den rec row e out] (R2); no mutable file-scope state - the collision table is const and 
      [PASS] (8) am_paula.c (prior art, R0526): names no identifier of another process but its own am_paula_* and the one allowance am_chipset_audio_output_t, the published output-stage record (R1); receivers within [p rec e
      [PASS] (13) [R0564: ks_menu_step once in ks_field, after the gesture's take and before the publication (p); the drive word g_df0_drive defined once and written only in ks_catalogue_boot_drive, ks_dm_apply and ks_swap_b
      [PASS] (14) refexport.c, the exporter's disk host half: every load_file( into a listed destination (spare->bytes in the insert block, g_rom, the power-on s->medium.bytes before its insert), medium2 only in the member a
      [PASS] (17) the presentation log (R0528, ADR-0072): the sinks are invoked only from am_bus_deliver_rows, am_bus_deliver_samples and the drain am_bus_present, which is called only from the step's and the reset's last st
      [PASS] (7c) R0541 (ADR-0080): in the ON configuration (AM_CORES, AM_CORES_CHECK, AM_CORES_SWITCH) R12, R14 and the rest of R13, R15 and R17 hold as written; their findings are exactly the 11 declared differences (the c
=== tests/check_cores_default.sh on the base: exit 0, 7 PASS, 0 FAIL
=== tests/check_cores_default.sh on the tree: exit 0, 7 PASS, 0 FAIL
      [PASS] CD1: the file is the pre-R0543 blob (9aa01d47) plus R0543's and R0546's pinned declared patches and nothing else; the hunk holds the 15 terms in order, the variable OFF before the if, the option on ${_aminds_cor
      [PASS] CD2: 58 configurations (32 + the stale-directory row + R0546's 21 flip-core rows) configured as declared: the same seven refused with the same messages, nine ON (the shipped configuration in four spellings and H
      [PASS] CD6: tools/check_rpi4_boot_image.sh passes on the shipped image C (.bss is 10297360 bytes (g_machine 5060736; bound [5060736, 11963248) ) - the machine instance and the dispatch index are linked) and on the OFF 
      [PASS] CD7: 28 AMINDS_* configuration inputs: the 15 terms of the condition read from it, the 13 exempt (AMINDS_CORE0_PROBE, AMINDS_CORES_K_ALLP, AMINDS_CORES_K_PROBE, AMINDS_DISK_IMAGE, AMINDS_DISK_MENU, AMINDS_EXT_DR
=== tests/check_smp_barrier.sh on the base: exit 0, 19 PASS, 0 FAIL
=== tests/check_smp_barrier.sh on the tree: exit 0, 19 PASS, 0 FAIL
      [PASS] B11: the eight edited files have no removed line; the seven C/header/assembly files minus their #ifdef AMINDS_SMP_BARRIER blocks are the base files byte for byte (base 3219d4fd); every added CMake line is a comm
      [PASS] B12: boot.S, mmu.c, mmu.h, link.ld, uart0.*, config.txt (less R0554's declared hunk, pinned by sha256), smp_layout.h, substrate_probe.* and R0535's/R0460's/the observation checks equal the base; src/machine, inc
      [PASS] B15: k_sched = k_sched_txt = AAABABA1BBB11A1A3113B33B133A31B3, period 32, each class once per residue mod 8, each ordered pair twice; BAR_TAINT == BAR_PERIOD; the _Static_asserts present (smp_bar.h, smp_bar.c, m
      [PASS] B18: smp_entry.S with -DAMINDS_SMP_BARRIER=1: (a) smp_idle is exactly 'b smp_bar_worker'; (b) one call, bl smp_core0_fatal, and every branch target a label of the file but that one; (c) after smp_joined every ac
=== tests/check_smp_flip.sh on the base: exit 0, 10 PASS, 0 FAIL
=== tests/check_smp_flip.sh on the tree: exit 0, 10 PASS, 0 FAIL
      [PASS] F3: the five declared patches are the only files in tests/host/declared, their sha256 are the pinned ones, and each reverse-applies (patch -R -F 0) to exactly the base blob
=== tests/check_audio_lazy_structure.sh on the base: exit 0, 34 PASS, 0 FAIL
=== tests/check_audio_lazy_structure.sh on the tree: exit 0, 34 PASS, 0 FAIL
      [PASS] (a) aud_percnt_stored is named in am_chipset.c only in aud_lazy_pay (2), am_chipset_aud_percnt (1), aud_arc (8), aud_requiet (1), aud_dat_write_event (1), aud_tick (5) and am_chipset_reset (4) - 22 mentions; am_
      [PASS] (c)3 aud_quiet is assigned six times in four functions: am_chipset_init (1), am_chipset_reset (1), am_chipset_custom_write (2: the AUDx clear, the DMACON zero), aud_requiet (2: set, clear)
      [PASS] (c)3 aud_quiet is assigned nowhere in src/ or tools/ outside am_chipset.c
      [PASS] (c)4 aud_state[...] is assigned only in am_chipset_reset (4), aud_dat_write_event (1) and aud_arc (8)
      [PASS] (c)4 aud_percnt_stored[...] is assigned only in am_chipset_reset (4), aud_dat_write_event (1), aud_arc (7), aud_tick (1: the fast path) and aud_lazy_pay (1)
      [PASS] (c)4 aud_lazy_debt is assigned only in aud_lazy_pay (1), aud_tick (1) and am_chipset_reset (1)
      [PASS] (c)4 aud_lazy_left is assigned only in aud_tick (2: the skip and the horizon), am_chipset_custom_write (2: the two write sites) and am_chipset_reset (1)
      [PASS] (c)4 aud_lazy_debt, aud_lazy_left and aud_percnt_stored are assigned nowhere outside am_chipset.c (src/, tools/, tests/, releases/*/tests/)
      [PASS] (c)5 dmacon is assigned directly only in am_chipset_reset (1); its one other writer is the SET/CLR tail's *target, whose address is taken once, in am_chipset_custom_write
      [PASS] (c)5 aud_per[...] is assigned only in am_chipset_custom_write (1: the AUDxPER case) and am_chipset_reset (4)
      [PASS] (c)5 dmacon, aud_state[...] and aud_per[...] are assigned nowhere in src/ or tools/ outside am_chipset.c
=== tests/check_cores_structure.sh on the base: exit 0, 10 PASS, 0 FAIL
=== tests/check_cores_structure.sh on the tree: exit 0, 10 PASS, 0 FAIL

=== releases/R0570_External_Drives_Profile/tests/host/check_xd_hunks.sh on the tree (the release-local hunk check, retired at the freeze)
    === R0570 check_xd_hunks.sh: the release's diff against 74e5a65c (/home/francesco/aminds-build/r0570-gate0-wt) ===
      [PASS] H1 include/aminds/am_bus.h: with its AM_EXT_DRIVES regions resolved OFF and comments stripped, the base's text (167 code lines)
      [PASS] H1 include/aminds/am_chipset.h: with its AM_EXT_DRIVES regions resolved OFF and comments stripped, the base's text (561 code lines)
      [PASS] H1 include/aminds/am_drive.h: with its AM_EXT_DRIVES regions resolved OFF and comments stripped, the base's text (79 code lines)
      [PASS] H1 include/aminds/am_machine.h: with its AM_EXT_DRIVES regions resolved OFF and comments stripped, the base's text (126 code lines)
      [PASS] H1 src/machine/am_bus.c: with its AM_EXT_DRIVES regions resolved OFF and comments stripped, the base's text (1217 code lines)
      [PASS] H1 src/machine/am_chipset.c: with its AM_EXT_DRIVES regions resolved OFF and comments stripped, the base's text (2880 code lines)
      [PASS] H1 src/machine/am_drive.c: with its AM_EXT_DRIVES regions resolved OFF and comments stripped, the base's text (535 code lines)
      [PASS] H1 src/machine/am_machine.c: with its AM_EXT_DRIVES regions resolved OFF and comments stripped, the base's text (902 code lines)
      [PASS] H1 src/machine/am_memory.c: with its AM_EXT_DRIVES regions resolved OFF and comments stripped, the base's text (644 code lines)
      [PASS] H1 tools/refexport/refexport.c: with its AM_EXT_DRIVES regions resolved OFF and comments stripped, the base's text (504 code lines)
      [PASS] H1 tools/refexport/refexport.h: with its AM_EXT_DRIVES regions resolved OFF and comments stripped, the base's text (38 code lines)
      [PASS] H1 tools/refexport/refexport_main.c: with its AM_EXT_DRIVES regions resolved OFF and comments stripped, the base's text (31 code lines)
      [PASS] H2 every AM_EXT_DRIVES branch checked (85) is brace-balanced on its own, or a failure is listed above
      [PASS] H3 src/hal/rpi4/CMakeLists.txt differs from the base by ONE hunk of 7 added lines: the option AMINDS_EXT_DRIVES (OFF) and its definition block, nothing removed
      [PASS] H3 AM_EXT_DRIVES is named under src/hal only in src/hal/rpi4/CMakeLists.txt
    R0570 HUNKS: PASS

=== CS7: releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh on the tree
    === R0541 7.2 (a): the OFF preprocessed identity against 09558f1d plus R0549's, R0551's, R0553's, R0556's, R0555's, R0557's, R0559's, R0562's, R0564's, R0563's and R0565's declared hunks (gcc 14.2.0) ===
      [PASS] CS7: the 14 units of src/machine and the 25 headers of include/aminds preprocess, with AM_CORES undefined, to 09558f1d's text (new files to nothing)

Note: this sweep ran in the work tree WITHOUT the timing lock, while the evidence chain's identity step held it (a procedural slip,
recorded: no timing measurement was running; the checks are text scans and image-size reads, their verdicts do not depend on load).
