R0570 GATE 3 - 12.9, THE HOT LOOP OBLIGATION: NOT DISCHARGED. THE XD BOARD BUILD OF SPEC 1.3 DOES NOT COMPILE AS RATIFIED - STOPPED, REPORTED
==========================================================================================================================================

The obligation (spec 12.9; ADR-0091 acceptance obligation 6): "the object code of enter_one_cck (or the function GCC inlines it into) in
the XD board build (1.3) compared with the default build's; the difference listed and explained in the Gate 3 record". Spec 1.3: the XD
board build is the board option AMINDS_EXT_DRIVES=ON, "the only src/hal/ change; no delivered image turns it on before P3. The 12.9
obligation's board build uses it ON". ADR-0091 D3.4: "A board build with it ON and no P2 composes am_machine_profile_a500_pal".

Command, under the lock: bash releases/R0570_External_Drives_Profile/tests/host/hotloop_r0570.sh c856156b <out> - from a git archive
outside every work tree, SOURCE_DATE_EPOCH fixed, F's configuration (name r0569-f, Wb13_1.adf) with -DAMINDS_EXT_DRIVES=OFF and =ON.
Output, verbatim:

=== hotloop_r0570.sh at c856156b62e8; aarch64-none-elf-gcc (Arm GNU Toolchain 15.2.Rel1 (Build arm-15.86)) 15.2.1 20251203 ===
  default (AMINDS_EXT_DRIVES=OFF): configure exit 0, build exit 0
    kernel8.img sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a, 955620 B
  xd (AMINDS_EXT_DRIVES=ON): configure exit 0, build exit 2
    the first errors:
      /home/francesco/aminds-build/tmp/r0570-hotloop/t/src/hal/rpi4/main.c:257:1: error: static assertion failed: "am_machine_t (AM_CORES) changed size: update the figure here, in mmu.h and in R0541\'s ON pins"
      gmake[2]: *** [CMakeFiles/aminds_rpi4_boot.dir/build.make:204: CMakeFiles/aminds_rpi4_boot.dir/main.c.obj] Error 1
      gmake[1]: *** [CMakeFiles/Makefile2:88: CMakeFiles/aminds_rpi4_boot.dir/all] Error 2
      gmake: *** [Makefile:91: all] Error 2

THE FINDING. src/hal/rpi4/main.c:257 asserts the machine's size, by figure, in every board image:
    _Static_assert(sizeof(am_machine_t) == 5060736u, "am_machine_t (AM_CORES) changed size: update the figure here, in mmu.h and in R0541's ON pins");
  (and, without AM_CORES, == 1486096u at :260). AM_EXT_DRIVES adds `am_drive_t ext[3]` to am_machine_t (ADR-0091 D4.1, ratified):
  host figures, test_xd_layout / test_cores_xd_layout: 1,524,704 bytes (XD) and 5,099,392 bytes (XD + AM_CORES), against 1,486,096 and
  5,060,736. So with the option ON the board image cannot compile unless main.c's assertion admits the XD figure (and mmu.h's comment,
  which states the figure, follows) - an edit of src/hal/rpi4/main.c, which the ratified text excludes ("the ONLY src/hal/ change of this
  release" is the option and its definition block: ADR-0091 Scope, D3.4, D9; spec 1.3, 11). The ratified text is therefore not
  implementable as written at this point: 12.9's build, and D3.4's last sentence, presuppose an XD board image that the text forbids the
  edit to build. Per the coordinating session's rule ("If the ratified text cannot be implemented as written at any point, stop and
  report; do not improvise"), 12.9 was NOT worked around: main.c was not edited, no scratch copy with a relaxed assertion was built, and
  no figure was measured on a non-ratified image.

What the build shows within the ratified text: with -DAMINDS_EXT_DRIVES=OFF the image is the shipped one (daf1645b..., the identity);
with =ON the definition reaches the HAL units (main.c is compiled with it - its assertion is what fails), so the block does what D3.4
says; the build stops at the first failing unit, so whether every machine unit compiles for the board under AM_EXT_DRIVES is not shown
here (the host's -Wall -Wextra -Werror builds of aminds_machine_xd and aminds_machine_cores_xd compile them).

FOR FRANCESCO (a decision, not taken here): a dated correction of ADR-0091 D3.4 / spec 1.3 admitting, under #ifdef AM_EXT_DRIVES, the XD
figures in main.c's two size assertions (and mmu.h's comment, and tests/check_cores_default.sh CD4, which pins the two literals), would
let 12.9 be discharged on the host in a later step at no cost to any default image; or 12.9 moves to P3 with the shipped switch, which
must edit main.c anyway. Until then 12.9 is OPEN and Gate 3 is not complete on this item.
