# R0569 Gate 0 - research record: the Disk Menu's long file names (R-DM-LONGNAME)

**Date:** 2026-11-23.
**Branch:** `r0569-gate0`, from `origin/main` at `09a66ad7` (R0566's freeze records). Worktree `/home/francesco/aminds-build/r0569-gate0-wt`.
**Tree read:** every `file:line` below was opened at `09a66ad7`.
**Model in force:** Opus 5.5 (`claude-opus-5-5`), the session in force. The Gate Model Policy default for Gate 0 is Sonnet, so this is a **recorded rule-14 deviation** (CLAUDE.md, "Model changes are never a reason to stop"). Effort: not observable from this session.
**Host use:** light only. No build, no `verify` and no ctest, because R0567's Gate 3 holds the host. Reads were `git`, `grep`, `sed`, `nm` on an ELF already built (`/home/francesco/aminds-build/r0565-shipped/build-shipped-wb13/aminds_rpi4_boot.elf`), and two small Python scripts in the session's scratchpad. They parse the board log and mirror the menu's text composer for illustration.
**No `src/` change.** No board action.

---

## 1. What opens it

- **The register row** R-DM-LONGNAME (`SIMD_PATHS_MILESTONE_STATE.md:298`) was added at R0565's freeze. Its owner is Francesco. Its trigger is "his request; or a title he wants that cannot be renamed".
- **The release was opened** by the coordinating session's brief of 2026-11-23, which names the three titles he cannot choose. The brief quotes no words of his. **His words, if any, are for the coordinating session to cite in the state file's ledger row.**
- **The defect, as the board shows it.** `logs/r0565_c1_f_spooky.log` (R0565 Gate 4 boot 1, not committed) prints, at lines 51, 54 and 86:
  - `[R0564] not in the catalogue: Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 2 of 2).adf (name too long)`
  - the same for `(Disk 1 of 2)`
  - `[R0564] not in the catalogue: Samurai - The Way of the Warrior (1992)(Impressions)[cr LSD].adf (name too long)`

  The same capture lists all three **in full** on their `[R0463] storage: entry ... 901120` lines (lines 50, 53, 85). The catalogue that follows holds 28 entries (`[R0564] catalogue 1..28`). The card holds 31 diskettes.
- **The milestone.** SIMD Paths. The row is in its register, re-homed from Disk Menu's register at that milestone's closure. This is a HAL-only fix inside the menu, like R0564's own scope.

## 2. Where the limit lives (question 1)

The limit is **one constant of the catalogue unit, and nothing else**. Each layer was checked in turn.

### 2.1 Not the FAT long-name reader

- FatFs is built with long names on: `FF_USE_LFN 1`, `FF_MAX_LFN 255` and `FF_LFN_BUF 255` (`third_party/fatfs/ffconf.h:140-141`, `:172`). Code page 437 is used with no Unicode API (`:104`, `:160`).
- `FILINFO.fname` is `TCHAR fname[FF_LFN_BUF + 1]`, that is 256 bytes (`third_party/fatfs/ff.h:271`).
- FatFs's own text: *"The FF_MAX_LFN defines size of the working buffer in UTF-16 code unit and it can be in range of 12 to 255. It is recommended to be set 255 to fully support the LFN specification."* (`ffconf.h:152-154`).
- The listing walk prints each name bounded at `FF_LFN_BUF` and hands it, whole, to the catalogue callback (`src/hal/rpi4/am_storage_rpi4.c:719`, `:730-732`). The board log shows the 71-character names printed whole.
- The load takes any name up to `FF_MAX_LFN` (`am_storage_rpi4.c:779`). It composes its path in `g.path[AM_STORAGE_PATH_MAX]`, where `AM_STORAGE_PATH_MAX = sizeof(AM_STORAGE_DIR) + 1 + FF_MAX_LFN + 1` (`:47`, `:102`).
- So R0463's storage unit already lists and opens every name these three files have.
- R0463's host test lists and loads a 32-character long name (`releases/R0463_SD_Storage_Path/tests/host/test_storage_rpi4.c:55-56`, `:94-103`; image made by `make_storage_images.sh:110`).
- On the board, a bracketed long name was opened from the F12 menu: R0565 boot 1 loaded *Shinobi (1989)(Sales Curve)[cr PNA].adf* (39 characters), and he said "tutto ok".

### 2.2 Not the menu's line width

- The panel is 80 x 16 cells (ADR-0086 D4.4, his Q4 a; `AM_DM_COLS 80u`, `src/hal/rpi4/am_disk_menu.h:52`). A list row draws the name from cell 2 (`AM_DM_NAME_COL 2u`, `:55`), so a list row holds 78 characters whole.
- The longest name on his card is 71 characters. 2 + 71 = 73, which is less than 80.
- The drive row and the status row **already cut** a name too wide for them, with the substitute glyph as the last shown cell: `dm_put3` (`src/hal/rpi4/am_disk_menu.c:406-424`; `AM_DM_CELL_CUT 0x7Fu`, `am_disk_menu.h:165-167`; spec revision 3, section 6.1, `releases/R0564_Disk_Menu/specs/disk_menu_rev3.md:434`).
- So the screen is not what refuses the names.

### 2.3 The limit: the catalogue's fixed-size name field

- `#define AM_DISK_SELECT_NAME 64u` (`src/hal/rpi4/am_disk_select.h:66`). The catalogue is `char name[AM_DISK_SELECT_MAX][AM_DISK_SELECT_NAME]` (`:80`).
- `am_disk_select_add` refuses a name as soon as the index `i` of a non-NUL byte reaches `AM_DISK_SELECT_NAME - 1`, that is, any name of **64 characters or more** (`am_disk_select.c:65-69`). It **never truncates**, and the comment gives the reason: *"A truncated name would name a file that does not exist"* (`:60-64`).
- `am_disk_select_refusal` gives `AM_DS_REFUSE_LONG` for the same names (`:150-154`).
- `ks_catalog_entry` prints the refusal (`src/hal/rpi4/main.c:1912-1918`).
- *Samurai* is exactly 64 characters, one over the bound. The two *Altered Beast* disks are 71.

### 2.4 The ratified text that fixes it, and its reason

- **ADR-0086 D6.1** (`docs/adr/0086-disk-menu.md:171`): *"The bound, C-DM1 = 256 entries, names up to 63 characters (unchanged)"*. D6.1 gives reasons for the **entry** bound (memory, the walk, the UART print, the paging, one directory). For the **name** bound it gives only "(unchanged)".
- **ADR-0086 D6.2** (`:172`): *"A name too long is still refused, never truncated (`am_disk_select.c:59-64`)."*
- **ADR-0086 D6.5** (`:175`): *"Long names: with 80-column cells every accepted name fits on one row with a two-cell cursor margin. (With 40-column cells a name wider than its row would be cut at display with a final substitute mark; the catalogue keeps the whole name.)"* This fit claim rests on the bound: 2 + 63 = 65, which is at most 80.
- **ADR-0086 Q4 (a)**, his answer (`:401`): *"80 x 16, hires proportions. Every accepted name (63 characters) fits on one row"*.
- **ADR-0086 Context 1** (`:40`): the comment "gives a reason for the name length ("64 is that bound's own order")".
- **The reason in the code** (`am_disk_select.h:54-56`): *"FatFs long names are bounded by FF_LFN_BUF; 64 is that bound's own order and is checked at the call site rather than assumed here."*
- **This reason does not hold.** `FF_LFN_BUF` is 255 (`ffconf.h:172`), not of order 64. Even read as "the same order of magnitude", it does not pick 64 over 128 or 256. The check "at the call site" is the refusal itself, so it guards the bound and does not justify it.
- So **the name bound has no reason in any ratified text**. R0479 chose it (`e06c5e08`), and R0564 kept it "(unchanged)". This is the same finding R0564's Context 1 made for the entry bound of 16 (No Magic, Manifest §7.2).
- **Also bound to 63/64:**
  - Acceptance obligation 7, T-CAT (`0086:343`): *"names of 63 characters accepted and 64 refused"*, and *"64 characters or longer ... gives `FOREIGN`"*.
  - D4.7's memory line (`0086:153`): "catalogue 16,384 B at 256 entries". Consequences (`:321`) says the same.
  - Spec revision 3, section 6.1 (`disk_menu_rev3.md:434`): *"a name of up to 63 characters ... A list-row name never needs the cut (2 + 63 <= 80)"*.
  - Spec section 6.3 (`:481`, `:483`): *"`AM_DISK_SELECT_NAME` stays 64u"*, and `AM_DS_REFUSE_LONG` *"if the name is 64 or more characters"*.
  - The tests: `releases/R0564_Disk_Menu/tests/host/test_dm_catalogue.c:42-48`, `test_dm_swap.c:260-272` and `test_dm_menu.c:248`.
  - R0479's `test_disk_select.c:128`, `:160-168` scales itself with `AM_DISK_SELECT_NAME + 8`.

## 3. The candidates (question 2)

None of the candidates touches the machine, FatFs's configuration, the storage unit, the walk, the input filter, the panel's geometry, the font, `am_fb_rpi4.c` or the packet contract.

### Option 0 - no code: he renames the three files (63 characters or fewer)

- **Cost:** nothing in the repository.
- **Ratified text:** none changes.
- **Against it:** the defect stays for the next long name. Tools that name ADFs this way (the `(year)(publisher)[cr ...][t ...](Disk n of m)` form) often pass 63 characters. And the row's own reason for a release ("a title he wants that cannot be renamed") remains possible.
- This is the register row's recorded workaround.

### Option A - a larger name field: `AM_DISK_SELECT_NAME` 256, so names of up to 255 characters  (RECOMMENDED)

- **The reason** (No Magic): 256 = `FF_LFN_BUF + 1` = `sizeof FILINFO.fname` (`ff.h:271`). Every name the listing walk can hand over fits, so no file on a FAT card is refused for its name length again.
  - The refusal stays: unreachable from the walk, but it keeps the unit's contract for any other caller. "Refused, never truncated" (D6.2) stands word for word.
  - Gate 1 may tie the two numbers with a `_Static_assert(AM_DISK_SELECT_NAME >= FF_LFN_BUF + 1u)` where both are visible (the storage unit or `main.c`). That keeps `am_disk_select.h` portable, with no FatFs include.
- **Code:**
  - one constant in `am_disk_select.h` and its comment;
  - in `am_disk_menu.c`, **one line**: the list row's `dm_put(out, AM_DM_NAME_COL, name, 78)` (`:534`) becomes the cut-aware composition the drive and status rows already use (`dm_put3` with the two-cell margin as its prefix, or the same arithmetic inline).
    - For a name of 78 characters or fewer the output is byte-identical. A longer name shows its first 77 bytes, then the substitute glyph in cell 79.
    - No new function, so `tests/check_component_observation.sh`'s pinned group map of `am_disk_menu.c` (`:1976-1980`) is unchanged.
    - Without this line, a name of 79-255 characters would be **silently clipped** at cell 79 with no mark, and would look complete. The line is needed for A's correctness, not for his card.
  - `am_disk_select.c` needs no edit: every loop is already bounded by the constant (`:14`, `:23`, `:66`, `:70`, `:91`, `:100`, `:115`, `:122`, `:151`). The sort's `key[AM_DISK_SELECT_NAME]` grows to 256 B on the boot stack.
  - `main.c` needs no edit.
- **Memory:** 256 x 256 = 65,536 B instead of 16,384 B: **+49,152 B of `.bss`**, against 6.9 MB of framebuffers (ADR-0086 D4.7's own comparison).
- **Boot time:**
  - `am_disk_select_init` zeroes 48 KB more: microseconds.
  - The sort copies 256 B instead of 64 per move: at most 32,640 moves at 256 entries (D6.4), about 8.4 MB of byte copies at boot in the worst case, a few ms. On his card of 31 entries it is negligible.
  - D6.1 (b)'s UART figure assumed "about 90 B a line". The worst case becomes 256 lines of up to about 280 B: about 71.7 KB at 11,520 B/s, **about 6.2 s, computed, only for a card of 256 names of 255 characters**. His card: 31 lines, about 0.1 s.
  - All of it runs before the machine starts (`ks_catalogue_boot`, `main.c:1927-1944`, called at `:2092` in the boot load), so rule L is not touched.
- **The image's layout (a recorded consequence, not a reason):**
  - In the shipped ELF, `g_disk_select.lto_priv.0` is at `0x36f4e0`, size `0x400c`. After it, in `.bss`, come `g_disk_medium`, `g_disk_io`, `g`, `g_store`, `g_xrgb_lut`, `g_dispatch_index`, `g_port`, `g_audio`, **`g_machine`** (`0x649480`, 5.07 MB), the UART ring, FatFs's state and the SMP stacks (`nm -n -S`; the listing is in the session's scratchpad, not committed).
  - Option A moves every one of them by **exactly `0xC000`** (49,152 B). That is a multiple of the 64 B cache line, the 4 KiB page and the A72's 16 KiB L1D way. So their line alignment, page offsets and L1 sets are unchanged, and their placement relative to each other is unchanged. Their L2 set (bits 6-15) moves relative to `.text`, `.rodata`, `.data` and the early `.bss` (`g_panel`, `g_pres_log`).
  - No reading in this project ties rule L to **data** placement. The known sensitivities are the **code** layout of the per-colour-clock function (R0563 D-A3.8, R0565's t7c) and of `aud_tick` (R0559 F1).
  - `check_cck_structure.sh` masks data addresses by design (*"Targets in other symbols (calls, adrp pages of data) may move: that is placement, not structure"*, `releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh:17-18`). Its verdict on R0569's F image is Gate 3's to read, and it decides the sitting (section 5).
  - Option B (below) would move the same data by about 3.8 KB, which is **not** a line multiple. That is one more reason to prefer A.
- **Ratified text it changes** (an ADR-0086 amendment; outline in `docs/adr_0086_a2_outline.md`):
  - D6.1's "names up to 63 characters (unchanged)" is annotated: up to 255, with the reason;
  - D6.5's "every accepted name fits on one row" is annotated: up to 78 whole, longer cut at display, the catalogue keeps the whole name;
  - D4.7's and Consequences' memory figure;
  - D6.1 (b)'s UART figure;
  - Acceptance obligation 7's 63/64;
  - Q4 (a)'s option text "(63 characters)", annotated only (his answer stands);
  - spec 6.1's last paragraph and spec 6.3's two lines;
  - the tests' assertions where they live.
  - **D6.2 does not change.**

### Option B - a field of 79 bytes: names of up to 78 characters, each one whole on its list row

- **Cost:** +3,840 B (256 x 79 = 20,224 B).
- **Code:** one constant. No composer change: D6.5's sentence stays true with a new number.
- **Against it:**
  - The defect only moves: a name of 79 or more is still refused.
  - 78 is a fact of the screen, not of the files on a card.
  - The data after the catalogue moves by a non-multiple of the cache line (section A's layout note).
- **Ratified text:** D6.1's number, D6.5's number, T-CAT's 63/64, the memory line, spec 6.1 and 6.3.

### Option C - truncate with an ellipsis in the display only, keep the full name to open the file

- This is not an alternative to A or B: to keep the full name the catalogue must hold it, so the field must grow anyway.
- As a **display rule** it is A's list-row cut. The question is only which mark: the project's substitute glyph (a hollow box), already ratified for the drive and status rows (spec 6.1; D6.5's parenthesis), or three dots (`...`).
  - Three dots take three cells and look like part of a name, since TOSEC names contain dots and spaces.
  - Changing the mark would also change the look of the rows R0564 already cuts.
- **His choice of look is Question D2.**
- A variant of the cut keeps the **end** of the name, where `(Disk n of m)` lives, and cuts the middle. It would change the drive and status rows' ratified look for names already cut today (for example the busy drive row with *Last Ninja 3*). It is offered as D2 (b), not recommended.

### Option D - scroll the selected line (a marquee)

- **Cost:**
  - a new timer state in the menu unit;
  - a render of the bar row on every field while the menu is open (one text row: 11-23 us a field, ADR-0086 D4.6's figures);
  - D4.6's rule "the render, only when the content changes" broken;
  - the stale-row mask exercised every field;
  - a new state member, which `check_component_observation.sh`'s pinned member and group sets must take.
- It does not remove the need to hold the full name (A).
- **Not recommended:** it is a new mechanism for a case his card does not have (no list row needs a cut on his card).

### Option E - the 8.3 short name as a fallback

- FatFs gives `fno.altname` (`ff.h:270`, `FF_SFN_BUF 12`).
- **Cost:**
  - the listing callback's signature changes (`am_storage_list_each`, `am_storage_rpi4.h:170-173`), since today it passes `fname` only. That is R0463's storage unit (ADR-0059, ADR-0060 S3.7), outside the menu.
  - The catalogue would hold a name the boot listing did not print as the entry's name, which breaks R0479's rule that the capture and the catalogue agree (`am_storage_rpi4.h:156-162`).
- **Its look:** the two *Altered Beast* disks would read `ALTERE~1.ADF` and `ALTERE~2.ADF`. Which is disk 1 depends on the order the files were written. On his card, Disk 2 is listed **before** Disk 1 (log lines 50 and 53), so `~1` may well be disk 2.
- **Not recommended.**

### Recommendation

**Option A**:
- 255 characters (the `FILINFO` bound);
- the list row cut by the rule already ratified for the other rows;
- the substitute glyph as the mark.

It is the smallest change that removes the class of defect, not only these three files. It reuses a ratified display rule, leaves every short name's row byte-identical, and changes no ratified decision but the number and the sentences that quoted it.

## 4. What he will see (question 3)

**The catalogue with the three titles**:
- 31 entries, sorted by D6.4's rule (case-insensitive ASCII, only A-Z folded, ties byte-exact);
- names from the log's storage lines, `._` forks and non-`.adf` names dropped by R0479's filter (`main.c:1879-1911`);
- computed by a script that mirrors `am_disk_select.c:82-138`.

The positions:
- 1 and 2: *Altered Beast* Disk 1 and Disk 2 (71 characters each);
- 3: ARKANOID.ADF;
- ...;
- 22: pegasus.adf;
- 23: *Samurai* (64);
- 24: *Shinobi*;
- ...;
- 30: Wb13_1.adf;
- 31: XENON.ADF.

That makes 4 pages (10, 10, 10, 1). Every entry after position 2 moves down by two, and every entry after 23 by three, against today's 28. The cursor at open still goes to the diskette in the drive (D3.2), so with Workbench 1.3 in DF0 the menu opens on page 3.

**Page 1** with the cursor on entry 1, Workbench 1.3 in the drive, after Return. The text cells come from a script mirroring `am_dm_row_text` (`am_disk_menu.c:461-540`). `>` marks the inverse bar, the rule rows are drawn as `-`, and `□` is the substitute glyph:

```
 0  | DF0: choose a diskette                                                    1/31
 1  |DF0: Wb13_1.adf
 2  |--------------------------------------------------------------------------------
 3 >|  Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 1 of 2).adf
 4  |  Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 2 of 2).adf
 5  |  ARKANOID.ADF
 6  |  Bomb Jack (1987)(Elite)[cr DF].adf
 7  |  Bubble Bobble.adf
 8  |  Capricorn One (Cydonia).adf
 9  |  Double Dragon.adf
10  |  DoubleDragon2.adf
11  |  Eon (The Black Lotus) A.adf
12  |  Eon (The Black Lotus) B.adf
13  |--------------------------------------------------------------------------------
14  |Inserting Altered Beast (1989)(Activision)[cr QTX][t +1 Avenger](Disk 1 of 2).a□
15  |Up/Down move  Left/Right page  Return insert  Esc/F12 close
```

Page 3 with *Samurai* in the drive and under the cursor:
- the drive row reads `DF0: Samurai - The Way of the Warrior (1992)(Impressions)[cr LSD].adf` whole (5 + 64 = 69);
- the list row is whole;
- `Inserting Samurai - ... [cr LSD].adf` is whole (10 + 64 = 74).

**Where a cut appears with his card**, by the rule already shipped (R0564), which Option A does not change:
- **`Inserting <name>`** for *Altered Beast*: 10 + 71 = 81 cells, one too many. It shows the name less its last two bytes (`...(Disk 1 of 2).a□`). The disk number stays visible.
- **The busy drive row and the `REFUSED_PENDING` status row**, `DF0: empty - <name> is being inserted`:
  - for *Altered Beast*: `DF0: empty - Altered Beast (1989)(Activision)[cr QTX][t +1 Av□ is being inserted`;
  - for *Samurai*: `...(1992)(Impressi□ is being inserted`.
  - For the two *Altered Beast* disks these rows **look the same**: the cut falls before `(Disk n of 2)`.
  - When the rows appear: the busy drive row only if he reopens F12 during ADR-0071's interval after a swap (ARMED closes the menu, D2.6). The `REFUSED_PENDING` row only if he asks for another diskette during that interval.
  - The same is already true today of *Last Ninja 3*'s busy row, which reads `...(Disk 1 of 2)[cr].a□`.
- **`eject refused: <name> stays in`**: `...[t +1 Avenger](□ stays in` for *Altered Beast*.
- **No list row is cut on his card.** The longest is 2 + 71 = 73 cells.

**Short names:** Option A changes the list row's composition only for names of 79 or more characters. For every name of 78 or fewer, every one of the 16 rows is byte-identical to R0564's, in every state. Gate 3 proves this on the host (section 5, H3). His menu's look for today's 28 entries does not change. The only visible differences are:
- the three new entries;
- the shifted positions;
- the count `n/31` in the title row instead of `n/28`.

A new register row is proposed for what A leaves: **R-DM-CUTSAME**. Two names that differ only after the cut look the same on a row that cuts them (the busy drive row above). This is the same kind of limit as R-DM-CP437, and its trigger would be his report.

## 5. Proof and board (question 4)

### 5.1 What the host proves (Gate 3)

R0569's own `tests/host/`, reusing R0564's and R0463's harnesses by inclusion. The changed assertions are amended where they live.

- **H1 T-CAT (amended in `test_dm_catalogue.c`):**
  - 255 characters accepted whole, 256 refused `AM_DS_REFUSE_LONG`, never truncated;
  - 63 and 64 now both accepted;
  - his card's 31 names, in the log's directory order, accepted;
  - the sort puts them at 1, 2 and 23 as section 4 shows;
  - `set_current` finds each long name;
  - the bound-256 and FULL-first cases kept.
- **H2 T-SWAP (amended in `test_dm_swap.c:260-272`):**
  - the 64-character power-on name becomes an entry, so `CATALOGUED`;
  - a 256-character name on the fake card gives `(name too long)` and `FOREIGN`. The walk cannot give one, but the fake card can, so the print stays tested;
  - a Return on *Altered Beast* Disk 1 reaches the load with **the full name** (the fake card's load records the name it was asked for).
- **H3 T-MENU, the look (new, plus the amended `test_dm_menu.c:248`):**
  - **every row's 80 cells byte-identical** to R0564's composer, pinned as a verbatim reference copy of `am_disk_menu.c` at `09a66ad7` in R0569's `tests/host/ref/` (the T-OLD pattern, ADR-0086 Acceptance 2). The comparison runs exhaustively over name lengths 0-78, the 16 rows, the three states, every status, the drive words, busy on and off, and the cursor on every row of a page;
  - for lengths 79-255: cells 2-78 hold the first 77 bytes, cell 79 holds `AM_DM_CELL_CUT`, cells 0-1 are blank, and the attribute is unchanged;
  - section 4's rows for his card, exactly.
- **H4 storage, on a FAT32 image:**
  - built by R0463's pinned dosfstools and mtools pipeline (`make_storage_images.sh`; never FatFs's own `f_mkfs`), holding **the three exact names** (six LFN entries each, with `[`, `]` and `+`, which an 8.3 name cannot hold) plus one name of 255 characters;
  - each is listed in full and loaded by its long name, with the bytes equal;
  - this proves on the host the one storage path the board has not yet run at these lengths (more LFN entries per name than *Shinobi*'s three).
- **H5 the panel's pixels (T-PANEL unchanged):** the font draws byte `0x7F` as the substitute glyph (spec section 7), as it already does for the rows R0564 cuts.
- **H6 the image:**
  - `check_fb_on_line_identity.sh` (T-ID) holds, since `am_fb_rpi4.c` is untouched;
  - `check_component_observation.sh` holds unchanged, since no new function or member is added;
  - the `.bss` map before and after is recorded: `g_disk_select` `0x400c` to `0x1000c`, every later symbol at +`0xC000`;
  - **`check_cck_structure.sh --verify`'s verdict on the F image** is read: SAME or DIFFERS;
  - the host Oracle and the goldens are unchanged, since the machine is untouched (the `verify` suite).

### 5.2 What only the board can say

Nothing about whether the files are chosen and opened is left to the board:
- the listing of these names on his card is already in a board capture;
- the open of a bracketed long name from the menu on his card has passed (*Shinobi*, R0565 boot 1);
- H4 covers the longer chains.

Two things remain:
- (i) **his eye on the panel** with the new entries. The font is already approved (R0564 boot 2, "font approvato"), and the composer's output is proved cell for cell;
- (ii) **the shipped image's bytes change.** The state file's standing constraint is "Every step passes host verification and a board benchmark before it ships" (`SIMD_PATHS_MILESTONE_STATE.md`, *Standing constraints*). The ratified rule D-A3.8 item 4 (f) asks for a *Spooky Town* rule-L row only when the F image reads DIFFERS on `check_cck_structure.sh`.

### 5.3 Riding along

R0567's S1 is one boot of the delivered F image plus the USB probe, on Workbench 1.3 (`releases/R0567_USB_Board_Probe/docs/gate1/sitting_plan.md`, revision 4, on branch `r0567-gate0`). It ends with his two answers (desktop, pointer) and a power-off.

R0569's row could follow his two answers in that same boot:
- F12;
- the three titles are listed;
- Return on *Altered Beast* Disk 1;
- Ctrl-Amiga-Amiga;
- the game starts.

This is possible only if all of these hold:
- (1) R0569 is through Gate 3 before R0567's S1 image is built, so the S1 image is a stack of R0567 on R0569;
- (2) R0569's F image reads SAME on `check_cck_structure.sh`, so D-A3.8 asks for no *Spooky Town* row;
- (3) he accepts one added row on R0567's ratified sheet, his decision (Question D3).

Otherwise R0569 has **one boot of its own**: its F image with *Spooky Town* in DF0, read for rule L with the menu closed, then the same F12 row. That is R0565 boot 1's shape.

A third option, zero boots (freeze on the host proof as R0566 did), is offered and not recommended. R0566 changed no image byte, and R0569 does.

The sitting plan is `docs/gate0/sitting_plan.md`.

## 6. Dependencies (question 5)

- **R0567** (Gate 3 on `r0567-gate0`; ADR-0089 RATIFIED 2026-11-23):
  - Its declared files are `am_fb_rpi4.c`, `main.c`, `mmu.c`, the checks, and new `pcie_rpi4.{c,h}`, `usb_probe*.h` (untracked in its worktree today).
  - R0569's are `am_disk_select.h`, `am_disk_menu.c`, R0564's three test files, R0569's own `tests/`, and `CMakeLists.txt` (new test targets only).
  - **Disjoint in `src/`.** `CMakeLists.txt` is shared text in different regions: serialised integration, rebase at the second freeze.
  - **The image coupling:**
    - R0567's AT-2 proves the F, H and bootstrap images with `AMINDS_USB_PROBE=OFF` cmp-identical to "the base". If R0569 freezes first, R0567's base becomes `main` with R0569, and its differential proof is re-run on it. If R0567 freezes first, R0569 rebases with no textual conflict.
    - R0569's `.bss` growth moves R0567's probe buffers too, if they are in `.bss` with the option ON. Placement only.
  - **R0569 does not block R0567,** and R0567 does not block R0569, unless he chooses D3 (a), which orders them.
- **R0561** (held, `r0561-gate3`):
  - It touches `am_chipset.{c,h}`, `am_cia.{c,h}`, `am_machine.c` and `am_memory.c`, all machine files. No file is shared with R0569.
  - Its rebase onto `main` (already owed) would pick up R0569 with no conflict.
  - Its images would carry R0569's `.bss` shift, as placement. Its own sitting is held by his decision.
- **R0568:** branch `r0568-gate0` exists at `09a66ad7` with no commit and no release folder. Its scope is unknown to this session. R0569 uses the next free number after it.
- **Model:**
  - Not new architecture: one bound changed with its reason, and one ratified display rule extended to the list row. No new state, mechanism, boundary or CPU state.
  - So **Sonnet at every Gate** by the Gate Model Policy, with no escalation.
  - No independent Gate 2 pass is required ("Gate ordering for new-architecture ADRs" governs only flagged releases, `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md:221-223`).
  - The amendment still needs **his ratification before code** (an ADR's ratified text changes).
  - This Gate 0 ran on Opus 5.5: a recorded rule-14 deviation.

## 7. Questions for him

They are in `docs/gate0/domande.md`, in Italian:
- **D1** the fix (A 255 / B 78 / 0 rename / E 8.3), recommended **A**;
- **D2** the look of a name too long for its row, recommended **(a)** the hollow box at the end, as today;
- **D3** the sitting, recommended **(a)** ride on R0567's S1 if conditions 1-2 hold, else one boot of its own.

## 8. Not done, and why

- No build, no ctest, no `verify` (the host is R0567's). `check_cck_structure.sh` was not run, and its verdict is Gate 3's.
- The `.bss` facts are from the R0565 shipped ELF already on disk, not from an R0569 build. The +`0xC000` shift is computed from the struct size.
- FatFs's behaviour for an LFN longer than `FF_LFN_BUF` after code-page conversion was not traced. It cannot arise with names of 255 UTF-16 units and CP437, which is single-byte.
