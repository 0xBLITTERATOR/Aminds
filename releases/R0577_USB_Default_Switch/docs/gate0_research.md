# R0577 Gate 0 research - Native USB Input P6: the default switch and the acceptance

Date 2026-12-01. Model in force: Sonnet 5.5 (claude-sonnet-5-5), no subagent, no deviation. The decision for the release is in section 10.
Branch `r0577-gate0` from `main` 68bfb0a5 (R0576 FROZEN 2026-12-01). R0577 is unused (grep of `releases/`, the state files and `git log --all` found none).
Nothing in `src/` changes at Gate 0; nothing was run on the board; no board result is claimed. One host probe was run on the PC (section 3, `docs/gate0/pair_probe/`).

Grades: [REPO f:l] this repository at main 68bfb0a5; [OBS] a board observation on record (a frozen release's log or record); [PROBE] this release's host probe; [INF] inference of this record;
[CONV] a convention proposed, with its reason (Manifest 7.2). No outside source is consulted: the release has no controller, PCIe, chipset or HID subject of its own, so there is no sources list
(R0574 had one for the VL805; R0576 had none).

## 0. What the release is

The Roadmap's P6: "USB becomes the default input; the RP2040 path stays buildable (Q5 a, A5); the acceptance" [REPO Aminds_Strategic_Roadmap_v2.4.md:405-409 table, :439-446 acceptance].
The ledger row: "P6 delivers two images" by his "a" of 2026-11-28: the shipped image switches to USB, and an RP2040-input image is built and delivered beside it at every freeze from P6 on
(one input source per image, A5, unchanged) [REPO NATIVE_USB_INPUT_MILESTONE_STATE.md:79]. Everything before it is behind options that are off by default (U8, state :58).

## 1. What the shipped image is built with today, and what P6 turns on

1.1 The shipped image F is `kernel8-r0575-shipped.img`, 993,420 bytes, sha256 854bb47bc0908f8ee1fe523733308afe4833e85474465c6d1416af0dfaeda817 [OBS /home/francesco/aminds-target-images/SHA256SUMS;
`ls` on the folder]. It is the default configure with the Kickstart ROM and `-DAMINDS_DISK_IMAGE=Wb13_1.adf` and no other option [REPO releases/R0575_Menu_Frame/tests/target/build_images_r0575.sh:43-52]. Its banner: `layout=default
kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk-menu=on ext-drives=on disk=Wb13_1.adf` [OBS strings of the image]. The probe's own rebuild of F from main reproduces
that sha byte for byte [PROBE pair_probe_output.txt, "built a 854bb47bc090 993420"].

1.2 The four USB options are all OFF by default and are never set ON by a computed default [REPO src/hal/rpi4/CMakeLists.txt:334 AMINDS_USB_HOST, :337 AMINDS_USB_KBD, :340 AMINDS_USB_PTR, :344 AMINDS_USB_PAD].
The chain of needs: PAD needs PTR needs KBD needs HOST [REPO :912-920]; HOST needs the flip core, the Kickstart ROM, and is refused with the board hash, the K instrument and the USB probe
[REPO :897-910]. The definitions: `AM_CORES_USB`, `AM_CORES_USB_KBD`, `AM_CORES_USB_PTR`, `AM_CORES_USB_PAD` [REPO :925-940]; the banner tokens `usb-host=on usb-kbd=on usb-ptr=on usb-pad=on` [REPO :473-484].
P6 turns these four ON for the shipped configuration (the Roadmap names the keyboard, the mouse and the joystick: A5 one source per image; R0576's pads are the joystick the acceptance reads).

1.3 THE DRIVES. `AMINDS_EXT_DRIVES` has a COMPUTED default: ON for the shipped configuration, and `NOT AMINDS_USB_HOST` is one of its deny terms [REPO :354-361, the term at :358]; configuring both explicitly is refused
(R0572-1, [REPO :893-894]). Every USB image so far (R0573 S3a, R0574 S3b, R0576 S4) is therefore the shipped configuration WITHOUT DF1-DF3: R0576's banner has `usb-host=on ... usb-pad=on disk=spooky_town_fixed.adf` and no
`ext-drives=on` [OBS strings of kernel8-r0576-f.img]. For P6 this means: the default switch must lift the deny term and the refusal, or the shipped image would lose DF1-DF3 (R0573's D2 a text: "o l'immagine di serie perderebbe i drive",
[REPO releases/R0573_USB_Keyboard/docs/gate0/risposte.md, D2]). ADR-0086 A4.5 gives the pair to P6: "Native USB Input's P6 (the default switch) plans and reads rule L, and the Oracle, on the image carrying both ... (his D2 a of 2026-11-26)"
[REPO docs/adr/0086-disk-menu.md:1004]. This is the single largest new fact of P6: the pair has never been built by the project, measured, or booted. [PROBE: section 3 below builds it on the PC.]

1.4 THE MMU. With `AM_CORES_USB` defined the default image gains two descriptors in `build_tables()`: g_level2_top[490] (the PCIe root complex block 0xFD400000) and g_level1[24] (the outbound window 0x6_0000_0000), both
Device-nGnRnE [REPO src/hal/rpi4/mmu.c:19, 102-117, 150-155]. No new MAIR attribute, TCR, SCTLR or enable-sequence change [REPO ADR-0089 D3, docs/adr/0089-native-usb-board-probe.md:190-203]. The register row R-MMU-LOWPERI
(0xFC000000..0xFDFFFFFF is mapped Normal cacheable in EVERY image though the datasheet makes it main peripherals in Low Peripheral mode; no driver uses it; the USB images map one 2 MiB block of it Device) names P6 as owner
"or the first release that uses another peripheral below 0xFE000000" [REPO state :102; ADR-0089 :645]. ADR-0089 D3.3 recorded why it was not fixed: moving MMU_DEVICE_BASE to 0xFC000000 changes sixteen descriptors in every
image and two scans take 0xFE000000 as the window (tests/den_worker_scan.py:35, tests/flip_worker_scan.py) [REPO ADR-0089 :198-202]. [INF] Fixing it at P6 would change the RP2040 image too (section 2.3). It is a design choice for Gate 1
(recommended: stays recorded, the USB image's one extra Device block is the only change; his question 4).

1.5 Anything else that changes with the switch [INF from the code read]:
- the .bss and the image size: the pair is 1,132,404 bytes against 993,420, .bss 19,412,224 against 18,543,872 [PROBE]; `tools/check_rpi4_boot_image.sh` (its .bss bound) PASSES on the pair, 43 [PASS], 0 [FAIL] [PROBE];
- the computed defaults and their closed-world check (CD7: every AMINDS_* input of the board CMakeLists is a term of the condition or in the exemption list, [REPO tests/check_cores_default.sh:19-20]) need the four options' defaults written as terms, with the same deny terms as the drives (research, bench, calibration, probe, hash images) [CONV];
- AMINDS_BOARD_HASH is not a deny term of the drives' default [REPO :350] but IS refused with the USB host (R0568-4, [REPO :906-907]): if the USB default had no deny term for it, every existing H build (board_compare.sh, R0575's recipe: `-DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON`) would stop configuring. The deny list of the USB default has to contain the hash image until the hash image with USB exists (section 3.3) [INF, confirmed by the probe's refusal text].

## 2. What "two images" means

2.1 By his "a" (2026-11-28) [REPO state :79]: the shipped image switches to USB; an RP2040-input image is always built and delivered beside it at every freeze from P6 on. One input source per image: UART0 (the RP2040) or the
virtual wire (USB); "no option selects the UART path: it is simply the body the macro does not select" [REPO releases/R0573_USB_Keyboard/specs/usb_keyboard.md:KB-3.6, line 134]. The two images therefore differ only in
USB_HOST/KBD/PTR/PAD (and, for the pair, the drives are in both). The RP2040 image is `-DAMINDS_USB_HOST=OFF` (or the explicit OFF of the four) on the P6 tree.

2.2 Delivery today: a folder `kernel8-rNNNN-shipped/` holding `kernel8-rNNNN-shipped.img`, a `config.txt` (the tree's `src/hal/rpi4/config.txt` with only `kernel=` changed and a one-line Italian comment first) and a `SHA256SUMS`,
in /home/francesco/aminds-target-images/ [OBS the folders and SHA256SUMS; REPO build_images_r0575.sh:61-67]. The RP2040's own firmware is `rp2040-firmware/aminds_kbd-r0564.uf2`, never reflashed in this milestone [REPO state :60].
[CONV] P6 delivers two folders from one tree: `kernel8-r0577-shipped/` (the USB image, the one CLAUDE.md item 1 names) and `kernel8-r0577-rp2040/` (the same configuration with the four USB options OFF). The name is the session's; the sha of each is in
the freeze record and CLAUDE.md names both.

2.3 [INF, to be proved at Gate 3 by T-ID] Because every USB line is under `AM_CORES_USB*` or `if(AMINDS_USB_*)` (the identity of R0573, R0574 and R0576 hold on that: nine images cmp-identical at B and R, [REPO R0576 build_identity_r0576.sh header]),
the RP2040 image can be BYTE-IDENTICAL to `kernel8-r0575-shipped.img` (854bb47b...), which he has run for real since 2026-11-30. That is the strongest claim available for the rollback: the image he already trusts, not a new build of it.
It holds only if P6 changes nothing common to both images; the MMU move of R-MMU-LOWPERI would break it (section 1.4). It is a design target for Gate 1, not yet a fact.

2.4 THE ROLLBACK (N3 a): "the RP2040 path stays buildable as the rollback for one milestone, until the closure of the first milestone opened after P6's freeze; then a release that removes it is proposed to him"
[REPO Roadmap v2.4:410]. His later word, 2026-11-28, "no lascerei sempre l'input RP2040 sino a quando possibile", HOLDS R-USB-RP2040-OUT: the removal is NOT proposed at any milestone's closure, and with P6's two images the RP2040 image
is a delivered image, not only a rollback [REPO state :105]. So the rollback at P6's freeze is the delivered RP2040 image (and `kernel8-r0575-shipped` while it is the same bytes); the end clause of N3 a is superseded by his word. Nothing to ask.

## 3. The pair, the host probe, and the board-hash image

3.1 [PROBE, `docs/gate0/pair_probe/`] On main 68bfb0a5, in a scratch copy where only refusal R0572-1 is removed, `F + AMINDS_USB_HOST/KBD/PTR/PAD=ON + AMINDS_EXT_DRIVES=ON` configures and builds from the unmodified sources:
banner `... flip-cut=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on ext-drives=on disk=Wb13_1.adf`; 1,132,404 bytes.
- R0563's `check_cck_structure.sh` strict, shipped F against the pair: PASS; SC1 `enter_one_cck.part.0` SAME STRUCTURE (3,128 instructions, 610 internal branch targets), every SC2 function the same (the tick's clones, the bus calls,
  the hand-overs, the cores' spin), SC3 information only.
- `check_usb_worker.sh` on the pair's ELF: 23 [PASS], 0 [FAIL] (U1-U12, K1-K8, X1-X3); `check_rpi4_boot_image.sh`: 43 [PASS], 0 [FAIL].
So the pair needs no new code for the machine side: it is a configuration, a removed refusal and a changed deny term. What is NOT shown: how it behaves on the board (rule L, the F12 tabs F1-F4 and DF1-DF3 driven by the USB keyboard, the drain), and the menu's host map for the USB keyboard
with drive tabs (R0573 proved the F12 open and swap on the drive-less image only [OBS section 4]).

3.2 The ADR text: A3.11's clause is restated by ADR-0086 A4.5 to be P6's; P6 amends the computed default of `AMINDS_EXT_DRIVES` (ADR-0091 A1.2: the deny term `AMINDS_USB_HOST` goes; R0572-1 goes) [REPO ADR-0091 A1.2, CMakeLists.txt:347-361].

3.3 THE BOARD-HASH IMAGE WITH THE USB HOST (his D3 a at R0573: "rinvio a P6"). The acceptance reads "the board Oracle PASSES on Workbench 1.3's board-hash form with typed input" [REPO Roadmap v2.4:441; state :52].
R0573's KB-3.4 states the facts [REPO releases/R0573_USB_Keyboard/specs/usb_keyboard.md:122-133]: R0568-2 makes the USB host need the flip core; refusal (16) refuses the flip core with the hash image (ADR-0084 D15.3: the hash image has no
presentation window and is built with the flip core off); R0568-4 refuses the host with the hash image. So the image the acceptance needs is "a hash image WITH the USB host and core 3's worker and WITHOUT a flip core, a configuration that exists
nowhere". [PROBE] confirms: configuring H (R0575's recipe) plus the four USB options stops at CMakeLists.txt:900 "AMINDS_USB_HOST=ON needs AMINDS_FLIP_CORE=ON". What P6 must change: ADR-0090 D2.2 (the need of the flip core, R0568-2; the refusal with the hash,
R0568-4) and U1's wording "AFTER the core-2 branch" [REPO docs/adr/0090-native-usb-host-stack.md:307] which in an image without a core-2 branch has nothing to follow; a new CMake combination; and a new justification that the hash is not perturbed by a live core 3
(HK10; the row R-USB-HASHUSB, [REPO R0573 specs:730-731]). The code does not obstruct it: `smp_entry.S` places core 3's branch under its own `#ifdef AM_CORES_USB`, independent of the flip branch [REPO src/hal/rpi4/smp_entry.S:248-258]. D15.3 is untouched
(the configuration has no flip core, which is what it prescribes). R0573 states the cost of the deferral: "if that configuration does not build or the Oracle FAILs there, it is found at the milestone's last release, before the default switch" [REPO specs KB-12.8, line 517-521].
This is NEW ARCHITECTURE (an amendment of ADR-0090 D2.2, a worker on core 3 beside a core 1 and no core 2) and it drives the model decision (section 10). [INF] the host can show the equivalence part (T-WIRE: the same bytes through the bridge directly and through the wire give the same events,
[REPO R0573 specs KB-12.8]); the board shows that a live core 3 does not perturb the hash.

## 4. The acceptance (state :52) mapped to what the board has already proved

All the board images below were drive-less USB images (section 1.3) on Spooky Town or Workbench 1.3 diskettes, read by readers that enforce their rules. "Where" cites the frozen record.

| acceptance item (S3, on the image P6 ships) | already proved on the board | where | new at P6 |
|---|---|---|---|
| keyboard types in Workbench 1.3 | yes, S3a repeated PASS (his 1-5, 7; a diskette that boots to a Shell) | R0573 docs/gate4_record.txt:3-4 | on the shipped pair |
| Caps Lock locks and the LED follows | yes (led=5/5, his "il LED segue") | R0573 gate4_record.txt:3, gate5_freeze.txt:5 | on the shipped pair |
| the reset combo resets | yes (three guest resets followed in every later sitting) | R0573 s3a_reading_2; R0576 reading_s4.txt "3 guest reset(s)" | on the shipped pair |
| F12 opens the menu and a swap is made | yes, Wb13_1.adf then Bubble Bobble.adf, each with a guest reset | R0576 reading_s4.txt SWAPS; R0574 gate4_record.txt | on the pair: the menu has the DF1-DF3 tabs (F1-F4); a swap into DF1 by the USB keyboard was never read |
| the mouse moves the pointer and clicks | yes (his 2-5 at S3b; q2-q4 again at S4); left selects an icon, right opens the menu bar | R0574 gate4/risposte.md; R0576 gate4/risposte.md | on the shipped pair |
| a joystick moves and fires in a title that reads it | yes: Bubble Bobble (R0574 his 6 and 10; R0576 q5, q6, the Competition Pro). "Pang among R0565's games" is the Roadmap's example, not a requirement of the text ("a title that reads it") | same | on the shipped pair |
| unplugging a device releases its keys | keyboard yes (two detach records, dm_orphan 0, his 6); joystick yes (R0574 his 7, R0576 q8); MOUSE NOT reached on the board (his 8 "N/A", pt_unmount 0) | R0573 gate4_record.txt:4; R0574 gate4_record.txt; R-USB-PTR-UNPLUG-BOARD | the mouse step, if he adds it (his question 3) |
| every standard HID joystick | PC proof; on the board the Competition Pro and the receiver's two interfaces read `notjoy` (S4 PASS) | R0576 reading_s4.txt HP9 NOT-REACHED; R-USB-PAD-REAL | his decision at the milestone's closure (question 5) |
| the board Oracle PASSES on Workbench 1.3's board-hash form with typed input | NOT proved: no H image carries the wire (his D3 a) | R0573 KB-12.8; section 3.3 | the whole row: the H image with USB, boot and `[BI]` replay on the host |
| rule L holds on Spooky Town with USB on and a keyboard and a mouse attached | yes on drive-less USB images (section 5); never on the pair | R0573 20 windows, R0574 9, R0576 14, 0 violated | on the pair, up to the menu's opening |
| core 0's drain cost measured by the core-0 probe | yes: 4341 cycles a line (keyboard, R0573, boot 2), 2517.3 (mouse and joystick, R0574 boot 2), against the UART's 3091.05; information, never a criterion | R0573 gate4_record.txt:5; R0574 gate4_record.txt | on the pair (a third boot, information) |
| the RP2040 image still builds, the rollback | host: R0566's move check; every later identity (the RP2040 default built and cmp-identical in nine images) | R0566 check_usbhid_move.sh; R0576 build_identity_r0576.sh | the delivered second image; no boot if byte-identical to r0575-shipped (his question 2) |
| until P6, the default images are byte-identical (U8) | yes at every freeze (R0573 six images, R0576 nine) | R0573 gate5_freeze.txt:3; R0576 identity | ENDS here: re-pinned (section 6) |

What R0573 deferred to P6 (his D2 a, D3 a) [REPO R0573 gate5_freeze.txt:2]: (D2 a) the pair USB + drives, planned and read by P6; (D3 a) the board Oracle with the USB keyboard on the hash image. Both are the "new" column above.
Minimal sitting by this map [CONV]: ONE boot of the shipped pair (everything the host cannot decide: keyboard, mouse, joystick, unplug, swaps incl. DF1, rule L on Spooky Town up to the menu, in the order of R0576's run sheet), ONE boot of the hash image with USB
(the Oracle), and, if he wants it, ONE boot of the core-0 probe pair (information only). Nothing else is new. The sitting's questions to him are the two he can decide (questions 1-3).
The reader: derive it from R0576's `tests/target/read_s4.py` (it enforces R-S3B-READER-TORN's rule) rather than `read_s3b.py` [REPO state :108].

## 5. The timing risk: rule L on the default image with USB on

Rule L's criterion is `lead_min_us >= -5,000` in every 5-second window, ratio = 100 and throttled 0, from the start up to the menu's first opening; windows after the menu opened are information, never judged [REPO R0576 reading_s4.txt verdict table; R0574 rule as written].
Readings on the USB images (drive-less) [OBS, the readers' own counts; the minima are the smallest `lead_min_us` of the status lines before the first `menu opened` line in the saved logs, read by this record with a one-line script, same window counts as the readers (20, 9, 14)]:
- R0573 S3a boot 1: 20 windows up to the menu, 0 violated; minimum -1,888 us; after the menu (information) the worst -2,501 us [REPO R0573 s3a_reading_2.txt:27].
- R0574 S3b boot 1: 9 windows, 0 violated; minimum -2,066 us; after the menu the worst -440 us [REPO R0574 gate4/reading_n5.txt:7, 14].
- R0576 S4: 14 windows, 0 violated; minimum -1,965 us; after the menu the worst -3 us [REPO R0576 gate4/reading_s4.txt RULE-L, INFORMATION].
The shipped F on Spooky Town (UART, drives on): minimum -1,805 us (R0572's c1) and -1,795 us (R0575's c2), same method. So the USB adds roughly 100-270 us of lead at the worst window and leaves about 2.9-3.1 ms of margin to the -5,000 us criterion. [INF]
What is NOT read: the pair (drives AND USB together): the machine now carries three more drive profiles (AM_EXT_DRIVES on every unit changes the layout of the machine's types) beside core 3's worker. The host structure of the tick is the same (section 3.1), which is the property
rule L's failure at R0563 turned on, but "a structure check cannot see a layout" is exactly why rule L is read on the board. The risk is moderate and named: K6-style (the K range and the closed lists) does not change; the timing of the pair is the one number to read.
If the pair FAILS rule L: a corrective release (a FAIL is the board's answer, R0573 AT-8), and the shipped image does not change (the freeze is after the sitting).

## 6. What changes for the host checks (the pins of "default byte-identical")

[REPO] places that pin or resolve the default, to be re-pinned or re-read at P6:
- The release-local identity scripts (`build_identity_r0573.sh`, `r0574.sh`, `r0576.sh`, R0575's `tid_r0575.sh`, R0568's, R0567's): each builds "F" as the default configure and compares it with the shipped sha (R0576: SHIPPED_SHA 854bb47b..., line 36; I1 line 184). They are registered DISABLED and run by name
  [REPO CMakeLists.txt:3764-3766, 3800-3802], and are frozen history: they are never run again on a post-P6 tree as written (the default is no longer F). P6 writes its own T-ID: (a) `-DAMINDS_USB_HOST=OFF` (the RP2040 image) == kernel8-r0575-shipped.img if section 2.3 holds, else the new RP2040 pin; (b) the default configure == the new shipped image == the explicit
  four-ON spelling; (c) the research and bench images (probe, core-0 probe, hash image, K, calibration) still what they were, by their deny terms.
- `tests/check_cores_default.sh` (R0543, amended per release): CD1 the pinned declared patch of the board CMakeLists, CD2 the 32-row matrix (each configuration's expected `R0568 usb host:` witness), CD3 the built default holding or not holding tokens, CD7 the closed world (every AMINDS_* input a term or an exemption: the four USB options
  are exempt today, [REPO :90, 94, 97]); all of them need the new terms/exemptions and the new default witness `R0568 usb host: ON`.
- `tests/r0542_frozen_view.py`: the layered reverse-apply of every release's declared patch (R0567_DECLARED ... R0576_DECLARED, nineteen layers) resolves `AM_CORES*` conditionals OFF to show the shipped view; P6's edits of the defaults are not under a macro, so P6 adds a twentieth layer or restates the view's definition of "shipped" [REPO tests/r0542_frozen_view.py:409-444, 509].
- `tests/check_usb_worker.sh` (U1-U12, K1-K8, X1-X3): the K rows run when the banner has `usb-kbd=on` and the fixtures FX3-FX5; on verify's case (no ELF) they are skipped, stated. On the pair's ELF they PASS [PROBE]; the fixture of the shipped candidate (FX5, R0576's cut) is re-cut for the pair if the K lists move (they do not: section 3.1).
- `check_cck_structure.sh` (R0563's tools): its base is "R0572's F Spooky image", moved at R0572's freeze [REPO CLAUDE.md:46]; at P6 the base moves again, to the RP2040 image if it is byte-identical to r0575 (the base stays the same ELF), and the candidate is the pair. Strict PASS on the host already [PROBE].
- `tools/check_rpi4_boot_image.sh` (the .bss bound) and main.c's `_Static_assert`s (CD4: 5,060,736 and 1,486,096) on the pair: PASS [PROBE for the former].
- `tests/check_kbd_drain.sh` T-DRAIN (the drain's shape: OFF = today's), R0541's `off_preprocessed_identity.sh`, `cores_offbuild_identity` (disabled), the R0573-R0576 `r05NN_*` tests that build with the options explicitly: they build with their options typed, so they do not change, but each whose script passes no `-DAMINDS_USB_HOST=OFF` while expecting "the RP2040 default" must be re-read [INF, Gate 3 does the sweep by grep].
- The state files and CLAUDE.md item 1 (the shipped image's name and sha).

## 7. The register rows due at P6 or the milestone's closure

Needing his decision NOW (Gate 0; the questions):
- R-MMU-LOWPERI (owner P6): fix (move MMU_DEVICE_BASE, sixteen descriptors in every image, two scans, the RP2040 image no longer r0575's bytes) or keep recorded. Question 4.
- The sitting's scope, which his rule "il minimo e l'essenziale" bounds: the core-0 probe boot (question 1); whether the RP2040 image is booted (question 2); the mouse-unplug step R-USB-PTR-UNPLUG-BOARD (question 3).
- R-USB-PAD-REAL and R-USB-PAD-IDENT (his decision "at the milestone's closure", AT-9, R0576 spec O6): whether to add a pad of his to the sitting, or to settle at the freeze. Question 5.

Not his, settled by the design and ratified at Gate 2: R-XD-USBXD (the pair: sections 1.3, 3); R-USB-HASHUSB (section 3.3); R-USB-KBD-STALL (owner P6: a `polls` stall with a key held, read by the reader; no action unless seen); the computed defaults (section 6); delivery names (2.2).
Held by his word, no question: R-USB-RP2040-OUT (HELD 2026-11-28); the two-image decision; N3 a's rollback (section 2.4).
Stay as opened, no P6 action (their triggers are their own): R-USB-PAD-MULTICOLL, -MULTIPKT, -DPAD, -LONG, -TOORID, -POOLFULL (a later release), R-USB-TWOPLAYER (his request), R-USB-LSFS-SPEED, R-USB-KBD-MULTI, R-USB-KBD-DROP, R-USB-KBD-LOCKRESET, R-USB-KBD-RANGE,
R-USB-REINIT, R-USB-INTXHCI, R-USB-DATASHEET (Q4 a), R-USBP-FWEVID, R-USBP-RCRESET, R-KBD-SOTA, R-PRES-CORE3, G-GIC, R-SMP-ASYNC, R-DM-FWHASH, R-DM-JOY (the joystick: read at P6 by N4 a, answered in section 4), R-DM-PROBE-L (binds the sitting: rule L never on a probe image).
R-S3B-READER-TORN: closes when P6's reader has the same rule as `read_s4.py` (it will, if derived from it) [state :108].
R-OTHERPAD closes at the milestone's closure with his decision on REAL and IDENT [state :87].

## 8. Failure modes and rollback

- Rule L fails on the pair (the structure is the same, the layout is not read): a corrective release; the shipped image is not switched until the freeze, so nothing is lost; the rollback image is the RP2040 image (and r0575-shipped).
- The pair does not boot or a drive tab misbehaves with the USB keyboard: the same; the USB image without drives is the sitting image of R0576 (kernel8-r0576-f) and stays on disk.
- The board-hash image with USB does not build, or the Oracle FAILs (a live core 3 perturbs the hash, HK10): found at the sitting; the recorded cost of D3 a. Options then: a corrective release, or his decision to read the Oracle on the RP2040 hash image (today's) and record the USB path's hash equivalence as host-only (T-WIRE). That is HIS call at that moment, not asked now.
- A USB fault on the shipped image leaves him without a keyboard: the RP2040 image is delivered beside it and boots with the Pico (Q5 a's reason). The Pico is never reflashed.
- A hot-plug fault, a device not enumerated, a hub fault: core 3 halts alone, the machine runs, only input is lost [REPO Roadmap v2.4:412]; R-USB-KBD-STALL (keys stay down), R-USB-REINIT (no re-initialisation of the VL805).
- A build error on a post-P6 tree: every H and research recipe that types its own options and relied on the default must be re-spelled; Gate 3 sweeps for them by grep (section 6).

## 9. Dependency analysis and the declared regions (rule 3)

Dependencies: every unit is FROZEN and on main (R0566-R0576); no unfrozen artifact is built on. R0577 is a SINGLETON release (it carries new architecture, section 3.3). Concurrent releases open: none in this milestone; SIMD Paths has R0561 held (needs a rebase onto main), whose region
(the lazy CIA) is disjoint [REPO CLAUDE.md:44]. Declared regions (expected; Gate 1 declares them exactly): `src/hal/rpi4/CMakeLists.txt` (the defaults of the four USB options, the drives' deny term, R0572-1, R0568-2 and -4 as they touch the hash image, the banner), `src/hal/rpi4/mmu.c` ONLY if question 4 is b,
`tests/check_cores_default.sh`, `tests/r0542_frozen_view.py`, `tests/check_usb_worker.sh` fixtures if the K lists move, `CMakeLists.txt` (the root: the release's own tests), `src/hal/rpi4/main.c` and `usb_boot.c` only if the hash image needs a change in what the worker does without a flip core (to be shown at Gate 1; the probe says the code does not obstruct it).
No unit in `src/hal/usbhid/` and no firmware changes.

## 10. Model decision (rules 10-14), once

The milestone's policy: Sonnet for P4-P6 "unless their own Gate 0 finds new architecture or state" [REPO state :65-67; Roadmap v2.4 "The model policy"]. This Gate 0 finds it, in ONE place: the board-hash image with the USB host and no flip core (section 3.3, R0573 KB-3.4's own words: "a configuration that exists nowhere"): an amendment of ADR-0090 D2.2
(the host's need of the flip core, its refusal with the hash), U1's wording, a new justification (HK10) that a live core 3 does not perturb the board hash, and a boot of it. The rest is the pattern of R0573-R0576 reused (the options, the identity scripts, the K-range checks: the probe shows the pair needs no new code).
**Decision: ESCALATE per rule 13: Gate 2 (blind architecture review, including the amendment's text) and Gate 3 (tests and implementation) on Opus 5.5; Gates 0, 1 and 5 on Sonnet 5.5; Gate 4 is the sitting and its reading by the coordinator. No Fable.**
The alternative (stay on Sonnet) would make a configuration that exists nowhere be reviewed by the model the policy reserves for the routine; the cost of Opus is two gates. The single named escalation inside it (rule 13, second bullet) stays Gate 4's.
A model that cannot be arranged is a recorded deviation, never a stop (CLAUDE.md). The coordinating session may override with a recorded reason (rule 14).

## 11. Not found, not assumed

- No board measurement of the pair exists; the host structure check is not a timing proof.
- Whether the Oracle passes on a hash image with a live core 3 is unknown (HK10 NOT-REACHED).
- Whether a real USB keyboard drives the F12 menu's DF1-DF3 tabs: not read on the board (R0572 read the tabs with the RP2040 path, drives on; R0573 read the menu with USB, drives off) [OBS records].
- The Pang title was never run on the USB path (Bubble Bobble was); the acceptance text asks "a title that reads it".
- How a second-hand pad (not the Competition Pro) behaves: R-USB-PAD-REAL, his decision.
