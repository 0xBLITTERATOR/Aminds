R0566 GATE 3 - THE DIRECTORY-SWEEP STEP (spec section 5, Gate 2 attempt 1 B-1, attempt 2 C2-2)
==========================================================================================

Model in force: Opus 5.5 (claude-opus-5-5), the gate-new-mechanism-implementation subagent (his Q10 a).

What the step is (spec section 5): every check `verify` runs that reads src/, tests/ or firmware/
BY DIRECTORY (a recursive grep -r, find, os.walk, os.listdir, git ls-files, git grep, or a glob over a
directory, rather than named files) is listed by name, with the line that sweeps, and each is run on
the moved tree BEFORE the code commit, in a real work tree with the renames staged (never in a
git archive export, which has no index for git ls-files to read). One that fails is amended where it
lives, as spec 2.6 is, and joins spec 2.8's file set with a dated note.

Where it ran: the work tree /home/francesco/aminds-build/r0566-gate0-wt, branch r0566-gate0.
  B  = 4e700201 (the ratified texts placed; main 41351761 merged in at 50b54669), a clean tree;
  moved = B plus every change of the code commit, the 24 renames staged with `git mv` and the edits
          staged (git status: 24 R, 6 M, 1 A), before the commit.
Each check was run by its own command line, taken verbatim from the generated `verify` recipe
(build tree /home/francesco/aminds-build/r0566-sweep/CMakeFiles/verify.dir/build.make, configured
from the work tree), under TMPDIR=/home/francesco/aminds-build/tmp nice -n 19.

How the list was made: the `verify` target's 403 COMMAND lines (399 at B) were parsed; every script
they name (107) and every script those name (47 more, 154 in all) was searched for grep -r/-R,
find, os.walk, os.listdir, scandir, iterdir, glob, git ls-files, git grep and globs over src/,
tests/ or firmware/, comment lines excluded; each hit was then read. The C test programs `verify`
runs were searched for opendir/readdir/nftw/glob: none. Inline `verify` commands (cmake -E env,
python3 -I -B) name scripts only; none sweeps by itself.

Result: NO CHECK BEYOND SPEC 2.6's ROW FAILS ON THE MOVED TREE. No further amendment is owed, and
spec 2.8's file set is unchanged. Every check below passes at B and on the moved tree with the same
[PASS] count; the only content changes in the logs are the file counts of the src/ sweeps (107 files
at B, 127 moved: the 20 units and headers now under src/) and row (d)'s own text (spec 2.6).

A. Checks that sweep src/, tests/ or firmware/ of the work tree by directory
---------------------------------------------------------------------------
verify line numbers are the generated recipe's (B / moved). "B" and "moved" are the [PASS] counts (or
the mutation script's own kill line); every run exited 0 with no line beginning [FAIL]. "-" at B: the
build-backed checks (they copy the tree and build it, or need built targets) were run on the moved
tree only, which is what the step requires; the full verify at R runs them again (verify_record.md).

 check (verify line B/moved)                                   sweeping line(s), what it sweeps                                       B   moved
 releases/R0563_Eon_Interrupt_Sampling/tests/host/check_ipl_text.sh (313/313)
                                                               :129 find src include (*.c,*.h); :166 os.walk src, include             36  36
 releases/R0555_Spooky_Real_Time/tests/host/check_r0555_structure.sh (333/333)
                                                               :43-44 os.listdir src/machine, src/hal/rpi4, include/aminds            12  12
 tests/check_denise_structure.sh (441/441)                     :908 grep -rn src/; :961 git ls-files '*.c' '*.h' (all tracked)        19  19
 tests/check_denise_process_structure.sh (443/443)             :289 :297 :301 :362 :370 :424 git ls-files 'src/*.c' 'src/*.h' ...;
                                                               :425 find src (fallback)                                               20  20
 tests/check_disk_sense_structure.sh (445/445)                 :80 find src include                                                    4   4   (107 -> 127 files)
 tests/check_drive_event_closure.sh (447/447)                  :103 find src include                                                   6   6   (107 -> 127 files)
 tests/check_disk_disclosure_spelling.sh (449/449)             :117 grep -rl --include='*.c' src                                      11  11
 tests/check_input_boundary.sh (459/459)                       :102 find src/hal (*.c,*.h): reads src/hal/usbhid/ after the move;
                                                               :249 glob src/hal/rpi4/*.c                                              8   8
 tests/check_hash_coverage.sh (461/461)                        :272 :304 globs src/machine/*.c src/hal/*.c src/hal/rpi4/*.c            8   8
 tests/check_board_hash.sh (463/463)                           :116 :178 find src/hal -name '*.c' (reads src/hal/usbhid/);
                                                               :324 globs src/machine/*.c *.h                                         13  13
 tests/check_no_dynamic_allocation.sh (509/513)                :21 grep -rnE src/machine/ src/hal/ (reads src/hal/usbhid/)             1   1
 tests/check_bus_discipline.sh (511/515)                       :200 :291 :349 :425 :487 globs src/machine/*.c; :449 find src -name '*.c' 19  19
 tests/check_pmu_confinement.sh (537/541)                      :37 find src include (*.c,*.h,*.S)                                      1   1
 tests/check_smp_release.sh (543/547)                          :531 :768 os.listdir(src/hal/rpi4)                                     30  30
 tests/check_smp_barrier.sh (547/551)                          :951 os.walk src, include, reference, tools; :1105 os.walk
                                                               src/machine, include/aminds, reference                                 -   19  (B14 SKIPPED as in verify: BAR_KSMP_BUILD_DIR not set)
 tests/check_smp_flip.sh (551/555)                             :516 copytree src, include, third_party, tools, FIRMWARE, reference
                                                               into a scratch tree (then builds it); :304 os.listdir of R0539's
                                                               declared/ directory                                                    -   10  (F8: the copied tree, firmware/ included, builds; 1309 symbols)
 releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh (567/571)
                                                               :132-163 globs src/machine/*.c, *.o in its own extracts                -   1   (CS7)
 tests/check_cores_structure.sh (596/600) and --selftest (597/601)
                                                               :84-85 os.listdir src/machine, include/aminds; :272 the same           10+10 10+10
 releases/R0541_Denise_Core1/tests/host/mutate_cores.sh (599/603)
                                                               :25 git ls-files --cached --others (the whole tree, firmware/ and
                                                               tests/ included) into a scratch tree, then builds its mutants          -   26/26 killed
 releases/R0542_Denise_Core1_Board/tests/host/mutate_fw_hold.sh (607/611)
                                                               :32 git ls-files --cached --others (the whole tree)                    -   9/9 killed
 releases/R0542_Denise_Core1_Board/tests/host/mutate_observation_7c.sh (609/613)
                                                               :24 git ls-files -- src include tools ...                              -   8/8 killed
 releases/R0542_Denise_Core1_Board/tests/host/mutate_bf.sh (617/621)
                                                               :30 git ls-files --cached --others (the whole tree)                    -   9/9 killed
 releases/R0543_Cores_Default_Flip/tests/host/mutate_observation_7d.sh (683/687)
                                                               :26 git ls-files -- src include tools ... into a scratch tree,
                                                               then builds its mutants                                                -   20/20 killed
 tests/check_audio_lazy_structure.sh (645/649)                 :186 :273 grep -rlE src include tools tests releases/*/tests;
                                                               :223 :248 :286 :361 :372 grep -rlE src (tools); :416 grep -rlE
                                                               tests releases/*/tests. ROW (d) (:361) IS SPEC 2.6's: it FAILS on
                                                               the unamended move (Gate 2's simulation) and PASSES amended (59 rows).
                                                               The third sweep (:416) reads the four moved tests in
                                                               tests/hal/usbhid/: no new hit, no row owed (spec 2.6, re-checked)      34  34
 releases/R0562_Core0_HAL/tests/host/check_r0562_digest_structure.sh (660/664) and --selftest (661/665)
                                                               :47 os.walk src, tools                                                 10+0 10+0 (the selftest prints no [PASS] line; exit 0)
 tests/check_cores_board_structure.sh (676/680) and --selftest (677/681)
                                                               :352 os.walk src, include                                              9+16 9+16
 tests/check_flip_mbox.sh --selftest (693/697)                 :134 os.listdir(src/hal/rpi4)                                          18  18
 tests/check_display_window_spelling.sh (710/714)              :47 :117 grep -rlE src include releases; :79 :142 find src include;
                                                               :152 grep -rlE src include                                              1   1
 tests/check_storage_confinement.sh (747/751)                  :39 find src/machine include; :70 find the whole tree for
                                                               CMakeLists.txt and *.cmake (reads firmware/rp2040/CMakeLists.txt)       2   2
 tests/check_fatfs_call_sites.sh (749/753)                     :134 find src include                                                   2   2
 tools/check_r0463_line_spelling.sh (751/755)                  :86 :212 find src include                                              11  11  (107 -> 127 files)
 releases/R0566_USB_Sources_And_Move/tests/host/check_usbhid_move.sh and --selftest (new, moved 491/493)
                                                               R0566's own check: listings of firmware/rp2040/src, /include,
                                                               src/hal/usbhid, tests/hal/usbhid; find src/machine include
                                                               reference; globs src/hal/rpi4/*.{c,h,S}, src/hal/*.{c,h},
                                                               src/hal/usbhid/*.{c,h}                                                 -   8 + 15

B. Checks whose directory sweep reads something other than the work tree's src/, tests/ or firmware/
-----------------------------------------------------------------------------------------------------
Listed for completeness (they matched the search); the move cannot reach what they sweep. Run anyway.

 tests/check_reference_frozen.sh (5/5)                         :25 :31 :38 :75 find in reference/; :74 find in an extract of the
                                                               named Reference commit                                                  0   0   (prints its own result lines; exit 0)
 releases/R0555_Spooky_Real_Time/tests/host/clx_v21.sh (321/321)
                                                               :17 glob "$X"/src/machine/*.c of a git archive of the fixed commit
                                                               f8cd771b                                                               -   1
 the seven reference-correction checks (390, 398, 400, 402, 404, 406, 408; the same lines moved):
   releases/R0530_Workbench_Hang/tests/host/check_reference_correction.sh :35, R0531 ..._r0531.sh :48, R0549 ..._r0549.sh :48,
   R0551 ..._r0551.sh :48, R0556 ..._r0556.sh :49, R0557 ..._r0557.sh :48, R0563 ..._r0563.sh :48:
                                                               find corrections src include inside a scratch copy of reference/    14 17 18 19 19 19 19 (both)
 tests/check_substrate_probe.sh (539/543)                      :317 os.walk of its own temporary cross-build directory               -   19
 releases/R0540_Cores_Allocation/tests/host/check_reference_recipe.sh (559/563)
                                                               :220 os.listdir of its own clone's directory                           30  30
 releases/R0540_Cores_Allocation/tests/host/reference_sitting_rule.py --selftest (561/565)
                                                               :240-241 os.listdir reference/src/machine, reference/include/aminds   62  62
 releases/R0543_Cores_Default_Flip/tests/host/default_flip_rule.py --selftest (685/689)
                                                               :1049 os.listdir of its own temporary directory                        98  98
 releases/R0559_Lazy_Audio/tests/target/check_audio_loop_split.sh and --selftest (647-648/651-652)
                                                               :294 find in its own build directory (*.ltrans*.lsplit)                9+12 9+12
 tests/check_cores_default.sh (679/683)                        :133 :151 os.listdir of R0546's and R0543's declared/ directories      7   7
 tests/check_fatfs_vendoring.sh (745/749)                      :51 find in third_party/fatfs                                          11  11

C. Matched by the search, not a sweep
-------------------------------------
 releases/R0542_Denise_Core1_Board/tests/host/check_cores_options.sh (601/605): :58 the word "find" in
   a comment. Run anyway on the moved tree: 48 [PASS], exit 0.
 Scripts named only in comments or not run by `verify`, none of them a `verify` command: R0539's
   mutate_flip.sh (named in check_smp_flip.sh's header; its own ctest), R0541's offbuild_identity.sh
   and elprof_deletion_identity.sh and R0543's default_identity.sh (DISABLED ctests), R0562's
   mutate_r0562a.sh (its own ctest), R0564's font_compare.py (reads /usr/share/consolefonts).

D. Scripts that name the old paths by name (not sweeps), for the record
-----------------------------------------------------------------------
 tools/check_rpi4_driver_syntax.sh: edited (spec 2.4). The frozen release scripts that name
 firmware/rp2040 (R0564's build_r0564_images.sh and build_stack_r0563_r0564_images.sh, which clone an
 older commit; R0550's presented_area_reading.py, a comment; R0472's test_pad_quirk.c, a comment) are
 not run by `verify` as checks of the work tree and are unedited (spec 7). check_smp_flip.sh,
 mutate_flip.sh, mutate_default_flip.sh, offbuild_identity.sh and default_identity.sh name the
 directory firmware/ only as a whole (to copy it), which the move keeps.

Logs: /home/francesco/aminds-build/r0566-sweeplogs/{base,moved}/<verify line>.log (outside the
repository; not committed).
