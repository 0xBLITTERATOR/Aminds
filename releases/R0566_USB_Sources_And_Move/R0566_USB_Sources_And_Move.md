# R0566 — Native USB Input, P1: the sources, the design, and the move of the portable units

**Status (2026-11-23): FROZEN**, by the plan Francesco approved with *"ok avvia automaticamente e non chiedermi conferma"* (2026-11-22; `docs/gate5_freeze.txt`), merged to `main` with `--no-ff`. ADR-0034 A2 and ADR-0088 RATIFIED 2026-11-22 ("a: ratifico (Recommended)"; "a: D3 a, D4 a (Recommended)"), their dated notes placed at the freeze. Gate 3 DONE 2026-11-22 (`docs/gate3_record.md`); Gate 4 PASSED 2026-11-23 on the new base, main with R0565 FROZEN (`docs/gate4_record.txt`): every image cmp-identical with and without R0566, the shipped F image `kernel8-r0565-shipped.img` (`84efe43b…`) unchanged, the RP2040 image the file on his RP2040 (`d9753901…`). No board sitting, nothing delivered, nothing reflashed, no Reference correction, no tag. *(2026-11-23, R0566's freeze: this status said Gate 2 attempt 1 was BLOCKED and revision 2 written, with a narrow re-review and his ratification next, true only until them, Gates 3-4 and the freeze. Fixed, not worked around.)* Before it: **Status (2026-11-22): Gate 2 attempt 1 BLOCKED; revision 2 written.** The blind review (`docs/gate2/blind_review_1.md`) found the design sound and blocked on three text fixes (B-1 the audio-lazy check's memset list, B-2 the H image's build identity, B-3 an ADR-0088 citation), with conditions C-1..C-8 and notes N-1..N-9. **All are applied** in ADR-0034 A2 revision 2, ADR-0088 revision 2 and the spec revision 2; each disposition with file:line in `docs/gate2/response_1.md`. None changes his decisions. **Next: a narrow blind re-review of revision 2 on Opus, then his ratification** (`docs/gate1/ratifica.md`). *(2026-11-22, after Gate 2 attempt 1: this said "Gate 1 DONE ... Next: Gate 2, blind", true only until attempt 1 returned. Fixed, not worked around.)* Before it: **Gate 1 DONE.** The Release Document is final; ADR-0034 Amendment A2 and ADR-0088 are written in full (PROPOSED, not ratified); the specification is written. No code before it. No `src/` change; nothing on the board. Branch `r0566-gate0` (`origin/main` `41351761` merged in at `50b54669`). *(2026-11-22, Gate 1: this said Gate 0 was done and his answers to D1 and D2 awaited, true only until he gave them, "a: D1 a, D2 a (Recommended)". Fixed, not worked around.)*

**Milestone.** *Native USB Input* (`NATIVE_USB_INPUT_MILESTONE_STATE.md`), the milestone Roadmap v2.3 adds, opened 2026-11-22 beside SIMD Paths. This is its first release, P1. Release numbers are one sequence across both milestones (R0565 is SIMD Paths').

**Model.** Decided once at Gate 0: **Opus at Gates 2 and 3** by his Q10 a, **and at Gate 4** by rule 13 (Gates 2-4 for an escalated release; Q10 a names Gates 2-3 only), Gate 2 blind through `gate-architecture-review`; Sonnet at Gates 0, 1 and 5. **Gates 0 and 1 ran on Opus 5.5**, the session in force: recorded deviations (rule 14; CLAUDE.md, "Model changes are never a reason to stop"). Gate 5 likewise unless Sonnet can be arranged through the channels CLAUDE.md names.

## What opens it

- **His approval of Roadmap v2.3 (2026-11-22), as received:** "a: approvo (Recommended)"; to N1-N7, "a: tutte raccomandate (Recommended)".
- **The Roadmap's P1** (§9B *Native USB Input*): "The source ruling, an ADR in ADR-0073's shape (Q3, Q4 a); ADR-0034 Amendment A2 drafted at Gate 1 and ratified at Gate 2 (Q2 a); the move of the portable units to the common HAL folder, the RP2040 build pointed at them (Q9 a)"; host only; 0 sittings; risk low.
- **N2 a:** P1's only code is the move; the virtual wire is born in P4.
- **The research it rests on:** `docs/research/usb_native/` (his "decisione b"; Q1-Q10 "tutte raccomandate").
- **His answers to Gate 0** (2026-11-22), as received: **"a: D1 a, D2 a (Recommended)"** (`docs/gate0/risposte.md`):
  - **D1 a:** the ten modules and their headers in `src/hal/usbhid/`, the four tests in `tests/hal/usbhid/`; the Pico keeps only `main.c` and `tusb_config.h`;
  - **D2 a:** Intel 615212-003 admitted as vendor-secondary evidence, only for the positions of the standard PCI header fields; Q3 3d stands.

## Scope

1. **ADR-0088, the source ruling** (`docs/adr_0088_draft.md`), in ADR-0073's shape. The repository's precedent was checked: a ruling that opens a new milestone's sources is a new ADR (ADR-0060, ADR-0073); a later widening is an addendum (ADR-0073 A1, A2). No Manifest amendment (Q4 a).
2. **ADR-0034 Amendment A2, variant D** (`docs/adr_0034_a2_draft.md`), scoped to what P1 needs: D1's fourth variant, adopted as the target with B the default until P6; D2's path; D3's "virtual keyboard MCU"; D4's two producers of one set of units, the packet contract binding both; D5's and A1's side; where the units live and three standing properties. **Named only, each decided at its own release** (A2.4): P2 the notify and the memory map; P3 core 3's worker; P4 the wire, the contract's §1 and §3, ADR-0068 D4, ADR-0086 D1.6, D2.5-D2.7 and D2.9, the Caps Lock LED; P6 the default switch.
3. **The move** (`specs/usbhid_move.md`): the ten units and their headers from `firmware/rp2040/` to `src/hal/usbhid/`, the four tests to `tests/hal/usbhid/`, the RP2040 build and the host tests pointed at them; not one line of the units' code changes.
4. **The four owed sources** (R-USB-SRC): located, pinned and read at Gate 0 (`docs/gate0/sources_r0566.md`), dispositioned in ADR-0088 (S1, S4, S6).

**Out of scope:** the virtual wire (P4, N2 a); any unit in a Pi image; PCIe, xHCI, core 3 (P2, P3); any wording about who produces the packets beyond A2's own clauses; any board step; the RP2040's removal (N3 a).

## Gates

| Gate | state | model | record |
|---|---|---|---|
| 0 — research | DONE 2026-11-22 (`e3db809a`); his answers to D1-D2 the same day | Opus 5.5 (rule-14 deviation) | `docs/gate0_research.md`, `docs/gate0/`, `docs/gate0/risposte.md` |
| 1 — specification | **DONE 2026-11-22** | Opus 5.5 (rule-14 deviation) | `docs/adr_0034_a2_draft.md`, `docs/adr_0088_draft.md`, `specs/usbhid_move.md`, `docs/gate1/ratifica.md`, this document |
| 2 — review (blind) and ratification | attempt 1 BLOCKED (B-1..B-3, C-1..C-8, N-1..N-9), all applied in revision 2; **attempt 2 PASS WITH CONDITIONS C2-1..C2-4**, applied (`9c664c09`); **RATIFIED 2026-11-22** (texts at `463b4ec4`) | Opus (`gate-architecture-review`) | `docs/gate2/blind_review_1.md`, `docs/gate2/response_1.md`, `docs/gate2/blind_review_2.md`, `docs/gate0/risposte.md` (*Ratification*) |
| 3 — tests and implementation | **DONE 2026-11-22** (code commit `0e772274`) | Opus 5.5 (his Q10 a) | `docs/gate3_record.md`, `docs/gate3/` |
| 4 — acceptance (host only; no sitting) | **PASSED 2026-11-23**, on the new base (AT-7, AT-8 at the freeze verify) | Opus 5.5 | `docs/gate4_record.txt`, `docs/gate4/identity_record.txt` |
| 5 — freeze | **FROZEN 2026-11-23** | Opus 5.5 (rule-14 deviation: Sonnet could not be arranged) | `docs/gate5_freeze.txt` |

*Order.* Here the ADR texts and the spec are written at Gate 1 and reviewed together at Gate 2 (the Roadmap: A2 "drafted at P1's Gate 1, put to a blind Gate 2 and ratified by him before any code"). The independent pass precedes the freeze ("Gate ordering for new-architecture ADRs").

## Gate 0 — done (summary; the record is `docs/gate0_research.md`)

- **The sources:** USB 2.0 chapters 9 and 11 and both errata read; HUT 1.7's keyboard page re-checked against `am_keymap.c`, 90 usages, no discrepancy; the PCI header's witnesses (xHCI 1.2c §5.2, primary; Intel 615212-003, admitted by D2 a); Intel's xHCI adopter terms read: they bind nothing (N6 a).
- **The firmware's baseline:** the RP2040 image rebuilds byte for byte and path-independent once `SOURCE_DATE_EPOCH` pins the build date; at 2026-11-18 it is cmp-identical to the firmware on his RP2040 (`d9753901…`). So the move is proved by hash and the RP2040 is never reflashed. R-DM-FWHASH's probable cause is the build date.
- **Dependency analysis** (rule 3): built on frozen `main` only; a singleton release (new architecture at Gate 2); its declared regions pairwise disjoint from R0565's and R0561's. **Corrected after Gate 2 attempt 1 (B-1): not disjoint from R0561's for `tests/check_audio_lazy_structure.sh`**, whose row (d) the move obliges R0566 to amend (two `am_keymap.c` rows) and whose list R0561 also edits, as it sweeps `src/` again in its own `check_cia_lazy_structure.sh`; the release that integrates second re-amends (spec §2.6-§2.7; the note is in both state files). Disjoint from R0565's.
- **The repository sweep:** no Pi source compiles or includes a unit.

## Gate 1 — done (2026-11-22)

- **ADR-0088, revision 1:** S0 the route (§4.3.1, no Manifest change); S1 primary: xHCI 1.2c, USB 2.0, HID 1.11, HUT 1.7, each for its own subject, the VL805 read as an xHCI 1.0 controller; S2 hypothesis-grade: Linux v6.12, rpi-6.12.y, U-Boot v2026.10, Circle Step51.1.1, three subjects only, one witness on PCIe, never copied, every fact confirmed on the board; S3 vendor secondary: the Raspberry Pi documentation, rpi-eeprom, the mailbox wiki (its pin owed at P2) and Intel 615212-003 for the standard header fields only; S4 the PCI header a hypothesis confirmed on the board, its three witnesses each for its own fields; S5 not admitted; S6 the adopter terms read, binding nothing; S7 pins and extracts. Two questions for him.
- **ADR-0034 A2, revision 1:** as Scope 2. Every line naming the RP2040 in ADR-0034 (22), the packet contract (7) and ADR-0086's Decision section is dispositioned (A2.8). One question for him.
- **The spec, revision 1:** the move file by file; the build changes (RP2040, host tests, the syntax check, `verify`; **none in the Pi build**); the standing check M1-M7 with its mutants; the differential byte-identity proof (P-1 the F, H and bootstrap Pi images; P-2 the RP2040 `.uf2` and `.bin`, equal to `d9753901…`; P-3 the renames, the file set, the tests' output, the verify), all with `SOURCE_DATE_EPOCH=1795003200`; the acceptance tests AT-1..AT-9.
- **Gate 1 observations:**
  - `am_hostmap.c` and `am_pad_quirk.c`, which `check_rpi4_driver_syntax.sh` omits today, both compile freestanding with its flags at the base (spec §2.4 (3); kept as a proposal, his to strike);
  - `docs/gate0/sources_r0566.md` §5 said the two USB 2.0 errata were "NOT READ", contradicting `ev_usb2_ch9_ch11.md` and the research record; corrected in place with a dated note;
  - the Gate 0 records were renamed from `.txt` to `.md` with `git mv`, and their references to each other and the milestone file's updated.

## Acceptance (Gate 3 and Gate 4; host only; spec §5)

1. **AT-1** ADR-0034 A2 and ADR-0088 RATIFIED by him after a blind Gate 2, before any code.
2. **AT-2** the Pi images, differential (P-1): the F (shipped), H (board-hash) and bootstrap images, `kernel8.img` and the ELF cmp-identical at B and B+R0566; the Pi build's dependency files name no moved file; the diff over them is the one comment line of `am_disk_menu.h:61`.
3. **AT-3** the RP2040 image (P-2): `aminds_kbd.uf2` and `.bin` cmp-identical, the `.uf2` equal to `d9753901…` while `firmware/` is otherwise unchanged since R0564; the ELF's allocated sections equal.
4. **AT-4** 24 renames, 23 at R100; no file outside the declared set.
5. **AT-5** the six unit-test targets print the same output at B and B+R0566.
6. **AT-6** `check_usbhid_move.sh`: FAIL at B, M1-M7 PASS, every mutant killed.
7. **AT-7** the freestanding syntax check over all ten units (or eight).
8. **AT-8** the full verify, VERIFY_EXIT=0.
9. **AT-9 Board: none. Zero sittings.** The identity proof makes one unnecessary: no Pi image changes and the RP2040 already runs the moved code's image (spec §6).

## Rollback

Revert R0566's merge. The images are unchanged by construction (AT-2, AT-3), so nothing on the board or on the RP2040 changes either way.

## Register

- **R-USB-SRC:** discharged at Gate 0, recorded in ADR-0088; closes at Gate 2 if the reviewer accepts the dispositions, **with one residual moved to P3** (Gate 2 C-5): four USB 2.0 package files on chapter 9/11 subjects (the LPM ECN and its errata, the IAD ECN, the TEST_MODE ECN), owed before P3's Gate 2 (ADR-0088 S1).
- **R-DM-FWHASH** (SIMD Paths'): the annotation Gate 0 proposed is the coordinator's to apply.
- **No new row.** ADR-0088's register lists two board hypotheses for P2 (`HCIVERSION`, the header layout) and the mailbox wiki's pin; they are the ADR's rows, owned by P2 and his sittings, not new milestone rows.

## Questions for Francesco

`docs/gate1/ratifica.md` (in Italian), after Gate 2: ratify ADR-0034 A2; ratify ADR-0088; **D3** the pointer paragraph in the Gate 0 protocol (recommended a, add it; ADR-0088 Question 2); **D4** the two units added to the syntax check (recommended a, add them; spec §2.4 (3)).
