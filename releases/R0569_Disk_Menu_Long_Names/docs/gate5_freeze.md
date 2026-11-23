R0569, Gates 4 and 5: acceptance and the freeze, 2026-11-23
==============================================================

The session ran Gates 4 and 5 on Sonnet 5.5 (claude-sonnet-5-5), a subagent of the coordinating session; the project's
.claude/settings.json carries no model key. Gate 5 on Sonnet is the Gate Model Policy's default (rule 13): no deviation.
(Gate 0 ran on Opus 5.5, a recorded rule-14 deviation; Gates 1-3 on Sonnet.)

1. His words, verbatim
  - Gate 0, 2026-11-23 (docs/gate0/risposte.md): "a: tutte raccomandate (Recommended)" (D1 a, D2 a, D3 a). ADR-0086 Amendment A2 and
    specs/long_names.txt RATIFIED by them, text at commit 3716e09c.
  - The sitting, 2026-11-23, 17:02 (R0567's S1 boot, with R0569 stacked in the image by his D3 (a)). His report, as received:
    "desktop sì, puntatore sì, i tre titoli nella lista sì, Altered Beast parte sì."
  - The freeze, 2026-11-23, as received: "a: congela e unisci (Recommended)", to the question "Congelo R0569 e lo unisco a main?
    La nuova immagine di serie diventa kernel8-r0569-shipped.img, e kernel8-r0565-shipped resta come rientro."

2. AT-7, the board row: PASS (variant (a), no Spooky Town row)
  - The image: the stacked tree R0567 + R0569 (branch stack-r0567-r0569, commit a867917f = r0569-gate0 at 6349f5a1 merged into r0567-gate0),
    probe image kernel8-r0567-s1-usbprobe.img, sha256 99a2406b42cabe535e8d2e28bbd5e533833f6769c907fc2db136bc31ba43c589
    (record: releases/R0567_USB_Board_Probe/docs/gate3/stack_s1_r0569.txt on that branch, commit 7d5469db; check_cck_structure --verify
    on the stacked F tree: PASS, SC1 SAME STRUCTURE).
  - The capture: logs/r0567_s1_p2_usbprobe.log (in /home/francesco/projects/Aminds/logs; read only, never committed; root-owned; NUL
    bytes, read with grep -a), 64,421 bytes, 2026-11-23 17:02, sha256 66470278a5d5248ecfb436c10e01318a52687e1732d21092a45d50869a340474.
    Its lines: "[R0564] catalogue 1..31" (Altered Beast Disk 1 and Disk 2 at 1 and 2, Samurai at 23), zero "not in the catalogue" lines,
    "[R0479] disk change requested: Altered Beast ... (Disk 1 of 2).adf", "[R0463] storage: loaded ... bytes=901120", "[R0529] insert at
    field 6058". The three titles are in the list and Altered Beast starts: R-DM-LONGNAME's three missing names are listed and one loads.
  - The earlier capture logs/r0567_s1_usbprobe.log (1,598 bytes, sha256 b22de8381c5ce57406047db2e7a700632dbd29a8e630b36656ecdab73d264265)
    holds two boots that stopped inside R0567's probe before the machine started (his words: "aspetta ho sbagliato", "voglio rieseguire
    il test", "non ho aspettato a abbastanza, la schermata con i quadrati colorati dura almeno 1 minuto"). It is NOT a reading for R0569:
    the menu was never reached.
  - R0567's own verdict on the S1 boot (S1 VERDICT FAIL, an SError) belongs to R0567. R0569's rows do not depend on the probe; R0567 is
    not merged and is not part of this freeze.
  - Not read on the board, and said so: the machine of the sat image is the stacked probe image, not the shipped image bytes (section 3
    gives the relation); the sitting carried no Spooky Town rule-L row (variant (a); the check read SAME).

3. The shipped image and its identity
  - Recipe: releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh (derived from R0565's), run from a git archive of the
    commit, extracted outside every work tree, SOURCE_DATE_EPOCH=1795003200, aarch64-none-elf-gcc 15.2.rel1. Run on b70ca1d0 (the recipe's
    own commit; R0569's src/ equals the Gate 3 head 6349f5a1): output /home/francesco/aminds-build/r0569-ship.out, "ALL CHECKS PASS".
  - SHIPPED (name r0569-f, Wb13_1.adf, the F configuration: cores on, flip on core 2, cut, disk menu on): kernel8.img 955,620 bytes,
    sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a; ELF a84c6bf7c1cd680d71c5646df09233d13352fffd07ba75b9aefd0ab4705287f3.
    Built twice: kernel8.img and ELF cmp-identical. tools/check_rpi4_boot_image.sh: 41 PASS. No board-hash, core0-probe or usb-probe.
  - CONTROL (name r0565-f, the name the stacked tree's F used; same length as r0569-f): kernel8.img sha256
    b01d846d676605e2fe65b6cfbe3cb05a2a9f0bd78d8c7db4a7439527454e90df = the stacked tree's F image, cmp-identical to
    /home/francesco/aminds-build/stack-s1/build-F/kernel8.img. So R0569 alone builds the stacked F byte for byte (R0567's AT-2 holds
    where it was measured), and the shipped image differs from it in exactly one byte: the name's last digit ('9' for '5', offset
    952,349). Every executed byte is the stacked F's.
  - The sat image (the probe, USB_PROBE=ON) is not the shipped image: it is the stacked tree's research build. What the sitting read of
    R0569's code is the stacked tree's code under the probe option; the shipped image's own code is read here by identity with the
    stacked F, by the host tests (section 4) and by check_cck_structure (section 5).
  - Identity again, on the freeze commit and on the merge commit that lands on main: see sections 7 and 8.

4. Acceptance (Release Document AT-1..AT-8)
  - AT-1 met at ratification. AT-2..AT-5 (T-LN-CAT 320/320, T-LN-LOOK 24/24, 24.6M rows equal to R0564's composer, T-LN-SWAP 20/20,
    T-LN-FAT 38/38; R0564's tests amended where their assertions live) and AT-6 (20 of 20 mutant runs killed; the full verify) per
    docs/gate3_record.md. AT-6's verify is repeated on the freeze commit (section 6). AT-7 per section 2.
  - What changed in src/: am_disk_select.h AM_DISK_SELECT_NAME 64 -> 256; am_disk_menu.c one line (the list row through dm_put3). The
    machine is unchanged: no file under reference/, src/machine/ or include/ differs (git diff 09a66ad7 6349f5a1 -- reference src/machine
    include is empty), so no Reference correction and no tag.
  - The .bss map: every object placed after g_disk_select moves by exactly 0xC000 (Gate 3 record section 6; computed).

5. check_cck_structure.sh (ADR-0023 D-A3.8 item 4)
  - The reading: SAME on the Gate 3 tree (SC1 enter_one_cck.part.0 SAME STRUCTURE, 2800 instructions, 539 internal branches equal; all
    SC2 functions SAME; "check_cck_structure: PASS"), and SAME on the stacked tree's F. No obligation from item 4 (f).
  - THE BASE IS NOT MOVED. Item 4 (g): the base moves "only in a release's freeze commit ... to that release's own F Spooky Town image
    built by its F recipe from the freeze commit ... (i) when the check read PASS for that release, or (ii) when the check read DIFFERS
    and that release's sitting carried the Spooky Town rule-L row on that code and rule L held ... Moving is not required: an unmoved
    base keeps the comparison against R0564's sat image" (the text as ratified; the script's current pin is R0565's sat c3 image 8d83b210,
    moved by R0566's freeze). Reading: (i) literally permits a move here, because the check read PASS. The session does not move it:
    (1) moving is not required; (2) R0566's move was argued on the base "pinning a board reading" (R0565's boot 3, rule L in all 79
    windows, the very bytes); R0569's own F Spooky Town image was never sat, and its .bss moved by 0xC000, so a base at R0569 would pin
    bytes with no rule-L reading; (3) the obligation, not the base, carries a board reading, and the unmoved base still compares against
    the last image sat with Spooky Town. The text does not forbid a move; the reading above is the session's, recorded so that it can be
    checked; if he wants the base moved to R0569's F Spooky image, it is a later freeze's commit (item 4 (g)) or his word.
    BASE_COMMIT 836a7801, BASE_IMG 8d83b210, BASE_ELF cf3d89b7 stand.

6. The verify (AT-6 repeated at the freeze)
  - A clean clone of the freeze commit a6b15315 (/home/francesco/aminds-build/r0569-freeze-verify, cloned from /home/francesco/projects/Aminds,
    git status empty), cmake -DCMAKE_BUILD_TYPE=Release, `cmake --build build-verify -j3 --target verify` under nice -n 19 and
    flock -x /home/francesco/aminds-build/.timing.lock, alone on the host (nothing else of mine running; the machine idle). Log
    /home/francesco/aminds-build/r0569-freeze-verify1.log (outside the repository), 48,470 lines.
  - Attempt 1: VERIFY_EXIT=2, and ONLY at the last step, R0541 T-WAKE-LAT ("[FAIL] real: p90 625 ns", threshold 550 ns; "T-WAKE-LAT: 1
    failure(s)"). Every step before it ran to its end: 33,315 "[PASS]" lines, and the only other lines holding "FAIL" are PASS lines
    that name a failure on purpose (mutants and negative controls). No other test failed, R0536 T10/T11 included; goldens unchanged.
  - T-WAKE-LAT is a host-timing test (the same flake as R0565's freeze). Re-run alone under the lock on the same binary: three runs
    p90 584, 875, 667 ns (fail), then the watch (/home/francesco/aminds-build/r0569-wakelat-watch.sh, log r0569-wakelat-watch.log, 40
    tries cap): tries 1-3 fail (667, 2,750, 584), try 4 PASS (375), 5-7 fail (584, 666, 792), tries 8-10 PASS (125, 166, 125 ns): "CALM:
    3 consecutive passes", 17:36. The code under test (src/machine, the cores' wake protocol) is untouched by R0569, and the same code's
    Gate 3 verify (a291703b, attempt 4, VERIFY_EXIT=0) passed it. Read: a host-timing flake, not a defect; recorded as the R0565 freeze
    recorded it. A second full verify was not run: nothing but the timing of one test failed, and it passes alone when the host is calm.
    [2026-11-23: this said a second full verify was not run, true until the coordinating session ran one, as R0565's freeze did. Fixed,
    not worked around.] Attempt 2, by the coordinating session: a clean clone of main d8918716 (the merge 2ed778d4 plus the records'
    .md conversion, no code change), `cmake -DCMAKE_BUILD_TYPE=Release`, `cmake --build build-verify -j3 --target verify` under nice -n 19
    and flock -x /home/francesco/aminds-build/.timing.lock, 17:38:57-18:42:28: VERIFY_EXIT=0, 34,529 [PASS], no [FAIL] line, T-WAKE-LAT
    included (log /home/francesco/aminds-build/r0569-verify2.log).

7. The freeze commit's build inputs
  git diff b70ca1d0 a6b15315 -- src include firmware tools tests third_party reference CMakeLists.txt lists no file: the freeze commit
  adds documents only, so section 3's identity (run on b70ca1d0) is the identity at the freeze commit; the recipe is run again on the merge
  commit (section 9).

8. Tag, merge, delivery
  - No Reference correction, no tag. Branch r0569-gate0 (main 09a66ad7 already contained). The merge into main: --no-ff, citing his words.
  - Delivery: /home/francesco/aminds-target-images/kernel8-r0569-shipped/ (kernel8-r0569-shipped.img, config.txt = src/hal/rpi4/config.txt
    with only kernel= changed plus an Italian first comment line, SHA256SUMS). kernel8-r0565-shipped/ stays as the rollback;
    kernel8-r0567-s1-usbprobe/ (R0567's sitting folder) and rp2040-firmware/ stay; kernel8-r0563-shipped/ (two rollbacks back) removed.
    The RP2040 firmware is not touched.
  - Closed: R-DM-LONGNAME. Opened by A2 and carried: R-DM-CUTSAME. R0567 is not merged.

9. The identity on the merge commit that lands on main
  The merge commit 2ed778d4 (main 09a66ad7, which had not moved, plus r0569-gate0 at 24e77270; its tree equals the release branch's):
  build_shipped_r0569.sh 2ed778d4 (output /home/francesco/aminds-build/r0569-ship-merge.out): "R0569 SHIPPED: ALL CHECKS PASS": shipped
  kernel8.img daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a built twice cmp-identical, ELF a84c6bf7...; CONTROL
  b01d846d... = the stacked F; shipped vs control one byte; check_rpi4_boot_image 41 PASS. The delivered file
  /home/francesco/aminds-target-images/kernel8-r0569-shipped/kernel8-r0569-shipped.img is cmp-identical to it.
  Delivery listing: kernel8-r0565-shipped/ (rollback), kernel8-r0567-s1-usbprobe/ (R0567's sitting folder), kernel8-r0569-shipped/,
  rp2040-firmware/, fw-2026-10-06/, SHA256SUMS (relative paths, sha256sum -c: 7 OK). kernel8-r0563-shipped/ removed (its three files
  checked first: the image, config.txt, SHA256SUMS).

10. Deviations
  1. This record was written as .txt (the session cannot write .md files) and converted by the coordinating session (604676b7, d8918716).
  2. The sitting read the stacked probe image, not the shipped bytes (section 3). By his D3 (a) and his freeze decision.
  3. check_cck_structure's base left unmoved (section 5), by the session's reading of item 4 (g).
