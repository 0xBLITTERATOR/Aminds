# R0570 - The external drives DF1-DF3 in the machine, behind the profile and a build option (External Drives P1)

**Status (2026-11-24): Gate 2 attempt 1 BLOCKED** (`docs/gate2/blind_review_1.md`: B-1, B-2, C-1..C-9, N-1..N-11); **Gate 1 drafts revised to revision 2** (this document, `docs/adr_0091_draft.txt`, `specs/external_drives_machine.txt`; every finding disposed in `docs/gate2/response_1.txt`). **D-PBON answered by him 2026-11-24, "b: convenzione dichiarata (Recommended)"** (`docs/gate2/risposte.txt`; applied in ADR-0091 D4.6 and spec 5.5, option (a) kept under Alternatives and in the spec's Annex A); **the ADR renumbered ADR-0090 -> ADR-0091** (ADR-0090 is R0568's); **next: the narrow blind Gate 2 attempt 2.** Nothing ratified. No `src/` change. Nothing on the board. *(2026-11-24: this line said the Gate 1 drafts were written for a blind Gate 2, true only until attempt 1's verdict; then that one decision, D-PBON, was his, true only until his answer. Fixed, not worked around.)*

**Milestone:** *External Drives* (`EXTERNAL_DRIVES_MILESTONE_STATE.md`), Roadmap v2.4 §9B, APPROVED by Francesco 2026-11-24 ("a: approvo (Recommended)"; `docs/roadmap_v2_4_covering_note.md`). P1 of three. It runs beside SIMD Paths and Native USB Input (his R3, "a: in parallelo ora (Recommended)"). Release numbers are one sequence across the open milestones.

**Model:**
- Opus at Gates 2 and 3, decided by the coordinating session under `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md` rule 13 (the release adds machine state and changes the bus process's per-colour-clock schedule; `docs/gate0_research.md` section 12). Not put to him (M2): the Gate Model Policy's call. Gates 0, 1, 5 on Sonnet by the rule.
- **Gate 0 and the Gate 1 drafts ran on Opus 5.5**, the session in force: a recorded rule-14 deviation.

## What opens it

- **His request, 2026-11-24, as received:** "nel frattempo pensa pure a creare nel panello F12: 1. la gestione di almento 4 floppy (pensavo ad un sistema tipo tab, selezionalbili con F1, F2, F3, F4). 2. accoanto al titolo del tab un piccolla icona a forma di  floppy che indica in qualche modo (es. lampeggio intemittente?)  se Aminds sta leggendo/scrivendo sul floppy."
- **His answers, as received** (the full record, `docs/roadmap/risposte_roadmap.md`): "a: profilo di macchina (Recommended)"; "a: solo DF0, gli altri a scelta (Recommended)"; "a: motore, più segno di scrittura (Recommended)"; "a: solo nel menu, per ora (Recommended)"; to the Roadmap's R1-R6, R1/R2/R5 "a: sì, come proposto (Recommended)", R3 "a: in parallelo ora (Recommended)", R4 "b: tre (Recommended)", R6 "a: fino a tre, DF1-DF3 (Recommended)"; to this release's G1 "a: nessuna modifica (Recommended)", M1 "b: dietro un'opzione spenta (Recommended)", M3 "a: solo PAL, quattro (Recommended)", M4 "a: una convenzione dichiarata (Recommended)"; Roadmap v2.4 "a: approvo (Recommended)".
- **The register row** R-DM-DRIVES (re-homed from SIMD Paths' register into the milestone, 2026-11-24): its option B is this release's premise.

## What Gate 0 found (`docs/gate0_research.md`)

- The Manifest provides for profiles with connected devices (§2.4, §15.2) and needs no change to build them; it gives no correctness criterion for a profile the Reference cannot run (§4.3), so ADR-0091 D1.3 states one (his G1 a) (section 1).
- The code's profile (ADR-0020) is a const descriptor with one member; it gains one controlled element and three objects (section 1).
- The drive's code is unchanged since the 2026-11-16 prototype (no commit to `am_drive.c`/`am_drive.h` since `47e73207`); the prototype patch applies to 2b1a3c27 except one hunk, a context clash with R0565's `am_bus_field_flop_write` (section 5.1).
- The 2026-11-16 figures predate R0563 and R0565 and are re-measured at Gate 3 (R-XD-NUMBERS).
- The drive light follows the motor (AHRM node018F, node0114); the write is observed per drive from the drive's own stored words (node0192, node0193, node01AA) - P3's, but the read-only entry is this release's (ADR-0091 D6.1).

## Scope (ADR-0091; his G1 a, M1 b, M3 a, M4 a)

- **In:** DF1-DF3 in `src/machine/` as three more drives of the same code; each drive's own select (PB3-PB6); the Amiga-standard identification answer for the external drives; the sense lines as the AND of the selected drives; the pins event to every drive; PBON's path to SEL3*; one merged earliest-boundary word in the bus; the two-selected convention and its counter; the profile's `ext_drives` and four PAL objects; the machine's entries and taps with a unit; the hash for attached units; the exporter's `--profile` and the script's unit; the host libraries and exporter of the XD build; the board build option AMINDS_EXT_DRIVES, OFF.
- **All of it behind AM_EXT_DRIVES** (M1 b): the default board images cmp-identical to 2b1a3c27's (as `objcopy -O binary` images), the host's machine objects identical after `--strip-debug` (the host builds Debug, so DWARF line numbers move; review C-4).
- **One src/hal/ line**: the board option AMINDS_EXT_DRIVES (OFF) in `src/hal/rpi4/CMakeLists.txt`, nothing else under src/hal/ (review C-6).
- **PBON's path to SEL3***: his D-PBON (b), a declared convention: a SEL3* edge made by CIA-B timer A alone is not a drive event; DF3 reads its select live at its own boundaries; a saturating, hashed counter of CIA-B CRA writes with PBON set while DF3 is attached fires R-XD-PBON, which reopens option (a), designed (`specs/external_drives_machine.txt` 5.5, Annex A).
- **Out:** the board's configuration, mirrors, swaps and boot order (P2); the menu's tabs and lights, the shipped image's switch and the sitting (P3); the Frozen Reference and the goldens; NTSC objects with drives (M3 a); 5.25-inch drives (R-XD-525); hot-plug (R-XD-HOTPLUG).

## Gates

| Gate | what | model | state |
|---|---|---|---|
| 0 | research, his answers, the model decision | Opus (deviation) | DONE 2026-11-24 (`docs/gate0_research.md`, `docs/gate0/sources_r0570.md`) |
| 1 | this document, ADR-0091 draft, the specification | Opus (deviation) | drafts written 2026-11-24 |
| 2 | a blind architecture review of ADR-0091 and the specification; then his ratification | Opus (rule 13) | attempt 1 BLOCKED 2026-11-24; revision 2 written; D-PBON answered (b); the narrow attempt 2 next |
| 3 | the tests of `specs/external_drives_machine.txt` section 12, then the code, on the host | Opus (rule 13) | - |
| 4 | the acceptance on the host (no sitting) | Sonnet (rule 13's bullets name Gates 2-3; its heading's "Gates 2-4" read as the bullets; review N-10) | - |
| 5 | the freeze; merged to `main` under rule 4 | Sonnet | - |

## Acceptance (Gate 1's; the tests are in `specs/external_drives_machine.txt` section 12)

1. **Identity:** without AM_EXT_DRIVES, the default board images (the shipped recipe and the board-hash image) are cmp-identical to 2b1a3c27's as binary images; the host machine objects identical after `--strip-debug`; the stripped `refexport` and `refexport_new` identical (12.1).
2. **The DF0 profile with AM_EXT_DRIVES:** the host Oracle PASSES at epsilon = 0 on *Workbench 1.3*, *State of the Art*, *Capricorn One*; the F lines equal the goldens; the per-cycle bus trace and the barrier hash streams equal the default library's (12.2-12.4).
3. **The facts:** every AHRM fact ADR-0091 rests on is a passing bench test; the two-selected convention (decided in the bus) and its saturating counter; D-PBON (b)'s convention and counter (12.5); the merged word's invariant with its mutants (12.6).
4. **Kickstart 1.3** with each of the four profiles, each fact with its pass condition (ADR-0091 D1.3 (b)): one burst per external line; a non-answering unit never selected again and its run barrier-identical to the profile without it; an answering unit mounted and polled; with *Eon (The Black Lotus)* disk B in DF1, CHNG* cleared and track reads above zero; the figures recorded, not asserted (12.7); R-XD-NUMBERS closes.
5. **Determinism:** two runs of each external-drive profile identical at every barrier; the cores variant equal to the single-core one (12.8).
6. **The hot loop (an obligation, not a test):** the per-colour-clock function's object code in the XD board build compared with the default build's, the difference explained in the Gate 3 record (12.9). Rule L itself is read at P3's sitting.
7. **Structure:** the amended checks pass (12.10); the release-local hunk check passes and is retired at the freeze.
No sitting (host only). No ROM or ADF byte, no ADF-derived pixel in any committed evidence.

## Dependencies

- **Native USB Input:** none in code (its §12 clause: no machine code). This release touches one line of `src/hal/rpi4/CMakeLists.txt` (the option), which Native USB's releases also edit (their own options): a textual merge, serialized under rule 4. Its P3 (R0568) is at Gate 3.
- **SIMD Paths:** R0561 (ADR-0022 A1, the lazy CIA, held) is a DESIGN dependency, not an integration check (review B-1 (4)): with D-PBON answered (b), the drives read no CIA timing beyond today's live pins read, and DF3's live SEL3* read is that same read, which R0561 already makes exact (r0561-gate3 am_chipset.c:3505-3513); R0561's register row is annotated at this release's freeze with that fact, and with option (a)'s obligation (spec Annex A, 5.5a.8) should R-XD-PBON reopen it.
- **The host:** every build and host run under `flock -x /home/francesco/aminds-build/.timing.lock nice -n 19`, TMPDIR=/home/francesco/aminds-build/tmp, build trees under /home/francesco/aminds-build/.

## Register

R-XD-PROFILE, R-XD-TWOSEL, R-XD-LIGHT, R-XD-BLINK, R-XD-NUMBERS (this release closes it at Gate 3), R-XD-525, R-XD-HOTPLUG; R-XD-PBON (D-PBON (b)'s trigger); SRC-DK1 restated (ADR-0055 A2); P2's R-XD-BOOTORDER and R-XD-PERSIST (`EXTERNAL_DRIVES_MILESTONE_STATE.md`, Register).

## Risks (`docs/gate0_research.md` section 10)

- K1/K2: the merged compare and GCC's layout of the hot loop can move rule L on *Spooky Town* more than the host's +0.3 % says; read at P3 (the precedents R0559 F1, R0563 D-A3.8, R0565 D-A3.1). Mitigated here by 12.8.
- K3: two drives selected at once follow a convention, not the hardware (R-XD-TWOSEL).
- K4: the 2026-11-16 numbers may move after R0563 and R0565 (12.6).
- A guest with external drives has less RAM (about 23 KB a drive [MODEL]); the default profile has none.

## Gaps (unsourced, stated)

The sense lines' value with two selected [INF]; DKRD and INDEX with two selected [CONV]; whether DRESB clears an external change latch; the identification stream after bit 32 (moot for $FFFF FFFF); that the first external drive is always DF1 [INF from node0110]; the real polling rate; the board's cost.
