# R0570 - The external drives DF1-DF3 in the machine, behind the profile and a build option (External Drives P1)

**Status (2026-11-24, after Gate 3): Gate 3 DONE on the host EXCEPT 12.9, which the ratified text blocks** (`docs/gate3_record.txt`, evidence in `docs/gate3/`). The code is behind AM_EXT_DRIVES, OFF by default, code commit `c856156b`: the default images and host binaries are IDENTICAL to main `74e5a65c` by R0566/R0567's differential method, F = `kernel8-r0569-shipped.img` (`daf1645b...`); test_xd_units 128 checks pass, 20 mutants killed (one equivalent, recorded), 6 planted check defects caught; the DF0 profile in the XD build equals the default machine (Oracle, golden F lines, manifest, barrier hashes, bus trace); Kickstart 1.3's facts hold on the four profiles; R-XD-NUMBERS re-measured; **the full verify PASS on a clean clone of `a2fecd8c`** (34,923 [PASS], 0 [FAIL]; its third attempt, the first two stopped for two different causes, each fixed: `docs/gate3/verify_record.txt`). **12.9 NOT DISCHARGED:** the XD board build fails at `src/hal/rpi4/main.c:257` (`_Static_assert(sizeof(am_machine_t) == 5060736u ...)`); admitting the XD size is a main.c edit the ratified scope excludes - stopped and reported, his decision. **V2 for his acknowledgement:** `am_bus_t.ext` is excluded from the hash (a host pointer), against D7.3/8.4's "all hashed" parenthesis; D7.2's list hashes the units by content. Next: his decisions on 12.9 and V2; then Gate 4 (Sonnet). Nothing on the board; no image delivered. *(2026-11-24: this line said Gate 3 was in progress, true only until its record. Fixed, not worked around.)* Before: ADR-0091 revision 3.1 and the specification revision 3.1 RATIFIED by Francesco 2026-11-24** ("a: sì, ratifico (Recommended)"; D-PBON (b) confirmed, "b: confermo la convenzione (Recommended)"; texts at `2c0a9073`, recorded at `6d5e8475`; `docs/gate2/risposte.md`). **Gate 1 placement done:** ADR-0091 placed as `docs/adr/0091-external-drives-profile.md`, its status RATIFIED, unchanged below the status line; the dated notes and amendments of its table applied in place (ADR-0020 A1, ADR-0055 A2, ADR-0061 A3, ADR-0069 A1; annotations in ADR-0022, ADR-0063, ADR-0015, ADR-0080, ADR-0068). **Gate 3 in progress, on Opus 5.5 (rule 13).** *(2026-11-24: this line said Gate 2 attempt 2 was BLOCKED, revision 3 written and his ratification next, true only until his ratification. Fixed, not worked around.)* Before: Gate 2 attempt 2 (narrow) BLOCKED** (`docs/gate2/blind_review_2.md`: B2-1, B2-2, C2-1..C2-9, N2-1..N2-12); **revision 3 of the Gate 1 drafts** (this document, `docs/adr_0091_draft.txt`, `specs/external_drives_machine.txt`; every finding disposed in `docs/gate2/response_2.md`); the D-PBON question as shown to him recorded verbatim (`docs/gate2/risposte.md`); **next: his ratification of ADR-0091 and his confirmation of D-PBON (b) with its restated consequences, on the Italian sheet `docs/gate2/ratifica.md`.** Before it: Gate 2 attempt 1 BLOCKED (`docs/gate2/blind_review_1.md`), answered by revision 2 (`docs/gate2/response_1.md`); D-PBON answered (b), "b: convenzione dichiarata (Recommended)"; the ADR renumbered ADR-0090 -> ADR-0091. Nothing ratified. No `src/` change. Nothing on the board. *(2026-11-24: this line said the next step was the narrow attempt 2, true only until its verdict. Fixed, not worked around.)*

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

- **In:** DF1-DF3 in `src/machine/` as three more drives of the same code; each drive's own select (PB3-PB6); the Amiga-standard identification answer for the external drives; the sense lines as the AND of the selected drives; the pins event to every drive; PBON's path to SEL3*; one merged earliest-boundary word in the bus; the two-selected convention and its counter; the profile's `ext_drives` and four PAL objects; the machine's entries and taps with a unit; the hash for attached units; the exporter's `--machine-profile` and the script's unit; the host libraries and exporter of the XD build; the board build option AMINDS_EXT_DRIVES, OFF.
- **All of it behind AM_EXT_DRIVES** (M1 b): the default images proved identical by R0566/R0567's differential method, by citation (B = the main commit R0570 is built on at Gate 3, R = R0570; both git-archived outside any repository into the same paths; SOURCE_DATE_EPOCH): the board kernel8.img and ELFs cmp-identical; the host's machine objects and refexport/refexport_new identical after `objcopy --strip-debug -R .note.gnu.build-id` (reviews C-4, C2-1).
- **One src/hal/ option and its definition block**: AMINDS_EXT_DRIVES (OFF) in `src/hal/rpi4/CMakeLists.txt`, with AM_EXT_DRIVES on every unit of the image (machine and HAL, as AM_CORES, `:843-847`), nothing else under src/hal/ (reviews C-6, C2-2).
- **PBON's path to SEL3***: his D-PBON (b), a declared convention: a SEL3* edge made by CIA-B timer A alone is not a drive event; DF3 reads its select live at its own boundaries and ends its run there when the select is high; declared consequences: the motor latch on a timer-made edge late (latched at the next PRB/DDRB write only if the stored select is high and the live select low then) or lost, the run end at DF3's next boundary (review B2-2); a saturating, hashed counter, printed by refexport_xd's footer, of CIA-B CRA writes with PBON set while DF3 is attached fires R-XD-PBON, which reopens option (a), designed (`specs/external_drives_machine.txt` 5.5, Annex A).
- **Out:** the board's configuration, mirrors, swaps and boot order (P2); the menu's tabs and lights, the shipped image's switch and the sitting (P3); the Frozen Reference and the goldens; NTSC objects with drives (M3 a); 5.25-inch drives (R-XD-525); hot-plug (R-XD-HOTPLUG).

## Gates

| Gate | what | model | state |
|---|---|---|---|
| 0 | research, his answers, the model decision | Opus (deviation) | DONE 2026-11-24 (`docs/gate0_research.md`, `docs/gate0/sources_r0570.md`) |
| 1 | this document, ADR-0091 draft, the specification | Opus (deviation) | drafts written 2026-11-24; **placed 2026-11-24** after the ratification (`docs/adr/0091-external-drives-profile.md`, the nine ADRs' notes) |
| 2 | a blind architecture review of ADR-0091 and the specification; then his ratification | Opus (rule 13) | attempt 1 BLOCKED, revision 2; attempt 2 (narrow) BLOCKED, revision 3; mechanical check PASS WITH CONDITIONS, revision 3.1; **RATIFIED 2026-11-24** ("a: sì, ratifico (Recommended)"; D-PBON "b: confermo la convenzione (Recommended)") |
| 3 | the tests of `specs/external_drives_machine.txt` section 12, then the code, on the host | Opus (rule 13) | DONE 2026-11-24 except 12.9 (blocked by the ratified scope: main.c's size assertion; his decision) and V2 (his acknowledgement): `docs/gate3_record.txt`; code `c856156b`; the `gate-new-mechanism-implementation` subagent, Opus 5.5 |
| 4 | the acceptance on the host (no sitting) | Sonnet (rule 13's bullets name Gates 2-3; its heading's "Gates 2-4" read as the bullets; review N-10) | - |
| 5 | the freeze; merged to `main` under rule 4 | Sonnet | - |

## Acceptance (Gate 1's; the tests are in `specs/external_drives_machine.txt` section 12)

1. **Identity** (by the differential method, B against R): without AM_EXT_DRIVES, the board kernel8.img and ELFs of the shipped and board-hash recipes cmp-identical; the host machine objects and `refexport`/`refexport_new` identical after `objcopy --strip-debug -R .note.gnu.build-id` (12.1).
2. **The DF0 profile with AM_EXT_DRIVES:** the host Oracle PASSES at epsilon = 0 on *Workbench 1.3*, *State of the Art*, *Capricorn One*; the F lines equal the goldens; the per-cycle bus trace and the barrier hash streams equal the default library's (12.2-12.4).
3. **The facts:** every AHRM fact ADR-0091 rests on is a passing bench test; the two-selected convention (decided in the bus) and its saturating counter; D-PBON (b)'s convention, its declared consequences (latch late or lost, run end at DF3's next boundary, no gap decoded) and counter (12.5); a refusal at site A surfacing within one colour clock (12.6); the merged word's invariant with its mutants (12.6).
4. **Kickstart 1.3** with each of the four profiles, each fact with its pass condition (ADR-0091 D1.3 (b)): one burst per external line; the unattached lines selected only in that burst; an answering unit mounted and polled; with *Eon (The Black Lotus)* disk B in DF1, CHNG* cleared and track reads above zero; the footer counters; the host cost re-measured under the timing lock (the base refexport_new against refexport_xd's DF0 profile and DF1-DF3, three runs each; review C3-2); the figures recorded, not asserted (12.7); R-XD-NUMBERS closes.
5. **Determinism:** two runs of each external-drive profile identical at every barrier; the cores variant equal to the single-core one (12.8).
6. **The hot loop (an obligation, not a test):** the per-colour-clock function's object code in the XD board build compared with the default build's, the difference explained in the Gate 3 record (12.9). Rule L itself is read at P3's sitting.
7. **Structure:** the amended checks pass (12.10); the release-local hunk check passes and is retired at the freeze.
No sitting (host only). No ROM or ADF byte, no ADF-derived pixel in any committed evidence.

## Dependencies

- **Native USB Input:** none in code (its §12 clause: no machine code). This release touches one option and its definition block in `src/hal/rpi4/CMakeLists.txt`, which Native USB's releases also edit (their own options): a textual merge, serialized under rule 4. Its P3 (R0568) is at Gate 3.
- **SIMD Paths:** R0561 (ADR-0022 A1, the lazy CIA, held) is a DESIGN dependency, not an integration check (reviews B-1 (4), C2-6): R0561 rewrites am_chipset_disk_drive_pins as a read of an exact copy of CIA-B (r0561-gate3 am_chipset.c:3497-3530), and XD adds PB4-PB6 to it and two new per-run callers (the sense composition and DF3's live select read). Whichever of R0570 and R0561 lands second carries PB4-PB6 into R0561's version and measures the exact-copy cost at both new sites, or reads PB3-PB5 from the stored CIA and only PB6 exactly; R0561's register row is annotated at this release's freeze.
- **The host:** every build and host run under `flock -x /home/francesco/aminds-build/.timing.lock nice -n 19`, TMPDIR=/home/francesco/aminds-build/tmp, build trees under /home/francesco/aminds-build/.

## Register

R-XD-PROFILE, R-XD-TWOSEL, R-XD-LIGHT, R-XD-BLINK, R-XD-NUMBERS (**closed at Gate 3**, 2026-11-24: `docs/gate3/kickstart_record.txt`), R-XD-525, R-XD-HOTPLUG; **R-XD-HOTLOOP** and **R-XD-HASHEXT** (new at Gate 3: 12.9 blocked by main.c's size assertion; `am_bus_t.ext` excluded from the hash - both his; `docs/gate3_record.txt` sections 9 and 11); R-XD-PBON (D-PBON (b)'s trigger); SRC-DK1 restated (ADR-0055 A2); P2's R-XD-BOOTORDER and R-XD-PERSIST (`EXTERNAL_DRIVES_MILESTONE_STATE.md`, Register).

## Risks (`docs/gate0_research.md` section 10)

- K1/K2: the merged compare and GCC's layout of the hot loop can move rule L on *Spooky Town* more than the host's +0.3 % says; read at P3 (the precedents R0559 F1, R0563 D-A3.8, R0565 D-A3.1). Mitigated here by 12.9.
- K3: two drives selected at once follow a convention, not the hardware (R-XD-TWOSEL).
- K4: the 2026-11-16 numbers may move after R0563 and R0565 (12.7).
- A guest with external drives has less RAM (about 23 KB a drive [MODEL]); the default profile has none.

## Gaps (unsourced, stated)

The sense lines' value with two selected [INF]; DKRD and INDEX with two selected [CONV]; whether DRESB clears an external change latch; the identification stream after bit 32 (moot for $FFFF FFFF); that the first external drive is always DF1 [INF from node0110]; the real polling rate; the board's cost.
