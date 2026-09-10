# R0450 — the Gate 3 stale-comment sweep (Gate 2 attempt 2, C-5), 2026-09-10

Command (run from the repository root):

```
grep -rnE 'stale|load-time|what D4 needs|pixel.s own bit|BLTDMOD|blt_mod\[3\]|twice the scale|TWICE THE SCALE|C-BL13|C-BL4|C-BL5|narrowed to AREA' \
    src include tests HISTORICAL_BOOT_MILESTONE_STATE.md CUSTOM_CHIPSET_MILESTONE_STATE.md \
  | grep -iE 'blt|blit|line|C-BL|BLTDMOD|D4|load-time|scale|ADAT'
```

50 hits, every one dispositioned (STALE = a Gate 3/5 edit; STANDS = still true; irrelevant):

| hit | disposition |
|---|---|
| `src/machine/am_chipset.c:836` | irrelevant (reset/write/decode of BLTDMOD — still written, AREA uses it) |
| `src/machine/am_chipset.c:2271` | STALE — Gate 3: the BLTxPT write-path comment (mask drops bit 0); add the decision-neutral statement for the ROM's odd 1× accumulator (A1.2 D1's C7 note) |
| `src/machine/am_chipset.c:2326` | irrelevant (reset/write/decode of BLTDMOD — still written, AREA uses it) |
| `src/machine/am_chipset.c:2327` | irrelevant (reset/write/decode of BLTDMOD — still written, AREA uses it) |
| `src/machine/am_chipset.c:2349` | STANDS — C-BL13 governs every LOAD in both modes (A1.2 narrowing by channel); Gate 3 adds a pointer to C-BL20 for LINE-mode A |
| `src/machine/am_chipset.c:2357` | STANDS — C-BL13 governs every LOAD in both modes (A1.2 narrowing by channel); Gate 3 adds a pointer to C-BL20 for LINE-mode A |
| `src/machine/am_chipset.c:2798` | irrelevant (reset/write/decode of BLTDMOD — still written, AREA uses it) |
| `src/machine/am_chipset.c:5965` | STALE — Gate 3: blt_rot16's header ("THE LOAD-TIME ROTATION … exactly what D4 needs"); it gains a second caller at BLTSIZE (C-BL20) |
| `src/machine/am_chipset.c:5973` | STALE — Gate 3: blt_rot16's header ("THE LOAD-TIME ROTATION … exactly what D4 needs"); it gains a second caller at BLTSIZE (C-BL20) |
| `src/machine/am_chipset.c:5975` | STALE — Gate 3: blt_rot16's header ("THE LOAD-TIME ROTATION … exactly what D4 needs"); it gains a second caller at BLTSIZE (C-BL20) |
| `src/machine/am_chipset.c:6170` | STANDS (AREA disabled-A re-derivation, C-BL13's residue) |
| `src/machine/am_chipset.c:6213` | STANDS (AREA, USEB clear — B's load-time value, node011F's warning) |
| `src/machine/am_chipset.c:6314` | STALE — Gate 3: blt_line_pixel's header "TWICE THE SCALE" (C-BL4 rewritten: scale-free for any consistent triple) |
| `src/machine/am_chipset.c:6327` | STANDS (C-BL5, B's load-rotated texture, unchanged) |
| `src/machine/am_chipset.c:6337` | STANDS, and Gate 3 adds: the tie rule places two of the hand's pixels (#27, #33) |
| `src/machine/am_chipset.c:6429` | CODE CHANGE — Gate 3: the LINE vertical step reads blt_mod[2] for D (C-BL21) |
| `src/machine/am_chipset.c:6452` | STANDS (C-BL5) |
| `include/aminds/am_chipset.h:563` | irrelevant (the register's enum entry) |
| `include/aminds/am_chipset.h:2522` | irrelevant (Denise line buffer comment) |
| `src/hal/rpi4/main.c:914` | irrelevant (display coherency, not the blitter) |
| `tests/machine/test_blitter.c:132` | irrelevant / STANDS (AREA use of BLTDMOD, register decode) |
| `tests/machine/test_blitter.c:434` | irrelevant / STANDS (AREA use of BLTDMOD, register decode) |
| `tests/machine/test_blitter.c:435` | irrelevant / STANDS (AREA use of BLTDMOD, register decode) |
| `tests/machine/test_blitter.c:446` | STANDS (C-BL13 at the load, both modes) |
| `tests/machine/test_blitter.c:455` | STANDS (C-BL13 at the load, both modes) |
| `tests/machine/test_blitter.c:463` | STANDS (C-BL13 at the load, both modes) |
| `tests/machine/test_blitter.c:485` | STANDS (C-BL13 at the load, both modes) |
| `tests/machine/test_blitter.c:491` | STALE — Gate 3: the message's rationale ("exactly what D4 needs") now points D4 at the load; the check stays true |
| `tests/machine/test_blitter.c:492` | STALE — Gate 3: the message's rationale ("exactly what D4 needs") now points D4 at the load; the check stays true |
| `tests/machine/test_blitter.c:903` | STANDS (C-BL13 at the load, both modes) |
| `tests/machine/test_blitter.c:909` | STANDS (C-BL13 at the load, both modes) |
| `tests/machine/test_blitter.c:923` | STANDS (C-BL13 at the load, both modes) |
| `tests/machine/test_blitter.c:943` | irrelevant / STANDS (AREA use of BLTDMOD, register decode) |
| `tests/machine/test_blitter.c:951` | irrelevant / STANDS (AREA use of BLTDMOD, register decode) |
| `tests/machine/test_blitter.c:2007` | STALE — Gate 3: the message "vertical major step through BLTCMOD/BLTDMOD" (C-BL21: D by BLTCMOD) |
| `tests/machine/test_blitter.c:2055` | irrelevant / STANDS (AREA use of BLTDMOD, register decode) |
| `HISTORICAL_BOOT_MILESTONE_STATE.md:88` | status paragraph — updated in this revision |
| `HISTORICAL_BOOT_MILESTONE_STATE.md:159` | STALE — Gate 5: C-BL4 row rewritten (A1.2) with the #27/#33 tie note |
| `HISTORICAL_BOOT_MILESTONE_STATE.md:160` | STANDS (C-BL5) |
| `HISTORICAL_BOOT_MILESTONE_STATE.md:168` | STALE — Gate 5: C-BL13 row replaced by A1.2's drafted row |
| `HISTORICAL_BOOT_MILESTONE_STATE.md:283` | FIXED NOW (this revision): the R0450 ledger row said "narrowed to AREA" |
| `CUSTOM_CHIPSET_MILESTONE_STATE.md:46` | closed history (frozen state file) — NOT edited; its C-BL rows are carried in HISTORICAL_BOOT's register |
| `CUSTOM_CHIPSET_MILESTONE_STATE.md:635` | closed history (frozen state file) — NOT edited; its C-BL rows are carried in HISTORICAL_BOOT's register |
| `CUSTOM_CHIPSET_MILESTONE_STATE.md:636` | closed history (frozen state file) — NOT edited; its C-BL rows are carried in HISTORICAL_BOOT's register |
| `CUSTOM_CHIPSET_MILESTONE_STATE.md:644` | closed history (frozen state file) — NOT edited; its C-BL rows are carried in HISTORICAL_BOOT's register |
| `CUSTOM_CHIPSET_MILESTONE_STATE.md:1888` | closed history (frozen state file) — NOT edited; its C-BL rows are carried in HISTORICAL_BOOT's register |
| `CUSTOM_CHIPSET_MILESTONE_STATE.md:1889` | closed history (frozen state file) — NOT edited; its C-BL rows are carried in HISTORICAL_BOOT's register |
| `CUSTOM_CHIPSET_MILESTONE_STATE.md:1899` | closed history (frozen state file) — NOT edited; its C-BL rows are carried in HISTORICAL_BOOT's register |
| `CUSTOM_CHIPSET_MILESTONE_STATE.md:1905` | closed history (frozen state file) — NOT edited; its C-BL rows are carried in HISTORICAL_BOOT's register |
| `CUSTOM_CHIPSET_MILESTONE_STATE.md:1923` | closed history (frozen state file) — NOT edited; its C-BL rows are carried in HISTORICAL_BOOT's register |

Also outside the sweep's pattern, found by the reviewer and added: `releases/R0449_Kickstart_Cold_Start/docs/gate0_hand_investigation.md` — its "stand contradicted" line (§5) is superseded by ADR-0036 A1.4 ("no sentence is contradicted") and its corrections are now VISIBLE notes, not HTML comments (fixed in this revision).
