R0565 Gate 4 - RESPONSE TO THE BLIND GATE 2 OF ADR-0026 A3 ADDENDUM D-A3.1 (A3.2), ATTEMPT 1
==========================================================================================

Review: docs/gate4/gate2_d_a3_1_blind_review_1.md (gate-architecture-review, Opus 5.5, on b12939a6): BLOCKED on B-1; PASS WITH CONDITIONS
C-1 to C-4 once B-1 is fixed; notes N-1 to N-5.
Response by: the gate-new-mechanism-implementation subagent, Opus 5.5 (claude-opus-5-5), on the coordinator's brief (apply B-1, C-1, C-2,
C-4 option (a), N-1 to N-5; C-3 is the coordinator's question to Francesco).
Base: r0565-gate3 at 6acbc1c4. What changed: documents and evidence only. NO src/ change, NO new image: c3 stays
8d83b2106298d5de9b0303cd377ee6da5415b5709d450de62fef33c20e38314a. Nothing on the board; /home/francesco/aminds-target-images/ untouched.
The addendum is now revision 2 (docs/gate4/adr0026_a3_addendum.md); ADR-0026's copy is regenerated from it and compared equal.
Paths are under releases/R0565_Games_Corrections/ unless they name a top-level directory; "investigation/" is
docs/gate4/evidence_t7c/investigation/.


B-1 (a) - "t7c alone gives x1's block order back"                                                                         ACCEPTED, FIXED
-------------------------------------------------------------------------------------------------------------------------------------
Re-measured, not taken on trust. The first offsets of aud_arc / cop_tick / spr_tick in every variant's attr-* file
(investigation/block_order_vs_x1.txt) show x1's order (aud_arc +0x468, cop_tick +0x738, spr_tick +0x7c8) in t7, t7b, t7c, t7d and in the
nod control; t4, t8 and t10 put aud_arc first with cop_tick at +0x6c8; t2, t3, t5, t6 and t9 keep the sat order. check_cck_structure.sh
strict against x1's ELF, run on every variant ELF still in the investigation's scratch (investigation/variants_sc1_vs_x1.txt): t7c 553,
t7b 604, t7 = t7d 713 (one image, e6629f03), t10 1,280, t8 1,339, t4 1,375, t3 1,593, t2 1,792, t9 1,827 (the sat image itself), t6 1,828,
t5 (noinline) 2,589 - the reviewer's figures.
Changes:
- addendum item 5: a paragraph "HOW t7c WAS CHOSEN" states the selection rule (the smallest structural distance from x1), names the three
  other texts with x1's order, and gives the others' range as 604 to 2,589 (texts 604 to 1,828, the noinline 2,589); "t7c is the one that
  gave x1's block order back" is gone. Item 10 (D) restated the same way. The count is corrected too: ten other texts and one noinline,
  not nine (investigation/README.txt lists them).
- t10_investigation.md: the "Nine other texts ... (553-2,589)" line replaced, with a dated correction note.
- t7c_record.md section 8: the other texts and the selection rule added.

B-1 (b) - "t7c's residual SC1 difference is B's"                                                                           ACCEPTED, FIXED
---------------------------------------------------------------------------------------------------------------------------
Re-measured: img-pB (base + B) 24, imgg-nod (R0565 minus D) 24, t7c 553 (investigation/variants_sc1_vs_x1.txt). So at least 529 of t7c's
553 (about 95 %) are not B's; by attribution they are t7c's own reshape (blt_step 55, blt_line_pixel 49, apply_clock_bits 30,
word_boundary 25, memset 21, bpl_ddf_window 10, ...; evidence_t7c/layout_vs_x1.txt). R0565 without D is closer to x1 than t7c is.
Changes:
- addendum: item 5 (a new ESTABLISHED bullet, "but the tick is NOT x1's", and the NOT ESTABLISHED bullet), item 6 (the SC1 reason);
- t10_investigation.md (the DIFFERS line and the layout bullets);
- run_sheet_2.md (the "perche' questa riga e' obbligatoria" paragraph);
- t7c_record.md section 8: one more unmeasured attribution found and removed there - revision 1 of the record labelled apply_clock_bits and
  word_boundary "B's CIA code"; nothing measured that. The record's figures were otherwise right, as the reviewer says.
Also corrected in passing: item 5 said the audio path differs from x1 only by "B's register renames"; the renames are now stated as
register renames that R0565 minus D shows as well (attribution: aud_tick 7 / 7 in both nod and t7c against x1), without naming B.


C-1 - commit the investigation's evidence                                                                                      DONE
----------------------------------------------------------------------------------------------------------------------------------
investigation/ holds 53 small text files, README.txt and SHA256SUMS (sha256sum -c passes):
- the attr-* files (DWARF attribution of the project's own code) and attr-*.cnt;
- wc-base.out, wc-new.out, wc-t7c.out (work_count, 1,000 fields; wc-new = wc-t7c);
- the thirteen edit-*.py: t7c, the ten other texts (t2, t3, t4, t6, t7, t7b, t7d, t8, t9, t10), the noinline probe t5, the nod control;
- the tools (attr.py, regattr.py, fndiff.py, cmp.py, perf.py, perfn.py, lw.py, bimg.sh, bimg_g.sh, variant.sh, dvar.sh), work_count.c,
  ddf_equiv.c;
- NEW for this condition: variants_sc1_vs_x1.txt (the per-correction and per-text figures), block_order_vs_x1.txt,
  wc-t7c-18500.audio.txt (N-3).
No image, ELF, *.dis listing, DWARF line table, ROM or ADF byte. variant.sh and dvar.sh are MARKED in README.txt: both call
/home/francesco/aminds-build/r0563-a3-invest/sdiff.py, which no longer exists, so they cannot be re-run as written; their SC1 reading is
reproduced by check_cck_structure.sh in variants_sc1_vs_x1.txt.
"Why" and item 5 now cite these files. The ":34" figure: "R0565 minus D ... 21, B's only" becomes 24, the check's figure (equal to B
alone). 21 was the other side of the investigation's DWARF attribution count (regattr.py nod against x1: 14 regions, 17 / 21
instructions), a different measure; t10_investigation.md's table row is corrected the same way.

C-2 - complete the pre-declared outcomes                                                                                       DONE
----------------------------------------------------------------------------------------------------------------------------------
Addendum item 9 and the Italian run sheet now declare five cases:
- INVALID BOOT, not a verdict, repeated: banner not r0565-f, the card's kernel not 8d83b210 (its folder's SHA256SUMS), any FATAL, the F12
  menu opened, the log truncated before Spooky Town's end, "aw: fields=" not 249/250 after t = 5;
- CONFIRMS: rule L in every window, throttled 0 in every status line, AND his word: no slowdown, no crackle (the Italian CONFERMA
  includes "la tua parola: nessun rallentamento e nessun crepitio");
- rule L holds BUT throttled not 0, or he reports a slowdown or crackle: not a confirmation; reported to him, his decision;
- t = 10 holds but ANOTHER window fails: supports the inferred cause at t = 10, reports a new failure; no freeze on it;
- t = 10 FAILS again: refutes the inferred cause for t7c; the suspects now include t7c's own residual reshape (553); the controls are a
  repeat of c1 or c3 and a research boot of imgg-nod (SC1 24, without D's rule: research only, never shipped).
t7c_record.md section 11 summarises them.

C-3 - the c2 Oracle argument and its difference from D-A3.8                                        THE COORDINATOR'S; TEXTS STATE IT
---------------------------------------------------------------------------------------------------------------------------------
Not decided here. The addendum's item 9, the run sheet (in Italian) and the record now state both differences beside c4's cost:
(1) D-A3.8's restored text was main's, board-Oracle-passed in every release up to R0564; t7c's code has never run under a board Oracle;
(2) Manifest v2.2 section 17.8, quoted from the file: "Correctness under v2.x is measured, not argued", and on the board the comparison is
against the host run of "the same build, the same published state" - c2 is the Gate 3 build, not c3's.
The cost: one boot of c4 (499216d0..., id db70243a), Workbench 1.3 to at least t = 200, menu closed, board_compare. His answer is to be
recorded before the freeze.

C-4 - the source comment overstates the layout result                                                         OPTION (a), APPLIED
----------------------------------------------------------------------------------------------------------------------------------
The comment in src/machine/am_chipset.c stays as written, so the image stays 8d83b210. Addendum item 5, after the quoted comment, now says
that "this text gives back R0563's sat layout there" means the block order of the audio arcs, the Copper and the sprites, and that the
tick as a whole still differs from x1 (SC1 553). The run sheet says "lo stesso ordine dei blocchi audio, Copper e sprite" where it
compared c3 with x1.


NOTES
-----
N-1  "the same in both machines" -> "comparable" (addendum "Why"; t10_investigation.md, with a dated note).                       DONE
N-2  "a few percent" -> "its likelihood is not quantified" (addendum; t10_investigation.md).                                       DONE
N-3  The claim now rests on a source that covers the whole title: wc-t7c over all 18,500 fields of Spooky Town (76 s on the host; its
     first 1,000 fields equal wc-t7c.out). At field ends an enabled audio channel (DMAEN and AUDxEN) has AUDxPER < 100 only in fields
     313-391, its DMA switched off during 392; elsewhere the smallest enabled period is 113 (investigation/wc-t7c-18500.audio.txt; the
     full output's sha256 2c94259536d0273c..., not committed). Stated limit: field-end samples cannot see a period set and cleared inside
     one field. (AUDxPER is already 1 from field 109, with the channels' DMA off at every field end until 312.)                    DONE
N-4  The c4 config.txt comment line ("solo se l'Oracolo di c2 fallisce", written before c2's PASS) stays declared: the record's deviation 6
     and the run sheet's c4 row.                                                                                                     KEPT
N-5  Register row R-CCK-TEXT-STEER added beside R-IPL-STAMPS in SIMD_PATHS_MILESTONE_STATE.md: the standing debt of steering the board
     compiler's layout of the tick through the code's text (D-A3.8, D-A3.1), mechanism not established, guarded by an obligation, not a
     block; with owner and triggers. The addendum's item 8 names it.                                                                DONE


What was not re-run: no build, verify, Oracle, mutant or barrier run - nothing that feeds them changed. The new figures (variants SC1,
block order, the 18,500-field audio scan) were measured from the investigation's existing ELFs, attribution files and work_count binary.
