# ADR-0097 - The Kickstart ROM is a file on the card, /aminds/ROM/Kickstart_A500.ROM

Status: **RATIFIED by Francesco 2026-12-15** ("a: ratifico (Recommended)"), with OI-10 "a: ritirali (Recommended)" (the full-mode byte-identity comparisons against pre-R0592 images are retired) and the message language "a: inglese (Recommended)"; releases/R0592_Kickstart_From_SD/docs/gate2/risposte_ratifica.txt. Not yet frozen (the release is open at Gate 3).
Number: 0097 is the next free (docs/adr ends at 0096-project-licence-gpl-3-only.md; no 0097 exists, re-checked at placing, 2026-12-15).
Model: drafted on Sonnet 5.5 (Gate 1, revision 2 after Gate 2); Gate 2 review PASS WITH CHANGES (F1-F14 applied, docs/gate2/gate2_review.txt, applied.txt); placed at Gate 3 on Sonnet 5.5 (claude-sonnet-5-5).
Release: R0592 (releases/R0592_Kickstart_From_SD/), branch r0592-gate0. Specification: specs/kickstart_from_sd.txt revision 2 (cited "KS-n", "AT-n").
Placement: the text below "THE RATIFIED TEXT" is releases/R0592_Kickstart_From_SD/docs/gate1/adr_draft.txt revision 2 VERBATIM (as corrected by commit 462b3238), its own header lines (which say PROPOSED / NOT RATIFIED, true when written) included as history.


## THE RATIFIED TEXT (revision 2, verbatim)

R0592 - GATE 1 DRAFT, REVISION 2 (Gate 2 F1-F14 applied; docs/gate2/applied.txt): ADR-0097 (PROPOSED, NOT RATIFIED; the text Francesco ratifies or refuses)

Model in force: Sonnet 5.5 (claude-sonnet-5-5); effort as configured by the harness (not observable from inside the session). 2026-12-15. Revision 2 the same day, after docs/gate2/gate2_review.txt (PASS WITH CHANGES).
The ADR file docs/adr/0097-*.md is NOT created at Gate 1: it is placed at Gate 3 after his ratification, unchanged below this line (R0571's ADR-0092 and R0584's A2 practice).
Number checked: docs/adr/ ends at 0096-project-licence-gpl-3-only.md on this branch; no 0097 exists anywhere (ls docs/adr | grep 0097: empty).

ADR-0097 - The Kickstart ROM is a file on the card, /aminds/ROM/Kickstart_A500.ROM: read before the machine is composed, recognised by size and sha256 against a list of known ROMs, and its absence is a stop with the Aminds logo and a message; no image carries a ROM

Status: PROPOSED. Release: R0592 (one release, no Roadmap revision: his "a: una release (Recommended)"). Governing specification: releases/R0592_Kickstart_From_SD/specs/kickstart_from_sd.txt, revision 2 (cited "KS-n").
Gate 0: docs/gate0_research.txt ("G0 n"); his words verbatim: docs/gate0/risposte_anticipate.txt and risposte.txt.

WHY A NEW ADR AND NOT AN AMENDMENT
No ADR fixes where the ROM comes from (G0 section 3, re-checked 2026-12-15: `grep -il "k_kickstart_rom|kickstart_image|AMINDS_KICKSTART_ROM" docs/adr/*.md` lists 0023, 0075, 0076, 0080-0082,
0084, 0089-0091 and 0095; the ones read - ADR-0082 D1 :67, ADR-0091 :262, ADR-0023 :1389 - use the option's NAME as the condition "this is the Kickstart image", and none says where the bytes come
from; ADR-0016 C7 rejects an oversize ROM and D4 fixes the overlay, neither is about origin). The origin was a HAL build decision of R0449: releases/R0449_Kickstart_Cold_Start/R0449_Kickstart_Cold_Start.md:132-150 (F-KS5 option A) and its research,
releases/R0449_Kickstart_Cold_Start/docs/research_gate0.md:161-175, which kept the embedding because "no SD file I/O exists in the HAL" and left option C (an SD-card loader) "out of §6.5 for this
release". That reason no longer holds since R0463 (ADR-0059). So the decision to replace it is new, not an amendment of a text that did not state it. It does, however, change two ratified
texts, which this ADR names and annotates (Consequences): ADR-0059 Amendment A4's "an XD image only" first card stop, ADR-0092 D3.3's compiled-out first part and, found at Gate 2, ADR-0092 D2.5 ("every refusal is the DF0-only profile"; "none halts") and D3.3 (a refused SD initialisation is remembered and the boot continues). It touches the HAL
boundary (Manifest 6.3), so it is his to ratify.

CONTEXT (facts, each with its source)
1. Today every Kickstart image embeds the 262,144-byte ROM as a generated header (src/hal/rpi4/CMakeLists.txt:647-757; guest.c:762, 889). The ROM, the image and the header are never committed
   or handed out (Manifest 1.9.1, :341; ADR-0096 :24; CLAUDE.md item 1).
2. The machine takes any buffer up to 256 KiB through am_memory_load_rom (am_memory.c:1124-1143; AM_MEMORY_ROM_SIZE, am_memory.h:155) and never learns its origin (G0 1.3).
3. The card is already read once before the machine in the shipped image: ks_xd_boot_stop (main.c:2233) after am_fb_rpi4_init and am_audio_rpi4_init (main.c:5294) and before guest_run_kickstart
   (main.c:5332), reading /aminds/drives.txt through am_storage_read_config (am_storage_rpi4.c:1607-1662) (ADR-0092 D2.2, D3.1). In an image without AM_EXT_DRIVES the card is first touched
   AFTER the machine's composition, ROM load and reset (ks_storage_load, main.c:2452; ADR-0059:213-217) (G0 2.5).
4. There is no on-screen text before the machine runs (G0 2.6): the panel is drawn under the machine's loop. The font (am_menu_font.h) and the framebuffer exist.
5. The Aminds logo exists as project art: docs/brand/gen_logo.py generates the SVGs and has a rasteriser (:74-98); Francesco adopted it 2026-11-22 (docs/brand/README.md).
6. The machine and its acceptance know ONE ROM, Kickstart 1.3 rev 34.5 A500, sha256 ee05862d8102a08436ac4056da7d549db31625c7d47b24dfb7b3c9a5c113ca53 (CMakeLists.txt:650-651). No
   repository source states any header or checksum rule for ROMs (G0 5.5; Manifest 6.4).

DECISION
D1 (his) The ROM is read from /aminds/ROM/Kickstart_A500.ROM on the card's FAT32 partition; FAT is case-insensitive; he creates the folder (KS-1).
D2 (his) NO image keeps the ROM embedded: the embedding is removed for every image, shipped, bench, test, board-hash, U, F, H and the rest. He rejected the option "tengo entrambe"
   ("la versione col Kickstart dentro resta per i test e il banco"); he chose "a: tolgo quella CON dentro". The consequence he accepted by that answer, stated here so it is not hidden:
   every board image reads the card before the machine is composed, including images without the external drives (KS-6); and a missing card or file now means NO machine (G0 R6).
D3 The reader. One whole-file read in the shape of am_storage_read_config, factored into one static helper shared by the configuration and the ROM (KS-2.1): no new f_* call site,
   the exact counts of tests/check_fatfs_call_sites.sh unchanged, its entry's reason edited; ADR-0060's "any new f_* call site" trigger is not fired. Gate 2 confirmed the sharing is implementable (the helper is am_storage_read_config's own f_read, am_storage_rpi4.c:1646; the DF0 loader's, :970, is untouched). In the SPIRIT of the trigger, though, the same site now serves a 262,144-byte, multi-cluster read of a user-supplied file where tests/check_fatfs_call_sites.sh's clause 5 says "at most 4,096 bytes ... AMINDS_EXT_DRIVES only": the freeze therefore RE-READS the FatFs known-problems page as R0571's did (R-XD-FATFS) although the trigger is not literal, and the bound-before-read obligation (ADR-0060 S3.7) is met by the exact-size test before the read (proved by a canary in AT-2). (Fallback if Gate 3 cannot share: f_read 2->3, the trigger fires and is answered as R0571 answered it.) The reader refuses a wrong size without reading (the "size above cap refused without reading" rule, extended to an exact size).
D4 The identity. The file is accepted iff its size and its SHA-256 equal an entry of a LIST OF KNOWN ROMs held in source (am_kickstart_rom.c). Today the list holds ONE entry: Kickstart 1.3 rev 34.5
   A500 (the pinned digest). Others are added only by a later release, on a file he supplies, after its PC proof. NO header, checksum or version-word heuristic (no source states one; Manifest 6.4).
   The check moves from configure time (CMakeLists.txt:712-729) to run time, as the same rule.
D5 The order, in every image. The card's first stop (the mailbox read-backs, the as-found dump, the SD initialisation: the first half of today's ks_xd_boot_stop) is SPLIT OUT as an unconditional ks_card_stop; the ROM step
   (ks_rom_step) follows it; only then, under AM_EXT_DRIVES, ks_xd_boot_stop keeps its name for what its name says, the drives.txt read and profile; then the composition. ks_storage_load drops its own first part in every image (KS-6.1, KS-6.2). The stop is outside machine time (ADR-0059 D3; ADR-0092 D3.1):
   the ROM bytes, the machine code and the diskette are unchanged, so scanline determinism (Manifest 4.4) and the Oracle at epsilon = 0 are untouched BY CONSTRUCTION, and shown by the same-fold
   test (AT-3) and one board-hash sitting.
D6 The refusal. Five refusals - the card cannot be read; the file is absent; the size is wrong; the identity is unknown; a read error - each with its own UART line and its own screen text
   (KS-8, KS-9, exact strings). The Aminds logo (the project's own art, generated by docs/brand/gen_logo.py into a committed table with its provenance and a --check mode; no third-party art, no
   decoder in the image) is drawn with the message, in the project font, through the existing framebuffer present path (am_fb_rpi4_flip); the same message goes to the UART; then the board stops
   (the UART is drained, then kernel_main returns to boot.S's wfe loop, as the existing halt paths do). The halted board is HARMLESS, not stopped: cores 1-3 and the USB host were released earlier and keep running idle;
   neither writes the framebuffer or the mailbox without the machine (KS-6.6). No retry, no fallback. The message language is English, like the F12 menu (the session's default; his to overrule).
D7 The build. The embedding mechanism (the path option, the placement check, the size/sha256 checks, the generated header) is deleted. The option NAME AMINDS_KICKSTART_ROM is kept, as a BOOL
   meaning "the Kickstart image" (it is a term of ~20 computed defaults and 48 occurrences in CMakeLists.txt, and prints the banner token kickstart=yes read by board_compare.sh and two grammar checks); a PATH value
   is REFUSED with an explanation, never ignored, by a check at the head of the file (before the option's first reading) that accepts CMake's boolean spellings in any case (KS-4.4). Smallest Correct Change (Manifest 6.5): no rename.
D8 The check of what an image carries. tools/check_no_rom_in_image.sh reads the ROM in place by path (never committing, copying or printing a byte) and shows that the image holds no VERBATIM, NON-UNIFORM 4,096-byte window of the ROM,
   at any alignment (windows of one repeated value are excluded: they carry nothing of the ROM and would make a clean image RED on padding); its controls include the old shipped image, which must be caught (KS-11). It does NOT prove the
   absence of a transformed copy (compressed, XORed, byte-swapped, even/odd split, interleaved); the stronger evidence is the source - no code path embeds a ROM, the embedding and the generated header are deleted (KS-4.1, AT-7, AT-14). It proves a property; whether an image is handed out stays HIS decision, later
   (his "a: decido dopo"); Manifest 1.9.1 and CLAUDE.md item 1 are not changed by this ADR.
D9 The PC side is unchanged: the Frozen Reference, tools/refexport, the Oracle, board_compare.sh and every host test read the ROM by path. src/machine/ and the Reference are not edited.

ALTERNATIVES (each rejected, by him where marked)
A1 Keep the embedded build for tests and the bench (his option "b: tengo entrambe"): REJECTED BY HIM. It would also have kept the 300-file option and made the card read optional.
A2 Embedded as a fallback when the card has no ROM (G0 Q4 c): rejected by A1 and because it defeats the purpose (the image would still hold the ROM).
A3 Accept any 256 KB file with no check (G0 Q3 c): rejected (No Magic 7.2: the acceptance says nothing about other contents); he chose the list of known ROMs.
A4 Accept by a ROM header or checksum word: rejected by him (no heuristics) and by Manifest 6.4 (no repository source states a rule).
A5 "The one file in the folder, whatever its name" (G0 Q2 b): not chosen; he named the file, Kickstart_A500.ROM (no scanning, no `._` ambiguity).
A6 A Roadmap v2.5 and a milestone (G0 Q1 b): rejected by him ("a: una release"); there is one release's work and no sequencing to hold.
A7 Firmware placement of the ROM through config.txt (F-KS5 option B): not verified against the Raspberry Pi firmware documentation (R0449's own words), not proposed.
A8 A halt with the UART line only (G0 Q4 b): rejected by him ("il logo Aminds con un errore"); a viewer at a TV cannot read the UART.
A9 A PNG/SVG decoded at boot for the logo: rejected: a decoder in the boot image for one picture; the generated table is the smaller and the provable form.
A10 Renaming the CMake option to AMINDS_KICKSTART now: deferred (KS-4.7); recorded as row R-KS-OPTNAME.
A11 A menu to choose among several ROMs: a feature of its own; the ROM is read before the machine exists, so a choice made in the running machine could apply only at the next power-on.

CONSEQUENCES
C1 A dead, missing or wrong card now means no machine. The shipped image used to carry its ROM and boot to Workbench with a dead card. The rollback is kernel8-r0591-shipped.img (it embeds the
   ROM and boots without /aminds/ROM), valid and unchanged.
C2 The image shrinks by 262,144 bytes of .rodata and its .bss grows by the same 256 KiB (a static buffer). The layout pin, the .bss bound and the nm records are re-read at Gate 3 (KS-5.4).
C3 In images without the drives the SD lines now print before the Kickstart banner (as in XD images today) and ks_storage_load's printed stop= covers the catalogue and the load only (KS-6.2).
C4 Structural checks that pin the old order are amended where they live, each with its reason (KS-6.1 says where each pin lands): R0571's check_xd_boot.sh B1, B2 (split B2a/B2b), B4 and a new B7 in R0592's own file; tools/check_rpi4_boot_image.sh:598-605 (still true);
   tests/check_flip_mbox.sh P2_API, P2_CALLERS/BOOT (:86-91: ks_card_stop, ks_rom_step); tests/check_board_hash.sh:151's anchor; and the 53 consumers of the ROM path that the verify recipe and ctest run, found by a generated inventory
   (docs/gate2/f1_inventory.py; 24 in verify, 29 ctest-only; classes C, D, S, K, R, H, I; KS-5.1-KS-5.3), among them check_cores_default.sh and check_smp_*.sh whose ROM-absent preconditions and SKIPs are DELETED.
C5 R-BAR-GUESTSYNTAX (STANDING_REGISTER_STATE.md:78) CLOSES: guest.c no longer includes a generated header, so its syntax pass under -DAMINDS_KICKSTART=1 runs where verify runs (AT-8).
C6 Annotated, not rewritten (at Gate 3): ADR-0059 Amendment A4 (D3: "a first card stop before the composition in XD images" -> in every Kickstart image); ADR-0092 D3.3 (the first part of
   ks_storage_load compiled out for the XD image only -> in every image); ADR-0092 D2.5 ("every refusal is the DF0-only profile"; "none halts") and D3.3 (a refused SD initialisation is remembered and the boot continues): a card that does not initialise is now the CARD refusal and the board HALTS,
   in XD images too (the drives.txt refusals themselves still give a500_pal and continue); R0449's F-KS5 decision (option A, embedding) marked "superseded by ADR-0097, R0592"; ADR-0082 D1 and ADR-0091's computed default read "AMINDS_KICKSTART_ROM is set" - still true
   with `=ON` - and each gets one annotation that the option is now a boolean (D7), not a path (their other ADRs of the 0075-0095 list are read at Gate 2 for the same wording, OI-7).
C7 The shipped image changes bytes: a new *-shipped image (kernel8-r0592-shipped) with the standing guards - check_not_shipped_r0589.sh (R-UNP-DELIVERY), and the new no-ROM tool (R-KS-DELIVERY) -
   and a new rollback order; check_cck_structure.sh's verdict decides whether a Spooky row is added and the base moves (KS-7.4).
C8 Francesco prepares the card: /aminds/ROM/Kickstart_A500.ROM. The image never creates a folder or a file (FA_CREATE_* remain forbidden).
C9 The Manifest (1.9, 1.9.1), CLAUDE.md item 1 and Roadmap v2.4 are not changed by this ADR. CLAUDE.md item 1 ("The shipped image contains the Kickstart 1.3 ROM", docs/aminds_1_0.md:38) becomes
   stale at the freeze and is updated in place at the closure of R0592 (item 1 keeps only the current state), not by this ADR.
C10 The frozen-view chain gains a TWENTY-NINTH LAYER (KS-5A): R0592 removes lines from CMakeLists.txt, main.c and guest.c and adds unconditional text to am_fb_rpi4.c/.h, which R0571/R0572's `#else` device cannot avoid, so declared patches
   (one per edited file of src/hal/rpi4), a re-cut pin in tests/r0542_frozen_view.py, a new CD1 layer and the annotations of B11/B12, F3, R8 are part of the release, on R0589's pattern (ADR-0078 D7.2 / R-FLIP-DECL, one more layer).
C11 The full-mode byte-identity comparisons against pre-R0592 images (13 scripts, 12 of them ctest-only: KS-5.3) can no longer hold, because every Kickstart image changes bytes by design; they are RETIRED as comments naming this ADR, the
   OFF-image identities and the same-tree determinism rows are KEPT. Amending older releases' assertions by a ratified rule is what CLAUDE.md allows; it is his to approve with this ADR (OI-10).
C12 The layout: every later symbol of .data/.bss moves (KS-5.7); machine state does not, so determinism is untouched; the wall-clock margin on the board is not provable by the PC, and Gate 4 records the addresses (row R-KS-LAYOUT).

REGISTER ROWS (to STANDING_REGISTER_STATE.md at the freeze; triggers as the rows' last cells)
OPEN
R-KS-CARD      the machine now needs a readable card with the right file; rollback kernel8-r0591-shipped.img. Trigger: a card or file fault reported on the board.
R-KS-LIST      the list of known ROMs holds one entry; others only on a file he supplies and a PC proof of that release. Trigger: he supplies a ROM file.
R-KS-DELIVERY  every freeze that delivers a *-shipped image runs tools/check_no_rom_in_image.sh on it (and its control on the old image) and records the line, beside R-UNP-DELIVERY. Standing.
R-KS-HANDOUT   whether an image without the ROM is handed out: his alone; the property is provable (D8); NOT researched: the licence of the other contents (Raspberry Pi firmware files beside the
               image on a card; the music guest in the image, guest_image_valkyries.h:3-5's own words). Trigger: he says what he wants to publish (Manifest 1.9.1).
R-KS-TIME      the durations of the card read and of the SHA-256 on the board are not known; Gate 4 measures them (the [KSROM] us fields). Trigger: Gate 4's capture.
R-KS-LOOK      the logo's and the messages' look and wording (English; size 1:1; colours of docs/brand/README.md's table): his eye at the sitting. Trigger: his remark on the sitting.
R-KS-LAYOUT    the addresses of g_machine and the hot statics move (KS-5.7); recorded at Gate 4; rule L on Spooky Town is proven only with arm_boost=1 on his Pi 4B Rev. 1.5. Trigger: a move by other than a multiple of 64 KiB, or a wall-clock regression in a sitting.
R-KS-FATFS     the one read helper serves a 262,144-byte multi-cluster read of a user file; the freeze re-reads FatFs's known-problems page (D3). Trigger: the next FatFs upgrade or any new f_* call site.
R-KS-OPTNAME   AMINDS_KICKSTART_ROM is a boolean named for a path; a rename touches 48 occurrences, 45 rows of check_cores_default.sh and 305 files that mention it. Trigger: a release that edits those terms anyway, or his word.
CLOSE
R-BAR-GUESTSYNTAX (C5), after AT-8.

RATIFICATION
Francesco's questions for ratification are the open items of docs/gate1/gate1_record.txt section 4 that are his (OI-1, OI-2, OI-8 and the ADR itself) and OI-10 (the retirement of the byte-identity comparisons, C11; specification section 16). Gate 2 answered OI-3 (yes), OI-4 (keep the name on the XD tail), OI-5 (cores 1-3 and USB run, harmless), OI-6 (keep) and widened OI-9 (F1, F2); OI-7 and OI-9's greps are Gate 3's.
