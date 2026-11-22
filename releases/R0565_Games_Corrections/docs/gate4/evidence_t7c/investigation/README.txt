R0565 Gate 4 - the t = 10 investigation's evidence (blind Gate 2 of D-A3.1 (A3.2), attempt 1, condition C-1; D-A3.8 review C-7's precedent)
==========================================================================================================================================
Copied 2026-11-22 from /home/francesco/aminds-build/r0565-t10-invest/ (the gate-deep-investigation subagent's scratch, host only), byte for
byte except where marked NEW. Small text files only: no image, ELF, disassembly listing (*.dis), DWARF line table, ROM or ADF byte. The
counts, hashes and guest PCs in wc-* come from running the title on the host; they carry no ADF content (D-A3.8's evidence rule: counts,
hashes and disassembly attribution of the project's own code). SHA256SUMS covers every file here but itself.

THE CLAUSE TEXTS (edit-*.py; each rewrites bpl_ddf_window's D clause in a slim copy of the R0565 tree, built by dvar.sh as a -g F Spooky
image; the -g build's kernel8.img equals the plain build's, e.g. imgg-t7c and img-t7c-plain are both 8d83b210):
  edit-t2.py   the spec's first term, then a second if on the raw (ddfstop & $FC) >= $D8         [equivalence not checked]
  edit-t3.py   if / else if clamped_stop == $D8
  edit-t4.py   branch-free: last = stop + (unit & -(condition))
  edit-t5.py   NOT A TEXT: __attribute__((noinline)) on bpl_ddf_window, the spec's clause kept
  edit-t6.py   the spec's clause with __builtin_expect(clamped_stop == $D8, 0)
  edit-t7.py   stop + unit <= $D8 + (clamped_stop == $D8 ? unit : 0)                       (image e6629f03, = t7d)
  edit-t7b.py  stop + unit <= $D8 + ((clamped_stop == $D8) ? 4u : 0u)
  edit-t7c.py  stop + unit <= $D8 + (uint16_t)((clamped_stop == $D8) * unit)                  THE ADDENDUM'S TEXT (8d83b210)
  edit-t7d.py  stop + unit <= ((clamped_stop == $D8) ? $D8 + unit : $D8)                     (image e6629f03, = t7)
  edit-t8.py   if ... else if (hires) last += (clamped_stop == $D8) ? unit : 0
  edit-t9.py   nested if (hires) { if (spec's condition) }                                       (image eb4cfcf4, = the sat c1 image)
  edit-t10.py  the spec's first term || (raw ddfstop & $FC) >= $D8                               [equivalence not checked]
  edit-nod.py  NOT A TEXT: D removed (the control "R0565 minus D", imgg-nod)
  Only t7c's equivalence is proved (check_d_addendum_equiv.sh); the others were layout probes and were never proposed.

THE FIGURES (NEW, measured 2026-11-22 for this condition, from the ELFs still in the investigation's scratch):
  variants_sc1_vs_x1.txt  check_cck_structure.sh (strict) SC1 of every variant ELF against R0563 x1's ELF (2ccb5582...), with each
                          image's sha256 prefix: base 0 (img-v0); A, C, E+F, G alone 0; B alone (img-pB) 24; D alone (img-pD) 1,813;
                          all seven (img-vall = c1) 1,827; R0565 minus D (imgg-nod) 24; t7c 553; t7b 604; t7 = t7d 713; t10 1,280;
                          t8 1,339; t4 1,375; t3 1,593; t2 1,792; t9 1,827; t6 1,828; t5 (noinline) 2,589.
  block_order_vs_x1.txt   from attr-*: the first offset of aud_arc, cop_tick and spr_tick in enter_one_cck.part.0. x1's order (aud_arc
                          +0x468 before cop_tick +0x738 and spr_tick +0x7c8) in nod, t7, t7b, t7c, t7d; aud_arc first but cop_tick at
                          +0x6c8 in t4, t8, t10; aud_arc behind cop_tick and spr_tick in r65 (c1), t2, t3, t5, t6, t9.
  wc-t7c-18500.audio.txt  wc-t7c (work_count.c linked with the t7c machine library) over ALL 18,500 fields of Spooky Town, reduced to the
                          audio columns at each field's end (per1cck = colour clocks with all four AUDxPER = 1; dmacon; AUDxPER). Full
                          output sha256 2c94259536d0273cd22e5992c2941b60c6151d712c17855dee3a0bdaa3d7a5e9 (not committed); its first 1,000
                          fields equal wc-t7c.out. Field-end samples: an enabled audio channel (DMAEN and AUDxEN) has AUDxPER < 100 in
                          fields 313-391 only (79 fields); elsewhere the smallest enabled period is 113. AUDxPER is 1 from field 109, but
                          the channels' DMA is off at every field end from 109 to 312.

THE INVESTIGATION'S OWN FILES (byte for byte):
  attr-<tag>-<function>.txt, attr-<tag>.cnt   attr.py's DWARF attribution of each instruction to its inlined source function
  wc-base.out, wc-new.out, wc-t7c.out         work_count over 1,000 fields: base 09482676, R0565 df21fe79, R0565 + t7c (wc-new = wc-t7c)
  attr.py regattr.py fndiff.py cmp.py         the attribution and region tools
  perf.py perfn.py lw.py                      board-log readers (the logs themselves are not committed)
  work_count.c ddf_equiv.c                    the host programs (ddf_equiv.c is the copy-based forerunner of check_d_addendum_equiv.sh)
  bimg.sh bimg_g.sh                           the F Spooky image builds, plain and -g
  variant.sh  CALLS /home/francesco/aminds-build/r0563-a3-invest/sdiff.py, WHICH NO LONGER EXISTS: it cannot be re-run as written; its
              SC1/SC2 reading is reproduced by check_cck_structure.sh in variants_sc1_vs_x1.txt.
  dvar.sh     CALLS THE SAME DELETED sdiff.py (same remark); its attr.py/regattr.py steps still run.
