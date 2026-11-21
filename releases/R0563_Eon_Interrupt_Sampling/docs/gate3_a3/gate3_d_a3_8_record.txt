R0563 - Gate 3 record on addendum D-A3.8 (A3.3) to ADR-0023 Amendment A3 (2026-11-21)
=======================================================================================

Model in force: Opus 5.5 (claude-opus-5-5), a subagent of the main session (his R7 (a) puts the release's Gate 3 on Opus). Effort:
~/.claude/settings.json reads modelSettings."claude-opus-5-5".effortLevel "high"; the repository's .claude/settings.json carries no
model key. No fallback observed.
Bounds: D-A3.8 revision 3 as RATIFIED 2026-11-21 (docs/gate3_a3/adr0023_a3_addendum_d_a3_8.md, written into
docs/adr/0023-interrupt-backbone.md). His answers, as received: D-A3.8 "a: ratifico (Recommended)"; the structural check on a shape
change "b: avviso + riga Spooky (Recommended)"; the board Oracle rows of boots 5-7 "a: valgono (Recommended)". The blind Gate 2, attempt
2 (gate2_d_a3_8_blind_review_2.md): PASS WITH CONDITIONS C-1..C-5, N-1..N-5.
Branch r0563-gate3-a3, worktree /home/francesco/aminds-build/r0563-gate3-a3-wt. Build trees under /home/francesco/aminds-build/
(r0563d8-host, r0563d8-verify, r0563d8-cck, r0563d8-ident), TMPDIR=/home/francesco/aminds-build/tmp, nice -n 19. The ROM and the ADFs
were read in place; no ROM, ADF or frame byte is committed. reference/ and golden/ untouched (git diff 30af89cd HEAD -- reference golden:
empty). No tag created. Nothing merged to main. Nothing run on the board; nothing placed in /home/francesco/aminds-target-images/.
Paths below are under releases/R0563_Eon_Interrupt_Sampling/ unless they start with / or name a top-level directory; evidence/ is
docs/gate3_a3/evidence/.


1. Commits
----------
  a66b813b  7e87c2d9 cherry-picked (-x): src/machine/am_chipset.c, derive_ipl's pre-A2 text (the research commit's message kept, with the
            cherry-pick line).
  28dae6b5  the release comments in am_chipset.c (comment-only: the comment strip, gcc -fpreprocessed -dD -E -P, equals 7e87c2d9's,
            sha256 89c3ffd3...); check_ipl_text.sh item (7) and header; mutate_ipl_write_latency.sh (T-TEXT in every variant, A3-7,
            A3-8); c6_attrib.py comment.
  38164c11  check_cck_structure.sh --verify / --selftest (2) and its header; the ctest and verify wiring in CMakeLists.txt; B12's pin;
            CS7's declared am_chipset.c hunk re-cut. THE GATE 3 CODE COMMIT: verify, the identity builds and the host build's src/ and
            include/ are this commit's (git diff 7e87c2d9 38164c11 -- src include: am_chipset.c only, 18+/13-, comments).
  6825e327  documents: the addendum's revision 3 RATIFIED, appended to ADR-0023; the annotations of item 2; domande_a3_8.md (his three
            answers); R-IPL-STAMPS amended.
  (this)    this record, the evidence, the Release Document's status, the state file's R0563 row. Documents only: after 38164c11 no
            commit changes a build input (src, include, tools, third_party, CMakeLists.txt).


2. The source (addendum items 1, 5, 6)
--------------------------------------
- derive_ipl is 7e87c2d9's statements, literally (cherry-pick). The research comment above it is replaced by the release comment of item 5
  with the date and his words filled in; the A2 sentence above ipl_level_of is restated. git diff 7e87c2d9 38164c11 -- src include touches
  only src/machine/am_chipset.c, and its comment strip equals 7e87c2d9's byte for byte.
- No other src/ or include/ change.


3. T-TEXT (check_ipl_text.sh item (7); addendum item 3)
-------------------------------------------------------
- (7) reference/ derive_ipl is A2's one-line wrapper, exactly: PASS.
- (7) the new machine's derive_ipl is ipl_level_of's body with S1-S5, each exactly once: PASS.
- (7) the signature once, comment-blind: PASS.
- The whole script: check_ipl_text: PASS (in the worktree, in verify, in every mutant variant's M0).
- Its header names (7) as the fourth declared exception; the prototype of the Gate 2 response (evidence/d_a3_8_rev2_identity_checks.txt
  section 7) is what the release's script now does, written in the script's own style.


4. The mutants (evidence/mutants_final.txt)
-------------------------------------------
R0563 MUTANTS: PASS, all 22 killed (M0 passes in both trees, now including T-TEXT). Every variant runs T-TEXT in its own scratch tree.
- A3-7 (derive_ipl is A3's one-line wrapper again): KILLED by T-TEXT alone (measured: T-TEXT). As predicted: the wrapper is behaviour-
  equivalent, so no behaviour test can see it, and T-TEXT is the one instrument (beside the board check of item 4).
- A3-8 (derive_ipl's loop bound 14u -> 13u): KILLED (measured: T-DIFF:RND1 T-DIFF:RND2 T-DIFF:RND5 T-TEXT; predicted T-TEXT: met).
- M0-M15 and A3-1..A3-6: killed as at A3's Gate 3; T-TEXT now also appears among the measured killers of the variants that edit the new
  tree's text it reads (M1, M2, M4, M5, M9, M12, M13, M14, M15, A3-1..A3-4, A3-6). The three A3 predictions not met at A3's Gate 3 (A3-3, A3-4, A3-6) are
  unchanged, recorded, each killed by other cases.


5. The structural check (check_cck_structure.sh; addendum item 4; evidence/d_a3_8_cck_structure.txt)
----------------------------------------------------------------------------------------------------
- --verify on the tree: the compiler is the pinned one; the base (821139e1, r0564-f, spooky_town_fixed.adf) rebuilds to the pinned bytes,
  kernel8.img 357b3311... and ELF fdeaf99e...; the candidate (r0563a3-f) kernel8.img 9582470f822fb9a2..., which is the release-name image
  measured at Gate 2 (evidence/d_a3_8_rev2_identity_checks.txt section 2); SC1 enter_one_cck.part.0 SAME STRUCTURE (2,796 instructions,
  all 540 internal branch targets equal); SC2 ten of ten SAME; SC3 for information (guest_run_kickstart 1845 -> 1920, 215 in changed
  regions; am_bus_cpu_cycle 208 -> 208, 15; ks_field 1708 -> 1728, 55). Verdict "check_cck_structure: PASS", exit 0. So R0563 itself
  carries NO obligation from this check (its Spooky Town rule-L reading is x1's).
- --selftest: the five synthetic cases PASS; (2) the mutant (A3's wrapper in a scratch copy) reads "[DIFFERS] SC1 enter_one_cck.part.0:
  STRUCTURE DIFFERS; 2796 -> 2796 instructions, 456 in changed regions", verdict DIFFERS, exit 0: PASS (456 is the figure of A3 as sat).
- Report-only as ratified: a difference prints [DIFFERS] and exits 0; exit 2 on a missing or unusable input. The base cache
  (CCK_BASE_CACHE) is trusted only by the pinned sha256 of both files; ctest and verify point it into the build tree.
- Wired: ctest r0563_cck_structure, r0563_cck_structure_selftest; verify beside R0559's check (an echo line without apostrophes or
  parentheses, the lesson of A3's verify attempt 1).
- The header's "NOT WIRED" paragraph is annotated (dated, "Fixed, not worked around") and now states the obligation and the base's rule.


6. The pins the change moves
----------------------------
- B12 (tests/check_smp_barrier.sh): src/machine/am_chipset.c 7474e9cc... (A3) -> 1e4b9b616302597f... (the release text; not 74aa1697...,
  7e87c2d9's, since the comments changed), the previous values on its line. B12 PASS (run alone, then in verify).
- CS7 (R0541's off_preprocessed_identity.sh): R0563's declared hunk tests/host/declared/src__machine__am_chipset.c.patch re-cut,
  edc3d303... -> 90754401b1f16bd2..., by the method its header states: the layered base (09558f1d plus every earlier declared hunk, taken
  from the script itself, stopped after the R0563 layer) with R0563's old hunk reversed, then git diff --no-index against that tree plus
  R0563's edit with D-A3.8 applied. The method was first checked to reproduce the OLD patch byte for byte (cmp). CS7 PASS.
- The frozen view (tests/r0542_frozen_view.py) is not affected: it reads main.c and mmu.h, and D-A3.8 changes no size (g_machine and .bss
  unchanged, section 9).
- No barrier pin moves: the barrier streams are A3's (section 7).


7. The runs outside verify (C-4), at the Gate 3 build
-----------------------------------------------------
The host build: a clean clone of 28dae6b5 (src/ and include/ equal to 38164c11's), CMAKE_BUILD_TYPE=Release,
/home/francesco/aminds-build/r0563d8-host/; refexport --version id=28dae6b5f79be16a382f79beae3f88b176984f1d (clean, not -dirty).
- The Oracle at epsilon = 0, serial (oracle_r0563.sh; evidence/d_a3_8_oracle_serial.txt): R0563 ORACLE: PASS. State of the Art 12,800,
  Capricorn One 12,000, Workbench 1.3 6,000 (each also equal to golden/, END equal), Spooky Town 18,500 (20,472,562 samples), Eon disk A
  5,700: frames and audio VERDICT PASS, 0 rows and 0 samples differing; the F lines equal the corrected Reference's.
- The cores Oracle on four titles (releases/R0555_Spooky_Real_Time/tests/host/oracle_r0555.sh, one title at a time;
  evidence/d_a3_8_oracle_cores_<title>.txt): "ORACLE R0555: epsilon = 0 ... every check holds" on all four
  titles: Workbench 1.3 31 PASS, Capricorn One, State of the Art and Spooky Town 26 PASS each, 0 FAIL (the counts of A3's and A2's Gate 3).
  Each exits 5 because of the host-only rcm FINDING (the worker's largest per-replay CPU time, 0.79 to 11.1 ms here against the reading
  rule's 100 us), the reading A3's record (section 9) and R0557's give: a host-scheduling quantity, run while the host was shared (the
  games survey, ctest). The cores runs' frames and audio are exact against the Frozen Reference, and the serial runs are byte-equal
  prefixes of the cores runs.
- Eon (eon_script_check.sh; evidence/d_a3_8_eon_host_check.txt): R0563 EON: PASS. The two trees print the same (sha256 af78737a2cc4d76e,
  as at A3's Gate 3); the wolf part switches at field 4913 with late 0; the main loop's head is reached in every field of 4400-4409.
- C-7, the barrier streams (evidence/d_a3_8_c7_barrier_streams.txt): the complete AMBAR2 stream (--barrier-groups) of all five titles
  EQUAL to A3's C-7 digests (Spooky Town f420020d..., Eon cefbcb1d..., Workbench 1.3 9d98b8a4..., Capricorn One 30c8ad5e..., State of
  the Art fa49574a...); F/S/END lines equal to V2a's manifests; END totals 3b92cdef..., 51e1dc48..., afad6b6d..., c2ef45e2...,
  6bbc5170....
- goldens / F / END: golden/ untouched (git diff 30af89cd HEAD -- golden reference: empty); the (G) rows of the serial Oracle hold every F
  line and END on the three acceptance titles; Spooky Town's END 3b92cdefa8e8d178 and Eon's wolf part at field 4913, late 0, unchanged.


8. ctest and verify
-------------------
- ctest (evidence/d_a3_8_ctest.txt): in verify's build tree (the clean clone of 38164c11), ctest -j2 under nice, while the cores Oracle
  and the games survey shared the host: 363 tests, 13 disabled by configuration, 346 of 350 PASS. The 4 failures are smp_barrier_unit
  (R0536 T10/T11, the threading of the capture grammar), cores_mutants (R0541's mutate_cores.sh: its mutants hang or time out by design,
  T-STALL at 18 s and 180 s), cores_wake_lat and r0542_bf_e2e: host-timing tests. A3's record (section 11) names three of them
  under ctest -j3. All four PASS re-run alone (ctest -R, the host quiet: 7.9 s, 789 s, 8.6 s, 106 s). Every R0563 test passes in the run:
  ipl_write_latency, _ref, _diff, _text, _equiv, r0563_cck_structure (20 s with the base cached), r0563_cck_structure_selftest; and
  r0559_audio_loop_split, its selftest, smp_barrier_check (B12), board_hash, cores_default_check.
- verify on a clean clone of 38164c11 (evidence/d_a3_8_verify_summary.txt): git clone --no-hardlinks, detached, clean, the local
  Reference tags present; cmake -DCMAKE_BUILD_TYPE=Release; flock -x /home/francesco/aminds-build/.timing.lock nice -n 19 cmake --build
  build-verify -j3 --target verify.
  - Attempt 1 (19:12-19:32): VERIFY_EXIT=2 at R0536's host unit tests, T10 and T11 FAIL (T10 "window at field 64 ... BAD", T11 (iii)
    "worker dead"), run while my serial Oracle, the mutants and the games survey loaded all four cores (load 7-8). smp_barrier_unit
    passed alone at once (ctest -R, 9 s).
  - Attempt 2 (19:32-19:45): VERIFY_EXIT=2 at the same place, T10 alone (T11 PASS), with the cores Oracle and the games survey running.
  - Attempt 3 (20:24-21:25), ALONE, as the main session asked (the games survey paused, nothing of mine beside it; load 2.2 falling to
    1.0): **VERIFY_EXIT=0. 33,910 [PASS] lines, 48,616 lines, 0 [FAIL] lines** (log sha256 begins 5655b39edb3a4bcf, not committed).
    R0536 T10 and T11 PASS there.
  - The T10/T11 code is identical to main's (git diff origin/main 38164c11 -- src/hal/rpi4/smp_bar.c src/hal/rpi4/smp_bar.h
    src/hal/rpi4/smp_bar_worker.S releases/R0536_Barrier_Instrument/tests/host/test_smp_bar.c run_unit_tests.sh: empty; the only
    R0536 file that differs is mutate_smp_bar.sh, by R0563 A2's declared directory). Because it passed on the quiet host, no A/B on
    main was needed; the two failed attempts are recorded as host-load failures of an unchanged test, not as R0563 findings.
  - Read from attempt 3's log: R0563's test 112 checks in the new tree and 101 in the Reference, 0 failures; T-DIFF, T-TEXT (item (7)
    included) and T-EQUIV PASS; T-REFGUARD "seven corrections"; T-REENTRY PASS; B12 PASS; CS7 PASS; R0541 mutate_cores 26/26 killed;
    R0559 LOOP-SPLIT CHECK PASS (F S1) and its SELFTEST PASS; check_cck_structure --verify PASS (the base from the build tree's cache,
    by its pinned sha256; the candidate 9582470f...) and its selftest PASS (the mutant DIFFERS at SC1, 456 instructions).
  - The count: A3's Gate 3 verify had 33,888 PASS; this one has 33,910, +22, exactly the new lines: T-TEXT's item (7), 3; check_cck_structure
    --verify, 13 (the compiler, the base, SC1 and the ten SC2 functions); its --selftest, 6 (five synthetic cases and the mutant).
- Expected pins: B12 and CS7 moved (section 6) and pass; no other failure appeared in the attempt that ran to its end.


9. THE IDENTITY CHECK (mandatory; addendum item 6; evidence/d_a3_8_gate3_identity.txt)
--------------------------------------------------------------------------------------
One clean clone of 38164c11, the research recipe's configuration (the F configuration, name r0563v2a-f, disk spooky_town_fixed.adf):
- kernel8.img 957,708 bytes, sha256 3eb38e99475e4151c5eb7b6b574405db2f1ad7f96f47abdaa31c2496e6030ad1: cmp-IDENTICAL to the image sat at
  boot x1 (kernel8-r0563-x1-f-spooky-v2a.img). PASS. x1's reading (rule L holding in all 76 windows) is therefore a reading of this
  release's code.
- The release name (r0563a3-f, spooky_town_fixed.adf): kernel8.img 9582470f822fb9a2b21e0b110bda2ac4142b7c2bc5c0f4d9df67ffb74f667192; 6
  bytes differ from 3eb38e99 (image offsets 115698 and 954422-954426: one add immediate in kernel_main, 0x3a -> 0x39, and five name bytes);
  .text, .rodata, .data and .bss at the same addresses and sizes; image_compare.py: 1,353 of 1,353 functions identical normalised; every
  .bss symbol at the same address. As at Gate 2 (evidence/d_a3_8_rev2_identity_checks.txt section 3).
- THE SHIPPED CONFIGURATION (R0564's freeze recipe, build_shipped_r0564.sh's configure line, with this release's name: r0563a3-f, power-on
  diskette Wb13_1.adf): kernel8.img 957,700 bytes, sha256 93774960694a920bf92d698a6e2be00469f880597e66bbc9dcbefa050e38a831, ELF
  3ea1f023e8a80e04...; image_compare.py against the research image: 1,353 functions in common, 1,352 identical normalised, the one that
  differs is boot.S's hang (the __bss_start literal, 0x169d10 -> 0x169d08: the diskette name is 8 bytes shorter, so .rodata is 8 bytes
  shorter and .data starts 8 bytes lower); every .bss object at the same address (nm without the linker label __bss_start: identical;
  g_machine.lto_priv.0 at 0x649480 in both); the .bss section at 0x16a000 in both. As at R0564's freeze. The predicted value (Gate 2's
  b-a3wb13 from 7e87c2d9, 93774960...) is reproduced. This is the image a freeze would ship as kernel8-r0563-shipped.img (not delivered).
- main's build inputs: git diff b44ecff7 origin/main -- src include tools third_party CMakeLists.txt src/hal is empty (origin/main
  4af65095; its one commit since 821139e1 is a register row, no build input). The rebase clause (addendum item 6) does not fire today.


10. My errors, recorded
-----------------------
- My first scripted edit of check_cck_structure.sh used a shell here-document whose body contained the terminator word (PY) of an inner
  here-document; the shell ended it early and the Python edit failed without writing anything. Rewritten as two files; nothing
  half-written was committed.
- I started check_cck_structure.sh --selftest once with a stray '&' inside a pipeline, so its output was lost; I stopped that run's own
  process tree (by PID, mine only) before it finished, then ran --verify and --selftest properly (section 5). No result of the lost run
  is used.
- The document-annotation script stopped half-way on an anchor that did not match ("**The cost" with its markup); the five annotations it
  had written were checked, the rest applied by a corrected copy; each annotation was then read in the diff.
- I cherry-picked 7e87c2d9 first without -x and redid it with -x before anything else was committed on top (no push in between).
- My first two verify attempts ran while my own Oracle and mutant runs (and then the cores Oracle) loaded the host; R0536's T10/T11 failed
  both times. The third attempt, alone, passed. Running verify beside heavy jobs cost two attempts; it is not a finding of the release.
- The first ctest run's own log of cores_mutants was lost: a ctest -N I ran afterwards in the same build tree rewrote
  Testing/Temporary/LastTest.log. The test was re-run alone and passed (section 8); mutate_cores also passed inside verify attempt 3.


11. Left for the freeze (Francesco decides it)
---------------------------------------------
- THE IDENTITY CHECK AGAIN at the freeze commit (addendum item 6), and on the commit that actually lands on main: the research recipe
  must give 3eb38e99... by cmp; the shipped configuration's sha256 and its image_compare against the research image recorded again.
- The shipped image (name r0563a3-f, Wb13_1.adf; 93774960... at this commit) built from the freeze commit and delivered by the freeze, as
  R0564's was; Francesco's choice whether the freeze needs a boot (the code is x1's, byte for byte).
- The board Oracle rows of boots 5-7 count for the release by his "a: valgono" (addendum item 9): an argument, recorded as one.
- The check's base may move at R0563's freeze by item 4 (g) (to R0563's own F Spooky image, which with x1's name is the sat 3eb38e99...);
  moving it is not required.
- The merge: main has moved (4af65095, SIMD_PATHS_MILESTONE_STATE.md); the state file will need the usual merge of its rows. If main
  changes any build input before the merge, the rebase clause fires (rule L re-read on the board before the freeze).
- Carried from A3's Gate 3, unchanged: R0536's mutant runner's declared directories; C-10's Workbench 1.3 host cost; R-DNHIST-REF,
  R-A36-REFCOMMENTS, R-REF-IMG-SIZE; the local tag frozen-reference-r0563 (not pushed).
