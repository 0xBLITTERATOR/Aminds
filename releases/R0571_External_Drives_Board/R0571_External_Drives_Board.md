# R0571 - External drives on the board: the configuration on the card, a drive's medium, mirror and card record, one swap at a time (External Drives P2)

**Status (2026-11-25, Gate 5): FROZEN 2026-11-25**, his "a: congela e unisci (Recommended)" (`docs/gate5/risposte.md`); merged to `main` (--no-ff); the shipped image unchanged, `kernel8-r0569-shipped.img` (the option is off); no Reference change, no tag, zero sittings; `r0571_off_view` retired; the record `docs/gate5_freeze.txt`. **Status (2026-11-25, before Gate 5): ADR-0092 and the specification revision 2.1 RATIFIED by Francesco 2026-11-24** ("a: ratifico (Recommended)"; W1 "a: tutti entro il campo (Recommended)", C-3 "a: si caricano comunque (Recommended)", X1 "a: niente menu fino a P3 (Recommended)"; `docs/gate2/risposte.md`, at `14beab0c`). **Gate 1 placement done 2026-11-25** (`docs/adr/0092-external-drives-board.md`; ADR-0059 A4, ADR-0070 A2, ADR-0071 A1, ADR-0084 D3.5 placed text; annotations in ADR-0068 A2, ADR-0091 D2.4 and D3.4, ADR-0020 D1, ADR-0086 D7.2 and D7.6; the script `docs/gate1/place_adr0092_script.py.txt`). **Gate 3 DONE 2026-11-25** (Opus 5.5, rule 13) on `r0571-gate0`, cut on `main` `f7e2a83e` before R0568's merge (ADR-0092 D13.3 inverted, R0568 rebases): every test of spec 13 PASS, 38 of 39 mutants killed and X19 argued equivalent, the identity PASS, the full verify VERIFY_EXIT=0 with 34,941 [PASS] (`docs/gate3_record.md`); two findings for him (F-WB, and K-DF1ONLY's answer to C-3). **Next: Gate 4 (Sonnet).** Nothing on the board; nothing delivered. *(2026-11-25: this said Gate 3 was in progress, true only until its record. Fixed, not worked around.)* *(2026-11-25: the status below said his four answers were next, true only until his ratification of 2026-11-24. Fixed, not worked around.)* **Status (2026-11-24): Gate 2 attempt 1 BLOCKED (B-1, B-2; C-1..C-10; N-1..N-12; `docs/gate2/blind_review_1.md`); draft 2 written, every finding disposed (`docs/gate2/response_1.md`); his ratification sheet rewritten (`docs/gate1/ratifica.txt`: the ratification, W1 re-confirmed with its corrected cost, X1, C-3). **Narrow attempt 2: PASS WITH CONDITIONS** (C2-1..C2-6, N2-1..N2-7; `docs/gate2/blind_review_2.md`); all applied, revision 2.1 (`docs/gate2/response_2.md`); ADR-0086 D7.2/D7.6 now ANNOTATED for XD images (C2-1). **Next: his four answers.** NOT ratified; no src/ change; nothing on the board; nothing delivered.** *(2026-11-24: this said the Gate 1 drafts were written for a blind Gate 2, true only until its verdict. Fixed, not worked around.)* The shipped image stays `kernel8-r0569-shipped.img`.

**Milestone:** *External Drives* (`EXTERNAL_DRIVES_MILESTONE_STATE.md`), Roadmap v2.4 §9B. P2 of three. It runs beside SIMD Paths and Native USB Input (his R3, "a: in parallelo ora (Recommended)"). Release numbers are one sequence across the open milestones.

**Model:**
- Opus at Gates 2 and 3, decided by the coordinating session under `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md` rule 13: the board chooses the machine's profile at run time from a file read before the composition, which is new architecture (`docs/gate0_research.md` section 11). Not put to him. Gates 0, 1 and 5 run on Sonnet by the rule.
- **Gate 0 and the Gate 1 drafts ran on Opus 5.5**, the model the subagent was given: a recorded rule-14 deviation.

## What opens it

- The Roadmap's P2 row (Aminds_Strategic_Roadmap_v2.4.md §9B): "the configuration file read before the machine is composed, the boot-order change reviewed alone (ADR-0059 amended); the diskette mirror and its write-back per connected drive; the swap in Amiga time per drive (ADR-0071 amended; one image never in two drives); the board-hash record naming the profile (ADR-0070 amended) | on the PC ... 0 sittings".
- R0570 (P1) FROZEN 2026-11-24: the drives are in the machine behind AM_EXT_DRIVES; ADR-0091 D2.4: "How a board image chooses an object is P2's."
- **His answers to Gate 0's questions, 2026-11-24, as received** (`docs/gate0/risposte.md`): B1 "a: un file /aminds/drives.txt (Recommended)"; B2 "b: sì, per DF1-DF3 (Recommended)"; S1 "a: uno alla volta (Recommended)"; S2, W1, H1 "a: sì, tutte e tre (Recommended)".

## What Gate 0 found (`docs/gate0_research.md`)

- The Kickstart machine is composed at `src/hal/rpi4/guest.c:858`, not at `main.c:3605` (the boot self-test, shut down at :3706): R0570's §6.2 and the row R-XD-BOOTORDER are corrected by dated notes (section 1).
- The card is first read after the composition (`ks_storage_load` in `ks_on_start`); the configuration must be read before it (section 4).
- About 2.72 MB of buffers per drive; an image carrying DF1-DF3's buffers exceeds `check_rpi4_boot_image.sh`'s .bss sanity bound by about 6.5 MB (section 5.2).
- FatFs compares names case-insensitively, so "one image" is a file identity, not a name (section 5.3).
- The overlap with R0568 is mapped (section 9).

## What Gate 1 found (new)

- **The storage unit keeps one load record**: `am_storage_write_sectors` writes to the LBAs the last load recorded (`am_storage_rpi4.c:917-960`). With two drives, a load into one would make the other write into the wrong file. The design gives each drive its own record (ADR-0092 Context 3, D4).
- **The menu in an XD image**: DF0's menu could put into DF0 a diskette that DF1 holds, and ADR-0086's outcome table has no row to say so. That table is P3's to amend. This is open point X1 for him (`docs/gate1/ratifica.txt`).
- **The ADR's form**: a new ADR-0092 rather than ADR-0091 A1. ADR-0091 is the machine's ADR (its D9: "src/hal/: nothing but the one option"); this release is HAL throughout, and its runtime profile choice is a decision of its own. Gate 0 had proposed "amendments only".

## Scope (ADR-0092, draft revision 2.1)

- **In:**
  - /aminds/drives.txt (`external N`, `dfK NAME`), read once at a new card stop before the composition, with a strict grammar and printed refusals that fall back to DF0 only;
  - the profile set through a guest.c setter, with guest.c:858 composing with it;
  - one storage load record per drive, and a file's identity taken as its first data cluster;
  - a medium, a mirror, a card record and write-through per connected drive, with every drive persisted in the field it was written in (W1 a, re-presented to him with its corrected cost: about 5.4 ms for two commits, 181-333 ms for a first commit after idle, Gate 2 B-1);
  - DF0's menu state never written by a swap aimed at DF1-DF3 (Gate 2 C-1); DF1-DF3's power-on loads when DF0's fails (C-3, his to answer);
  - the power-on diskettes for DF1-DF3 (B2 b);
  - one swap countdown for the machine (S1 a);
  - the one-image rule, enforced at power-on and on the DF0 gesture's refusal (S2 a);
  - the log lines and the `[XD]` and `[BM] df<K>` lines;
  - board_compare.sh and refexport_xd's power-on media;
  - the restated .bss bound;
  - main.c's size assertions' XD arm, and the hot-loop record as information only (H1 a);
  - the checks that move.
- **All of it behind AM_EXT_DRIVES** (M1 b): the default images are cmp-identical at B and R by the differential method (R0566/R0567/R0570), and refexport/refexport_new are identical after strip.
- **Out:**
  - the menu's tabs, lights and outcome rows, ADR-0086 A3 (P3);
  - the shipped image's switch and the sitting (P3);
  - src/machine/, the Reference, the goldens;
  - DF0's power-on path;
  - hot-plug (R-XD-HOTPLUG);
  - a board requester for DF1-DF3 swaps (R-XD-NOREQ).

## Gates

| Gate | what | model | state |
|---|---|---|---|
| 0 | research, his answers, the model decision | Opus (deviation) | DONE 2026-11-24 (`docs/gate0_research.md`, `docs/gate0/risposte.md`) |
| 1 | this document, the ADR-0092 draft, the specification, the ratification sheet | Opus (deviation) | **drafts written 2026-11-24** (`docs/adr_0092_draft.txt`, `specs/external_drives_board.txt`, `docs/gate1/ratifica.txt`); **placement DONE 2026-11-25** (`docs/adr/0092-external-drives-board.md`, the Amends rows in place; `docs/gate1/place_adr0092_script.py.txt`) |
| 2 | a blind architecture review of ADR-0092 and the specification, the boot order read as its own item (his R4 b, "reviewed alone"); then his ratification, W1's confirmation, X1 and C-3 | Opus (rule 13) | attempt 1 **BLOCKED 2026-11-24** (`docs/gate2/blind_review_1.md`); draft 2 (`docs/gate2/response_1.md`); narrow attempt 2 **PASS WITH CONDITIONS 2026-11-24** (`docs/gate2/blind_review_2.md`), applied, revision 2.1 (`docs/gate2/response_2.md`); **RATIFIED 2026-11-24** with W1 a, C-3 a, X1 a (`docs/gate2/risposte.md`); placed 2026-11-25 *(2026-11-25: this said "next: a narrow attempt 2 or his ratification", true only until both. Fixed, not worked around.)* |
| 3 | the tests of spec section 13, then the code, on the host; cut on main after R0568's freeze-merge | Opus (rule 13) | **DONE 2026-11-25** on `r0571-gate0` (code `b496aa5c`, the hash-image fix `18d34f01`, the pre-scan amendments `6dd584f1`; records to `110dedeb` and after), cut on `main` `f7e2a83e` BEFORE R0568's merge: ADR-0092 D13.3's inversion applies, R0568 rebases at its own merge. Every test of spec 13 PASS; mutants 38 of 39 killed, X19 argued equivalent; identity PASS (F = `kernel8-r0569-shipped.img`); full verify on a clean clone of `110dedeb` VERIFY_EXIT=0, 34,941 [PASS] (`docs/gate3_record.md`) *(2026-11-25: this said Gate 3 was in progress, true only until its record. Fixed, not worked around.)* |
| 4 | the acceptance on the host (no sitting) | Sonnet | **DONE 2026-11-25** (`docs/gate4_record.md`): 11 of 11 rows PASS (rows 3, 8, 9 on Gate 3's run records for what was not re-run); F at HEAD cmp-identical to `kernel8-r0569-shipped.img`; the five ctests PASS; R-XD-FATFS re-read, no entry after 2026-07-10; `r0571_off_view`'s retirement proposed (Gate 5's edit); H1 and H2 his, neither blocks |
| 5 | the freeze; merged to `main` under rule 4 | Sonnet | **FROZEN 2026-11-25**, his "a: congela e unisci (Recommended)"; H1 "a: sì, il rifiuto resta (Recommended)"; H2 information; ctest `r0571_off_view` retired (spec 1.1); R-XD-FATFS closed; merged to `main`, shipped image unchanged (`docs/gate5_freeze.txt`) |

## Acceptance (Gate 1's; the tests are in spec section 13)

1. **Identity:** without the option, F, H and the boot kernel are cmp-identical at B and R; refexport/refexport_new are identical after strip; check_rpi4_boot_image.sh's output on F is identical (13.1).
2. **The configuration:** every form and every refusal of the grammar; DF0 only on any refusal (13.2).
3. **The boot order:** the structure in the XD and default views (13.3).
4. **The storage records and the identity** on real FAT images (13.4).
5. **The power-on diskettes** and their refusals, from the board's own text (13.5).
6. **The swap:** one countdown; the gesture's refusal (S2 a) with `current` restored; the per-drive swap on the host (13.6).
7. **W1 a:** two drives committed in one field, both on the card in that field (13.7).
8. **The hash record replayed on the host:** board_compare.sh PASS with the DF1 profile and a power-on DF1 diskette, plus its REFUSED cases; non-XD captures read as today (13.8, 13.9).
9. **The XD board build** compiles and passes the restated bound; the H1 record (13.10).
10. **The mutants** X1-X22 are killed (13.11). *(2026-11-25, Gate 5: this said all of X1-X22 are killed; X19 SURVIVED and is argued equivalent (docs/gate3_record.md, 13.11 allows an argued equivalence; X19h and X19b, Gate 4 AC-10): 38 of 39 mutants run are killed. Corrected in place, not worked around.)*
11. **The full verify** passes (13.12).

There is no sitting (host only), and no ROM or ADF byte in committed evidence.

## Dependencies

- **Native USB Input, R0568** (in its Gate 3, branch `r0568-gate0`):
  - its hunks in main.c and guest.c are disjoint from this release's;
  - **the same lines** in tests/check_flip_mbox.sh (P2_CALLERS, BOOT) and the same list in ADR-0084 D3.5;
  - **adjacent** in src/hal/rpi4/CMakeLists.txt.
  - The order: R0568 lands first; this release's Gate 3 is cut on main after it and re-checks its declared regions (spec 1.4) against R0568's final text (rule 4). ADR-0092 D13.
- **SIMD Paths:** none in code (no machine change).
- **The host:** every build and host run under `flock -x /home/francesco/aminds-build/.timing.lock nice -n 19`, TMPDIR=/home/francesco/aminds-build/tmp, build trees under /home/francesco/aminds-build/.

## Register (spec section 14)

- **New:** R-XD-BSS, R-XD-SAMEFILE, R-XD-CFGOFF, R-XD-FATFS, R-XD-BOOTTIME, R-XD-NOREQ, R-XD-STORREC, R-XD-MENUXD, R-XD-USBXD (Gate 2 N-12).
- **Restated:** R-XD-BOOTORDER (the composition at guest.c:858), R-XD-PERSIST (owner P3).
- **Read:** R-0070-SWAP, R-XD-HOTPLUG, R-XD-HOTLOOP (P3's; H1 a only records; *2026-11-25, Gate 5: his H1 on the write-backs, a different H1 from Gate 0's, is "a: sì, il rifiuto resta (Recommended)", docs/gate5/risposte.md*), A2-W4 (its 35 ms is the pre-A3 path; the current figures are ADR-0092 Context 10's).

## Risks

- K1: the boot order touches the board's most fragile code (SD, mailbox, cores release). The PC cannot run the EMMC2, so its board half is read at P3's first boot.
- K2: text-reading checks see both #ifdef branches, so the cost is in amending them (spec section 11).
- K3: a two-drive write in one field: about 5.4 ms after recent commits, absorbed; 181-333 ms for a first commit after idle, the card's or each file's (unsourced), up to about twice that if each file's (W1; R-XD-PERSIST). *(2026-11-24: this said "about 70 ms", the pre-A3 figure, Gate 2 B-1. Fixed, not worked around.)*
- K4: the .bss grows by about 8.2 MB in an XD image, and data placement moves (rule L at P3).
- K5: the integration with R0568 on check_flip_mbox.sh's lines.

## Gaps (unsourced, stated)

- The board time of the moved SD bring-up and of clearing the larger .bss.
- How often two drives commit in one field.
- That a first cluster identifies one file (it does on consistent volumes only).
- What Kickstart 1.3 does with DF1 loaded and DF0 empty.
