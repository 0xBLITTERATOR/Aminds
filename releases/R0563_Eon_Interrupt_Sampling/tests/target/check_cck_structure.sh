#!/usr/bin/env bash
#
# check_cck_structure.sh - R0563 Gate 3 on ADR-0023 Amendment A3, the board investigation's option D (docs/gate3_a3/board_investigation.md,
# section 7 D): THE PER-COLOUR-CLOCK FUNCTION OF A BOARD IMAGE MUST HAVE THE SHIPPED IMAGE'S STRUCTURE.
#
# Why this exists. The sitting of 2026-11-21 (docs/gate3_a3/sitting_notes.md) read rule L failing on Spooky Town at t = 10 and t = 120 on A3's
# F image, with the emulated workload unchanged (the investigation, section 3) and core 0 about 1.5 % slower per field across the title
# (section 4). What differs in the board image is the shape of the chipset tick, enter_one_cck.part.0: the same instruction COUNT as the
# shipped image's (Gate 3's C-6 compared counts and passed) but a different layout, caused by A2's split of derive_ipl into ipl_level_of plus
# a wrapper, which the tick inlines (section 6; the scratch variants V2a and V0r show it in both directions). Like R0559's
# check_audio_loop_split.sh, this guards a COMPILER's behaviour that nothing behavioural can see.
#
# What it compares: the two ELFs' disassemblies (aarch64-none-elf-objdump -d), function by function, with every immediate and memory offset
# masked (`#...`) and every symbolic address masked (`<sym+off>`), so that what remains is the instruction sequence with its registers and
# its control flow. A function has THE SAME STRUCTURE iff (a) the masked sequences are equal and (b) every branch whose target lies inside the
# function itself goes to the same offset in both (the control-flow graph is the same). Targets in other symbols (calls, adrp pages of data)
# may move: that is placement, not structure.
#   SC0 (only with --img) the candidate image IS the candidate ELF: objcopy -O binary of the ELF equals the delivered kernel8 bytes, so the
#       verdict is about the bytes the board boots.
#   SC1 THE GUARD: enter_one_cck.part.0 has the same structure in both.
#   SC2 the hot functions A3 does not change have the same structure in both: the tick's other clones, the per-step bus calls, the per-line
#       hand-overs and the cores' spin (the list below). A function missing from either ELF FAILS (the compiler renamed or merged it: the
#       list is to be reclassified, never silently skipped).
#   SC3 (information, not a criterion) the functions A3 changes by design: the step loop (guest_run_kickstart.constprop.0: D-A3.4's poll
#       and A2's step-end stamps), am_bus_cpu_cycle (the request stamp), ks_field; the size of their changed regions is printed. Whether
#       their cost matters on the board is what the research boot of V2a asked (docs/gate3_a3/run_sheet_v2a.md), not this check.
#
# --selftest: the comparator on synthetic listings: equal but for immediates, offsets and external targets -> SAME; one instruction inserted
# -> DIFFERS; one register changed -> DIFFERS; an internal branch retargeted -> DIFFERS; a function absent -> FAIL.
#
# [2026-11-21: this paragraph said "NOT WIRED into verify: it is to be wired with ADR-0023 A3's addendum D-A3.8 ... if he ratifies it", true
#  until his ratification. Fixed, not worked around.] WIRED, REPORT-ONLY, by addendum D-A3.8 (A3.3) to Amendment A3, item 4 (RATIFIED by
# Francesco 2026-11-21, "a: ratifico (Recommended)"; his answer on a shape change, as received: "b: avviso + riga Spooky (Recommended)"):
# ctest r0563_cck_structure and r0563_cck_structure_selftest, and verify beside R0559's check_audio_loop_split.sh. The mode --verify builds
# both ELFs itself (below) and NEVER fails on a shape difference: it prints PASS or DIFFERS and exits 0. A release whose F image reads DIFFERS
# must put a Spooky Town rule-L row (its F image; lead_min_us >= -5,000 us in every window, rule_l_reader.py on his capture) in its sitting
# plan, and its run sheet must say so, citing this check's output. What does fail (exit 2): a missing or unusable input - the board
# toolchain, the base commit, a build, the F configuration's configure lines, or a base that the pinned compiler does not rebuild to the
# pinned bytes - because a check that cannot read must not read as PASS.
# Run by hand earlier: on A3 as sat it FAILS at SC1; on the research variant V2a it PASSES (docs/gate3_a3/evidence/
# v2a_research_host_and_image.txt, section 4).
# [2026-11-21, after the blind Gate 2 review of D-A3.8 (C-7): these lines cited run_sheet_v2a.txt and adr0023_a3_addendum_d_a3_8.txt,
#  renamed .md, and evidence/cck_structure_check.txt, which never existed. Fixed, not worked around.]
# --verify (D-A3.8 item 4, report-only):
#   (a) THE BASE, pinned here: BASE_COMMIT, extracted by git archive from the repository (CCK_GIT, default this tree's) outside every
#       work tree and built with the base's F recipe (name BASE_NAME, disk spooky_town_fixed.adf, the F configuration). Its kernel8.img
#       must be BASE_IMG, a sat F Spooky image whose rule-L reading held, and its ELF BASE_ELF, or
#       [2026-11-23, R0566's freeze: this said "BASE_COMMIT (main when x1's control was built; R0564's freeze code) ... built with
#        R0564's control recipe (name r0564-f ...). Its kernel8.img must be BASE_IMG, R0564's sat F Spooky image", true until this
#        freeze moved the base (below, "THE MOVES MADE"). Fixed, not worked around.]
#       exit 2 (with the pinned compiler; with another compiler see (c)). With CCK_BASE_CACHE set, a kernel8.img and ELF found there whose
#       sha256 are BASE_IMG and BASE_ELF are used instead of a rebuild (they are then the base by their bytes); a fresh base is copied there.
#   (b) THE CANDIDATE: the tree under test (CCK_ROOT, default this tree), built outside it with the release recipe's F image on Spooky Town
#       (name r0563a3-f, disk spooky_town_fixed.adf); its configure log must hold "R0546 flip: ON, cut: ON, cal: OFF", "R0542 cores: ON"
#       and "R0564 disk menu: ON" (base and candidate both), else exit 2.
#   (c) THE COMPILER: the first line of aarch64-none-elf-gcc --version must be BASE_GCC. If it is not, the structure (and the reading it
#       stands for) is not the pinned compiler's: the result is DIFFERS whatever the comparison says (the comparison is still printed).
#   (d) SC1 and SC2 as above (SC3 information; SC0 does not apply: no delivered image).
#   THE BASE MOVES (D-A3.8 item 4 (g), as ratified with his Q2 b): BASE_COMMIT, BASE_IMG, BASE_ELF and, if it changed, BASE_GCC change
#   together, by commit, only in a release's freeze commit, to that release's own F Spooky image built by its F recipe from the freeze
#   commit; allowed when this check read PASS for that release, or when it read DIFFERS and that release's sitting carried the Spooky Town
#   rule-L row on that image's code and rule L held. Never in any other commit, and never to turn a DIFFERS into a PASS for a release whose
#   sitting carried no such row.
#   [2026-11-23, R0566's freeze: this paragraph cited "D-A3.8 item 4 (h)", revision 2's numbering; the ratified revision 3 numbers it
#    item 4 (g). Fixed, not worked around.]
#   THE MOVES MADE: R0563's and R0565's freezes did not move it (R0564's sat F Spooky image 357b3311..., BASE_COMMIT 821139e1, name
#   r0564-f). R0566's freeze commit (2026-11-23) moved it to R0565's sat c3 F Spooky image, 8d83b210... (R0565's Gate 4 boot 3, rule L
#   held in all 79 windows), BASE_COMMIT 836a7801 (R0565's freeze commit), name r0565-f: the F recipe R0566 ships under, built from
#   R0566's freeze commit, rebuilds those bytes (R0566 changes no image byte), so the base is R0566's own F Spooky image as (g) asks,
#   and the code it pins is the code R0565's sitting read with rule L holding, as (g) (ii) asks. Authorised by Francesco's "ok avvia
#   automaticamente e non chiedermi conferma" (2026-11-22) to the plan that named this move; releases/R0566_USB_Sources_And_Move/docs/
#   gate5_freeze.md.
#   [2026-11-28, R0572's freeze: moved again, to R0572's own F Spooky Town image, name r0572-f, disk spooky_town_fixed.adf, built from the
#    code commit 4aae81fe (the freeze commit's src/ include/ tools/ third_party/ are 4aae81fe's): kernel8.img f7ba80b9..., ELF 3becd273...
#    (item 4 (g) (ii): this check read DIFFERS on R0572's F image (SC1 enter_one_cck.part.0 2,800 -> 3,128 instructions; the external drives'
#    per-colour-clock loop), R0572's boot 1 carried the Spooky Town rule-L row and rule L held in all 75 windows (worst lead -2,375 us, throttled 0).
#    The sat bytes are the Wb13_1.adf-named F (6366562a..., the card's Wb13_1.adf was the Spooky copy); this base differs from them only in the
#    disk name's string, and this script run in strict mode, sat ELF 5f0625d1... against this base's ELF, reads PASS: SC1 and every SC2 function SAME
#    STRUCTURE. releases/R0572_External_Drives_Menu/docs/gate5_freeze.txt section 5.]
#   [2026-12-02, R0577's freeze: moved again, to R0577's own F Spooky Town image, name r0577-f, disk spooky_town_fixed.adf, built from the
#    code commit ece978b0 (the freeze commit's src/ include/ tools/ third_party/ are ece978b0's): kernel8.img 48235182..., ELF f1979be3...
#    (item 4 (g) (i): this check read PASS for R0577's tree against the R0572 base, in the verify on a clean clone of the merge commit, and
#    R0577's boot 1 carried the Spooky Town rule-L row on this code and rule L held (11 and 14 windows to the menu, 0 violated). The sat bytes
#    are the Wb13_1.adf-named F (9fb6c822..., kernel8-r0577-shipped.img, the card's Wb13_1.adf being the Spooky copy); this base differs from
#    them only in the disk name's string, and this script run in strict mode, sat ELF 6e561d1a... against this base's ELF, reads PASS: SC1 and
#    every SC2 function SAME STRUCTURE. releases/R0577_USB_Default_Switch/docs/gate5_freeze.txt section 6.]
#   [2026-12-05, R0580's freeze: moved again, to R0580's own F Spooky Town image, name r0580-f, disk spooky_town_fixed.adf, built from the
#    code commit f24e736a (the freeze commit's src/ include/ tools/ third_party/ are f24e736a's): kernel8.img 6a0562b9..., ELF d474156a...
#    (item 4 (g) (ii): this check read DIFFERS on R0580's F image (SC1 enter_one_cck.part.0 3,128 -> 3,156 instructions, 949 in changed
#    regions: the LTO link reshaped core 0's loop with am_denise.c's size, F-R2-8), R0580's sitting S2 carried the Spooky Town rule-L row on
#    this code and rule L held (78 windows to t = 390 on F, 99 to t = 495 on P, 0 violated). The sat bytes are the Wb13_1.adf-named F
#    (db3098f4..., kernel8-r0580-shipped.img, the card's Wb13_1.adf being the Spooky copy); this base differs from them only in the disk
#    name's string (24 bytes longer), and this script run in strict mode, sat ELF 163815f9... against this base's ELF, reads PASS: SC1 and
#    every SC2 function SAME STRUCTURE. There is no P base: the script pins one F base. releases/R0580_Right_Edge/docs/gate5_freeze.txt
#    section 6.]
#   [2026-12-07, R0581's and R0582's freeze (one step): moved again, to R0582's own F Spooky Town image, name r0582-f, disk spooky_town_fixed.adf,
#    built from the code commit 00a21df8 (the freeze merge's src/ include/ tools/ third_party/ are 00a21df8's): kernel8.img a4842111..., ELF 2dcf8395...
#    (item 4 (g) (i): this check read SAME STRUCTURE / PASS for the F image (tall frame 784 x 572 plus the clean on core 2) against R0580's base, strict and
#    in the verify; the sitting S1's repeat capture carried the Spooky Town rule-L row on this code and rule L held (73 windows to t = 365, t = 10 +78 us).
#    The sat bytes are the Wb13_1.adf-named F (9eedb7df..., kernel8-r0582-shipped.img, the card's Wb13_1.adf being the Spooky copy); this base differs
#    from them only in the disk name's string, and this script run in strict mode, sat ELF 89e965ce... against this base's ELF, reads PASS. There is no
#    P base. releases/R0582_Clean_Core2/docs/gate5_freeze.txt section 6.]
#   [2026-12-08, R0561's freeze: moved again, to R0561's own F Spooky Town image, name r0561-f, disk spooky_town_fixed.adf, built from the merged
#    commit e53c8077 (its src/ include/ tools/ third_party/ are the freeze commit's): kernel8.img 2c37cb11..., ELF 46b4c43d... (item 4 (g) (ii): this check
#    read DIFFERS for R0561's F image against R0582's base (SC1 enter_one_cck.part.0, 3,156 -> 3,612 instructions, 2,327 in changed regions; the lazy CIA
#    reshapes the tick); the sitting S1 carried the Spooky Town rule-L row on that code and rule L held (73 windows to t = 365, none violated, worst t = 110
#    -1,752 us; both readers). The sat bytes are the Wb13_1.adf-named F (342f2397..., kernel8-r0561-shipped.img); this base differs from them only in the
#    disk name's string (24 bytes longer), and this script run in strict mode, sat ELF c4d50974... against this base's ELF, reads PASS. There is no P base.
#    releases/R0561_Lazy_CIA/docs/gate5_freeze.txt section 6.]
#   [2026-12-09, R0583's freeze: moved again, to R0583's own F Spooky Town image, name r0583-f, disk spooky_town_fixed.adf, built from the merged
#    commit 2d65220e (its src/ include/ tools/ third_party/ are the freeze commit's): kernel8.img 9df8abb0..., ELF 798f7d63... (item 4 (g) (i): this check
#    read SAME STRUCTURE / PASS for R0583's sat F image against R0561's base, strict, since the NEON kernels change no function this check lists
#    (R0583's finding F-9); the sitting S1 carried the Spooky Town rule-L row on this code and rule L held (73 windows to t = 365, none violated, worst t = 325
#    -28 us; both readers). The sat bytes are the Wb13_1.adf-named F (2863b104..., kernel8-r0583-shipped.img); this base differs from them only in the disk
#    name's string (16 bytes longer), and this script run in strict mode, sat ELF b0015c03... against this base's ELF, reads PASS. There is no P base.
#    releases/R0583_NEON_Paths/docs/gate5_freeze.txt section 6.]
#   [2026-12-11, R0584's freeze: moved again, to R0584's own F Spooky Town image, name r0584-f, disk spooky_town_fixed.adf, built from the merged
#    commit 79cbfd52 (its src/ include/ tools/ third_party/ are the code commit d02c8c7c's, and the sat F-spooky image's): kernel8.img 107932e5..., ELF d27969dc...
#    (item 4 (g) (ii): this check read DIFFERS for R0584's F image against R0583's base, strict, SC2 am_memory_read16 140 -> 144 and am_memory_write16 128 -> 132,
#    the memory accessors' layout after the CIA mirrors (ADR-0016 A2); the sitting carried the Spooky Town rule-L row on this code and rule L held: 73 windows to
#    t = 365, none violated, worst t = 325 -94 us; both readers). This base IS the sat F-spooky image's bytes; the shipped bytes are the Wb13_1.adf-named F
#    (3062a994..., kernel8-r0584-shipped.img), which differ from it only in the disk name's string (16 bytes shorter), and this script run in strict mode,
#    shipped ELF 97167e2a... against this base's ELF, reads PASS. There is no P base. releases/R0584_Games_Campaign_Corrections/docs/gate5_freeze.txt section 6.]
#   [2026-12-12, R0585's freeze: moved again, to R0585's own F Spooky Town image, name r0585-f, disk spooky_town_fixed.adf, built from the merged
#    commit 9ebca7a5 (its src/ include/ tools/ third_party/ are the code commit 21c2826c's, and the sat F-spooky image's): kernel8.img d4d2844f..., ELF a95acd53...
#    (item 4 (g) (ii): this check read DIFFERS for R0585's F image against R0584's base, strict, SC1 enter_one_cck.part.0 3,612 -> 3,644 instructions, 500 in changed
#    regions (the Copper's taken-SKIP branch, ADR-0027 A2, CC-50), SC2 SAME STRUCTURE; the sitting carried the Spooky Town rule-L row on this code and rule L held: 181
#    windows to t = 905, none negative, worst t = 325 +7 us; both readers). This base IS the sat F-spooky image's bytes; the shipped bytes are the Wb13_1.adf-named F
#    (685a583b..., kernel8-r0585-shipped.img), which differ from it only in the disk name's string (16 bytes shorter), and this script run in strict mode,
#    shipped ELF 16230243... against this base's ELF, reads PASS. There is no P base. releases/R0585_Copper_Skip_Halt/docs/gate5_freeze.txt section 6.]
#   [2026-12-13, R0586's freeze: moved again, to R0586's own F Spooky Town image, name r0586-f, disk spooky_town_fixed.adf, built from the merged
#    commit 16660507 (its src/ include/ tools/ third_party/ are the code commit e0764192's, and the sat F-spooky image's): kernel8.img 7b46b9dd..., ELF 52b9b2a4...
#    (item 4 (g) (ii): this check read DIFFERS for R0586's F image against R0585's base, strict, SC1 enter_one_cck.part.0 3,644 -> 3,604 instructions, 318 in changed
#    regions (the 68000's two held words, ADR-0035 A1, CC-51), SC2 SAME STRUCTURE on all ten functions; the second sitting (arm_boost=1, 1.8 GHz) carried the Spooky Town
#    rule-L row on this code and rule L held: 76 windows to t = 380, none negative, worst t = 325 +2,984 us; the first sitting at 1.5 GHz had failed it). This base IS
#    the sat F-spooky image's bytes; the shipped bytes are the Wb13_1.adf-named F (b1b5ad56..., kernel8-r0586-shipped.img), which differ from it only in the disk
#    name's string (16 bytes shorter), and this script run in strict mode, shipped ELF 9d42bc67... against this base's ELF, reads PASS. There is no P base.
#    releases/R0586_CPU_Prefetch_Queue/docs/gate5_freeze.txt section 6.]
#   [2026-12-14, R0591's freeze: moved again, to R0591's own F Spooky Town image, name r0591-f, disk spooky_town_fixed.adf, built from the merged
#    commit 71b111a2 (its src/ include/ tools/ third_party/ are the code commit f31c71a9's, and the sat F-spooky image's): kernel8.img bdb2c494..., ELF 5842f5fb...
#    (item 4 (g) (ii): this check read DIFFERS for R0591's images against R0586's base, strict, SC1 enter_one_cck.part.0 SAME STRUCTURE 3,604 instructions, SC2 SAME on
#    eight of ten functions and DIFFERS on am_memory_read16 144 -> 144 and am_memory_write16 132 -> 132, one instruction each in changed regions (the custom-register
#    mirror's decode gate, ADR-0016 A3, CC-52); the sitting (arm_boost=1, 1.8 GHz) carried the Spooky Town rule-L row on this code and rule L held: 277 windows to
#    t = 1385, none negative, worst t = 325 +3,018 us). This base IS the sat F-spooky image's bytes; the shipped bytes are the Wb13_1.adf-named F (f7a90334...,
#    kernel8-r0591-shipped.img), which differ from it only in the disk name's string (16 bytes shorter), and this script run in strict mode, shipped ELF 5e71e7c8...
#    against this base's ELF, reads PASS. There is no P base. releases/R0591_Custom_Mirror/docs/gate5_freeze.txt section 6.]
#   [2026-12-16, R0592's freeze: moved again, to R0592's own F Spooky Town image, name r0592-f, disk spooky_town_fixed.adf, built from the code commit d1378812
#    (the freeze commit's src/ include/ tools/ third_party/ are d1378812's: git diff d1378812 <freeze commit> on them is empty), kernel8.img 924e42c6..., ELF ddb1ebfe...
#    (item 4 (g) (ii): this check read DIFFERS for R0592's images against R0591's base, strict, SC1 enter_one_cck.part.0 3,604 -> 3,644 instructions, 289 in changed
#    regions (KS-7.4; the ROM step and the guest, ADR-0097); the sitting (arm_boost=1, 1.8 GHz) carried the Spooky Town rule-L row on this code and rule L held: 74 windows
#    to t = 370, none negative, lowest lead_min_us 2,729 at t = 325). This base IS the sat F-spooky image's bytes; the shipped bytes are the Wb13_1.adf-named F
#    (kernel8-r0592-shipped.img, 339a3fcf...), which differ from it only in the disk name's string (16 bytes shorter). The image embeds no ROM, so from this base on
#    the base side of cbuild types ON too and this script touches no ROM at all (KS-5.2 K, KS-5.3). There is no P base.
#    releases/R0592_Kickstart_From_SD/docs/gate5_freeze.txt section 6.]
# Usage: bash check_cck_structure.sh [--img <candidate kernel8.img>] <shipped-base.elf> <candidate.elf>     (strict: exit 1 on a difference)
#        bash check_cck_structure.sh --verify                                                                 (report-only, above)
#        bash check_cck_structure.sh --selftest     (1) the comparator on synthetic listings; (2) the mutant: in a scratch copy of the tree,
#            derive_ipl's body replaced by A3's wrapper (the edit must occur exactly once, exit 3 otherwise: a vacuous mutant); --verify on
#            it must report DIFFERS at SC1 and exit 0.
# Environment: RPI4_TOOLCHAIN_BIN (default the project's aarch64-none-elf toolchain); CCK_ROOT,
#   CCK_GIT, CCK_BASE_CACHE, CCK_J (build jobs, default 3), TMPDIR.
set -u
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
OBJDUMP="${TCB}/aarch64-none-elf-objdump"; OBJCOPY="${TCB}/aarch64-none-elf-objcopy"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# The base, pinned (D-A3.8 item 4 (a)); moved only by the rule in the header.
# [2026-11-23, R0566's freeze: these were 821139e15a58376e6f80f1e2c9b82de607e77de3 (main at x1's control build; R0564's freeze code),
#  357b3311471501661c41db39196e9075aea743d022f5c5d641c820b7c59b46f9 (R0564's sat F Spooky image, boots 1 and 4),
#  fdeaf99e8e74ab8d1c3baf692f0b4cb6ddfd1e1f53c2ee50a1e4dcca3643b995 (its ELF) and the name r0564-f. Moved by D-A3.8 item 4 (g) (header).]
# [2026-11-28, R0572's freeze: these were 836a7801fa168f8320eaae2f4beeeb54d5712941 (R0565's freeze commit),
#  8d83b2106298d5de9b0303cd377ee6da5415b5709d450de62fef33c20e38314a (R0565's sat c3 F Spooky image), cf3d89b70b4c24510d204f13e3acee60e4efe0398d7400b51e1297dddf90dfcc
#  (its ELF) and the name r0565-f. Moved by D-A3.8 item 4 (g) (header).]
# [2026-12-09, R0583's freeze: these were e53c80777edb8873c176323d1e42a287e554bab1 (R0561's merged commit),
#  2c37cb11cdd9482251e627027ea1d6972e0d5c6736387f1f8a7bedbd1044de60 (R0561's F Spooky image), 46b4c43dec1863f92a5200d507a2020334222fbf243cbad2d162f6ab2ebd5852
#  (its ELF) and the name r0561-f. Moved by D-A3.8 item 4 (g) (header).]
# [2026-12-11, R0584's freeze: these were 2d65220e78cc676599d102d93454f77bab099981 (R0583's merged commit),
#  9df8abb0e16cb4a063353732fa39da81352f8187687780fa8ab06891f2c2ec6f (R0583's F Spooky image), 798f7d638bd5ca0e10bb71f1727fca1a75c7227d77edd99b9d07ba0f6f732a5d
#  (its ELF) and the name r0583-f. Moved by D-A3.8 item 4 (g) (header).]
# [2026-12-12, R0585's freeze: these were 79cbfd52b06955d1590d221e1ccc94637b446be6 (R0584's merged commit),
#  107932e5ac16515ba006599c836be567e97652de20c5d62a8ac718af5bbb14cd (R0584's F Spooky image), d27969dca293afacca0651dbaa9770556f8fb9305c1488e557193fcdc9ca3b2b
#  (its ELF) and the name r0584-f. Moved by D-A3.8 item 4 (g) (header).]
# [2026-12-13, R0586's freeze: these were 9ebca7a59ddcd85e29ed146456437ccca7898e72 (R0585's merged commit),
#  d4d2844f9e9a776e6a843c56f2476fb0931e63cc72b9dbfaac867374a8850b9d (R0585's F Spooky image), a95acd53179822ecf99b47dee600e3a8806c1d69f60dbd571cdeb51f15af2294
#  (its ELF) and the name r0585-f. Moved by D-A3.8 item 4 (g) (header).]
# [2026-12-16, R0592's freeze: these were 71b111a2f8258259940d5d83beb79da3ca6cd3a4 (R0591's merged commit),
#  bdb2c4945bf627f915a111e2c1aa9308e0102105bcab4e4cb642dcf6e17dd1c9 (R0591's F Spooky image), 5842f5fb5e0386cdce0b961447d543f835f4d391351c7ade6e9ab189ca99eaa5
#  (its ELF) and the name r0591-f. Moved by D-A3.8 item 4 (g) (header).]
# [2026-12-14, R0591's freeze: these were 1666050794b4b2eb936867e55efd2645472f0ab5 (R0586's merged commit),
#  7b46b9dd11f1a10d8f71177b30b07e9c6f2151b6265b5aa83632cd4dbffb9a46 (R0586's F Spooky image), 52b9b2a4db41324b4384084a226dfc0dcc70b6079565fbd19eba86dc7a2d47f1
#  (its ELF) and the name r0586-f. Moved by D-A3.8 item 4 (g) (header).]
BASE_COMMIT=d13788126d22f508a6c7f639f832111eceb1105e   # R0592's code commit (the freeze commit cannot name itself); its src/ include/ tools/ third_party/ are the freeze commit's
BASE_IMG=924e42c619f515e80dab8f232300ce61dbe60366b9bf89beedc355bd1adc2722      # R0592's F recipe on spooky_town_fixed.adf, built from d1378812 (= the sat F-spooky image)
BASE_ELF=ddb1ebfe7de3d86be2006d787f619a1158fd91393e31b9726a5c888ecd5586e0      # its ELF
BASE_NAME=r0592-f                                                               # the base's F recipe's name (R0592's shipped recipe)
BASE_GCC="aarch64-none-elf-gcc (Arm GNU Toolchain 15.2.Rel1 (Build arm-15.86)) 15.2.1 20251203"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0563_cck.XXXXXX")"; trap 'rm -rf "${X}"' EXIT

cat > "${X}/cmp.py" <<'PY'
import sys, re, difflib
SC1 = ['enter_one_cck.part.0']
SC2 = ['enter_one_cck.lto_priv.0', 'enter_one_cck.constprop.0', 'am_bus_present', 'am_bus_settle.constprop.0',
       'am_bus_instruction_boundary.constprop.0', 'am_bus_deliver_rows', 'cores_spin.lto_priv.0', 'bus_den_hand_over.lto_priv.0',
       'am_memory_read16', 'am_memory_write16']
SC3 = ['guest_run_kickstart.constprop.0', 'am_bus_cpu_cycle', 'ks_field.lto_priv.0']
def load(path):
    F = {}; cur = None
    for l in open(path, errors='replace'):
        m = re.match(r'^([0-9a-f]+) <(.+)>:$', l)
        if m: cur = m.group(2); base = int(m.group(1), 16); F[cur] = []; continue
        m = re.match(r'^\s*([0-9a-f]+):\t([0-9a-f]{8})\s+(.*)$', l)
        if not (m and cur): continue
        ins = re.sub(r'\t// .*$', '', m.group(3)).strip()
        tgt = None
        mm = re.search(r'([0-9a-f]+) <([^>+]+)(\+0x([0-9a-f]+))?>', ins)
        if mm:
            tgt = (mm.group(2), int(mm.group(4), 16) if mm.group(4) else 0)
            ins = ins[:mm.start()] + 'T'
        F[cur].append((re.sub(r'#-?(0x)?[0-9a-f]+', '#', ins), tgt))
    return F
def compare(a, b, f):
    if f not in a or f not in b:
        return None, 'ABSENT from the %s ELF' % ('base' if f not in a else 'candidate')
    x = [i[0] for i in a[f]]; y = [i[0] for i in b[f]]
    if x != y:
        sm = difflib.SequenceMatcher(None, x, y, autojunk=False)
        ch = sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in sm.get_opcodes() if t != 'equal')
        return False, '%d -> %d instructions, %d in changed regions' % (len(x), len(y), ch)
    internal = sum(1 for i, j in zip(a[f], b[f]) if (i[1] and i[1][0] == f) or (j[1] and j[1][0] == f))
    moved = sum(1 for i, j in zip(a[f], b[f]) if ((i[1] and i[1][0] == f) or (j[1] and j[1][0] == f)) and i[1] != j[1])
    if moved:
        return False, '%d instructions, the same masked sequence but %d of %d internal branches go elsewhere' % (len(x), moved, internal)
    return True, '%d instructions, the same masked sequence, all %d internal branch targets equal' % (len(x), internal)
def main(da, db, neg='FAIL'):
    a = load(da); b = load(db); rc = 0
    for crit, fns in (('SC1', SC1), ('SC2', SC2)):
        for f in fns:
            ok, why = compare(a, b, f)
            print('  [%s] %s %s: %s' % ('PASS' if ok else neg, crit, f, ('SAME STRUCTURE; ' if ok else 'STRUCTURE DIFFERS; ' if ok is False else '') + why))
            if not ok: rc = 1
    for f in SC3:
        ok, why = compare(a, b, f)
        print('  [info] SC3 %s: %s%s' % (f, 'same structure; ' if ok else '', why))
    return rc
def selftest():
    def lst(fn, rows):
        return '\n%016x <%s>:\n' % (0x1000, fn) + ''.join('    %x:\t%08x \t%s\n' % (0x1000 + 4 * k, 0, r) for k, r in enumerate(rows))
    import tempfile, os
    base = ['ldr\tw0, [x1, #16]', 'add\tw0, w0, #0x1', 'cbz\tw0, 1010 <enter_one_cck.part.0+0x10>', 'bl\t2000 <aud_x>', 'ret']
    cases = [
        ('equal but immediates, offsets and external targets', ['ldr\tw0, [x1, #24]', 'add\tw0, w0, #0x2', 'cbz\tw0, 1010 <enter_one_cck.part.0+0x10>', 'bl\t3000 <aud_y>', 'ret'], True),
        ('one instruction inserted', base[:2] + ['nop'] + base[2:], False),
        ('one register changed', ['ldr\tw2, [x1, #16]'] + base[1:], False),
        ('an internal branch retargeted', base[:2] + ['cbz\tw0, 100c <enter_one_cck.part.0+0xc>'] + base[3:], False),
        ('the function absent', None, None),
    ]
    rc = 0
    d = tempfile.mkdtemp(dir=os.environ.get('SELFDIR'))
    for name, rows, want in cases:
        pa = os.path.join(d, 'a'); pb = os.path.join(d, 'b')
        open(pa, 'w').write(lst('enter_one_cck.part.0', base))
        open(pb, 'w').write(lst('enter_one_cck.part.0', rows) if rows is not None else lst('other', base))
        got, why = compare(load(pa), load(pb), 'enter_one_cck.part.0')
        good = (got is want) if want is not None else (got is None)
        print('  [%s] selftest: %s -> %s (%s)' % ('PASS' if good else 'FAIL', name, {True: 'SAME', False: 'DIFFERS', None: 'ABSENT'}[got], why))
        if not good: rc = 1
    return rc
if sys.argv[1] == '--selftest': sys.exit(selftest())
sys.exit(main(sys.argv[1], sys.argv[2], *sys.argv[3:4]))
PY

# --verify: build the pinned base and the tree under test, compare, REPORT (D-A3.8 item 4; his Q2 b). Exit 0 on PASS and on DIFFERS; exit 2
# when an input is missing or unusable.
# [Amended by ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15 (KS-5.2 class K): the ROM is on the card, not in the image. cbuild took the spelling of the
#  option as its fourth argument. Until R0592's freeze the BASE side (a pre-R0592 commit, whose CMake took the ROM's path and refused =ON) kept the path and read the
#  ROM in place; at R0592's freeze (2026-12-16) the base moved to an R0592 image, so cbuild types ON for both sides (the fourth argument is gone), the ROM variable and the ROM precondition went, and
#  this script names no ROM path at all (KS-5.2 K, KS-5.3).]
cbuild() {   # cbuild <source tree> <dir> <name>: the F configuration on Spooky Town, as build_r0563_v2a_image.sh types it
    local w
    cmake -B "${X}/$2" -S "$1/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="$1/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=$3" \
        -DAMINDS_KICKSTART_ROM=ON -DAMINDS_DISK_IMAGE=spooky_town_fixed.adf > "${X}/$2.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $2: $(grep -m1 -iE 'error' "${X}/$2.cfg.log")"; return 2; }
    cmake --build "${X}/$2" -j"${CCK_J:-3}" > "${X}/$2.build.log" 2>&1 || { echo "  [FAIL] build $2: $(grep -m1 -E 'error' "${X}/$2.build.log")"; return 2; }
    for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"; do
        grep -qF -- "${w}" "${X}/$2.cfg.log" || { echo "  [FAIL] $2: the configure log lacks '${w}': not the F configuration"; return 2; }
    done
}
verify_mode() {
    local ROOT GIT C1 d x gok=1 V=0 BE BI ge gi
    ROOT="$(cd "${CCK_ROOT:-${HERE}/../../../..}" && pwd)" || { echo "  [FAIL] no tree to check"; return 2; }
    GIT="${CCK_GIT:-${ROOT}}"
    echo "=== R0563 check_cck_structure --verify (REPORT-ONLY, D-A3.8 (A3.3) item 4): tree ${ROOT}; base ${BASE_COMMIT:0:12} (sat ${BASE_IMG:0:16}...) ==="
    case "${X}" in "${ROOT}"/*) echo "  [FAIL] the scratch directory must be outside the tree"; return 2;; esac
    d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "  [FAIL] the scratch directory ${X} is inside a work tree (${d})"; return 2; }; d="$(dirname "${d}")"; done
    for x in aarch64-none-elf-gcc aarch64-none-elf-objdump aarch64-none-elf-objcopy; do [ -x "${TCB}/${x}" ] || { echo "  [FAIL] the board toolchain is required: ${TCB}/${x}"; return 2; }; done
    export PATH="${TCB}:${PATH}"
    C1="$(aarch64-none-elf-gcc --version | head -1)"
    if [ "${C1}" = "${BASE_GCC}" ]; then echo "  [PASS] the compiler is the pinned one: ${C1}"
    else echo "  [DIFFERS] the compiler is not the pinned one (${C1}; pinned: ${BASE_GCC}): the structure below is not the pinned compiler's"; gok=0; V=1; fi
    # (a) the base
    if [ -n "${CCK_BASE_CACHE:-}" ] && [ -f "${CCK_BASE_CACHE}/aminds_rpi4_boot.elf" ] && [ -f "${CCK_BASE_CACHE}/kernel8.img" ] \
        && [ "$(sha256sum < "${CCK_BASE_CACHE}/aminds_rpi4_boot.elf" | cut -d' ' -f1)" = "${BASE_ELF}" ] \
        && [ "$(sha256sum < "${CCK_BASE_CACHE}/kernel8.img" | cut -d' ' -f1)" = "${BASE_IMG}" ]; then
        BE="${CCK_BASE_CACHE}/aminds_rpi4_boot.elf"; BI="${CCK_BASE_CACHE}/kernel8.img"
        echo "  [PASS] the base: the cached ELF and kernel8.img in ${CCK_BASE_CACHE} are the pinned bytes (ELF ${BASE_ELF:0:16}..., image ${BASE_IMG:0:16}...)"
    else
        mkdir -p "${X}/base-src"
        git -C "${GIT}" archive "${BASE_COMMIT}" -- src include tools third_party | tar -x -C "${X}/base-src" \
            || { echo "  [FAIL] cannot extract the base commit ${BASE_COMMIT} from ${GIT}"; return 2; }
        cbuild "${X}/base-src" base "${BASE_NAME}" || return 2
        BE="${X}/base/aminds_rpi4_boot.elf"; BI="${X}/base/kernel8.img"
        ge="$(sha256sum < "${BE}" | cut -d' ' -f1)"; gi="$(sha256sum < "${BI}" | cut -d' ' -f1)"
        if [ "${gi}" = "${BASE_IMG}" ] && [ "${ge}" = "${BASE_ELF}" ]; then
            echo "  [PASS] the base (${BASE_COMMIT:0:12}, name ${BASE_NAME}, spooky_town_fixed.adf) rebuilds to the pinned bytes: kernel8.img ${BASE_IMG:0:16}... (R0572's F Spooky image, structure equal to the sat F's), ELF ${BASE_ELF:0:16}..."
            if [ -n "${CCK_BASE_CACHE:-}" ]; then mkdir -p "${CCK_BASE_CACHE}" && cp "${BE}" "${BI}" "${CCK_BASE_CACHE}/"; fi
        elif [ "${gok}" = 1 ]; then
            echo "  [FAIL] the base rebuilt by the pinned compiler is not the pinned bytes (kernel8.img ${gi:0:16}..., ELF ${ge:0:16}...; pinned ${BASE_IMG:0:16}..., ${BASE_ELF:0:16}...): an input is not the pinned one, so the comparison would not be against the sat image"
            return 2
        else echo "  [DIFFERS] the base rebuilt by this compiler is not the sat image (kernel8.img ${gi:0:16}...): expected with another compiler"; fi
    fi
    # (b) the candidate
    cbuild "${ROOT}" cand r0563a3-f || return 2
    echo "  [info] the candidate (name r0563a3-f, spooky_town_fixed.adf): kernel8.img $(sha256sum < "${X}/cand/kernel8.img" | cut -d' ' -f1), ELF $(sha256sum < "${X}/cand/aminds_rpi4_boot.elf" | cut -d' ' -f1)"
    "${OBJDUMP}" -d "${BE}" > "${X}/base.dis" && "${OBJDUMP}" -d "${X}/cand/aminds_rpi4_boot.elf" > "${X}/cand.dis" || { echo "  [FAIL] objdump failed"; return 2; }
    python3 -I "${X}/cmp.py" "${X}/base.dis" "${X}/cand.dis" DIFFERS || V=1
    if [ "${V}" = 0 ]; then echo "check_cck_structure: PASS (report-only mode: the candidate's per-colour-clock function and SC2's functions have the base's structure)"
    else echo "check_cck_structure: DIFFERS (REPORT ONLY, D-A3.8 (A3.3) item 4 as ratified with his Q2 b: verify does not fail on it. A release whose F image reads DIFFERS must put a Spooky Town rule-L row in its sitting plan, and its run sheet must say so)"; fi
    return 0
}
if [ "${1:-}" = "--verify" ]; then verify_mode; exit $?; fi
if [ "${1:-}" = "--selftest" ]; then
    echo "=== R0563 check_cck_structure --selftest: (1) the comparator on synthetic listings; (2) the mutant, A3's wrapper back in derive_ipl ==="
    SELFDIR="${X}" python3 -I "${X}/cmp.py" --selftest; rc=$?
    # (2) the mutant (D-A3.8 item 4 (f)): a scratch copy of the tree with derive_ipl's body replaced by A3's wrapper, the F configuration;
    #     --verify on it must report DIFFERS at SC1 and exit 0 (report-only)
    SR="$(cd "${CCK_ROOT:-${HERE}/../../../..}" && pwd)"; M="${X}/mut"; mkdir -p "${M}"
    ( cd "${SR}" && tar -c src include tools third_party ) | tar -x -C "${M}" || { echo "  [FAIL] selftest (2): cannot copy the tree"; exit 2; }
    python3 -I -c '
import sys
p = sys.argv[1]; t = open(p, encoding="utf-8").read()
head = "static void derive_ipl(am_chipset_t *chipset)\n{\n"
if t.count(head) != 1: sys.exit(1)
i = t.index(head); j = t.index("\n}\n", i) + 3
if "ipl_level_of(" in t[i:j] or "for (bit = 0u; bit < 14u; bit++)" not in t[i:j]: sys.exit(1)
t = t[:i] + head + "    chipset->ipl = ipl_level_of(chipset->intreq, chipset->intena);\n}\n" + t[j:]
if t.count("    chipset->ipl = ipl_level_of(chipset->intreq, chipset->intena);\n") != 1: sys.exit(1)
open(p, "w", encoding="utf-8").write(t)' "${M}/src/machine/am_chipset.c" \
        || { echo "  [FAIL] selftest (2): MUTANT PATTERN ABSENT or not unique (derive_ipl's written-out body): a vacuous mutant"; exit 3; }
    CCK_ROOT="${M}" CCK_GIT="${CCK_GIT:-${SR}}" TMPDIR="${X}" bash "${HERE}/check_cck_structure.sh" --verify > "${X}/mut.out" 2>&1; mrc=$?
    if [ "${mrc}" = 0 ] && grep -q '^  \[DIFFERS\] SC1 enter_one_cck.part.0: STRUCTURE DIFFERS' "${X}/mut.out" && grep -q '^check_cck_structure: DIFFERS' "${X}/mut.out"; then
        echo "  [PASS] selftest (2): the mutant (A3's wrapper in derive_ipl) reads DIFFERS at SC1, exit 0: $(grep -m1 'SC1 enter_one_cck.part.0' "${X}/mut.out" | sed 's/^ *//')"
    else echo "  [FAIL] selftest (2): the mutant (A3's wrapper in derive_ipl) does not read DIFFERS at SC1 (exit ${mrc})"; sed 's/^/      /' "${X}/mut.out"; rc=1; fi
    [ "${rc}" = 0 ] && echo "check_cck_structure selftest: PASS" || echo "check_cck_structure selftest: FAIL"; exit "${rc}"
fi
IMG=""
if [ "${1:-}" = "--img" ]; then IMG="${2:?--img needs a path}"; shift 2; fi
BASE="${1:?usage: check_cck_structure.sh [--img <candidate.img>] <shipped-base.elf> <candidate.elf>}"; CAND="${2:?usage}"
[ -x "${OBJDUMP}" ] || { echo "[FAIL] the board objdump is required: ${OBJDUMP}"; exit 2; }
for e in "${BASE}" "${CAND}"; do [ -f "${e}" ] || { echo "[FAIL] no such ELF: ${e}"; exit 2; }; done
echo "=== R0563 check_cck_structure: base $(sha256sum "${BASE}" | cut -c1-16)... ${BASE}"
echo "                                candidate $(sha256sum "${CAND}" | cut -c1-16)... ${CAND}"
fail=0
if [ -n "${IMG}" ]; then
    "${OBJCOPY}" -O binary "${CAND}" "${X}/cand.bin" || { echo "  [FAIL] SC0 objcopy failed"; exit 2; }
    if cmp -s "${X}/cand.bin" "${IMG}"; then echo "  [PASS] SC0 the candidate image ($(sha256sum "${IMG}" | cut -c1-16)...) is the candidate ELF's objcopy -O binary, byte for byte"
    else echo "  [FAIL] SC0 the candidate image is not the candidate ELF's bytes: the verdict below would not be about the delivered image"; fail=1; fi
fi
"${OBJDUMP}" -d "${BASE}" > "${X}/base.dis" && "${OBJDUMP}" -d "${CAND}" > "${X}/cand.dis" || { echo "  [FAIL] objdump failed"; exit 2; }
python3 -I "${X}/cmp.py" "${X}/base.dis" "${X}/cand.dis" || fail=1
[ "${fail}" = 0 ] && echo "check_cck_structure: PASS" || echo "check_cck_structure: FAIL"
exit "${fail}"
