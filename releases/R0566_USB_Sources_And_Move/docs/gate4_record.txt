R0566 - GATE 4 RECORD: ACCEPTANCE, HOST ONLY (P1 of Native USB Input: the move of the portable units to src/hal/usbhid/)
==========================================================================================================================

Date: 2026-11-23 (the session began 2026-11-22, the date of his instruction below).
Branch r0566-gate0, work tree /home/francesco/aminds-build/r0566-gate0-wt.
Model in force: Opus 5.5 (claude-opus-5-5), a subagent of the coordinating session. Rule 13 names Opus for Gate 4 of an escalated
release (the Release Document's model decision, decided once at Gate 0): no deviation at this Gate.
Authority: the spec specs/usbhid_move.md (revision 2, Gate 2 attempt 2's C2-1..C2-4 applied), section 5 (AT-1..AT-9), section 4 (the
proof), section 6 (no sitting); ADR-0034 A2 and ADR-0088, RATIFIED 2026-11-22 (docs/gate0/risposte.md, Ratification).
His standing instruction, verbatim, to the session's plan (merge main, redo the byte-identity proof, run Gate 4, move
check_cck_structure.sh's base to R0565's board-validated image so that R0566 needs no Spooky Town boot, then freeze and merge without
a board sitting): "ok avvia automaticamente e non chiedermi conferma".

Status: GATE 4 PASSED, AT-1..AT-9: AT-1..AT-6 and AT-9 on the new base; AT-7 and AT-8 at the freeze verify (section 3), VERIFY_EXIT=0
(docs/gate5_freeze.txt). [2026-11-23: this said AT-7 and AT-8 were still to be read, true until the freeze verify. Fixed, not worked
around.] Nothing was done on the board, and nothing was prepared for it.

-----------------------------------------------------------------------------------------------------------------------------
1. What changed since Gate 3: main moved
-----------------------------------------------------------------------------------------------------------------------------
R0565 FROZE into main on 2026-11-22 (0a02bfb0, ceeeef4d, 3e8e0856; tag frozen-reference-r0565; shipped image
kernel8-r0565-shipped.img, 84efe43b...). Its model corrections changed src/machine/, include/, reference/ and the Pi images. main was
merged into r0566-gate0 at bf0404ea: automatic, no conflict (the state files, CLAUDE.md and CMakeLists.txt were edited in different
hunks). R0565 touched neither tests/check_audio_lazy_structure.sh nor firmware/ (spec 2.7), and verify's R0566 lines (now
CMakeLists.txt:4869-4872) sit where Gate 3 put them, after check_rpi4_driver_syntax.sh.

Because the proof is differential (spec 4), it was re-run whole with the new base. B and R (docs/gate4/identity_record.txt):
  B = 3cfdefac = R0566's ratified texts (4e700201, no code) with main 3e8e0856 merged in; its build inputs equal main's.
  R = de56f329 = B plus the code commit 0e772274 (cherry-picked, clean); its build inputs equal bf0404ea's.
build_identity_r0566.sh refused at first, as written, because B carries R0565's shipped recipe; it was adapted the declared way (its
refusal: "the F name must be re-read from it"; spec 4.1: "R0565's recipe if R0565 has frozen into B"): R0565's recipe accepted and
its name, r0565-f, read from it; anything later still refuses. Dated note in the script; no other line changed.

-----------------------------------------------------------------------------------------------------------------------------
2. The acceptance table (spec 5), read on the new base
-----------------------------------------------------------------------------------------------------------------------------
 AT-1  PASS  ratification before the code commit (unchanged since Gate 3): risposte.md f680daee, the ADR status lines at 4e700201,
             the code at 0e772274. Neither text changed after it but by the dated notes and statuses this freeze places.
 AT-2  PASS  P-1 at B 3cfdefac and R de56f329: F, H and bootstrap kernel8.img and aminds_rpi4_boot.elf cmp-identical; F's three
             configure witnesses at B and R; H board-hash=on, build identity unknown-dirty at both; R's Pi dependency union (99 paths)
             names nothing under firmware/, src/hal/usbhid/ or tests/hal/; git diff B R meets it in exactly
             {src/hal/rpi4/am_disk_menu.h}.
             F kernel8.img = 84efe43b040ef9fc4627933c229d4105a8854e501bd39f94c3ee4a0d2c97596d = R0565's shipped image, cmp-identical
             to the delivered kernel8-r0565-shipped.img (read only); its ELF 7e767ea2... = R0565's shipped ELF. No difference.
 AT-3  PASS  P-2: aminds_kbd.uf2 and .bin cmp-identical at B and R; the precondition (git diff df26962e B -- firmware
             include/aminds/am_packet.h empty) holds; the .uf2 is d9753901... at both, cmp-identical to aminds_kbd-r0564.uf2 on his
             RP2040 (read only); the ELF's allocated sections equal; the diagnostic -DAMINDS_TUSB_LOG=ON build builds at R.
 AT-4  PASS  P-3 (a), (b): 24 renames, 23 at R100, am_hid_report.h at R098 with exactly spec 1.2's line; the other files are
             exactly spec 2.8's five plus files under releases/R0566_USB_Sources_And_Move/; am_disk_menu.h's diff exactly spec 1.3's.
 AT-5  PASS  P-3 (c): the six targets exit 0 at B and R with identical standard output (test_rp2040_firmware 90 [PASS],
             test_pad_quirk 9, test_am_keymap "All keymap tests passed.", test_am_hid_report 28, test_am_hid_mount 26,
             test_dm_firmware 1): the same counts as at Gate 3.
 AT-6  PASS  P-3 (e): check_usbhid_move.sh FAILS at B (M1 M2 M4 M7), passes P0 and M1-M7 at R; --selftest 13/13 mutants killed.
 AT-7  PASS at the freeze verify: the ten units compile freestanding from src/hal/usbhid/ inside verify, then "[PASS] the input
             driver and RP2040 firmware logic compile freestanding" (docs/gate5/verify_record_freeze.txt). [2026-11-23: this row said
             "at the freeze verify", true until it ran. Fixed, not worked around.]
 AT-8  PASS at the freeze verify: a clean clone of the freeze commit 4e878305, alone, under the timing lock: VERIFY_EXIT=0 at attempt
             1, 34,525 [PASS] lines, no line beginning [FAIL] (docs/gate5_freeze.txt section 2). [2026-11-23: as AT-7.]
 AT-9  none: zero sittings (spec 6). Every Pi image is cmp-identical with and without R0566, and the F image is the shipped image
             already on his card; the RP2040 image is the file already on his RP2040. Nothing to boot, nothing to flash.

-----------------------------------------------------------------------------------------------------------------------------
3. Why AT-7 and AT-8 are read at the freeze verify, not on R
-----------------------------------------------------------------------------------------------------------------------------
Two full verifies (one on R, one on the freeze commit) would cost the host about three hours under the timing lock, and they would
differ in their inputs only by the freeze commit's documents and check_cck_structure.sh's re-based pin (section 4), which is itself
a verify check: the freeze commit's verify is the stricter reading of the two, and it is the one the freeze rests on (as R0565's
freeze verify was). R's build inputs equal bf0404ea's (identity record), and the freeze commit adds no build input. If the freeze
verify fails for a reason that is not host timing, Gate 4 is reopened, not the freeze carried.

-----------------------------------------------------------------------------------------------------------------------------
4. The Spooky Town row: check_cck_structure.sh (D-A3.8 item 4), read for R0566
-----------------------------------------------------------------------------------------------------------------------------
Against R0564's base (357b3311..., pinned until now) every later F image reads DIFFERS at least by R0565's reshape (R0565's freeze,
R-IPL-STAMPS: SC1 553 instructions in changed regions), which by item 4 (f) would oblige R0566 to a Spooky Town rule-L row on the
board. His plan, which he approved with the words above, moves the base instead, at R0566's freeze commit, to R0565's board-validated
code. Read in the work tree with the move applied (outputs /home/francesco/aminds-build/r0566-cck-verify-wt.out and
r0566-cck-selftest-wt.out; repeated inside the freeze verify):
  - the new base (836a7801, R0565's freeze commit, name r0565-f, spooky_town_fixed.adf), extracted by git archive and built by the
    check itself, rebuilds to the pinned bytes: kernel8.img 8d83b210... (R0565's sat c3 F Spooky image, Gate 4 boot 3, rule L held
    in all 79 windows), ELF cf3d89b7...; the compiler is the pinned one;
  - R0566's candidate: SC1 enter_one_cck.part.0 SAME STRUCTURE (2,800 instructions, all 539 internal branch targets equal); every
    SC2 function SAME STRUCTURE; SC3 the same structure too; "check_cck_structure: PASS";
  - --selftest: the five synthetic cases PASS; the mutant (A3's wrapper back in derive_ipl) reads DIFFERS at SC1 (365 instructions
    in changed regions) against the new base, exit 0: "check_cck_structure selftest: PASS".
The move, its reading of item 4 (g) and the discharge of the Spooky Town row are the freeze's (docs/gate5_freeze.txt section 3).

-----------------------------------------------------------------------------------------------------------------------------
5. Deviations
-----------------------------------------------------------------------------------------------------------------------------
 D4-1  build_identity_r0566.sh adapted at its declared refusal point (section 1). Not a change of the proof: the F name is the one
       spec 4.1 names for this case.
 D4-2  AT-7 and AT-8 read at the freeze verify (section 3).
 D4-3  This record is .txt: the session cannot create .md files; the coordinating session converts it.

Scratch (outside the repository, removed or kept as stated in docs/gate5_freeze.txt): /home/francesco/aminds-build/r0566-identity-out-g4
(the proof's outputs), /home/francesco/aminds-build/r0566-g4-bwt (the work tree that made B and R), r0566-cck-cache (the check's base
cache), r0566-cck-verify-wt.out, r0566-cck-selftest-wt.out.
