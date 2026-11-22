R0566 MOVE PLAN - the portable units to a common HAL folder (P1's only code)
==========================================================================

Authority: his Q9 a ("the shared modules moved to a common HAL folder, a small
release of its own (a repository-structure change, his under Manifest 6.3)")
and N2 a ("P1 ha come unico codice lo spostamento; il filo nasce in P4").
Roadmap v2.3 section 9B Scope: "The portable units moved, unchanged in
behaviour, from firmware/rp2040/src/ to a common HAL folder (for example
src/hal/usbhid/), built into both the Pi kernel and, while it exists, the
RP2040 firmware". By N2 a the Pi kernel links them only from P4, behind the
option; in P1 nothing of them enters any Pi image.
No code is written at Gate 0. This is the plan Gate 2 reviews and Gate 3
executes, after ADR-0034 A2 is ratified (A2's D4 is what lets one set of files
serve two codebases; the move needs it).

-------------------------------------------------------------------------------
1. WHAT MOVES, FROM WHERE, TO WHERE (paths proposed; question D1)
-------------------------------------------------------------------------------
By `git mv` (history kept), at 832efd1f's content:

  from firmware/rp2040/src/              to src/hal/usbhid/          lines
    am_hid_descriptor.c                     am_hid_descriptor.c        286
    am_hid_mount.c                          am_hid_mount.c              89
    am_hid_report.c                         am_hid_report.c            188
    am_hostmap.c                            am_hostmap.c                19
    am_kbd_state.c                          am_kbd_state.c             103
    am_keymap.c                             am_keymap.c                160
    am_mouse_report.c                       am_mouse_report.c          140
    am_packetizer.c                         am_packetizer.c             28
    am_pad_quirk.c                          am_pad_quirk.c              26
    am_pad_report.c                         am_pad_report.c            206
  from firmware/rp2040/include/          to src/hal/usbhid/
    am_hid_descriptor.h  am_hid_mount.h  am_hid_report.h  am_hostmap.h
    am_kbd_state.h  am_keymap.h  am_mouse_report.h  am_packetizer.h
    am_pad_quirk.h  am_pad_report.h                          (735 lines)
  from firmware/rp2040/tests/            to tests/hal/usbhid/
    test_rp2040_firmware.c (724)  test_am_keymap.c (252)
    test_am_hid_report.c (245)    test_am_hid_mount.c (120)

  STAYS in firmware/rp2040/: src/main.c (the TinyUSB and Pico SDK glue, 524
  lines; X3), include/tusb_config.h (TinyUSB's configuration), CMakeLists.txt
  (edited, section 2).
  STAYS where it is: include/aminds/am_packet.h (already shared by the Pi and
  the firmware; the units include it as "aminds/am_packet.h"),
  src/hal/am_input_bridge.c and the rest of src/hal/.

Why these places (each a convention, with its reason; the layout is his, D1):
- src/hal/usbhid/ holds both the .c and the .h, as src/hal/rpi4/ holds its
  private headers beside its sources. The headers are NOT put in
  include/aminds/: that directory is on the machine library's include path
  (root CMakeLists.txt, aminds_machine), and the units are HAL-only (ADR-0008;
  Manifest 13.6). Keeping them out of include/ makes "the machine cannot
  include them" a property of the tree, checked (section 4, M5).
- tests/hal/usbhid/ for the four existing tests: they are the units' tests
  and must outlive the RP2040 tree (Q5 a: the RP2040 path is removed after
  the rollback period, N3 a). tests/ has no hal/ level today (bench,
  execution, machine, mcl68, vectors); tests/machine/ already holds the
  bridge's test (test_input_bridge.c tests src/hal/am_input_bridge.c), so
  tests/machine/ is the alternative (D1 b). These are MOVED tests, not new
  ones: CLAUDE.md's rule (a release's NEW tests in its own tests/) does not
  apply; R0566's new check lives in releases/R0566_.../tests/host/.
- The name "usbhid": the units turn USB HID reports into the D4 packet; it is
  the "virtual keyboard MCU" of ADR-0034 A2's D3 (adr0034_a2_outline.md).

What does NOT change: not one line of the ten units' code. Comments that name
a path are updated in place, keeping the line count (section 3):
  src/hal/usbhid/am_hid_report.h:61 "needs no include beyond
  firmware/rp2040/include" -> "... beyond src/hal/usbhid";
  src/hal/rpi4/am_disk_menu.h:61 "firmware/rp2040/src/am_keymap.c" ->
  "src/hal/usbhid/am_keymap.c" (a Pi header, compiled into every Pi image:
  comment-only, same line, so the image cannot change; proved anyway, P-1).
Comments that name the RP2040 as the PRODUCER (ev_repo_sweep X2: 15 files)
stay: in P1 the RP2040 is still the only producer. They change with the wire
(P4).

-------------------------------------------------------------------------------
2. THE BUILD FILES (declared regions, rule 3)
-------------------------------------------------------------------------------
R1 firmware/rp2040/CMakeLists.txt: add_executable's ten unit lines point at
   ${CMAKE_SOURCE_DIR}/../../src/hal/usbhid/<unit>.c (the file already reaches
   outside its tree for ../../include, :39-42); target_include_directories
   gains ${CMAKE_SOURCE_DIR}/../../src/hal/usbhid (main.c's includes resolve
   there; include/ keeps tusb_config.h). The header comment (:5-8) names the
   new place. Source ORDER kept, so the link order and the image stay the
   same (P-2 proves it).
R2 root CMakeLists.txt, lines 2980-3061 (test_rp2040_firmware, test_pad_quirk,
   test_am_keymap, test_am_hid_report, test_am_hid_mount: source paths and
   include directories) and 4127-4130 (R0564's test_dm_firmware: paths only;
   its test file in releases/R0564_Disk_Menu/tests/host/ is NOT edited, a
   frozen release's file). Target names, add_test names (4283-4287) and the
   verify list (4809-4813, 5153) unchanged, so every existing reference to
   them stands.
R3 tools/check_rpi4_driver_syntax.sh, lines 120-141: the eight unit paths and
   the -I; PROPOSED in the same edit, the two units its list misses today,
   am_hostmap.c and am_pad_quirk.c (ev_repo_sweep X2: "a gap the move closes"):
   the folder's claim "portable units" is then checked for all ten. Gate 2 may
   strike it as incidental (Manifest 6.5); the recommendation is to keep it,
   because the folder name makes a claim the check should cover.
R4 the comment lines of section 1.
R5 releases/R0566_USB_Sources_And_Move/tests/host/check_usbhid_move.sh (NEW,
   the release's own), wired into verify after check_rpi4_driver_syntax.sh.
Nothing else. No src/machine/ file, no include/ file, no Pi source but the
one comment, no reference/ file.

Pairwise check against the open releases (rule 3; their branches at
2026-11-22): R0565 (r0565-gate3) touches root CMakeLists.txt at hunks
@2580, @3700, @4633..4726 (verify), @5146; R0561 (r0561-gate3) at @4061,
@4841, @5013. R0566's 2980-3061 and 4127-4130 are disjoint from both and not
adjacent. R0565 touches tools/check_rpi4_boot_image.sh, src/hal/rpi4/main.c,
mmu.h, am_audio_rs_window.h; R0566 touches none of them. Neither touches
firmware/, src/hal/usbhid/, tests/hal/ or check_rpi4_driver_syntax.sh.
DISJOINT. Re-checked at integration (rule 4), against whatever has frozen.
(2026-11-22, after Gate 2 attempt 1, B-1: not disjoint for
tests/check_audio_lazy_structure.sh, which the move obliges R0566 to amend and
R0561 also edits; see gate0_research.md section 4's note and
specs/usbhid_move.md 2.6-2.7. Fixed, not worked around.)

-------------------------------------------------------------------------------
3. THE PROOF: "the default images stay byte-identical" (Roadmap section 9B;
   U8; ADR-0086 D8 precedent), and "the RP2040 image still builds from the
   moved units"
-------------------------------------------------------------------------------
The proof is DIFFERENTIAL: the same base B (main at the time of Gate 3,
whatever has frozen into it, R0565 included if it has) built with and
without R0566's commits, same toolchain, same configure lines, same image
names. It never compares against an image of a different base.

P-1 The Pi images. At B and at B+R0566, from clean clones:
    (a) the shipped recipe (the F configuration: cores on, flip on core 2,
        the cut, the disk menu on; disk Wb13_1.adf; the current recipe's
        release name, e.g. R0563's r0563a3-f, or R0565's if it has frozen;
        releases/R0563_Eon_Interrupt_Sampling/tests/target/build_shipped_r0563.sh
        is the procedure to copy);
    (b) the board-hash H image on Wb13_1.adf (the board Oracle's image);
    (c) the image `cmake -S src/hal/rpi4` gives with the toolchain file and
        no other option (the bootstrap default).
    Each kernel8.img and ELF: sha256 equal and cmp-identical, B against
    B+R0566. Expected: identical, because no file in the Pi build's
    dependency set changes except am_disk_menu.h's comment. That premise is
    itself checked: the union of the Pi build's depfiles (every .d CMake
    writes) at B lists no path under firmware/ and no unit header; `git diff
    B B+R0566` over the files in that union shows only am_disk_menu.h:61.
    Baseline today: the shipped image of record is kernel8-r0563-shipped.img,
    sha256 93774960694a920bf92d698a6e2be00469f880597e66bbc9dcbefa050e38a831,
    built at R0563's merge commit 06ffffc2; `git diff --stat 06ffffc2
    832efd1f -- src include firmware tools CMakeLists.txt reference tests`
    is EMPTY (this session), so 832efd1f's shipped image is that file; no Pi
    build was run at Gate 0 (none needed: the recorded identity holds).
P-2 The RP2040 image. At B and at B+R0566, firmware/rp2040 built with
    SOURCE_DATE_EPOCH=1795003200: aminds_kbd.uf2 cmp-identical, and equal to
    d9753901... (aminds_kbd-r0564.uf2, the firmware on his RP2040) as long as
    no frozen release has changed firmware/ (none has since R0564).
    ev_fw_reproducibility.md shows the method works (built at Gate 0: S is
    cmp-identical to the delivered file). This is a HASH proof, stronger than
    the Roadmap's "host tests and compiled objects"; both are kept. Result:
    no reflash, ever, for the move.
P-3 The host. git shows the 24 files as renames (git diff -M --stat B
    B+R0566: R100 for 22 files, the two path-comment files at their rename
    score); the five host test targets and R0564's test_dm_firmware build from
    the new paths and print the same [PASS] counts as at B (test_rp2040_firmware
    91, as recorded at R0564's Gate 3; the others counted at B); the full
    verify VERIFY_EXIT=0.
P-4 The structure: check_usbhid_move.sh (section 4) PASS, and its mutants
    fail it (one unit left behind; a unit including a non-portable header; a
    usbhid header included from src/machine/; a usbhid unit added to the Pi
    build).

-------------------------------------------------------------------------------
4. THE NEW CHECK (releases/R0566_USB_Sources_And_Move/tests/host/
   check_usbhid_move.sh), rows
-------------------------------------------------------------------------------
M1 firmware/rp2040/src/ holds main.c only; firmware/rp2040/include/ holds
   tusb_config.h only.
M2 src/hal/usbhid/ holds exactly the ten units and their ten headers.
M3 every #include in src/hal/usbhid/ is one of <stdint.h>, <stdbool.h>,
   <stddef.h>, <string.h>, "aminds/am_packet.h" or a header of the folder
   (X3's portability, now enforced; LC_ALL=C /bin/grep -a, protocol A-iv-bis).
M4 firmware/rp2040/CMakeLists.txt names each of the ten units from
   src/hal/usbhid/ and no unit from its own src/ but main.c.
M5 no file under src/machine/, include/ or reference/ includes a usbhid header
   or names src/hal/usbhid (ADR-0008; Manifest 13.6).
M6 src/hal/rpi4/CMakeLists.txt names no usbhid unit (true until P4 adds them
   behind the option; P4 amends this row, by name).
M7 check_rpi4_driver_syntax.sh compiles all ten units freestanding.

-------------------------------------------------------------------------------
5. RISKS AND WHAT IS NOT DONE
-------------------------------------------------------------------------------
- Risk: a frozen release's script that builds firmware/rp2040 at a LATER
  commit. Swept: releases/R0564_Disk_Menu/tests/target/build_r0564_images.sh
  and build_stack_r0563_r0564_images.sh build it from a clone of a given
  (older) commit; unaffected. No other script names the paths (sweep in
  gate0_research.md section 3).
- Risk: documents that cite firmware/rp2040/src/*.c:line (ADR-0034, ADR-0060
  :66, ADR-0086, the closed state files, the Roadmaps, release records).
  They cite the tree at their date; they are not rewritten (ratified texts
  and history). ADR-0034 A2 names the new place once, for every later reader.
- Not done in P1 (N2 a): the virtual wire, any Pi build of the units, any
  wording change about the producer, any new behaviour.
