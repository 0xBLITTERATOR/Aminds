R0569 - GATE 2: SELF-REVIEW of ADR-0086 Amendment A2 and specs/long_names.txt (revision 1)
==========================================================================================

Date:        2026-11-23
Reviewer:    the main session, Sonnet 5.5 (the Gate Model Policy's default; Gate 0 found no new architecture, so no
             blind Opus pass is required: docs/guides/CONCURRENT_RELEASE_PROTOCOL.md, "Gate ordering for
             new-architecture ADRs" governs only flagged releases). This is the author reviewing the author: its
             independence is limited, which is why every item below names the command or the file that carries it.
Reviewed:    docs/adr/0086-disk-menu.md (Amendment A2 and the inline notes), specs/long_names.txt,
             specs/verify_citations_gate1.sh, R0569_Disk_Menu_Long_Names.md, the state file's R0569 and R-DM-CUTSAME rows.
Against:     Manifest v2.2 section 6.4 (No Fabricated Knowledge), 6.5 (Smallest Correct Change), 7.2 (No Magic);
             his answers of 2026-11-23 (docs/gate0/risposte.md), the bounds of his advance ratification.
VERDICT:     PASS. No genuine architectural question found. No finding goes back to him.

1. His advance ratification: is every sentence inside D1 a, D2 a, D3 a?
-----------------------------------------------------------------------
- D1 a (names up to 255): A2.1 (256 = FF_LFN_BUF + 1), A2.2 (the refusal at 256), A2.4, A2.5 (its consequences).
- D2 a (end cut with the empty square, as today): A2.3 uses the same call (dm_put3) and the same glyph (AM_DM_CELL_CUT)
  as the drive and status rows; no row that is drawn today changes for a name of 78 characters or fewer (A2.3, and
  proved by T-LN-LOOK b against a pinned copy).
- D3 a: A2.6, in his own words, with the one reading that decides the branch (check_cck_structure.sh --verify,
  SAME / DIFFERS) left to Gate 3 as the sitting plan says.
- Reopens nothing: D6.2 ("refused, never truncated") stands (A2.2); D6.5 and Q4 (a) are annotated, not changed
  (his answer to Q4 stands as given); no ratified rule is reopened beyond D6.1's 63-character limit and its
  consequences (the memory and UART figures, the 63/64 sentences). The ratification's last paragraph (risposte.md)
  lists three things that go back to him; none occurs here.
- One disposition worth stating: the Gate 0 outline listed a _Static_assert tying the bound to FF_LFN_BUF in "a file
  Gate 1 names". Gate 1 puts it in the test (A2.1, Revision log), so that src/ carries exactly what the brief and the
  Release Document say: one constant, one line and comments. This reduces scope; it is not a new choice.

2. Manifest 6.4 (No Fabricated Knowledge): every claim has a source that carries it
-----------------------------------------------------------------------------------
Method: specs/verify_citations_gate1.sh re-greps 34 file:line rows (output docs/gate1/verify_citations_out.txt:
"citations: 34 PASS, 0 FAIL"). Claims and their carriers:
- FF_LFN_BUF 255, FF_MAX_LFN 255, code page 437, FILINFO.fname[FF_LFN_BUF + 1]: ffconf.h:172, :141, :104; ff.h:271.
- the walk hands a name bounded at FF_LFN_BUF whole to the callback; the load path and its print line are sized
  for a 255-character name: am_storage_rpi4.c:719, :731, :870, :47, :49-51.
- the limit is one constant and the refusal is written against it: am_disk_select.h:66, :78; am_disk_select.c:14,
  :65-67, :122, :150-152.
- the list row clips at cell 79 with no mark; the drive and status rows cut with the glyph: am_disk_menu.c:534, :409;
  am_disk_menu.h:51, :54, :167.
- "64 is that bound's own order" is the only recorded reason and does not hold: am_disk_select.h:54-56 against
  ffconf.h:172.
- the 63/64 sentences annotated, each at its place: ADR Context 1, D4.7, D6.1, D6.5, Consequences, Acceptance 7, Q4 (a);
  spec revision 3 6.1, 6.3 (three notes). The grep of the tree for other quoters (63 char|64 char|16,384 B|64u) found
  none beyond the unit's own comments (am_disk_select.h:60, :104, rewritten at Gate 3), R0479's test (scales itself),
  R0564's three tests (amended where they live) and R0564's superseded spec revisions 1 and 2 (history, not annotated).
- the cost figures are COMPUTED, and said to be: 49,152 B = 256 x (256 - 64); 65,548 B = 12 + 256 x 256;
  8,355,840 B = 32,640 x 256; 6.2 s = 256 x 279 / 11,520 (279 = 18 + 3 + 2 + 255 + 1); his card 1,522 B, 0.13 s
  (awk over the log's 31 names). The 28 ms is stated as an UPPER BOUND under an assumption (5 cycles a copied byte at
  1.5 GHz, D4.6's frequency) and the text says the assumption is its only source: not a measurement and not fabricated.
- NOT claimed, and said so: rule L is unaffected by data placement. A2.4 states only that the state file, ADR-0085
  and ADR-0026 record no such tie (a search), that check_cck_structure.sh masks data addresses by design
  (check_cck_structure.sh:17-18), and that the sitting exists for this reason. Gate 3 reads the check; the board is his.
- ADR-0071, ADR-0059/0060, FatFs behaviour beyond the lines above: not relied on.
- Hardware behaviour: none is claimed. The release does not touch the machine.
Finding: none. (One precision applied during this review: A2.4's "no reading in this project ties rule L to data
placement" was narrowed to the files searched.)

3. Manifest 6.5 (Smallest Correct Change)
-----------------------------------------
- The code is one constant (am_disk_select.h), one changed line (am_disk_menu.c:534) and comments. The alternatives that
  would change more (a middle cut, a marquee, the 8.3 name, a storage-unit change) are listed with their costs and
  not chosen (A2 Alternatives); two of them were the ones his D2 offered.
- Why the line is needed and is not incidental: with the bound at 256, a name of 79 to 255 characters would be clipped
  at cell 79 with no mark and look complete (Context 6). It is the defect's own consequence, and it reuses the
  existing call and glyph, adding no function and no state, so check_component_observation.sh's pinned group set is
  unchanged (to be run at Gate 3).
- No refactoring: am_disk_select.c and main.c are not edited; the storage unit, FatFs and the machine are untouched.
- The tests amended are the three R0564 assertions that quote 63/64, plus one harness addition (the fake card records
  the name it was asked for). Every new test is in R0569's own tests/host/, reusing R0564's and R0463's harnesses by
  inclusion, as CLAUDE.md requires.

4. Manifest 7.2 (No Magic)
--------------------------
- The constant has its reason, which it lacked: 256 = FF_LFN_BUF + 1 = sizeof the member FatFs fills (A2.1), and a
  test ties them so the reason cannot rot silently (T-LN-CAT a; mutant M3).
- The two spaces passed to dm_put3 are AM_DM_NAME_COL's two cells, said so in the comment, and the identity test
  (b) and mutant M15 catch a different margin. 77 and 79 are 80 - 2 - 1 and 80 - 1, the rule of spec 6.1, not new numbers.
- The 256-character name is refused for a reason that no longer arises from the walk (unreachable) and is kept for the
  unit's contract; A2.2 says so, and T-SWAP still drives the print.
- The 28 ms and 6.2 s figures state their assumptions; none enters code.

5. Checks of internal consistency (what an author misses, looked for)
---------------------------------------------------------------------
- A2.3's identity argument: dm_put3 writes pre + name + post whole when lp + ln + lq <= 80 (am_disk_menu.c:409-424);
  with lp = 2, lq = 0, ln <= 78 gives <= 80. For ln >= 79: room = 80 - 2 - 0 = 78, name drawn for room - 1 = 77 bytes
  from cell 2 (cells 2-78), mark at cell 79. Matches spec 2.2.
- The reference (R0564) draws name bytes 0..77 in cells 2..79 for ln >= 78; for ln = 78 that is the whole name, equal;
  for ln >= 79, byte 78 is in cell 79 where the new row has the mark; cells 0-78 are equal. Spec 5.2 c states this.
- The bound's loops in am_disk_select.c compare against the constant, so the refusal index is 255 and the stored name
  holds 255 + NUL (the 256th byte). add stores up to NUL inside the loop bound.
- The sort's key is a 256-byte automatic: on the boot stack at boot (ks_catalogue_boot), before the machine runs. A2.5.
- Acceptance numbering: A2's H1-H6 map to spec 5.x and 6; the Release Document's AT-1..AT-7 map to the same.
- Every row of A2.8 names the text and its note; row 11 (the state file) is applied here, row 10 at Gate 3.
- The Release Document's Gate 3 row says DONE only after Gate 3's record exists (checked at the end of Gate 3).

6. Not reviewed, and why
------------------------
- The board, the sitting and the image bytes: his, and Gate 3's reading of the check (A2.6).
- FatFs's behaviour for an LFN of 255 UTF-16 units after code-page conversion: unchanged by R0569 and not traced; the
  host test T-LN-FAT loads a 255-character name through the real FatFs and the real storage unit.

7. Findings and dispositions
----------------------------
No blocking finding. No condition. One precision applied (section 2). Nothing to him.
