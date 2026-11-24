# EXTERNAL DRIVES MILESTONE — Persistent State

**Read this file first** when working on External Drives. It is the resumption point for this milestone. It is not normative: where this file and the Manifest, the Roadmap or an ADR disagree, **they win** (§11.1), and this file is the one to fix.

**OPENED 2026-11-24 at Gate 0.** It is the milestone that Roadmap v2.4 adds (§7, §8, §9B *External Drives*). Francesco approved v2.4 the same day, in the session's question dialog. His words, as received:
- to the approval of the Roadmap v2.4 text: *"a: approvo (Recommended)"*;
- before it, to the draft's questions R1-R6: R1, R2 and R5 together *"a: sì, come proposto (Recommended)"*; R3 *"a: in parallelo ora (Recommended)"*; R4 *"b: tre (Recommended)"*; R6 *"a: fino a tre, DF1-DF3 (Recommended)"*;
- and, earlier the same day, to the four questions that shaped it: *"a: profilo di macchina (Recommended)"*, *"a: solo DF0, gli altri a scelta (Recommended)"*, *"a: motore, più segno di scrittura (Recommended)"*, *"a: solo nel menu, per ora (Recommended)"*.
The verbatim record: `releases/R0570_External_Drives_Profile/docs/roadmap/risposte_roadmap.md`; the decision record: `docs/roadmap_v2_4_covering_note.md`.

It opens **beside SIMD Paths and Native USB Input**, with its own state file (his R1 a), **in parallel now** (his R3 a).
- **SIMD Paths stays open** (`SIMD_PATHS_MILESTONE_STATE.md`; R0561 held). **Native USB Input stays open** (`NATIVE_USB_INPUT_MILESTONE_STATE.md`; P3, R0568, at its Gate 3 on 2026-11-24).
- **Release numbers** continue in one sequence across the three milestones. P1 is **R0570** (R0568 is Native USB's P3, R0569 the Disk Menu's long names).
- **Integration** into `main` is serialized under `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, rule 4. P1 touches only `src/machine/`, the machine's headers and the host exporter, which Native USB Input never touches. P2 and P3 touch `src/hal/rpi4/main.c`, and P3 amends ADR-0086, which Native USB's P4 also amends: they are merged in order, and **the second to land re-reads rule L on an image carrying both** (R3 a).

**Where it stands (2026-11-24, after attempt 2):** R0570 (P1): **Gate 2 attempt 2 (narrow) BLOCKED** (`releases/R0570_External_Drives_Profile/docs/gate2/blind_review_2.md`: B2-1 the site-A refusal discarded and its cite wrong, B2-2 D-PBON (b)'s consequences misstated; C2-1..C2-9, N2-1..N2-12); **draft 3 applied** (every finding disposed, `docs/gate2/response_2.md`): the end_run at a DF3 boundary with SEL3* high, (b)'s declared consequences (the motor latch late or lost on a timer-made edge, the run end at DF3's next boundary), the differential identity method by citation, AM_EXT_DRIVES on every unit, the timed host re-measure in 12.7; the D-PBON question as shown to him recorded verbatim (`docs/gate2/risposte.md`), its two defects (scope, consequences) recorded. **Next: the mechanical check of the changed lines, then his ratification of ADR-0091 and his confirmation of D-PBON (b) as restated, on the Italian sheet `docs/gate2/ratifica.md`.** Nothing ratified; no `src/` change; nothing on the board. *(2026-11-24: the paragraph below said the narrow attempt 2 was next, true only until its verdict. Fixed, not worked around.)*
**Where it stood (2026-11-24, after attempt 1):** R0570 (P1): **Gate 2 attempt 1 BLOCKED** (`releases/R0570_External_Drives_Profile/docs/gate2/blind_review_1.md`: B-1 PBON's path to SEL3* undesigned, B-2 the identification citation and SRC-DK1; C-1..C-9, N-1..N-11); **draft 2 applied** (every finding disposed, `docs/gate2/response_1.md`); **the ADR renumbered ADR-0090 -> ADR-0091** (ADR-0090 is R0568's, RATIFIED 2026-11-23; the coordinating session's finding); **D-PBON answered** by him, as received, *"b: convenzione dichiarata (Recommended)"* (`docs/gate2/risposte.md`), applied (ADR-0091 D4.6; option (a) kept under Alternatives); the PBON probe found no CRA/CRB write with PBON on either CIA in Workbench 1.3, State of the Art, Capricorn One, Eon A (`docs/gate2/pbon_probe/`). **Next: the narrow blind Gate 2 attempt 2.** Nothing ratified; no `src/` change; nothing on the board. *(2026-11-24: the paragraph below stood at the end of Gate 0, true only until Gate 2 attempt 1. Fixed, not worked around.)* **Where it stood (2026-11-24, earlier):** R0570 (P1) has finished Gate 0 (`releases/R0570_External_Drives_Profile/docs/gate0_research.md`, with its sources, `docs/gate0/sources_r0570.md`); his answers G1 a, M1 b, M3 a, M4 a are recorded; the coordinating session decided Opus at Gates 2 and 3 (M2, rule 13). The Gate 1 drafts (the Release Document, ADR-0091, the specification) are written for a blind Gate 2. Nothing is ratified; no `src/` change; nothing on the board.

## How to resume

1. Read this file, then the ledger heads of `NATIVE_USB_INPUT_MILESTONE_STATE.md` and `SIMD_PATHS_MILESTONE_STATE.md` (the other two active files), so that an integration or a sitting of the three milestones is not planned blind.
2. Find the current release in the ledger below and open its Release Document (`releases/RXXXX_*/`). Its Gate notes say what is next.
3. Before any board step: the sitting is Francesco's alone. Prepare its boots, log names and expected outcomes as a table (his rule, "dobbiamo ridurre al minimo e all'essenziale i run sulla board"), and stop there. This milestone plans **one** sitting, at P3.

## What to read, and in what order

1. `Aminds_Strategic_Roadmap_v2.4.md` §9B *External Drives*, and `docs/roadmap_v2_4_covering_note.md`: the decisions and why.
2. The research: `docs/research/osd_drives/` (2026-11-16: `findings.md`, `sources_ground_truth.txt`, `experiment_results.txt`, `governance_extracts.txt`, `scratch/`) and R0570's Gate 0 (`releases/R0570_External_Drives_Profile/docs/gate0_research.md`, `docs/gate0/sources_r0570.md`).
3. `Aminds_Development_Manifest_v2.2.md`: §2.3, §2.3.1 (the Reference is not given the drives), §2.4 and §15.2-15.3 (machine profiles, connected devices), §4.3 (correctness by the Oracle on the acceptance set), §4.4 (determinism given the profile and the configuration), §17.8 (the Oracle). No Manifest change (G1 a).
4. **The ADRs this milestone touches** (R0570 Gate 0 section 5.3): ADR-0020 (machine profiles; "storage devices | none modelled yet"), ADR-0055 (D1's configuration), ADR-0061 (the drive; A1's row P7), ADR-0069 (the hash groups), ADR-0063 D2(e) (the medium's write tap); for P2, ADR-0059 (D3, D4, D6), ADR-0070, ADR-0071; for P3, ADR-0086 (D2.5, D3, D4.6, D5.3, D7, D8).
5. The code the milestone starts from: `src/machine/am_drive.c`, `include/aminds/am_drive.h`, `src/machine/am_bus.c` (the drive's compare, `:176`), `src/machine/am_chipset.c` (`am_chipset_disk_sense`, `am_chipset_disk_drive_pins`), `src/machine/am_machine.c`, `include/aminds/am_machine.h` (the profile, the diskette entries), `tools/refexport/refexport.c`; for P2-P3, `src/hal/rpi4/main.c`, `src/hal/am_disk_io.c`, `src/hal/am_disk_swap.c`, `src/hal/rpi4/am_disk_menu.{c,h}`, `src/hal/rpi4/am_disk_select.{c,h}`, `src/hal/rpi4/am_fb_rpi4.{c,h}`, `src/hal/rpi4/am_menu_font.txt`.
6. `docs/guides/GATE0_RESEARCH_PROTOCOL.md` and `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`.

## The objective, from the Roadmap

*"On the board, with a configuration on the card connecting DF1 (and up to DF3), Kickstart 1.3 and Workbench 1.3 see each connected drive as the A500 does and use its diskette; the F12 menu chooses the diskette of any connected drive from its tab, and each tab's light shows that drive's motor and its writes; with no configuration, the machine, its output and its checks are those of today."* (`Aminds_Strategic_Roadmap_v2.4.md` §9B *External Drives*, **Objective**.)

His decisions, each a premise (Roadmap v2.4 §9B):
- **machine profiles** ("a: profilo di macchina"): the Oracle stays on the DF0-only profile; the drive code is the same for all four; DF1-DF3 are checked by host tests against the AHRM, Kickstart on the model, determinism and the board against the host, not by the Oracle (G1 a: no Manifest change);
- **DF0 alone by default** ("a: solo DF0, gli altri a scelta"): DF1-DF3 connected by a configuration on the SD card; tabs F2-F4 "not connected" until then;
- **the light** ("a: motore, più segno di scrittura"): lit while that drive's motor runs (AHRM node018F), blinking while the Amiga writes to it, the blink an Aminds addition, declared;
- **menu only** ("a: solo nel menu, per ora"): an always-visible light is a later, separate step;
- **three releases, one sitting** (R4 b), **up to three external drives** (R6 a), **four PAL profile objects** (M3 a), **behind a build option off by default until P3** (M1 b), **two drives selected at once by a declared convention** (M4 a).

## The acceptance, as the Roadmap states it

Read at P3's sitting on the image P3 ships: with no configuration on the card, **rule L holds** on *Spooky Town* in every window, the menu closed and opened; the **board Oracle PASSES** on *Workbench 1.3*'s board-hash form; on the host, the Oracle passes at ε = 0 on the three titles with the DF0 profile; with DF1 connected, on *Workbench 1.3* a diskette chosen from tab F2 appears as a volume, tab F2's light is lit while DF1's motor runs and blinks while DF1 is written, tabs F3 and F4 read "not connected", the written diskette is on the card after the write-back; the board-hash image with the DF1 profile **equals its host run**; on the host, every AHRM fact the drives rest on is a test and two runs of a DF1-DF3 profile are identical at every barrier; until P3 switches it on, the default images are byte-identical to the images before the milestone.

## Standing constraints

- **The Frozen Reference and the Oracle's acceptance set are not touched** (Manifest §2.3.1). The Reference gains no drive.
- **Architecture before implementation.** ADR-0091 and each amendment is drafted at the release that first needs it, put to a blind Gate 2, and ratified by him before code (§6.3).
- **Default images byte-identical until P3** (M1 b): the machine change sits behind a build option, off by default; P2's board additions too.
- **The DF0 profile's output byte-identical** to today's: the host Oracle at ε = 0, the per-cycle bus trace equal, the board-hash host runs unchanged.
- **No input change**: no packet type, no firmware change, no change to the input filter (F1-F4 are the menu's only while it is open).
- **The ROM and the ADFs are read in place**, never copied or committed; no ROM or ADF bytes or ADF-derived pixels in committed evidence.
- **Bare-Metal Target Validation is Francesco's alone.** One sitting planned, at P3.

## The model policy

P1 (R0570) adds machine state and changes the bus process's per-colour-clock schedule: **Opus at Gates 2 and 3** (`CONCURRENT_RELEASE_PROTOCOL.md` rule 13), decided by the coordinating session at R0570's Gate 0 (M2 was not put to him). Gates 0, 1, 5 on Sonnet by the rule; R0570's Gate 0 ran on Opus, a recorded rule-14 deviation. P2 and P3: Sonnet unless their own Gate 0 finds new architecture (P2's boot order is the candidate).

## Release ledger

| | release | scope (Roadmap v2.4 §9B) | state |
|---|---|---|---|
| P1 | **R0570** | The drives in the machine, behind the profile and a build option off by default: ADR-0091 and the amendments of ADR-0020, ADR-0055, ADR-0061, ADR-0069, ADR-0063 D2(e); DF1-DF3 in `src/machine/`, the four PAL profile objects, the API with a drive number, the hashes, the exporter's profile argument; host only, 0 sittings | **Gate 0 DONE 2026-11-24** (branch `r0570-gate0`, from `main` `2b1a3c27`; `releases/R0570_External_Drives_Profile/docs/gate0_research.md`). His answers, as received: G1 "a: nessuna modifica (Recommended)", M1 "b: dietro un'opzione spenta (Recommended)", M3 "a: solo PAL, quattro (Recommended)", M4 "a: una convenzione dichiarata (Recommended)"; M2 decided by the coordinating session (Opus at Gates 2-3). No host experiment at Gate 0 (the timing lock was held); the 2026-11-16 figures are `47e73207`'s (R-XD-NUMBERS). **Gate 1 drafts written** (the Release Document, ADR-0091, the specification), for a blind Gate 2. **Gate 2 attempt 1 BLOCKED 2026-11-24** (B-1, B-2, C-1..C-9, N-1..N-11; `docs/gate2/blind_review_1.md`); **draft 2** written and every finding disposed (`docs/gate2/response_1.md`, commit `1a460dc7`); **renumbered to ADR-0091** (`7b916fef`; ADR-0090 is R0568's); **D-PBON answered (b)**, "b: convenzione dichiarata (Recommended)" (`docs/gate2/risposte.md`), applied; the narrow blind Gate 2 attempt 2 **BLOCKED 2026-11-24** (B2-1, B2-2, C2-1..C2-9, N2-1..N2-12; `docs/gate2/blind_review_2.md`); **draft 3** written, every finding disposed (`docs/gate2/response_2.md`); the D-PBON question recorded verbatim (`docs/gate2/risposte.md`); the ratification sheet written (`docs/gate2/ratifica.md`: ADR-0091, and D-PBON (b) re-presented for confirmation with its consequences); **next: the mechanical check of the changed lines, then his ratification**; nothing ratified |
| P2 | not opened | The drives on the board and the configuration: the configuration file read before the machine is composed (the boot-order change reviewed alone; ADR-0059 amended), the mirror and the write-back per drive, the swap per drive (ADR-0071 amended; one image never in two drives), the board-hash record naming the profile (ADR-0070 amended); proved on the PC, 0 sittings. Its questions B1, B2 (R0570 Gate 0 section 14) | — |
| P3 | not opened | The F1-F4 tabs, the drive lights, the shipped image switched, the one sitting (four boots) and the acceptance (ADR-0086 Amendment A3; the light's glyph drawn by the project and approved by him). Its questions I1-I5; S1 settled by R5 a. **Obligations carried from R0570** (Gate 2): a board status-line field for the counters twosel and pbon_sel3 (C2-4); an XD-ON board image announces itself in its banner/name, any `_img_cfg` token placed above `src/hal/rpi4/CMakeLists.txt:479` (the warning at :464-467) (mechanical check N3-6) | — |

## Register

| row | what | owner | trigger |
|---|---|---|---|
| **R-DM-DRIVES** *(re-homed from SIMD Paths' register 2026-11-24, Roadmap v2.4 approved: "a: approvo (Recommended)")* | External drives DF1-DF3 (his original "sino a 4"); options B (a machine profile) and C (a Reference extension) in `docs/research/osd_drives/findings.md` §4. **CLOSED INTO THE MILESTONE 2026-11-24**: his "a: profilo di macchina (Recommended)" chose B; its content is this milestone's objective; the work is tracked by the ledger above, not by this row | closed | closed (the milestone opened) |
| **R-XD-PROFILE** (new) | DF1-DF3 are validated by host tests against the AHRM, Kickstart on the model, determinism and the board against the host, not by the Oracle against the Reference (§4.3 has no criterion for a profile the Reference cannot run); no Manifest change (G1 a) | Francesco | a Manifest revision, or a Reference-extension ruling |
| **R-XD-TWOSEL** (new) | two units selected at once: the sense lines' value is an [INF] AND; read data and index by a declared convention (M4 a: the lowest-numbered selected unit delivers; a counter records the cases) | the milestone | a title that selects two drives, or a source |
| **R-XD-PBON** (new, R0570 Gate 2, his D-PBON (b), 2026-11-24) | a SEL3* edge made by CIA-B timer A alone (PBON) is not a drive event, by declared convention; DF3 reads its select live at its own boundaries and ends its run there when the select is high; declared consequences (Gate 2 attempt 2, B2-2; worded by the mechanical check's N3-3): the motor latch on a timer-made fall late (latched at the next PRB/DDRB write only if the stored select is high and the live select low then) or otherwise lost, the run end at DF3's next boundary; the counter printed by refexport_xd's footer; option (a), the PB6 watch, designed and kept (ADR-0091 Alternatives; spec Annex A) | Francesco | the saturating counter `pbon_sel3` non-zero on a run, or a source showing software that drives SEL3* with PBON; reopens (a) |
| **R-XD-LIGHT** (new) | the drive light follows the motor (node018F) and each drive's latched state [INF]; the A500 case's LED wiring and the light's colour are unsourced | Francesco | an admitted source on the A500 case |
| **R-XD-BLINK** (new) | the write blink is an Aminds addition, not hardware | Francesco | his word |
| **R-XD-NUMBERS** (new) | the 2026-11-16 figures (the ID burst's field, the Oracle rows, free memory, the host cost) are `47e73207`'s, before R0563 and R0565; R0570's Gate 3 re-measures them | R0570 | R0570's Gate 3; closes there |
| **R-XD-BOOTORDER** (new) | the card is read after the machine is composed today (`src/hal/rpi4/main.c:3605` before `ks_on_start`, `:2382-2385`) | P2 | P2's Gate 1 |
| **R-XD-525** (new) | 5.25-inch ($5555 5555) and other non-standard units need the identification shift register (node0111); out of scope | Francesco | his word |
| **R-XD-HOTPLUG** (new) | connecting a drive while the machine runs is not modelled; the configuration takes a reboot | Francesco | his word |
| **R-XD-PERSIST** (new) | the write-back stop per drive (ADR-0059 A2) with up to four drives written: frequency and cost on the board unmeasured | P2 | a sitting row that writes to two drives |

**Rows read from other registers, not re-homed** (pointers, not copies):
- **R-DM-WPROT** (`SIMD_PATHS_MILESTONE_STATE.md`): write protect per diskette; unaffected, out of scope.
- **C-DK2** (ADR-0055): whether the internal drive answers an identification; unsourced, moot for Kickstart 1.3, which never asks it.
- **C-DM14** (`src/machine/am_drive.c:708`): the drives' "write-protect flip-flops" at reset are not modelled; node01AA's DRESB- sentence extends it to the external drives.
- **R-DM-PROBE-L** (`SIMD_PATHS_MILESTONE_STATE.md`): rule L is never read on a core-0 probe image; binds P3's sitting.
