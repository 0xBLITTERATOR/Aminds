R0565 - GATE 1 SPECIFICATION, SECTION H: THE GOLDENS, REGENERATED AND COMPARED
2026-11-22. Opus 5.5. Status: RATIFIED 2026-11-22 by his advance words (risposte.md); text at commit 242f8c21 (unchanged by Gate 2 attempt 2; restamped with the release's texts) (the Gate 2 rework of attempt 1; first ratified text eb8c6adf).
His Q3 a accepted it, as received: "a: accetto (Recommended)", against the warning "I golden si rigenerano tutti".

0. WHAT golden/ HOLDS AND WHAT CHANGES
- golden/{workbench_13,capricorn_one,state_of_the_art}/ hold three files each:
    manifest.txt  F lines: field, frame_hash, audio_hash, samples, lines, same_as_previous; S stage lines; END total
    stages.txt    the declared stage anchors
    profile_host.txt
- The procedure is reference/README.md "The procedure", step 6: regenerate-and-compare. The committed files change
  only where the comparison shows a difference, and the release names each difference.
- Predicted from Gate 0's variants (docs/gate0/t3_goldens_cost.md section 2; evidence/gold_results.txt).
  Gate 0's "all" variant equals exactly C's one field plus G's fields:
    title              F lines   first diff (C)   G from    differing F lines (C + G)
    Workbench 1.3        6,000   57               105         5,896
    Capricorn One       12,000   57               105        11,896
    State of the Art    12,800   57               105        12,696
  A, B, D, E and F change no F line of the set.
- Every F line from 105 on reads lines 313 and samples 1,110/1,111, where it read 312 and 1,106/1,107.
  Every frame hash from 105 on changes: line 312 is hashed (the hash covers (vpos, units, colour) per line).
  Every audio hash changes too: the field carries about 3.6 more pairs.

1. THE RECIPE (tests/host/goldens_r0565.sh, R0563's goldens_r0563.sh shape)
- The three titles are re-exported with the CORRECTED Reference: refexport of the Gate 3 build, each title's own
  --title, --stages and --fields, and --commit <the code commit>. Output goes to a scratch directory under
  /home/francesco/aminds-build/. The ROM and the ADFs are read in place, never copied, and no ADF-derived pixels
  are committed.
- At most two exports run at once (the session rule). R0563's script runs three in parallel; this script runs at
  most two.
- Then the checks of section 2. Only if every check holds does --write replace golden/<title>/manifest.txt,
  in one commit that can be reverted alone, R0563 Gate 3 (3)'s shape.

2. THE CHECKS (the release STOPS on any failure; nothing is waved through)
(1) DECOMPOSITION, the explanation of every changed line.
    Two scratch Reference builds are made by reverting hunks of the R0565 patch. Neither is committed; the recipe
    script builds them in the scratch tree:
      R-noG    the corrected Reference without G's hunks (am_timing.c's wrap and test, the VPOSW claim and route)
      R-noGC   the corrected Reference without G's and C's hunks
    Required:
      (a) R-noGC's export equals golden/ in every F line, END total and S line, header lines aside. So A, B, D,
          E and F change nothing on the set.
      (b) R-noG's export differs from golden/ in exactly one F line per title, field 57, frame hash only, audio
          equal (C: Kickstart's chip-RAM sizing probe, t3 section 3).
      (c) The corrected export's F lines 0-104 equal R-noG's.
      (d) From 105 on, every F line has lines = 313, and the samples sequence is the long field's.
    (a)-(c) prove that the differences from 105 on are G's alone. The machine-side counterpart is K's Oracle
    (the new machine equals the corrected Reference).
(2) THE VPOSW WRITES (rewritten by the Gate 2 rework: finding 2, note N6). The exporter's run, with a write hook
    in the word-write path that records value and writer (Gate 3 records which instrument it used), must show
    on each title:
      - NO VPOSW write in fields 0-104;
      - exactly TWO VPOSW word writes in field 105, at lines 273 and 274 (colour clocks 7,498,569 and
        7,498,784 on the base machine; Gate 3 records them on the corrected one);
      - both from PC $FCAF90, MOVE.W D0,42(A1), both of value $8001 (bit 15 = 1; V8 = 1, unclaimed);
      - no other VPOSW write to the end of the run.
    This is what the Gate 2 rework measured on the base machine, 400 fields of each title
    (docs/gate2/evidence/vposw_values.txt), and what Gate 0 logged as two address-only cycles
    (docs/gate0/evidence/vposw_writes.txt). Under G the second write leaves LOF as the first set it, so field 105
    is the first 313-line field. Any other count, value or writer stops Gate 3.
    [Gate 1's text at eb8c6adf said "exactly one VPOSW write in fields 0-104 ... in field 105", which was both
    wrong (there are two) and self-contradictory (N6). Fixed, not worked around.]
(3) THE PICTURE ON THE COMMON ROWS. For every stage field and for fields 1500, 3000 and 4500 of each title,
    compare the corrected run's frame with R-noG's frame row by row on rows 0-311 (scratch PPMs, never
    committed). Gate 0 found:
      - 1500 and 3000 identical;
      - 4500 differing on rows 45-51 only, the Workbench title bar's free memory, 887,200 under base and
        887,224 under G (t3 section 4b).
    Each such difference must be EXPLAINED BY MEASUREMENT, not by inference: trace the frame's differing rows to
    the guest state that draws them (for Workbench, the free-memory figure, traced through exec's allocation
    calls between the two runs). If a difference cannot be traced, Gate 3 stops and returns it to Gate 1 as a
    finding.
(4) THE END TOTALS AND THE STAGE LINES. The new END totals and every S line are recorded in the commit message
    and the Gate 3 record. The S lines change by section 3's rule.
(5) EVERY OTHER LINE unchanged: title, rom, adf, fields, the column header, the hash definition. The
    "machine <commit>" line names the new commit.

3. THE STAGE ANCHORS (stages.txt): A NEW RULE IS NEEDED, AND THIS IS IT
- R0549's recipe (stages.txt headers; R0549 specs/blitter_idle.md section 3), as R0557 also used it, has two
  rules: the old S frame hash found again at the same position in its run of equal fields, else the same offset
  into the same code region. Under G the first rule can never fire: every frame from 105 has a 313th line, so
  no old hash recurs.
- R0565's rule. A stage is the first field of its code region (stages.txt's own definition, "Anchors are
  declared, not detected"). Its new anchor is the first field of that code region in the corrected run, found
  in two steps:
    (i) in R-noG the old anchor stays exactly where it was (check (1b): fields equal);
    (ii) the R-noG anchor's guest state is then found in the corrected run, by the instrument that placed it.
         For State of the Art and Capricorn One, R0547's segment table / main-loop PC markers
         (docs/research/r0547_sota_music_tempo/evidence/where_late_loads.txt). For Workbench 1.3, the stage's
         defining event: the first blit, the screen open, the quiescent desktop.
- Expected shift: the same Amiga instant falls about (f - 105)/313 fields earlier, since each field after 105
  lasts 313/312 as long. That is about 4 fields at 1250, 16 at 5000 and 40 at 12,800. Stages driven by the
  program's own field-counted waits (VERTB counts) can stay at the same field. The rule finds the code region,
  never applies the arithmetic.
- Each re-anchored stage:
  - is written into stages.txt with an annotation, "R0565 (ADR-0040 A1 / ADR-0025 A1, Q3 a): re-anchored by the
    code-region rule ...; Was: <old list>", as R0549 and R0557 did;
  - passes check (3) at its new field: the picture equals R-noG's picture at the old anchor on rows 0-311
    (or the difference is traced).
- Workbench's "quiescent" is a settled-desktop identity. Its field is kept at 5000 unless check (3) shows the
  desktop not yet settled there. It is not moved for the arithmetic alone.

4. THE OTHER RECORDINGS
- profile_host.txt is regenerated, not compared (R0549's precedent).
- Spooky Town and Eon are not in golden/. As R0563 did, they are exported old Reference against new, and the
  differences are run down by the same decomposition (Gate 0: 17,395/17,500 and 8,895/9,000, both from 105).
- The new machine's barrier-hash pins (section J item 3) are regenerated only after the Oracle at epsilon = 0
  passes (R0563 G2 C-5). Every barrier stream changes under G (timing.vpos and frame from 105; the CIA and CPU
  fields).
- The board's H image (the board Oracle on Workbench 1.3, sitting row 2) is compared with a host run of the same
  machine, not with golden/. Both run G.

5. ORDER (spec section N): after the change passes verify, before the Oracle; one commit, revertible alone.
