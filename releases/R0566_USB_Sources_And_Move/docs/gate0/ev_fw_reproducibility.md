EV_FW_REPRODUCIBILITY - the RP2040 firmware's baseline, built at R0566's Gate 0
==============================================================================

Why a build at Gate 0: the brief allows builds "only if needed to prove a
byte-identity baseline". The Roadmap (section 9B, The RP2040) says P1 shows the
firmware unchanged by the move "through the host tests and the compiled
objects, not by hash", because "the firmware build is not reproducible against
its last recorded hash (R-DM-FWHASH)". Whether a hash proof is possible decides
how strong P1's proof can be, so the baseline was built. No src/ change; no
image delivered; nothing on the board.

Environment: TMPDIR=/home/francesco/aminds-build/tmp, nice -n 19, -j2; Pico SDK
at /home/francesco/pico/pico-sdk (PICO_SDK_VERSION_MAJOR 2; owned by root; git
refuses to describe it, "dubious ownership", so it is identified by path only:
an unpinned input, already noted in the protocol's "Third-party code in the
image" paragraph); arm-none-eabi-gcc 14.2.1 20241119 (Debian 15:14.2.rel1-1).
Script: tools/fw_baseline.sh (its last line, a git describe of the SDK, exits
128 for the reason above; the builds before it completed). Output:
tools/fw_baseline.out.

Builds, all from clean clones of 832efd1f (r0566-gate0's base; firmware/ is
identical to main's ef83f887 and to R0564's freeze):
  A  clone at /home/francesco/aminds-build/r0566-g0/clone_a, build fw_a
  B  clone at a DIFFERENT path, .../clone_b_other_path_x, build fw_b
  S  clone_a again, build fw_sde, with SOURCE_DATE_EPOCH=1795003200
     (2026-11-18T12:00:00Z)

Results:
  A aminds_kbd.uf2  681141d0ba410b00422e48a99d2628c41aeb779d8ca2d9452c63436de062270f
  B aminds_kbd.uf2  681141d0ba410b00422e48a99d2628c41aeb779d8ca2d9452c63436de062270f
  A aminds_kbd.bin  f1929a5081e555c5ab4df8f7098cde206a72e3e1c81b11850a3ffb4ff97e19b0
  B aminds_kbd.bin  f1929a5081e555c5ab4df8f7098cde206a72e3e1c81b11850a3ffb4ff97e19b0
  => A and B cmp-identical: the image does not depend on the source path.
  A against the firmware on his RP2040, aminds_kbd-r0564.uf2
     (d9753901b13fede4865413d4d14fc3426947167b326f2834d4f245cf0adf1e89, in
     /home/francesco/aminds-target-images/rp2040-firmware/): 2 bytes differ,
     offsets 62217-62218; strings: A carries "Nov 22 2026", the delivered file
     "Nov 18 2026": the Pico SDK's program build date (the C __DATE__ in its
     binary information), and nothing else.
  S aminds_kbd.uf2  d9753901b13fede4865413d4d14fc3426947167b326f2834d4f245cf0adf1e89
  => S is cmp-IDENTICAL to the firmware on his RP2040.

What this establishes:
F1 The RP2040 firmware build is reproducible byte for byte, path-independent,
   once the build date is pinned (GCC takes __DATE__ from SOURCE_DATE_EPOCH).
F2 So P1 can show the firmware unchanged by the move BY HASH, which is
   stronger than the Roadmap's "host tests and compiled objects": the move's
   firmware, built with SOURCE_DATE_EPOCH=1795003200, must be cmp-identical to
   aminds_kbd-r0564.uf2 (d9753901...). If it is, the RP2040 needs no reflash
   and the image on his RP2040 is, provably, the moved code's image. The
   Roadmap's weaker proof is kept as well (the host tests), not replaced.
F3 R-DM-FWHASH's cause, very probably: the rebuild that "differs" from a
   recorded hash differs by its build date. Shown for the pair (A, delivered):
   only the date bytes differ. NOT shown for the row's own pair (f65bab8c...
   against b7de1f53...): the b7de1f53 file is lost (the row, 2026-11-21), so
   that pair cannot be compared; the rebuild f65bab8c carries "Nov 16 2026".
   Proposed for the row: annotate the probable cause and the method
   (SOURCE_DATE_EPOCH), keep the row open on its own pair. This is a
   SIMD Paths register row; the annotation is proposed, not applied here.
F4 The Pico SDK itself is an unpinned input (path, no commit readable). The
   identity in F2 holds on THIS machine's SDK; it is the same SDK that built
   d9753901, as S shows.
