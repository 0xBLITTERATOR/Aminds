R0565 GATE 0 - TASK 3: THE ACCEPTANCE SET UNDER EACH CORRECTION, AND THE COST ON THE BOARD
2026-11-21. Host only. Opus 5.5.

=====================================================================================================
1. METHOD
=====================================================================================================
- Variants (tools/build_variant.sh.txt): each is the gate0 worktree's src/ and reference/ (= origin/main
  4af65095 = 821139e1 for both trees) with ONLY that correction's scratch patch in both trees
  (tools/scratch_patches.txt): vA (WORDSYNC, shape A2), vB (CIA output), vC (chip mirror), vD (hires
  $D8), vE (address-error PC, the pc+4 approximation), vF (trace exception alone), vG2 (VPOSW LOF + the
  wrap keeps it), and "all" (A2 + B + C + D + E + F + G2 together). "base" is the unpatched recipe.
- The recipe is faithful: base's Reference exporter reproduces golden/ exactly - workbench_13 0 of
  6,000 F lines differ, capricorn_one 0 of 12,000, state_of_the_art 0 of 12,800 - and saves Spooky Town
  (17,500 fields) and Eon A (9,000 fields, no disk swap) as their base for the old-vs-new comparison.
- tools/gold.sh.txt: each variant's REFERENCE exporter on each title, F lines compared with golden/ (the
  three acceptance titles, with golden/'s stages) or with base (Spooky Town, Eon). Evidence:
  evidence/gold_results.txt.

=====================================================================================================
2. THE RESULTS (F lines differing / total)
=====================================================================================================
(the table is evidence/gold_results.txt, sorted; summarised here)
  A  WORDSYNC .......... 0 on all five titles.
  B  CIA output ........ 0 on all five (no title of the set writes SDR in output mode; Kickstart's
                         handshake toggles CRA6 only).
  C  chip mirror ....... 1 on every title, the same field 57, frame hash only (audio equal).
  D  hires $D8 ......... 0 on all five (no title of the set fetches hires with DDFSTOP $D8).
  E  address-error PC .. 0 on all five (no address error is raised in the set).
  F  trace ............. 0 on all five (no title of the set sets T).
  G2 VPOSW LOF ......... every field from 105 on: Workbench 5,895 of 6,000, Capricorn One 11,895 of
                         12,000, State of the Art 12,695 of 12,800, Spooky Town 17,395 of 17,500, Eon
                         8,895 of 9,000 (all first at field 105); section 4.
  all .................. exactly C's field 57 plus G2's fields 105 onwards on every title (5,896 /
                         11,896 / 12,696 / 17,396 / 8,896): the seven corrections do not interact on
                         the acceptance set.

=====================================================================================================
3. C's ONE FIELD: KICKSTART'S CHIP-RAM SIZING, A FEW CLOCKS EARLIER
=====================================================================================================
[established] Rows (oracle frames on 60 Workbench fields, base vs C): one row differs, field 57, line
163, units 752-795 (44 units = 11 CCK): grey $444 under base, $888 under C. Everything before and after
is equal. [established] The unmapped-access counter shows Kickstart writing at $080000 at field 37 of
every boot (its chip-RAM sizing probe): under C that write is a chip RAM cycle (ARBITRATED) instead of an
uncontended placeholder, and the sizing routine reads back the repeat. [inferred] The boot's grey step
on line 163 of field 57 therefore lands 11 CCK earlier, and the boot re-converges at the next step (the
fields after it are equal). On screen: one line of one boot field, at the Kickstart's grey hand-over.
A correction (the original machine repeats the chip RAM there), not a regression.

=====================================================================================================
4. G2's FIELDS: ONE LINE LONGER FROM KICKSTART'S VPOSW WRITE ON
=====================================================================================================
[established] Workbench 1.3 under G2: fields 0-104 have 312 lines and equal hashes; from field 105 (the
field of Kickstart's VPOSW write, evidence/vposw_writes.txt) every field has 313 lines and 1,110/1,111
audio samples instead of 1,106/1,107 (6,660,658 samples over 6,000 fields against 6,639,750). Every
frame and audio hash after 104 therefore differs: the same picture with one more line per field, and
the beam's phase drifting by one line per field against the old machine.
4b. [established] The pictures (Workbench 1.3, the new machine base vs G2, full frames at fields 1500,
3000, 4500; scratch PPMs): 1500 and 3000 are identical row for row on the 312 common rows (G2's frame
has one more, line 312, in the vertical blank). At 4500 seven rows differ (45-51), units 488-501: the
Workbench title bar's free-memory figure reads 887,200 under base and 887,224 under G2. [inferred] The
same emulated field number is now a slightly later instant (313/312 of the time per field), so the
title bar's periodic refresh sees the system's allocations at a different moment; not a picture
defect. Gate 3 re-checks the stages of every golden (stages.txt) against the regenerated output.
This is the largest golden change of the release: every acceptance title's golden is regenerated, its
stage boundaries re-checked (golden/*/stages.txt), and R0563's goldens with it.

=====================================================================================================
5. THE COST ON THE BOARD (core 0, rule L) AND THE STRUCTURAL CHECK
=====================================================================================================
The board's base ELF (R0564's F Spooky image, fdeaf99e...; check_cck_structure.sh's BASE_ELF) was read
with nm/objdump: which function each change lands in.
  A  the DSKLEN start branch (am_chipset_custom_write.isra.0, a separate function): cold. No SC1/SC2
     function is expected to change.
  B  am_cia_e_tick.isra.0 (separate; called from the tick by bl) and the CIA write path: a test on the
     Timer A underflow path only. SC1 expected unchanged; am_cia_e_tick is not in SC1/SC2.
  C  resolve_cycle, inlined into am_memory_read16/write16 (SC2 functions): one more range test per CPU
     access. SC2 DIFFERS expected. [About one compare per CPU bus cycle; tens per line.]
  D  bpl_ddf_window, inlined into enter_one_cck.part.0 (SC1, the per-colour-clock function): a simpler
     condition. SC1 DIFFERS expected.
  E  the address-error primitive (cold) plus the words-consumed count (Gate 1: per extension-word
     fetch, the hot instruction path; one store each).
  F  one test of SR.T per instruction (the execute epilogue; hot but one branch).
  G  the field wrap (once per line, unchanged count of tests) and the VPOSW claim in the CPU write path
     (path_word_write, inlined into am_memory_write16 - SC2). A field becomes 313 lines: the work per
     LINE is unchanged, the work per field +0.32 %; the field rate 50.08 -> 49.92 Hz.
Conclusion: check_cck_structure.sh --verify will read DIFFERS (SC1 by D; SC2 by C and G) - predicted
from the ELF's inlining, not built (a full board build waits for Gate 3). By D-A3.8 the release's
sitting must carry the Spooky Town rule-L row; it is row 1 of sitting_plan.md.
GATE 1 ITEM: how the board paces real time against the display's 50 Hz scan-out with 313-line fields
(src/hal/rpi4: board_hash.c and the presentation already handle 312/313-line fields for interlace;
main.c's field-paced work, e.g. ks_field's input drain, "50.08" in a comment at main.c:2780).

=====================================================================================================
6. THE COMBINED VARIANT ON THE GAMES (machine vs Reference, both "all", Oracle epsilon = 0)
=====================================================================================================
[established] evidence/games_all.txt: nine runs - Shinobi WITH keys, Double Dragon WITH keys, Pang,
Toki, Lionheart, Last Ninja 3 (disk 2), Arkanoid (no SPACE), and two titles that already worked
(Xenon, Turrican) as a regression check: frames PASS, audio PASS, F lines EQUAL on every one; each
freed title reaches gameplay (described in the evidence file). Fire and Ice plays on main (no change
needed). Of the survey's other working titles only Xenon and Turrican were re-run under "all"; Bomb Jack,
Bubble Bobble, Altered Beast, Giana Sisters, Samurai and Double Dragon (joystick) were not - Gate 3's
regression list. Double Dragon II stays out (its ADF).
