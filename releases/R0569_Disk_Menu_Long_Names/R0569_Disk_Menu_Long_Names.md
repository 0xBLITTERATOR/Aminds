# R0569 - The Disk Menu's long file names (R-DM-LONGNAME)

**Status (2026-11-23, freeze): FROZEN 2026-11-23**, by his choice, as received, *"a: congela e unisci (Recommended)"*; merged to `main`; the shipped image `kernel8-r0569-shipped.img` (`releases/R0569_Disk_Menu_Long_Names/docs/gate5_freeze.txt`). *(2026-11-23: this line said Gate 3 was the last gate done, true only until the freeze. Fixed, not worked around.)* Before it: **Status (2026-11-23): Gates 1 and 2 done; Gate 3 (tests and implementation) per `docs/gate3_record.txt`. ADR-0086 Amendment A2 and `specs/long_names.txt` RATIFIED 2026-11-23 by his answers (`docs/gate0/risposte.md`: "a: tutte raccomandate (Recommended)", D1 a, D2 a, D3 a); text at commit 3716e09c.** Branch `r0569-gate0`, from `origin/main` at `09a66ad7`.

**Milestone:** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`). R-DM-LONGNAME is a row of its register (`:298`), added at R0565's freeze. The defect is in Disk Menu's ADR-0086 (R0564), and that milestone closed 2026-11-21. Release numbers are one sequence across the open milestones.

**Model:**
- Sonnet at every Gate by the Gate Model Policy (Gates 1-3 ran on Sonnet 5.5, no deviation). Gate 0 found no new architecture, no new state and no new mechanism: one bound and its reason, and one ratified display rule extended to the one row that lacked it. Decided once, no escalation.
- **Gate 0 ran on Opus 5.5**, the session in force: a recorded rule-14 deviation.

## What opens it

- **The register row** (owner Francesco; trigger "his request; or a title he wants that cannot be renamed"). The coordinating session's brief of 2026-11-23 opened it. His words, if any, are to be cited in the state file's ledger row.
- **The board's evidence:** `logs/r0565_c1_f_spooky.log` lines 51, 54, 86 (not committed). They read `[R0564] not in the catalogue: ... (name too long)` for:
  - *Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 1 of 2).adf*
  - the same title's *(Disk 2 of 2)*
  - *Samurai - The Way of the Warrior (1992)(Impressions)[cr LSD].adf*

## The cause (Gate 0, `docs/gate0_research.md` section 2)

- The catalogue's name field is `AM_DISK_SELECT_NAME 64u` (`src/hal/rpi4/am_disk_select.h:66`). It holds at most 63 characters, and `am_disk_select_add` refuses a longer name without truncating it (`am_disk_select.c:59-69`).
- FatFs is not the limit: `FF_LFN_BUF 255`, and the walk and the load take 255. The screen is not the limit either: a list row holds 78.
- ADR-0086 D6.1 kept the 63 "(unchanged)" with no reason. The header's reason ("64 is that bound's own order" of `FF_LFN_BUF`) does not hold, because `FF_LFN_BUF` is 255.

## Scope (his D1 a, D2 a, D3 a)

1. **ADR-0086 Amendment A2** (final text in `docs/adr/0086-disk-menu.md`; the Gate 0 outline is `docs/adr_0086_a2_outline.md`):
   - names up to 255 characters (`FF_LFN_BUF + 1`);
   - the list row cut at display by spec 6.1's existing rule;
   - D6.2's "refused, never truncated" unchanged;
   - the dated notes on the ratified sentences that quoted 63/64.
2. **The code:**
   - `am_disk_select.h`: the constant and its comment;
   - `am_disk_menu.c`: one line in the list row's composition;
   - **no `_Static_assert` in `src/`**: the tie of the bound to `FF_LFN_BUF + 1` is a `_Static_assert` in the test (T-LN-CAT), so the code is one constant, one line and comments (Gate 1's disposition of the outline's open item).
3. **The tests:**
   - the spec is `specs/long_names.txt`; R0569's own `tests/host/`: the composer identity against a pinned copy, the cut, his card's 31 names, a FAT32 image with the three exact names;
   - R0564's `test_dm_catalogue.c`, `test_dm_swap.c` and `test_dm_menu.c`, amended where the assertions live (ratified rule changed);
   - `CMakeLists.txt`: new test targets.

**Out of scope:**
- the machine, the Reference and the Oracle;
- FatFs and the storage unit, the walk and the filter;
- the font, the panel and `am_fb_rpi4.{c,h}`;
- the entry bound;
- DF1-DF3 (R-DM-DRIVES);
- the RP2040;
- any renaming on his card.

## Gates

| Gate | state | model | record |
|---|---|---|---|
| 0 - research | **DONE 2026-11-23** | Opus 5.5 (rule-14 deviation) | `docs/gate0_research.md`, `docs/gate0/domande.md`, `docs/gate0/sitting_plan.md` |
| 1 - specification | **DONE 2026-11-23** | Sonnet 5.5 | ADR-0086 A2, `specs/long_names.txt`, `specs/verify_citations_gate1.sh`, `docs/gate1/` |
| 2 - review | **DONE 2026-11-23**: self-review on the main session (no independent pass required); ratification by his advance answers | Sonnet 5.5 | `docs/gate2_review.txt` |
| 3 - tests and implementation | **DONE** (see the record) | Sonnet 5.5 | `docs/gate3_record.txt` |
| 4 - acceptance | host H1-H6, then the sitting's one row (D3) | Sonnet; the sitting is his | `docs/gate4/` |
| 5 - freeze | | Sonnet | `docs/gate5_freeze` |

## Acceptance (Gate 1's; the tests are in `specs/long_names.txt` 5 and 6)

- **AT-1** A2 RATIFIED before any code: by his answers of 2026-11-23 (`docs/gate0/risposte.md`), text at commit 3716e09c. Met.
- **AT-2** H1 T-CAT:
  - 255 accepted whole, 256 refused LONG;
  - 63 and 64 accepted;
  - his card's 31 names accepted and sorted, with *Altered Beast* at 1 and 2 and *Samurai* at 23.
- **AT-3** H2 T-SWAP: the 64-character power-on name is `CATALOGUED`; 256 gives `FOREIGN` with the print; Return on *Altered Beast* Disk 1 reaches the load with the full name.
- **AT-4** H3 the look:
  - every row byte-identical to R0564's composer (pinned copy) for every name of 0-78 characters, in every row and state;
  - 79-255 cut with `AM_DM_CELL_CUT` in cell 79;
  - the research record's section 4 rows exactly.
- **AT-5** H4: on a dosfstools/mtools FAT32 image, the three exact names and one of 255 are listed whole and loaded by name, with the bytes equal.
- **AT-6** H5 (every mutant of `specs/long_names.txt` 6 killed) and H6:
  - T-ID and `check_component_observation.sh` hold unchanged;
  - the `.bss` map recorded (`g_disk_select` `0x400c` to `0x1000c`, every later symbol at +`0xC000`);
  - `check_cck_structure.sh --verify`'s verdict recorded, deciding D3's branch;
  - `verify` VERIFY_EXIT=0 with the goldens unchanged.
- **AT-7** the sitting's row (`docs/gate0/sitting_plan.md`):
  - his "tre titoli si, Altered Beast parte si";
  - the log's `[R0564] catalogue 1..31` and no `not in the catalogue` line;
  - in variant (b), rule L in every window with the menu closed.

## Dependencies (research record section 6)

- **R0567** (Gate 3):
  - disjoint in `src/`; `CMakeLists.txt` shared in different regions;
  - its AT-2 base moves if R0569 freezes first;
  - coupled only if he chooses D3 (a).
- **R0561** (held): disjoint; its owed rebase picks R0569 up.
- **R0568:** no commit yet; scope unknown here.

## Register

- R-DM-LONGNAME is closed at the freeze by AT-7.
- Opened at Gate 1: **R-DM-CUTSAME** (`SIMD_PATHS_MILESTONE_STATE.md` register; owner Francesco, trigger his report). Two names that differ only after a cut look the same on the row that cuts them, as the two *Altered Beast* disks do on the busy drive row. Trigger: his report.

## Risks

- **Low.**
- The one board unknown is data placement: every `.bss` object after the catalogue moves by `0xC000`, with line, page and L1 set preserved and the L2 set moved. That is why D3 (a) depends on the structure check and (b) carries the *Spooky Town* row.
