# ADR-0086 Amendment A2 - OUTLINE (Gate 0; the text is Gate 1's): the catalogue holds every name the card can give

**Status:** OUTLINE, R0569 Gate 0, 2026-11-23. Not a draft and not proposed for ratification. Gate 1 writes the text after his answers to D1-D2.
**Model:** Opus 5.5, a rule-14 deviation (Sonnet by policy).
**Amends:** `docs/adr/0086-disk-menu.md` (RATIFIED 2026-11-17, with Amendment A1 RATIFIED 2026-11-18; IMPLEMENTED and FROZEN 2026-11-21, R0564).
**Precedent for the form:** A1 in the same file, and ADR-0026 A3's addendum (R0565).
**What this outline assumes:** D1 (a) and D2 (a). Another answer changes A2.1-A2.3 as the research record's section 3 says.

## A2 Context (to be written from `gate0_research.md` sections 1-2)

1. **The defect.** On R0565's boot 1 three of the 31 diskettes on his card never reach the catalogue, `(name too long)` (log lines 51, 54, 86): *Altered Beast* Disks 1 and 2 (71 characters each) and *Samurai* (64).
2. **Where the limit lives.**
   - The limit is the catalogue's name field, `AM_DISK_SELECT_NAME 64u` (`am_disk_select.h:66`). It holds 63 characters.
   - Not the FAT reader. `FF_LFN_BUF 255`, and `FILINFO.fname` is 256 B. The walk hands over the whole name, and the board log prints it whole.
   - Not the screen. 80 cells; a list row holds 78.
3. **The bound had no reason.**
   - D6.1 says "(unchanged)".
   - The header's "64 is that bound's own order" does not hold: `FF_LFN_BUF` is 255.
   - The same finding as Context 1's for the entry bound of 16, which D6.1 answered.
4. **The display rule already exists.** The drive and status rows cut a name too wide for them, the substitute glyph as the last shown cell (spec revision 3, 6.1; `dm_put3`). D6.5's parenthesis gives the same rule for a row the name does not fit. The list row is the one row with no cut, because with 63 characters it never needed one.

## A2 Decision

- **A2.1 The name bound.**
  - `AM_DISK_SELECT_NAME` = **256**, names up to **255** characters.
  - **The reason:** it is `FF_LFN_BUF + 1`, the size of `FILINFO.fname` (`third_party/fatfs/ff.h:271`, `ffconf.h:172`). So every name the boot's listing walk can hand to the catalogue fits. The bound is the card's, not a convention.
  - A `_Static_assert` ties the two numbers where both are visible. Gate 1 names the file; `am_disk_select.h` keeps no FatFs include.
  - **The refusal stays, and D6.2 is unchanged:** "A name too long is still refused, never truncated". Its `[R0564] not in the catalogue: <name> (name too long)` print stays. It is unreachable from the walk and kept for the unit's contract.
- **A2.2 The list row.**
  - A name of up to 78 characters is drawn as today, from cell 2.
  - A longer one is cut by spec 6.1's rule: its first 77 bytes, then the substitute glyph in cell 79 (`AM_DM_CELL_CUT`).
  - The catalogue keeps the whole name, so the file opened is the file named (D5.1's principle).
  - One line in `am_dm_row_text`. No new function, no new member, no new state. The `[pure]` group's pinned function set is unchanged.
- **A2.3 What a short name sees.** For every name of 78 characters or fewer, every one of the 16 rows is byte-identical to R0564's, in every state. This is an acceptance obligation (A2.7 H3), not a claim.
- **A2.4 Memory.**
  - The catalogue is 65,536 B (was 16,384): +49,152 B of `.bss`.
  - Every later `.bss` object moves by exactly `0xC000`, a multiple of the line, the page and the L1D way.
  - Recorded as a consequence. It is placement, which `check_cck_structure.sh` masks by design, and no reading ties rule L to data placement.
- **A2.5 Boot.**
  - The sort's copies and the zeroing grow by a factor of 4, both before the machine starts.
  - D6.1 (b)'s UART figure restated: about 6.2 s, computed, only for 256 names of 255 characters; about 0.1 s on his card of 31.
- **A2.6 What does not change:**
  - the machine and the Reference;
  - FatFs's configuration, the storage unit, the walk and R0479's filter;
  - the sort rule (D6.4), and its position before the boot's lookup;
  - the entry bound C-DM1 = 256;
  - the panel's geometry, cells, font and colours;
  - `am_fb_rpi4.{c,h}` and `fb_on_line` (A1);
  - the filter, the hand-off words and the owner tags (D2, D3.4);
  - the swap and its outcomes (D7, ADR-0071);
  - the packet contract, the option `AMINDS_DISK_MENU` (D8) and the hash image's refusal;
  - the drive and status rows' texts and cut, which R0564 ships.

## A2 Amends / Annotates (dated notes placed at the freeze, in the project's form)

| row | text | kind | the note |
|---|---|---|---|
| 1 | ADR-0086 D6.1 (`0086:171`): "names up to 63 characters (unchanged)" | annotation | up to 255 (A2.1), with its reason |
| 2 | D6.1 (b) (`:171`): "about 90 B a line ... 256 entries add about 2.0 s" | annotation | A2.5's worst case |
| 3 | D6.5 (`:175`): "every accepted name fits on one row with a two-cell cursor margin" | annotation | true up to 78 characters; a longer name is cut at display (A2.2); the parenthesis's rule now applies at 80 columns |
| 4 | D4.7 (`:153`) and Consequences (`:321`): "catalogue 16,384 B at 256 entries" | annotation | 65,536 B (A2.4) |
| 5 | Acceptance obligation 7, T-CAT (`:343`): "names of 63 characters accepted and 64 refused"; "64 characters or longer ... gives `FOREIGN`" | annotation | 255 accepted, 256 refused; `FOREIGN` at 256 |
| 6 | Question 4 (a)'s option text (`:401`): "Every accepted name (63 characters) fits on one row" | annotation only | his answer (a), 80 x 16, stands; the parenthesis named the bound of the day |
| 7 | spec revision 3, 6.1 (`releases/R0564_Disk_Menu/specs/disk_menu_rev3.md:434`): "a name of up to 63 characters ... A list-row name never needs the cut (2 + 63 <= 80)" | annotation | A2.2 |
| 8 | spec 6.3 (`:481`, `:483`): "`AM_DISK_SELECT_NAME` stays 64u"; `AM_DS_REFUSE_LONG` "if the name is 64 or more characters" | annotation | 256u; 256 or more |
| 9 | `am_disk_select.h:54-56` (R0479's unit; not an ADR): "64 is that bound's own order" | superseded by declaration in the comment | A2.1's reason |
| 10 | register row R-DM-LONGNAME (`SIMD_PATHS_MILESTONE_STATE.md:298`) | closed at the freeze | by the sitting's row |

## A2 Alternatives considered (from the research record, section 3)

- 0 rename the files;
- B 78 characters;
- C the ellipsis mark;
- C' the middle cut;
- D the marquee;
- E the 8.3 name.

Each is given with its cost and why it is not chosen.

## A2 Consequences

- The three diskettes, and any later one up to 255 characters, are choosable.
- His card's catalogue goes from 28 entries to 31, on 4 pages.
- The positions after entry 2 move.
- Two names that differ only after a cut look the same on the row that cuts them: proposed register row **R-DM-CUTSAME**, the kind of R-DM-CP437. On his card it is the busy drive row and the `REFUSED_PENDING` row for the two *Altered Beast* disks.

## A2 Acceptance obligations (host; the board row is the sitting plan's)

- **H1** T-CAT amended.
- **H2** T-SWAP amended, including the full name reaching the load.
- **H3** the look:
  - byte identity against a pinned copy of R0564's composer for every name of 0-78 characters, over every row and state;
  - the cut for 79-255;
  - the research record's section 4 rows exactly.
- **H4** storage on a dosfstools/mtools FAT32 image with the three exact names and one of 255: listed whole and loaded by name.
- **H6** T-ID and `check_component_observation.sh` hold unchanged; the `.bss` map recorded; `check_cck_structure.sh --verify`'s verdict read; `verify` passes with the goldens unchanged.

The research record's section 5.1 has the detail.

## A2 Questions for Francesco

D1-D3 (`docs/gate0/domande.md`).

## A2 Model and review

- Sonnet at Gates 1-5 by the Gate Model Policy: not new architecture.
- Gate 2 a review of the amendment and the spec on the main session. No independent pass is required.
- His ratification before code.
