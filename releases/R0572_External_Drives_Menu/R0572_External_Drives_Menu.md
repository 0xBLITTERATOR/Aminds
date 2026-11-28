# R0572 - External drives in the F12 menu: four tabs on F1-F4, a drive light per tab, the shipped image switched, the milestone's one sitting (External Drives P3)

**Status (2026-11-25): Gate 0 DONE** (`docs/gate0_research.md`); **his answers to Q1-Q7 RECEIVED 2026-11-25**, all seven "a ... (Recommended)" (`docs/gate0/risposte.md`); **Gate 1 DRAFTED 2026-11-25** (Sonnet 5.5): `docs/adr_0086_a3_draft.txt` (ADR-0086 Amendment A3), `docs/adr_0091_a1_draft.txt` (ADR-0091 Amendment A1), `specs/external_drives_menu.txt` (revision 4), `docs/gate1/sitting_plan.txt`, `docs/gate1/ratifica.txt` (his sheet, Italian), `docs/gate1/preview_tabs.png` and `preview_tabs_1080p.png` (the icon's PC preview, his D5 a; `docs/gate1/render_preview.py.txt`). **REVISED 2026-11-25 on his answer to the preview, "b: due caselle, più larga (Recommended)"** (`docs/gate0/risposte.md` at `28b4313e`): the icon is two cells (six glyphs, `docs/gate1/preview_icon_zoom.png`), the tabs eleven cells; texts at revision 2; **REVISED AGAIN 2026-11-25 on his words "La scrittura deve essere lampeggiante arancione"** ("a: arancione e acceso normale (Recommended)", "a: in blu sulla scheda scelta (Recommended)"; `docs/gate0/risposte.md` at `9a594150`): the WRITE form is orange (blue on the selected tab) by one rule on the glyph code in the panel's render path (ADR-0086 A3.5), texts at revision 3. **REVISION 4 (2026-11-25): the blind Gate 2 attempt 1 applied** (`docs/gate2/response_1.md`): the default narrowed, the identity delivered literally against the shipped file, the arithmetic of the blink corrected, a new hot-loop script, the sheet re-read. **Next: his ratification of revision 4** (the blind Gate 2 attempt 1 is done). *(2026-11-25: this said "Next: the blind Gate 2", true only until the review. Fixed, not worked around.)* The old line: of both amendments and the specification, then his ratification. DRAFT; nothing ratified; no src/ change; nothing on the board; nothing delivered. The shipped image stays `kernel8-r0569-shipped.img`.

**Milestone:** *External Drives* (`EXTERNAL_DRIVES_MILESTONE_STATE.md`), Roadmap v2.4 §9B. P3 of three, the last. It runs beside SIMD Paths and Native USB Input (his R3, "a: in parallelo ora (Recommended)"). Release numbers are one sequence across the open milestones.

**Model:**
- **Sonnet at Gates 1 to 5**, by rule 11 of `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`: Gate 0 found no genuinely new architecture or state (`docs/gate0_research.md` section 13). The tabs extend ADR-0086's ratified hand-off; the light is one read-only machine entry ADR-0091 D6.2 already deferred to P3; the per-drive swap and the profile choice are P2's, the machine state P1's, both reviewed on Opus. The blind Gate 2 is a fresh Sonnet reviewer.
- One named escalation (rule 13's second bullet): a finding of 12.9's comparison, `check_cck_structure.sh` or boot 1's rule L that R0563's D-A3.8 and R0565's D-A3.1 cannot explain goes, alone, to `gate-deep-investigation`, the reason recorded.
- **Gate 0 ran on Opus 5.5**, the model the subagent was given: a recorded rule-14 deviation, as at P1 (R0570) and P2 (R0571).

## What opens it

- The Roadmap's P3 row (`Aminds_Strategic_Roadmap_v2.4.md` §9B): "the menu's four tabs and the light per tab (ADR-0086 Amendment A3), the light's glyph drawn by the project and approved by him; the shipped image switched; the milestone's one sitting and its acceptance".
- His request (2026-11-24), verbatim: "nel frattempo pensa pure a creare nel panello F12: 1. la gestione di almento 4 floppy (pensavo ad un sistema tipo tab, selezionalbili con F1, F2, F3, F4). 2. accoanto al titolo del tab un piccolla icona a forma di  floppy che indica in qualche modo (es. lampeggio intemittente?)  se Aminds sta leggendo/scrivendo sul floppy."
- His answers that fix P3 (`docs/gate0_research.md` section 2): "a: motore, più segno di scrittura (Recommended)"; "a: solo nel menu, per ora (Recommended)"; "a: solo DF0, gli altri a scelta (Recommended)"; R4 b and R5 a (one sitting, four boots); M1 b (the option off until P3); 12.9 "b: spostarlo a P3 (Recommended)"; R0571's B1 a, B2 b, S1 a, S2 a, W1 a, C-3 a and X1 "a: niente menu fino a P3 (Recommended)".
- R0570 (P1) FROZEN 2026-11-24; R0571 (P2) RATIFIED 2026-11-24, its Gate 3 in progress, not merged.

## What Gate 0 found (`docs/gate0_research.md`)

- **F1-F4 already reach the menu**: while it is open every key is withheld from the guest and given to the menu's decode, whose `default:` ignores F1-F4 (`src/hal/rpi4/am_disk_menu.c:185`); they are raw codes 0x50-0x53 (AHRM node019B, "50-59 Function keys F1-F10"; `src/hal/usbhid/am_keymap.c:50-51`). No input change, no conflict with the guest (section 5).
- **The light's signals exist per drive**: the motor latch (`am_drive_t.motor`) and the colour clock of the drive's last stored word (`last_write_cck`). ADR-0091 D6.2 deferred their read to P3: one read-only machine entry, read once a field with the menu open only (section 7).
- **The icon cannot be a printable code**: every non-printable byte draws the substitute today, and names keep their bytes. Proposed [REV4 2026-11-25: superseded by his "b: due caselle, più larga": a two-cell icon, SIX glyphs at 0x01-0x06 (102 in all), the tab eleven cells wide; spec 8]: three glyphs at 0x01-0x03 (revision 1), with any name byte below 0x20 drawn as the substitute it draws today (FatFs ends a name at such a byte, `ff.c:2916`) (section 7.4).
- **The panel has per-row attributes only**: a selected-tab inverse needs a small change in the panel's render path. `fb_on_line` is not touched, so T-ID stands (section 6.1).
- **The switch must reach the board-hash image too**: boot 4's DF1 profile is chosen from the card. So the default is computed, as the menu's, for every Kickstart-ROM image but the calibration image. The four boots need two kernels, F and H (sections 8.1, 9.2).
- **Rule L is the switch's risk**: the merged compare, +38,656 B of `am_machine_t`, about 8.2 MB more `.bss`. `check_cck_structure.sh` is expected to read DIFFERS (a hypothesis), which by D-A3.8 item 4 requires the *Spooky Town* row; boot 1 is that row (section 8.4).

## Scope (proposed; Gate 1 writes it as ADR text)

- **In:**
  - the tab row and the per-tab rows (drive row, list, status, help) in the menu unit's composer;
  - F1-F4 in the menu's decode;
  - the tab and the request's unit in the hand-off words; the view per drive;
  - per-drive drive words and catalogue index for DF1-DF3 in `main.c` (DF0's unchanged);
  - the outcomes per drive, with REFUSED_INDRIVE, REFUSED_IDENT and REFUSED_PENDING for another drive;
  - the "(in DFk)" mark (his Q4);
  - the drive light: the machine entry (ADR-0091 A1), the per-field read in `ks_menu_step` with the menu open, the blink (his Q2), six glyphs (the two-cell icon, his "b: due caselle") under ADR-0086 D5.3's procedure (his Q5), the write form orange (his "La scrittura deve essere lampeggiante arancione");
  - the selected-tab marking (his Q1);
  - R0571's configure refusal lifted;
  - AMINDS_EXT_DRIVES's computed default [REV4, blind review C-1: NARROWED] ON only where AMINDS_SMP_CORES's own research and bench deny terms leave it on (the board-hash image included), plus AMINDS_USB_HOST as a deny term (ADR-0091 A1.2); an OFF build reproduces `kernel8-r0569-shipped.img` byte for byte by the R0569 recipe plus one flag (A1.3; his D7 a); the `ext-drives=on` banner token above `CMakeLists.txt:479`;
  - the status-line field for twosel and pbon_sel3;
  - spec 12.9 discharged on the image P3 ships;
  - R-XD-USBXD's analysis;
  - the checks that move (check_component_observation.sh rows (13) and the menu's, check_cores_default.sh, gen_menu_font.py's glyph count, the menu tests).
- **Out:**
  - an always-visible light;
  - the gesture (DF0's);
  - hot-plug;
  - write protect;
  - any input, packet or firmware change;
  - `fb_on_line`;
  - the Frozen Reference, the Oracle's goldens;
  - P2's storage, boot order and swap (used as ratified);
  - Native USB's code.

## Gates

| Gate | what | model | state |
|---|---|---|---|
| 0 | research, the questions, the model decision | Opus (deviation) | **DONE 2026-11-25** (`docs/gate0_research.md`, `docs/gate0/domande.md`) |
| 1 | this document, ADR-0086 A3 and ADR-0091 A1 drafts, the specification, the ratification sheet; rule 3's regions against R0571's final text and Native USB P4's if opened | Sonnet | **DRAFTED 2026-11-25** (`docs/adr_0086_a3_draft.txt`, `docs/adr_0091_a1_draft.txt`, `specs/external_drives_menu.txt`, `docs/gate1/sitting_plan.txt`, `docs/gate1/ratifica.txt`, `docs/gate1/preview_tabs*.png`); rule 3's regions: R0571's declared (spec-R0571 1.4) re-read, Native USB P4 not opened (spec 1.2-1.3) |
| 2 | a blind architecture review of both amendments and the specification; his ratification | Sonnet (blind, fresh reviewer) | **attempt 1 DONE 2026-11-25: PASS WITH CONDITIONS C-1..C-9, N-1..N-8** (`docs/gate2/blind_review_1.md` at `3c902b9d`, Sonnet, blind); every item applied at revision 4 (`docs/gate2/response_1.md`); next: his ratification of revision 4 (`docs/gate1/ratifica.txt`) |
| 3 | the tests, then the code, on the host; cut on `main` after R0571's freeze-merge; T-ID, check_cck_structure.sh, 12.9's comparison, the identity of OFF builds (per his Q7), the panel preview (per his Q5), the four images built twice and compared, the run sheet | Sonnet | **DONE on the host 2026-11-26, the verify in `docs/gate3_record.txt` section 12** (`docs/gate3_record.txt`; tests first with their failing runs on B in `docs/gate3/base_fail/`; mutants M1-M40 killed; rule 3: 62 injections; images F and H built twice, run sheet `docs/gate4/run_sheet.txt`); **Gate 4's sitting is Francesco's** |
| 4 | the host acceptance, then **the sitting** (four boots, his alone), read against the run sheet | Sonnet | - |
| 5 | the freeze; merged to `main` under rule 4; the new shipped image delivered with the rollback beside it | Sonnet | - |

## Acceptance (the Roadmap's, read on the image P3 ships)

1. **No configuration on the card:**
   - **rule L holds** on *Spooky Town* in every window (`lead_min_us >= -5,000 us`, `throttled` 0), with the menu closed and opened (boot 1);
   - the **board Oracle PASSES** on *Workbench 1.3*'s board-hash form (boot 2);
   - on the host, the Oracle at epsilon = 0 on the three titles with the DF0 profile.
2. **DF1 connected, *Workbench 1.3*** (boot 3):
   - a diskette chosen from tab F2 appears as a volume;
   - F2's light is lit while DF1's motor runs and blinks while DF1 is written;
   - F3 and F4 read "not connected";
   - the written diskette is on the card after the write-back (read on the PC after the sitting).
3. **The board-hash image with the DF1 profile equals its host run** (boot 4, board_compare.sh with DF1's ADF).
4. **On the host:**
   - every AHRM fact the drives rest on is a test (R0570);
   - two runs of a DF1-DF3 profile are identical at every barrier;
   - the menu's rows, keys, outcomes and light logic are tested;
   - T-ID holds;
   - the verify passes.
5. **12.9:** the per-colour-clock function's object code compared with the default build's and the difference explained (R-XD-HOTLOOP).
6. **The icon approved by him** (on the PC preview and on his screen, or at the sitting only, per his Q5).

## The sitting (proposed; Gate 3's run sheet is the table he reads)

| boot | kernel | card | log | outcome to verify |
|---|---|---|---|---|
| 1 | F `kernel8-r0572-c1-f.img` | no drives.txt | `r0572_c1_f_spooky.log` | *Spooky Town*: rule L in every window, the menu closed, then opened once at t = 30-50 and closed; `[XD] drives.txt: absent - profile a500_pal` |
| 2 | H `kernel8-r0572-c2-h.img` | no drives.txt | `r0572_c2_h_wb13.log` | *Workbench 1.3*: board_compare.sh PASS |
| 4 | the H of boot 2 | `external 1`, `df1 <NAME>` | `r0572_c4_h_wb13_df1.log` | board_compare.sh with NAME PASS |
| 3 | the F of boot 1 | the same drives.txt | `r0572_c3_f_wb13_df1.log` | tabs, "not connected", a disposable diskette inserted from F2, its volume, the light lit and blinking on a copy, the icon on his screen |

- Two kernels, one card edit (after boot 2), the writing boot last.
- No probe image (R-DM-PROBE-L).
- A row is repeated only if it fails.

## Dependencies

- **R0571 (P2), ratified, in its Gate 3.** P3 uses its D2-D10 as ratified (`docs/gate0_research.md` 3.2, P2-1..P2-15): the profile from drives.txt, the boot order, the per-drive records, media and power-on diskettes, one countdown with a target unit, the one-image rule by identity, DF0's menu state kept DF0's, X1's refusal (lifted here), the `df<K>` lines and board_compare.sh's DF1 replay, the .bss bound and the size assertions' XD arm, H1 a's hot-loop script. Gate 3 is cut after R0571's freeze-merge; a dated correction from R0571's Gates 3-4 is followed by P3's Gate 1.
- **Native USB Input P4** (not opened): it amends ADR-0086 D1.1, D2.5's wording and the F12 path; P3 amends D3, D5, D7, D8 and adds the light. Same file, different clauses; the amendment letter by ratification order (A3 if P3 is first). The second of the two to land re-reads rule L on an image carrying both (his R3 a). Rule 3's disjointness check at whichever Gate 1 comes second.
- **R0568 (Native USB P3)** lands before R0571 (ADR-0092 D13); P3 after R0571.
- **SIMD Paths:** R0561 held; no shared code.
- **The host:** every build and host run under `flock -x /home/francesco/aminds-build/.timing.lock nice -n 19`, TMPDIR=/home/francesco/aminds-build/tmp, build trees under /home/francesco/aminds-build/; the ROM and ADFs read in place.

## Register (Gate 0 section 10)

- **Closed by P3 (proposed):**
  - R-XD-MENUXD (Gate 3);
  - R-XD-NOREQ (Gate 3, confirmed at boot 3);
  - R-XD-CFGOFF (the freeze);
  - R-XD-HOTLOOP (the freeze, with 12.9 explained and boot 1 holding);
  - R-XD-BSS and R-XD-BOOTORDER's board half (boot 1).
- **Read:**
  - R-XD-HOTPLUG;
  - R-0070-SWAP (the hash image's menu refuses on every tab);
  - R-XD-LIGHT, R-XD-BLINK (declared in A3);
  - R-XD-BOOTTIME (boots 3-4, information);
  - R-DM-PROBE-L, R-DM-CUTSAME.
- **His choice:** R-XD-PERSIST (Q6; a row would be a fifth boot).
- **Analysed at Gate 1:** R-XD-USBXD (proposed: the combination refused at configure until an image carrying both is planned).
- **New (proposed):** R-XD-ICONCODE, R-XD-TABMARK.

## Risks

- K1: **rule L on the switched image**. Two kinds of change on core 0 at once, both of which have failed rule L before (R0563, R0565): the machine (the merged compare, the external units) and the code shape (LTO, layout). The board alone reads it. A failure returns P3 to Gate 1 with the structure check and 12.9 as evidence.
- K2: **the boot order** (P2's), first booted on the board here: the SD bring-up before the composition, the SD lines before the banner.
- K3: **the menu-open cost**: the tabs do not change the copy, and the light adds one row render every K fields while writing. The open's and a tab change's whole-panel render stay inside D4.6's bound.
- K4: **the icon's approval**: a redraw after the sitting would cost a row (his Q5 reduces it).
- K5: **boot 4's replay**: a mounted NAME written by AmigaDOS on its own would make board_compare.sh refuse (not pass falsely). The writing boot comes last; the row is repeated if refused.
- K6: **the integration**: three branches (R0568, R0571, R0572) serial on `main`, and Native USB P4's ADR-0086 amendment.

## Gaps (unsourced, stated)

- The A500 case LED's wiring and the light's colour.
- That an external drive's light follows its own latched motor [INF].
- The blink (an addition).
- Whether AmigaDOS writes a mounted diskette unasked.
- Whether a catalogue name can carry a byte below 0x20.
- The long first-commit stop's owner (card or file).
- The check_cck_structure verdict on P3's F image (expected DIFFERS).
