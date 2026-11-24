R0571 Gate 0 - research record: External Drives P2, the drives on the board and the configuration on the SD card, proved on the PC, zero sittings

Date: 2026-11-24.
Branch: r0571-gate0, from main at f7e2a83e (R0570's freeze record). Worktree /home/francesco/aminds-build/r0571-gate0-wt.
Tree read: every file:line below was opened at f7e2a83e unless it names another commit. R0568's branch was read at r0568-gate0 = d963011e
(its merge base with main is 74e5a65c, before R0570's merge).
Model in force: Opus 5.5 (claude-opus-5-5), the model this subagent was given. The Gate Model Policy names Sonnet for Gate 0
(docs/guides/CONCURRENT_RELEASE_PROTOCOL.md rules 11, 13): a recorded rule-14 deviation, as R0566, R0569 and R0570 recorded theirs.
Effort: not observable from this session.
Host use: reading only (git, grep, sed, awk) and one web fetch (the FatFs known-problems page, section 13). No build, no host run, so the
timing lock (held by R0568's verify) was not needed. The AHRM corpus (/home/francesco/ahrm_adcd21/txt) was read in place. The ROM and
the ADFs were not opened.
No src/ change. No ADR placed. No board action.
Status: a proposal for Francesco. Architectural Authority (Manifest §6.3): every decision below is his; "proposed" means proposed.
Short name: "External_Drives_Board" is a proposal.

Grades used for every claim:
  [REPO]      the repository's own code, ADRs or records, read at the commit named (file:line given)
  [SRC]       an Authorized Technical Ground Truth passage (AHRM node, quoted or dispositioned)
  [3P-CODE]   the pinned third-party source in third_party/ (FatFs R0.16 + patch 2), read as what the library does
  [VENDOR]    a vendor's published page, secondary (ADR-0060 S4's class), fetched on the date given
  [MODEL]     Kickstart 1.3's code on this project's model (R0570's records), not original-hardware evidence
  [ARITH]     arithmetic on figures cited beside it
  [INF]       an inference, stated as one
  [UNSRC]     not in any source read; stated so it is not mistaken for sourced

======================================================================
0. WHAT P2 IS, EXACTLY AS THE ROADMAP AND R0570'S RECORDS DEFINE IT
======================================================================

0.1 The Roadmap (Aminds_Strategic_Roadmap_v2.4.md, §9B External Drives, the releases table, row P2) [REPO]:
  "The drives on the board and the configuration | the configuration file read before the machine is composed, the boot-order change
  reviewed alone (ADR-0059 amended); the diskette mirror and its write-back per connected drive; the swap in Amiga time per drive
  (ADR-0071 amended; one image never in two drives); the board-hash record naming the profile (ADR-0070 amended) | on the PC: the
  configuration parser, the per-drive I/O and swap units, the boot order's structure checks, the board-hash record replayed on the host;
  0 sittings | medium: the boot order".
  Its Scope's board bullet: "the configuration file on the card, read once at boot before the machine is composed ...; a diskette
  mirror and its write-back per connected drive; the swap in Amiga time per drive (ADR-0071), with a new rule: an image is never in two
  drives at once; the board-hash record naming the profile (ADR-0070)".
  Its model policy: "P2 and P3 run Sonnet unless their own Gate 0 finds new architecture (P2's boot order is the candidate)".

0.2 His words that bind P2 (verbatim in releases/R0570_External_Drives_Profile/docs/roadmap/risposte_roadmap.md) [REPO]:
  - R4 "b: tre (Recommended)"; the option as relayed: "P2 the drives on the board and the configuration, proved on the PC; ... one
    sitting in all; the boot-order change reviewed alone". The option's own text in the draft: "Reason: smaller reviews; the boot-order
    change reviewed alone". Read here as: the boot order is reviewed in a release of its own, not mixed with the menu (P3).
  - "a: solo DF0, gli altri a scelta (Recommended)": DF1-DF3 connected by a configuration on the SD card.
  - M1 "b: dietro un'opzione spenta (Recommended)": the default images byte-identical until P3 (R0570 Gate 0 §8.2 (b): "P2's board
    images under test build it on"). The state file's standing constraint: "the machine change sits behind a build option, off by
    default; P2's board additions too" (EXTERNAL_DRIVES_MILESTONE_STATE.md, Standing constraints).
  - R5 a: the four-boot acceptance, at P3. P2 has no sitting.

0.3 What R0570 hands P2 [REPO]:
  - ADR-0091 D2.4: "How a board image chooses an object is P2's." D1.3 (d): "at P3, the board's hash stream equals its host run
    (ADR-0070)". D6.1: the unit entries (am_machine_disk_insert_unit, _eject_unit, _writes_quiet_unit, am_machine_medium_id_unit;
    include/aminds/am_machine.h:750-766), all under AM_EXT_DRIVES. D8: refexport_xd with --machine-profile and `disk insert [dfN] PATH`
    (tools/refexport/refexport.c:247-260, :466-469).
  - The board option AMINDS_EXT_DRIVES, OFF, AM_EXT_DRIVES on every unit (src/hal/rpi4/CMakeLists.txt:836-841).
  - Questions B1, B2 (R0570 gate0_research.md §14, "P2, put at P2's Gate 0"); research §6.1-6.3, T4, T5, K5, K6.
  - Register rows owned by P2: R-XD-BOOTORDER ("P2 | P2's Gate 1"), R-XD-PERSIST ("P2 | a sitting row that writes to two drives").
  - P3's obligations, which P2 must not take over: 12.9 / R-XD-HOTLOOP (his "b: spostarlo a P3 (Recommended)"); the status-line field for
    twosel and pbon_sel3 (C2-4); the XD banner token above src/hal/rpi4/CMakeLists.txt:479 (N3-6); ADR-0086 Amendment A3 (the tabs, the
    lights, the drive row, "not connected"). P2 must not amend ADR-0086.

0.4 Scope as proposed (all behind AMINDS_EXT_DRIVES, OFF; section 8):
  IN  the configuration's file, grammar, parser (a portable HAL unit with host tests) and its read at a new point before the composition;
      the profile chosen from it and passed to the composition; per-drive medium, mirror, card image, publication and write-through;
      the per-drive swap's mechanism with the one-image rule; the board-hash record's profile line and per-drive [BM]; DF1-DF3's log lines;
      the host tools that read them (board_compare.sh, and refexport_xd if B2 b); the checks the boot order moves; the XD board build made
      to compile (question H1); ADR-0059, ADR-0070, ADR-0071 amended; ADR-0020/0091 annotated; ADR-0084 annotated only if a new mailbox
      caller appears (section 9).
  OUT the menu (tabs, lights, F1-F4, the drive row, "not connected", the outcome table) - P3, ADR-0086 A3; the shipped image's switch -
      P3; any sitting; the machine (src/machine/ is not touched: R0570 delivered it); DF0's power-on diskette (stays the compile-time
      AMINDS_DISK_IMAGE, main.c:1695, unless B2 c); hot-plug (R-XD-HOTPLUG); the gesture's drive (stays DF0's, Roadmap Out of scope).

======================================================================
1. A CORRECTION TO R0570'S FINDING: WHERE THE MACHINE IS COMPOSED
======================================================================

R0570 Gate 0 §6.2 and the register row R-XD-BOOTORDER say: "The board composes the machine at src/hal/rpi4/main.c:3605
(am_machine_init(&g_machine))". Read at f7e2a83e [REPO]:
  - main.c:3605 is kernel_main's boot self-test ("[BOOT] 6 am_machine_init -> ", :3606), followed by a synthetic ROM (:3615-3617) and a
    reset; the machine is SHUT DOWN at main.c:3706 ("The machine is shut down and handed to guest_run, which reinitialises it",
    :3701-3705).
  - The Kickstart stage's machine is composed INSIDE guest_run_kickstart: src/hal/rpi4/guest.c:858 `if (am_machine_init(m) != AM_OK)`,
    then the ROM (:869), the hash image's line attach (:875-883, AMINDS_BOARD_HASH), the reset (:884), the banner, the sinks, the
    presentation log and window, AM_CORES's am_machine_cores_start (:940), and only then on_start (:951-952), which is main.c's
    ks_on_start (:2382), whose first statement is the load stop ks_storage_load (:2385).
  - guest_run_kickstart is called from kernel_main's AMINDS_KICKSTART block at main.c:4387, after am_fb_rpi4_init and
    am_audio_rpi4_init (:4363).
  So the first card access (ks_storage_load's mailbox read-backs at main.c:2013-2016, the as-found dump, am_sd_rpi4_init at :2049) comes
  after guest.c:858's composition, R0570's conclusion holds, but the site that must receive the profile is guest.c:858, in guest.c, not
  main.c:3605. R0570's text and the state file's row are corrected by dated notes at P2's Gate 1 (proposed), not here.

======================================================================
2. WHERE THE CONFIGURATION LIVES AND HOW IT IS READ (B1)
======================================================================

2.1 The candidates.
  C1 A text file in the project's folder on the card, /aminds/drives.txt (name and grammar Gate 1's), read once at boot.
     - The calls: f_open with FA_READ, f_read, f_close, all in ADR-0059 D4's list (docs/adr/0059-sd-storage-path.md, D4) [REPO]. The open
       can reuse am_storage_rpi4.c's open_read() (:588-591, the one FA_READ site) and close_file() (:598) [REPO]; the read needs a loop
       of its own unless the medium's loop is generalised (the medium's load reads exactly AM_DISK_MEDIUM_BYTES, :828-840) [REPO].
     - tests/check_fatfs_call_sites.sh clause 5 counts each call ("f_read 1 the load's one-cluster-at-a-time loop") [REPO]: a second
       f_read site changes the count, and ADR-0060's register row "CVE-2026-6686 / 6688 caller obligations (S3.7) ... trigger: any new
       f_* call site or directory-listing code" fires (docs/adr/0060-...md:424) [REPO]. 6686 concerns f_lseek past EOF and 6688 a long
       name copied out of FILINFO (ADR-0060 :155-156) [REPO]; a bounded f_read of a small file opened FA_READ touches neither [INF].
       The known-problems page was read for this Gate 0 (section 13): no entry after 2026-07-10.
     - ADR-0059 D6 ("/aminds/disks/ ... spelled once") is amended: a second path, spelled once, beside AM_STORAGE_DIR
       (am_storage_rpi4.c:44) [REPO].
     - The file sits OUTSIDE /aminds/disks/, so the catalogue's walk never sees it (the walk lists AM_STORAGE_DIR only, :698; its filter
       takes only names ending ".adf", main.c ks_catalog_entry) [REPO].
     - It survives a kernel delivery: his delivery folders hold the kernel, a config.txt and SHA256SUMS
       (/home/francesco/aminds-target-images/kernel8-r0569-shipped/, listed this session) [REPO-adjacent: the delivery directory].
  C2 Marker directories (/aminds/df1/ ...): f_opendir is counted once (am_storage_list, check_fatfs_call_sites.sh clause 5) and a
     presence test needs a second f_opendir or a walk of /aminds/ [REPO]. Says only "connected"; cannot name a diskette (B2 b
     impossible); an empty directory left by mistake connects a drive [INF].
  C3 The Pi firmware's config.txt.
     - It is the firmware's file; how the firmware treats a key it does not know is in no source read for this record [UNSRC].
     - It is the REPOSITORY's file: every delivered kernel folder carries "a config.txt that is the repo's src/hal/rpi4/config.txt with
       only kernel=kernel8.img changed" (the delivery rule; src/hal/rpi4/config.txt) [REPO]. A drive choice written there would be
       overwritten by every new kernel folder he copies, or would have to become a build input. This is the decisive cost.
     - It lives at the card's root, outside /aminds/; reading it is a path outside the storage unit's directory rule (am_storage_rpi4.c
       :780, "The caller names a file in AM_STORAGE_DIR, never a path") [REPO].
  C4 (considered, not proposed) The firmware's command line (cmdline.txt) through the mailbox's "get command line" property tag or the
     device tree's /chosen node. No such call or parser exists in the repository (grep for 0x00050001 and cmdline: none) [REPO]; the tag
     is not documented in any admitted source in the repository [UNSRC]; the file is the firmware's, as in C3.
  C5 (not a candidate) A build option: not "on the card" (his "a: solo DF0, gli altri a scelta"); it remains what research and hash
     images may use.

2.2 The grammar proposed for C1 (Gate 1 writes it; here so B1 and B2 can be judged):
     # comment lines and blank lines ignored
     external 1                 (0..3; the profile object a500_pal, _df1, _df1_df2, _df1_df3; ADR-0091 D2.2)
     df1 <catalogue name>       (only if B2 b or c; one line per drive; names as the catalogue holds them)
  - Read once, bounded (a few KiB, a constant Gate 1 states), ASCII; the parser is a portable HAL unit (src/hal/, no FatFs, no UART:
    bytes in, a result struct out), host-tested like am_disk_select and am_disk_swap [REPO precedent: include/aminds/am_disk_swap.h,
    "it calls nothing"].
  - Absent, unreadable, empty, malformed or out of range -> the DF0-only profile (am_machine_profile_a500_pal) and ONE printed line
    naming the file and the reason (and the line number); never a halt, as the load stop never halts (main.c:1984-1989, "Halting would
    make a card fault an unbootable image") [REPO].
  - A card error (the SD fails to initialise) -> the DF0-only profile and the existing "sd: init refused" line (ks_sd_error) [REPO].
  - The result is printed once before the first step (section 6.1), and it is a function of the file's bytes alone (§4.4: "Given the
    same: machine profile; system software; configuration; input sequence") [REPO, Manifest v2.2 §4.4].

2.3 Proposed: C1. Question B1 (section 15).

======================================================================
3. A DISKETTE PER DRIVE AT POWER-ON (B2)
======================================================================

  - Today DF0's power-on diskette is the compile-time name AM_KS_DISK_IMAGE = AMINDS_DISK_IMAGE (main.c:1695), loaded and inserted in
    ks_storage_load (:2096, :2123/:2132) [REPO].
  - The host already runs the case: R0570's Kickstart record, profile a500_pal_df1 with Eon B in DF1 at power-on: "CHNG* cleared at
    field 486; ... track reads 1" (releases/R0570_External_Drives_Profile/docs/gate3/kickstart_record.md:16, :103-106) [MODEL]. What
    Kickstart 1.3 does with a diskette in DF1 and none in DF0 was not run and is not sourced (the AHRM sweep, section 13, has no
    boot-drive sentence) [UNSRC]; it is not needed by either option.
  - Why it matters for the acceptance: the board-hash images refuse a swap (ADR-0070 D1; ADR-0086 D8.3) [REPO], so in P3's boot 4 (the
    DF1 board-hash row, the only check ADR-0091 D1.3 (d) gives DF1) DF1 can hold a diskette ONLY if it is there at power-on. With B2 a
    that row compares an empty DF1 (identification, polling, 50 steps: kickstart_record.md:81) [MODEL]; with B2 b it also compares a
    mount and its reads.
  - What B2 b costs: a lookup per named drive at boot in the catalogue (as DF0's, main.c:2110, am_disk_select_set_current, exact match)
    [REPO]; the one-image rule at boot (section 5.3); a [BM] line per drive in the hash image (section 6); refexport_xd needs a power-on
    medium per unit (today it has --adf for DF0 only, refexport.c:515; refexport_main.c:28) and board_compare.sh one ADF per drive
    (today `CAPTURE ROM ADF`, tools/board_compare.sh:3) [REPO]. The host already supports a script `disk insert df1 PATH`
    (refexport.c:247-298), but a script event is applied at a field boundary after the first step, not before it as the board's
    power-on insert is [REPO: refexport.c:515 inserts before the loop; INF on the consequence], so a power-on option is needed, not a
    script line.
  - B2 c (DF0 named by the file too) would change DF0's power-on path, the one the shipped image and the board Oracle use; under M1 b it
    could only live behind the option, and it opens a second way to name DF0's diskette beside AMINDS_DISK_IMAGE [INF].

======================================================================
4. THE BOOT-ORDER CHANGE (R-XD-BOOTORDER), AND ITS RISKS
======================================================================

4.1 Why it is needed. ADR-0020 D1: "a read-only descriptor ... the machine holds a pointer to it" (docs/adr/0020-machine-profiles.md
  :52-56) [REPO]; ADR-0091 D2.1: ext_drives "CONTROLS the wiring of DF1..DF(ext_drives) at am_machine_init_with_profile" [REPO]. The
  profile must be known at guest.c:858. Today the card is first read at main.c:2013, inside on_start, after it (section 1).

4.2 The alternatives.
  O1 (proposed) Split the load stop in two, under AM_EXT_DRIVES only:
     (i)  BEFORE the composition, in kernel_main's AMINDS_KICKSTART block between the sinks' init (:4363) and guest_run_kickstart
          (:4387): the mailbox read-backs, the as-found dump, am_sd_rpi4_init, and the configuration's read and parse; the result is the
          profile pointer;
     (ii) guest_run_kickstart gains the profile (a parameter, guest.h:141; guest.c:858 becomes am_machine_init_with_profile under
          AM_EXT_DRIVES; without it the line is today's);
     (iii) the rest of the load stop stays in ks_on_start where it is: am_disk_io_init per drive, the swap unit, the catalogue walk and
          sort, the loads and the inserts (between the reset and the first step, as ADR-0061 D6 requires of every caller and as the
          comment at main.c:2104-2105 states) [REPO].
     Reasons: the smallest move (only what the composition needs moves); the inserts stay where ADR-0059 D3 and ADR-0061 D6 put them;
     the catalogue, the sort and the DF0 load and their checks (check_component_observation.sh R10 (i), (r); check_board_hash.sh (10);
     check_rpi4_boot_image.sh's "the load runs inside ks_on_start BEFORE gov_prime()") keep their objects [REPO].
  O2 Move the whole load stop (catalogue, loads) before the composition, only the inserts in on_start. More moves; the loaded medium
     would sit through am_machine_init and the reset, which ADR-0059 D3.3 gives as a reason for the current place ("So the loaded bytes
     do not pass through the machine's init or reset") [REPO]; no gain for B2 (the lookup works in ks_on_start too).
  O3 Compose with DF0 only, read the card in on_start, then shut down and recompose. Rejected: ADR-0020 D1 (no setter; the pointer is
     fixed) and guest.c:935-937 "after a SUCCESSFUL start the stage never calls am_machine_shutdown" (AM_CORES, ADR-0081 A-Q1 (xlvi))
     [REPO].
  O4 Read the card in kernel_main's self-test region (before :3605): earlier than needed, before the wait hooks are installed on the
     bench path (install_wait_hooks at :4141, after the self-test) [REPO]; the SD driver's polls must call its wait hook (ADR-0059 D3.2)
     [REPO]. Rejected.

4.3 What O1 keeps true (each to be shown at Gate 3 by a structure check, not argued).
  - ADR-0059 D3's definition: "a stop point is an interval in which no colour clocks advance and the card is read or written" - before
    the composition no machine exists, so the definition holds [REPO; INF that the definition covers a pre-composition stop]. D3.3's
    placement text ("The load stop runs inside the stage's on_start callback") is amended for XD images: a first card stop before the
    composition.
  - The wait hooks are installed before it on both boot paths (main.c:3968, :4141; install_wait_hooks :865-870, which sets
    am_sd_rpi4_set_wait_hook) [REPO].
  - The mailbox: ks_storage_load's read-backs are mailbox calls (main.c:2010-2016) and the flip core closes core 0's mailbox in fc_start,
    which runs in ks_on_start "after every call that reaches the mailbox" (main.c:2407) [REPO]. A read before guest_run_kickstart is
    earlier still, so the handover's rule holds [INF]. But tests/check_flip_mbox.sh M2 pins the exact set of mailbox callers outside
    am_fb_rpi4.c (P2_CALLERS) and M3 the boot-time ones (BOOT) [REPO]: a NEW function calling the mailbox fails M2 unless the list is
    amended - and R0568 rewrites exactly those lines (section 9). Proposed: the pre-composition half keeps the existing name
    ks_storage_load (already in P2_CALLERS and BOOT), and the post-composition half takes a new name that makes no mailbox call; Gate 1
    confirms the spelling. ADR-0084 D3.5's caller list then needs no annotation [INF, to be confirmed by running M2-M3 at Gate 3].
  - The audio: am_audio_rpi4_init has run (:4363); the governor is primed only after on_start (ks_on_start, gov_prime) [REPO]. Today the
    SD bring-up also runs before the prime, inside on_start; moving it before guest_run_kickstart moves it earlier in the same
    no-producer interval, so the audio sees the same starvation hold as today's load stop [INF; ADR-0059 D3.1-D3.2].
  - The cores: am_machine_cores_start runs at guest.c:940, after the composition and before on_start [REPO]; the read in O1 (i) precedes
    both. Core 1's descriptors are filled before the release by address-of only (main.c:3580-3586) and do not depend on the profile;
    am_machine_t carries ext[3] in every XD build whatever the profile (include/aminds/am_machine.h:147-155) [REPO].
  - The hash image: the line attach (guest.c:875-883) and the reset are after the composition and unchanged [REPO].
  - The default images: every line of O1 is under AM_EXT_DRIVES, so they are byte-identical (section 8).

4.4 Risks (K-items).
  K1 The board's initialisation is the most fragile code on the board (SD, mailbox, cores release) (R0570 K5) [REPO]. O1 moves the SD
     bring-up across am_fb_rpi4_init's mailbox traffic and before the stage's prints; no host test can run the EMMC2 [INF]. The first
     board boot of the XD image is P3's sitting; a failure there returns P2's code to Gate 1, not P3's.
  K2 Text-reading checks see both #ifdef branches (check_flip_mbox.sh resolves AM_CORES* and AMINDS_VSYNC_ALIGN only: its RESOLVED
     pattern) [REPO]. Every check that counts call sites in main.c (check_component_observation.sh R10 (i): "am_disk_io_load( occurs
     ... want 2"; R10 (r); check_board_hash.sh (10); check_rpi4_boot_image.sh (a); check_fatfs_call_sites.sh (5)) must be given an XD
     view or amended; the cost is in the checks, not in the code. Putting the per-drive code in its own board file (compiled only with
     the option) shrinks the #ifdef surface in main.c [INF; a Gate 1 choice].
  K3 The printed stop durations change meaning: ks_storage_load's stop_start_us is taken at its first statement (main.c:2002-2005), so
     with the split the "sd:" stop and the load stop are printed separately [REPO; INF on the print].
  K4 Boot time: the SD bring-up moves earlier (no net change) and boot.S's bss_clear_loop zeroes about 8 MB more (section 5.2); its time
     is unmeasured (R-XD-BOOTTIME) [INF].
  K5 With the option OFF the boot is today's; with it ON and no /aminds/drives.txt the profile is a500_pal, but the image is not
     today's (the stop split, the .bss) - that image is what P3 ships, and its rule L is P3's reading [REPO: Roadmap acceptance].

======================================================================
5. PER-DRIVE MEDIUM, MIRROR, WRITE-BACK AND SWAP
======================================================================

5.1 What exists, once (DF0) [REPO]:
  g_disk_medium (main.c:1742), g_sd (:1743), g_disk_io (:1823), g_swap, g_df0_drive (:1834; ADR-0086 D7.6's drive word, P3's to
  generalise); am_disk_io's machine half calls am_machine_disk_insert / _eject (am_disk_io.c:95, :123, :133), unit-less; ks_field's
  boundary order (ADR-0068 A2.D4): the port boundary, the swap, then am_disk_io_publish and the host half's persist (am_disk_io.h, "THE
  BOUNDARY ORDER"); ks_persist (main.c:2860), ks_disk_swap (:2904), ks_swap_boundary (:3011), ks_field (:3276).

5.2 Per drive, proposed:
  - One am_disk_medium_t and one am_disk_io_t per connected drive (statics for DF1-DF3, the board has no allocator: ADR-0060 S2 fit 1,
    "They use no allocator") [REPO]; am_disk_io gains a unit (a [machine] member set at wiring) and calls the _unit entries under
    AM_EXT_DRIVES; DF0's calls stay the unit-less ones (ADR-0091 D6.1, "The unit-less entries mean DF0") [REPO].
  - Publication and write-through per drive, in unit order, at every field boundary, each under ADR-0068 A2's G1-G9 unchanged (question
    W1 for the case of two drives written in the same field).
  - THE MEMORY [ARITH on include/aminds/am_disk_io.h and am_disk_medium.h, LP64 alignment]:
      am_disk_io_t     1,816,440 B (mirror 901,120 + card_img 901,120 + pub_gen 7,040 + card_gen 7,040 + 120 B of words and padding)
      am_disk_medium_t   901,124 B (bytes 901,120 + generation 4)
      per drive        2,717,564 B (about 2.72 MB, 2.59 MiB); for DF1-DF3 8,152,692 B; the swap unit (if per drive) about 40 B more.
    The figure is checked against R0569's ELF map: g_disk_medium at 0x3734f0, g_disk_io at 0x44f500 (0xDC010 = 901,136 = 901,124 plus
    alignment) and the next object `g` at 0x60ac78 (0x1BB778 = 1,816,440) (releases/R0569_Disk_Menu_Long_Names/docs/gate3_record.md
    :47-49) [REPO]. The statics exist in every XD image whatever the profile (no allocator), so an XD image with the DF0 profile carries
    them too [INF].
  - THE .bss BOUND, A FINDING. tools/check_rpi4_boot_image.sh:196-201 bounds .bss at BSS_MAX = 8,388,608 + sizeof(g_machine) -
    1,486,096 ("a sanity bound") [REPO]. The shipped F image: g_machine 5,060,736, BSS_MAX 11,963,248; .bss 10,248,224 at R0565
    (R0565 gate5_freeze.md:26) plus R0569's 49,152 = 10,297,376 [ARITH; no build since]. An XD F image with DF1-DF3's statics:
    g_machine 5,099,392 (R0570 hotloop_record.md), BSS_MAX 12,001,904, .bss about 10,297,376 + 38,656 + 8,152,692 = 18,488,724
    [ARITH] - it FAILS the check by about 6.5 MB; even one extra drive (+2.72 MB) fails it. The bound must be restated for XD images (P2's
    change to the check, proposed: the bound derived from the drives' statics as it is derived from g_machine today). The hard limit,
    _stack_top < 0x10000000 (check_rpi4_boot_image.sh:227), holds with a wide margin [ARITH]. kernel8.img does not grow (.bss is NOLOAD,
    link.ld) [REPO]. Every .bss object after the new statics moves; that is data placement (ADR-0086 A2.4's reading of
    check_cck_structure.sh), P3's rule L reading [REPO].

5.3 One image never in two drives (the Roadmap's new rule).
  - Why: two drives holding one card file would be two writers of the same sectors from two mirrors (R0570 K6) [INF]; a physical
    diskette cannot be in two drives [INF, no source needed or found].
  - "The same image" is not "the same catalogue name": FatFs compares long names case-insensitively (third_party/fatfs/ff.c:1905,
    cmp_lfn, :1921 `ff_wtoupper(chr) != ff_wtoupper(lfnbuf[ni++])`) [3P-CODE], and DF0's power-on name is a compile-time string that
    may differ in case from its catalogue entry (ADR-0086 D7.6's FOREIGN case; "case-insensitive lookup was considered and not taken")
    [REPO]. So "Wb13_1.adf" and "WB13_1.ADF" open one file.
  - Proposed identity (Gate 1 to decide): the file's first data cluster, which am_storage_load can report after its f_open
    (FFOBJID.sclust, third_party/fatfs/ff.h:200, "Object data cluster") [3P-CODE]; on a consistent FAT volume one cluster starts one
    chain [INF; an inconsistent, cross-linked volume defeats it: register row R-XD-SAMEFILE]. Alternative: ASCII case-folded names
    (misses non-ASCII CP437 folding, FF_CODE_PAGE 437, ffconf.h:104 [3P-CODE]; ADR-0086 D7.6 refused a second copy of ff_wtoupper).
  - Where it is enforced in P2: at boot (B2 b/c: a drive whose named image is already in a lower-numbered drive stays empty, with a
    print), and in the per-drive swap path BEFORE ks_disk_swap is called, so ks_disk_swap's body and its outcome set (am_dm_outcome_t,
    ADR-0086 D7.2's table) are not changed in P2. The menu's outcome name and status text for it are P3's (ADR-0086 A3). The gesture
    stays DF0's; with an image in DF1 it can meet that image in its cycle (question S2).

5.4 Swaps per drive under ADR-0071 [REPO: docs/adr/0071-disk-swap-in-amiga-time.md D1-D12]:
  - Kept per drive: D1 (eject at the request's boundary, insert N later, the drive empty between), D2 (N = 100 fields, the floor 26),
    D3 (the order eject -> persist -> refusal if sectors outstanding -> load -> arm), D4, D5's outcomes, D6 (a request during the
    interval refused, not queued), D7 (/KBRST during the interval), D8 (what the guest observes, per drive: the sense lines are shared,
    so what the guest sees of DF1's swap is what DF1 puts on them while selected, ADR-0091 D4), D9 (G1-G9 per drive), D10 (the lines
    carry the field), D11 (the countdown unit calls nothing).
  - New: the target unit; the one-image rule (5.3); whether one countdown serves the machine or one per drive (question S1, which R0570
    listed as P3's I5; it is asked here because the Roadmap puts "the swap in Amiga time per drive" in P2).
  - Requesters in P2: none on the board for DF1-DF3. The gesture is DF0's (Roadmap Out of scope) and the menu's tabs are P3's. P2's
    per-drive swap is therefore proved on the host only (5.6); P3 wires the menu to it.
  - The hash image keeps refusing every swap, for every drive (ADR-0070 D1; R-0070-SWAP unchanged) [REPO].

5.5 Write-back cost (R-XD-PERSIST). ADR-0059 A2-W4: "A single-sector write-through costs 35 ms, against a 41 ms audio queue" [REPO].
  With two drives committed in the same field the stops add (about 70 ms, ks_persist re-anchors the governor when a stop exceeds one
  field, main.c:2864) [ARITH; INF]. How often two drives commit in one field is unmeasured (a DiskCopy reads one drive and writes another;
  two writes in one field need two writers) [INF]. Question W1.
  *(DATED CORRECTION 2026-11-24, R0571 Gate 2 attempt 1, B-1: the 35 ms and "about 70 ms" above are ADR-0059 A2-W4's pre-A3 figures. After ADR-0059 A3 (one commit = one block write by LBA, A3.2 (1)) the board read every later commit at 2,677-2,727 us and the FIRST commit after the card has been idle at 333,018 us and 181,042 us, wt_long_stops=4 (PLATFORM_INPUT_MILESTONE_STATE.md:296-297). So two commits in one field cost about 5.4 ms, inside one field; the risk is the long first stop after idle, 181-333 ms, which is the card's or each file's: UNSOURCED which. W1 is re-presented to him with this cost (docs/gate1/ratifica.txt). Fixed, not worked around.)*

5.6 What the host proves for 5.2-5.5 (no sitting):
  - am_disk_io with a unit: R0525's harness pattern (a fake card), four instances, G1-G9 per drive, the lend per drive, DF0's behaviour
    byte-identical to today's under the XD build.
  - The swap per drive: R0529's T-SEQ method (the board's own driver text extracted verbatim, a fake card, the real machine: the eject at
    F and the insert at F+N per unit; the refusals; /KBRST in the interval; the one-image refusal; nothing written while empty), on
    aminds_machine_xd [REPO precedent: ADR-0071 D12].
  - The memory: the .bss of the XD board build read by nm (the restated bound of 5.2).

======================================================================
6. THE BOARD-HASH RECORD AND THE LOG LINES (DRIVE NUMBERS)
======================================================================

6.1 Today [REPO]:
  - The banner carries `board-hash=on id=<build id>` (main.c:3537); its configuration tokens are build-time (_img_cfg,
    src/hal/rpi4/CMakeLists.txt:372-426), so it cannot name a profile chosen from the card at run time [INF].
  - `[BM] medium_id=<16 hex> insert_us=<n>` once, DF0's, from am_machine_medium_id (main.c:2114-2129; ADR-0070 D4).
  - board_compare.sh reads the banner's id, the ROM prefix, the FIRST `[BM] medium_id=` line (tools/board_compare.sh:359, `grep -a -m1
    '^\[BM\] medium_id='`), and replays with REFEXPORT_NEW (default build/refexport_new, :94) given --rom, --adf, --script (:435).
  - The exporter's grammar: `F[:L] disk insert [dfN] PATH` exists in refexport_xd (refexport.c:247-248; ADR-0091 D8.2), unused on the
    board because the hash image refuses swaps.
  - The swap's and the menu's lines (`[R0529] eject at field F`, `[R0529] insert at field F+N: <name> ...`, `[R0564] ...`) name no
    drive; `sd: inserted df0 generation=` (main.c:2141) already names DF0 [REPO].

6.2 Proposed (ADR-0070 amended; the precedent is ADR-0091 D8.2: "The log line is today's for DF0 and names the unit otherwise"):
  - DF0's lines stay byte for byte; every DF1-DF3 line names its unit (`[R0529] df1 eject at field F` or similar, spelling Gate 1's).
  - One new line before the first step in XD images: the configuration's result and the profile, e.g. `[XD] profile=a500_pal_df1 from
    /aminds/drives.txt` (or `from default: <reason>`).
  - In the XD hash image, one `[BM] dfN medium_id=... insert_us=...` per extra drive with a power-on diskette (B2 b); DF0's `[BM]`
    line unchanged and first, so board_compare.sh's -m1 match still finds DF0's [REPO: the regex requires "medium_id=" right after
    "[BM] "; INF that a "dfN" token after "[BM] " is not matched by it].
  - board_compare.sh: a capture with an `[XD]` line is replayed by refexport_xd with --machine-profile and one ADF per drive that held
    one at power-on, each checked against its `[BM]` line; a capture without one is read exactly as today (the R0542 precedent: "every
    earlier capture takes no new step and prints exactly what it printed", board_compare.sh:31-33).
    *(DATED CORRECTION 2026-11-24, R0571 Gate 2 attempt 1, B-2: the sentence is at board_compare.sh:35-38, not :31-33. Fixed, not worked around.)*
  - With B2 a the XD hash image carries no DF1 [BM] and refexport_xd needs no new option.

6.3 The host proof that stands in for the board: R0522's T3 method (releases/R0522_Board_Hash/tests/host/test_board_method.c: a harness
  driving the machine as the board's loop does, the drain into a buffer, the tool's path) on aminds_machine_xd with the DF1 profile, its
  output fed to board_compare.sh: PASS; a wrong profile in the `[XD]` line, a DF1 ADF that does not match its `[BM]`, and a capture with
  no `[XD]` line on an XD build each give the stated REFUSED; the DF0-profile capture compares as today's. The board's own stream is P3's
  boot 4.

======================================================================
7. THE HOST PROOF THAT STANDS IN FOR A SITTING (summary)
======================================================================

  H1 the configuration parser: every accepted form, every refusal, the bounds, the default, on the host (a portable unit).
  H2 the boot order: structure checks that, in the XD view, the configuration's read precedes guest_run_kickstart, the profile reaches
     guest.c's composition, the inserts follow the reset and precede the first step, fc_start still follows every mailbox call
     (check_flip_mbox.sh M4), the FatFs call list and counts (check_fatfs_call_sites.sh) and the wait-hook order hold; in the default
     view, today's checks unchanged.
  H3 the per-drive disk I/O and write-through (5.6).
  H4 the swap per drive and the one-image rule (5.6).
  H5 the board-hash record replayed on the host (6.3).
  H6 the identity: the default images (F, H, the boot kernel) cmp-identical at B and R, the host binaries identical after
     `objcopy --strip-debug -R .note.gnu.build-id` (ADR-0091 D3.2's differential method, by citation) [REPO].
  H7 the XD board build compiles (F plus -DAMINDS_EXT_DRIVES=ON) and passes check_rpi4_boot_image.sh with the restated .bss bound
     (question H1 for what else it records).
  H8 the full verify on a clean clone, under the lock.
  What the PC cannot decide, left to P3's sitting: the SD's bring-up at the new point on the real EMMC2; the read of his card's file;
  the boot time; the data placement's effect on rule L; a write-back to two drives on the card (R-XD-PERSIST).

======================================================================
8. WHAT STAYS BEHIND THE OPTION (M1 b)
======================================================================

  - Every P2 line in src/hal/rpi4/main.c, guest.c, guest.h and any new board file is under AM_EXT_DRIVES (defined only when
    AMINDS_EXT_DRIVES=ON, src/hal/rpi4/CMakeLists.txt:838-841) [REPO]. A new portable unit (the parser; am_disk_io's unit member) is
    either compiled only with the option or, if it is in every image, must leave the default images cmp-identical; Gate 1 chooses (the
    am_disk_io member is under AM_EXT_DRIVES so the [published]/[host] layout and check_component_observation.sh's tags do not move in
    a default image) [INF].
  - Tools (board_compare.sh, refexport_xd) change only in paths an `[XD]` capture or the XD exporter reaches; refexport and
    refexport_new byte-identical after strip (H6).
  - With the option OFF a card's /aminds/drives.txt is IGNORED, silently: the shipped image prints nothing about it until P3 switches
    the option on (a print would break byte identity) (register row R-XD-CFGOFF).
  - P2 does not ship: the shipped image stays kernel8-r0569-shipped.img; nothing is delivered.

======================================================================
9. THE OVERLAP WITH R0568 AND THE INTEGRATION ORDER
======================================================================

9.1 R0568 at d963011e, diff from its merge base 74e5a65c [REPO, git diff --stat]: src/hal/rpi4/main.c (+15), guest.c (+9),
  am_fb_rpi4.c/.h (+1/-1 each), mmu.c (+3/-3), smp_entry.S (+6), src/hal/rpi4/CMakeLists.txt (+39), CMakeLists.txt (+58), ten new
  usb_* / smp_usb_* files, tools/check_rpi4_driver_syntax.sh (+10), tests/check_flip_mbox.sh (+98/-), check_cores_default.sh (+17),
  check_cores_board_structure.sh, check_smp_release.sh, check_usb_worker.sh, usb_worker_scan.py, r0542_frozen_view.py; ADRs 0034, 0074,
  0075, 0079, 0081, 0084, 0088, 0089, 0090 (git diff --name-only).

9.2 The regions, R0568's hunks against P2's proposed ones (line numbers at f7e2a83e for P2; R0568's from its hunk headers):
  file                                   R0568                                              P2 (proposed)                                   verdict
  src/hal/rpi4/main.c                    includes (:34-40); ks_on_status (:2499-2505);      size asserts :241-262 (XD arm, H1); disk         same file, disjoint,
                                         kernel_main descriptors before the release         statics :1742-1835; ks_storage_load :1990-2144;  none adjacent
                                         (:3568-3580); usb_boot_run before marker 5         ks_on_start :2382-2410; ks_persist :2860;
                                         (:3599-3615)                                       ks_disk_swap :2904-; ks_swap_boundary :3011-;
                                                                                            ks_field :3276-; KICKSTART block :4347-4392;
                                                                                            [BM] :2114-2129
  src/hal/rpi4/guest.c                   include (:29-34); after the status line            guest_run_kickstart's signature :831-839 and     disjoint
                                         (:1367-1377)                                       the composition :858
  src/hal/rpi4/guest.h                   -                                                  :141 (the signature)                            disjoint
  src/hal/rpi4/CMakeLists.txt            option (:328); _img_cfg (:440); refusals and       a source in the XD block (:836-841 on main),     ADJACENT on main:
                                         definition after :832; sources (:981)              if any                                          R0568's after-:832 hunk
                                                                                                                                            meets R0570's block
  CMakeLists.txt (root)                  verify entries at :3748, :4937                     P2's tests appended after R0570's (:5195 area)   disjoint if declared
  tests/check_flip_mbox.sh               P2_CALLERS and BOOT (:68-70), VIEWS                none, if the mailbox calls stay in               OVERLAP only if P2
                                                                                            ks_storage_load (4.3); else the same lines       adds a mailbox caller
  docs/adr/0084-flip-core.md             D3.5's caller list annotated                       none, under the same condition                  as above
  tests/check_cores_default.sh           TERMS (:84), EXEMPT (:432)                         CD4 (:392-401), the size literals (H1)           disjoint
  tools/check_rpi4_driver_syntax.sh      +10 at :117 (the USB units)                        an XD syntax line, if any                       adjacent if appended
  tools/check_rpi4_boot_image.sh         -                                                  the .bss bound (:196-201)                       disjoint
  src/hal/am_disk_io.c/.h, am_disk_swap, -                                                  the unit                                        P2 only
  am_storage_rpi4.c, board_compare.sh,
  refexport_xd, ADR-0059/0070/0071
  ADR-0086                               - (its P4 amends it later)                         NOT touched by P2                               -
  Mailbox at run time: R0568's only new caller is usb0_prop, init-time, from usb_boot_run before marker 5 (its check_flip_mbox.sh M9
  (c), as amended on its branch) [REPO]; P2's read is init-time on core 0 too, later (after am_fb_rpi4_init) and before fc_start
  [INF]. Core 3's USB worker makes no mailbox call (its M9 (f)) [REPO].
  The images: R0568 refuses AMINDS_USB_HOST with AMINDS_BOARD_HASH (its R0568-4) [REPO]; the XD option is orthogonal to it.

9.3 The order, proposed. R0568 is in its Gate 3; P2 is at Gate 0 and cannot overtake it. Rule 4 (CONCURRENT_RELEASE_PROTOCOL.md):
  integrate and freeze serially. So: R0568 lands first; P2's Gate 3 is cut on main after R0568's freeze-merge, and its declared regions
  (9.2) are re-checked against R0568's final text before P2's code is written (rule 4's "re-run the pairwise disjointness check").
  Neither builds on the other's unfrozen artifacts: P2 builds on R0570 (frozen) [REPO]. Rule 2's single-milestone boundary is superseded
  for these milestones by his R3 a, "in parallelo ora" (Roadmap v2.4 §9B) [REPO]. The Roadmap's "the second to land re-reads rule L on
  an image carrying both" binds the ADR-0086 amenders (P3 and Native USB's P4); P2 changes no default image, so no rule-L reading is
  owed at P2 [REPO; INF]. For the integrator, not P2: R0568's src/hal/rpi4/CMakeLists.txt hunk after :832 was cut before R0570's block
  at :836-841 existed and will meet it at R0568's own merge [REPO].

======================================================================
10. REGISTER ROWS (proposed; owners and triggers his to confirm)
======================================================================

  R-XD-BOOTORDER (carried, owner P2): restated - the composition is guest.c:858, not main.c:3605 (section 1); closes at P2's Gate 3 with
                 H2's checks; its board half (the real EMMC2 at the new point) is read at P3's sitting.
  R-XD-PERSIST   (carried): owner P2 -> proposed P3 (its trigger, "a sitting row that writes to two drives", can only fire at a sitting);
                 W1 decides the policy it measures.
  R-XD-BSS       (new) the XD image's .bss grows by about 8.15 MB (three drives' statics) and fails check_rpi4_boot_image.sh's sanity
                 bound as written (5.2); P2 restates the bound; every later .bss object moves (data placement; P3's rule L). Owner P2
                 (the bound), P3 (the reading). Trigger: P2's Gate 3.
  R-XD-SAMEFILE  (new) "one image" is decided by the file's first cluster (or the folded name, Gate 1); a cross-linked (inconsistent)
                 volume defeats it; FatFs's own case folding is not copied. Owner Francesco. Trigger: a refusal or a missed duplicate
                 seen on his card.
  R-XD-CFGOFF    (new) until P3 switches the option on, the shipped image ignores /aminds/drives.txt silently. Owner P3. Trigger: P3's
                 freeze (closes).
  R-XD-FATFS     (new) a new f_read call site fires ADR-0060's CVE row; the known-problems page read 2026-11-24 (section 13): no entry
                 after 2026-07-10. Owner P2. Trigger: re-read before P2's freeze.
  R-XD-BOOTTIME  (new) the boot's time with the SD bring-up moved and about 8 MB more .bss to clear: unmeasured. Owner P3. Trigger: P3's
                 sitting (boot 1's capture carries the timestamps).
  R-XD-NOREQ     (new) in P2 no board requester can swap DF1-DF3 (the gesture is DF0's, the menu P3's): the per-drive swap is proved on
                 the host only until P3. Owner P3. Trigger: P3's Gate 3.
  Rows read, not re-homed: R-0070-SWAP (ADR-0070; the hash image refuses swaps on every drive), R-XD-HOTPLUG (stands: the configuration
  takes a reboot), R-XD-HOTLOOP (P3's; H1 asks only what P2 records), R-DM-WPROT (unaffected), A2-W4 (ADR-0059; the 35 ms commit).
  *(DATED CORRECTION 2026-11-24, Gate 2 B-1: A2-W4's 35 ms is the pre-A3 path; the current figures are those of the note in 5.5. Fixed, not worked around.)*

======================================================================
11. GENUINELY NEW ARCHITECTURE? (for the model-policy decision, rule 13)
======================================================================

  - The finding: YES, narrowly, in one place. For the first time the board chooses the machine's profile at run time, from a file read
    at a stop placed outside the stage, before the composition: a new stop position in the initialisation (ADR-0059 D3's placement), a
    new input into the composition (guest_run_kickstart's signature), the first runtime configuration input of the board (Manifest §4.4's
    "configuration"). The Roadmap names it "the candidate".
  - Established patterns elsewhere: am_disk_io and am_disk_swap instantiated per drive (ADR-0068 A2, ADR-0071), a portable parser unit
    with host tests (am_disk_select, am_disk_swap), log and hash-record extensions keeping old captures readable (R0542's board_compare
    precedent), the XD exporter (R0570).
  - Consequence under rule 13 (the coordinating session's decision, as R0570's M2 was): Gates 2 and 3 on Opus, Gates 0, 1, 5 on Sonnet;
    Gate 2 a blind review in which the boot order is read as its own item (his R4 b's "reviewed alone"). Rule 3: a singleton release.
    The alternative (Sonnet throughout, the boot order's risk carried to Gate 4) is recorded, not proposed.

======================================================================
12. ADR CLAUSES TOUCHED (Gate 1 drafts; none placed here)
======================================================================

  ADR-0059: D3 (a first card stop before the composition, XD images), D6 (a second path, spelled once), D4's list unchanged in names
            (its counts in the check), A2/A3 per drive (G1-G9 per drive; W1). An amendment (A4).
  ADR-0070: D1 (the refusal applies to every drive), D4 (the `[XD]` line; `[BM] dfN`), D6 (board_compare.sh with a profile and an ADF
            per drive). An amendment (A2; A1 is R0524's).
  ADR-0071: D1-D11 per drive; the one-image rule; S1's answer; D10's lines with a unit. An amendment (A1).
  ADR-0068 A2: the unit member of am_disk_io (annotation, if the member is added).
  ADR-0020 / ADR-0091 D2.4: annotated (how a board image chooses its object).
  ADR-0084 D3.5: only if a new mailbox caller appears (9.2).
  ADR-0060: none (no new call NAME, no option change); its register's CVE row's trigger fires (R-XD-FATFS).
  ADR-0086: NOT touched (P3's A3).
  Whether P2 needs an ADR of its own or the three amendments suffice: proposed, amendments only (ADR-0091 is the milestone's decision
  record; P2 implements its D2.4).

======================================================================
13. SOURCES AND THE SWEEP (GATE0_RESEARCH_PROTOCOL Families A and B)
======================================================================

13.1 Family A, the hardware corpus. P2 decides on platform matters; its machine facts are R0570's (ADR-0091 Context 1-4, sources in
  R0570's docs/gate0/sources_r0570.md and docs/research/osd_drives/sources_ground_truth.txt, not repeated). The terms P2 could lean on
  were swept across the whole AHRM corpus (/home/francesco/ahrm_adcd21/txt, 745 nodes; `LC_ALL=C /bin/grep -l -a -i`, per A-iv-bis):
    'df1'            none
    'df0'            00D3, 012E, 02CD: hex digits only (BF D000.., BFDF00, $..3DF0), consulted and irrelevant
    'external drive' 00FB, 01A9: in R0570's extracts (selects, sense lines), used there, nothing on boot or configuration
    'external dis'   0000 (contents), 00F4, 0100, 010F (connector headings), 00FB, 0110, 0111, 0112, 01A8, 01A9, 01AA, 01AB (R0570's
                     extracts): consulted, nothing on power-on media, boot drive or configuration
    'boot'           0007, 000C, 00D2 (memory allocated at boot), 0171 (reboot code), 0177 (keyboard power-up), 021C (glossary), 027F
                     (index), 029B, 02C8 (Zorro autoboot), 02E3 (coldreboot.asm): consulted and irrelevant; none names a boot drive
    'trackdisk'      000A, 000B, 000D (guidelines), 0285 (index): consulted and irrelevant
  Adjacent to the absence (A-v): the corpus states the external interface's selects and sense lines (R0570's extracts) and nothing about
  which drive Kickstart boots from; P2 needs no such fact (section 3). No figure node is reached from a node used here (A-iv-quater: no
  AHRM node is USED by this record).
13.2 The platform sources, graded.
  - The repository's code and ADRs at f7e2a83e [REPO]: the primary evidence for every boot-order, mailbox, storage, swap and check claim.
  - FatFs R0.16 + patch 2, third_party/fatfs/ff.c:1905-1921 (case-folded LFN compare), ff.h:200 (sclust), ffconf.h:21, :104, :140-141,
    :160, :180 [3P-CODE], admitted by ADR-0060 S2/S3.
  - The FatFs known-problems page, http://elm-chan.org/fsw/ff/patches.html, fetched 2026-11-24 [VENDOR]: latest version R0.16 (July 22,
    2025); entries 2025-08-03, 2025-09-13 (patch 1), 2026-07-10 (seven CVEs, patch 2). No entry after 2026-07-10. One wording
    difference, recorded not resolved: the page now marks 6683 and 6687 "fixed by patch-2", where ADR-0060's table says they "concern
    exFAT, which is off"; both readings leave them inapplicable to this configuration (exFAT off) [INF].
  - R0570's Kickstart record [MODEL]: DF1 with a power-on diskette mounted and read on the model.
  - The Raspberry Pi firmware's treatment of unknown config.txt keys, and the mailbox's command-line tag [UNSRC]: not needed if B1 a.
13.3 Family B. No claim rests on a single outlier against convergent sources. The one weighing made: the delivery rule (each kernel
  folder carries the repository's config.txt) is weighed against C3's convenience; it is the repository's own practice, not a source
  conflict. The size figure of 5.2 rests on two independent readings (the header's arithmetic and R0569's ELF map), which agree (B-i).

======================================================================
14. NOT DONE, AND CLAIMS NOT SOURCED
======================================================================

  - No build: the .bss figures for an XD image are arithmetic (5.2), not nm; the XD board build does not compile until main.c:257 has
    its XD arm (R0570 hotloop_record.md).
  - Not sourced: how the Pi firmware treats unknown config.txt keys; the mailbox command-line tag; what Kickstart 1.3 does with DF1
    loaded and DF0 empty; the boot-time cost of the move and of the larger .bss; how often two drives commit in one field; that a start
    cluster identifies one file on every card he uses (consistent volumes only).
  - WinUAE and vAmiga were not consulted (no chipset behaviour is decided here).

======================================================================
15. QUESTIONS FOR HIM (neutral; each option with its reason and its cost; "(Recommended)" marks the session's recommendation and why)
======================================================================

B1  Where the drives' configuration lives (section 2).
    a) A text file in the project's folder, /aminds/drives.txt, read once at boot (Recommended). Reason: Aminds owns its grammar; it
       survives every kernel delivery; only calls ADR-0059 already lists. Cost: a parser and its tests, a second spelled path (ADR-0059
       D6), one new f_read site (ADR-0060's CVE row re-read).
    b) Marker directories (/aminds/df1/ ...). Reason: no parser. Cost: says only "connected" (B2 b impossible); a new directory call;
       an empty directory left by mistake connects a drive.
    c) The Pi firmware's config.txt. Reason: one file. Cost: every delivered kernel folder carries the repository's config.txt and would
       overwrite his choice; Aminds would parse the firmware's file, whose handling of unknown keys is unsourced.
    Why (a) is recommended: it is the only option that is both on the card and his to edit without being overwritten.

B2  Whether the file also names a diskette per drive at power-on (section 3).
    a) No: DF1-DF3 start empty; the menu (P3) fills them. Reason: the smallest change. Cost: P3's boot 4 (the DF1 board-hash row, the
       only check DF1 gets) compares an empty DF1: identification and polling, no reads.
    b) Yes, for DF1-DF3 only: a catalogue name per drive (Recommended). Reason: boot 4 then compares a mount and its reads, a far
       stronger board-against-host check; Workbench starts with DF1 already in. Cost: a lookup at boot and its refusals, the one-image
       rule at boot, a [BM] line per drive, a power-on option in refexport_xd and an ADF per drive in board_compare.sh.
    c) Yes, DF0 included. Reason: one place for every drive. Cost: a second way to name DF0's diskette beside the build's, on the path
       the board Oracle uses.
    Why (b) is recommended: the board-against-host comparison is the whole of DF1's board acceptance (his "a: profilo di macchina"),
    and only (b) lets it see DF1 read.

S1  Swaps across drives (R0570's I5, asked now because the Roadmap puts the per-drive swap in P2; section 5.4).
    a) One swap at a time, machine-wide: a request into any drive is refused while another drive's 100-field interval runs
       (Recommended). Reason: one countdown, the smallest change to ADR-0071. Cost: two diskettes changed one after the other, about 2 s
       each.
    b) One swap per drive, at the same time. Reason: closer to two hands. Cost: four countdowns and their refusals, more tests, two loads'
       stops close together.
    Why (a): the cost to him is seconds; the saving is a whole class of interleavings to prove.

S2  The DF0 gesture (Ctrl + Left-Amiga + Left-Alt) meeting, in its cycle, a diskette that is in another drive (section 5.3).
    a) Refused with a print, the catalogue's position restored, as ADR-0071 D6 does for a request in the interval (Recommended).
       Reason: one rule, checked in one place, for the gesture now and the menu at P3; the user sees why. Cost: a press that does
       nothing but print.
    b) Skipped: the gesture moves to the next entry not in another drive. Reason: every press changes the diskette. Cost: changes the
       gesture's cycling, which ADR-0086 fixed ("cycles the sorted catalogue"), so it touches ADR-0086, which P2 must leave to P3.
    Why (a): it keeps ADR-0086 out of P2.

W1  The write-back when two drives are written in the same field (section 5.5).
    a) Every drive, every field, in unit order: ADR-0059 A2's "within one field" holds for each drive (Recommended). Reason: his
       persistence rule ("come una vera Amiga"). Cost: two commits in one field stop the machine about 70 ms, past the 41 ms audio queue.
       *(DATED CORRECTION 2026-11-24, Gate 2 B-1: this cost was misstated; corrected in the note in 5.5 and re-presented to him. Fixed, not worked around.)*
    b) One drive per field, in turn. Reason: a stop is never longer than one commit. Cost: a drive's write may wait one or more fields
       before reaching the card; the ratified "within one field" becomes "within n fields".
    Why (a): it keeps a guarantee he ratified; the case is rare and its cost is measured at P3 (R-XD-PERSIST).

H1  What P2 does about the hot-loop obligation (12.9, R-XD-HOTLOOP, his "b: spostarlo a P3").
    a) P2 gives main.c's size assertions their XD arm (its own board code cannot compile otherwise), builds the XD board image for its
       checks, and records the object-code comparison of the per-colour-clock function as information; the obligation stays P3's, on
       the image P3 ships (Recommended). Reason: an early warning at no extra cost; with -flto, P3's later code can still move the
       layout, so only P3's reading binds. Cost: a few lines of record.
    b) P2 gives the assertions their XD arm and builds the image; no comparison until P3. Reason: his decision taken literally. Cost: a
       layout change, if P2 causes one, is found one release later.
    Why (a): it does not move his decision; it only reads earlier.

Not put to him: the model (section 11; the coordinating session's decision under rule 13); the boot order's alternatives (section 4.2:
design, for Gate 1 and the blind Gate 2, his R4 b's "reviewed alone"); the identity rule for "one image" (5.3, Gate 1, with R-XD-SAMEFILE).
