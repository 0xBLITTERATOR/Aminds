R0568 Gate 3 on spec revision 7 (RATIFIED 2026-11-25, "a: ratifico (Recommended)"; draft 5 at c32d4d3a) - the record
=========================================================================================================
Model in force: Sonnet (the Gate Model Policy default; the delta's own status records Opus 5.5 for the drafting session).
Branch r0568-gate0, worktree /home/francesco/aminds-build/r0568-gate0-wt. Part A of specs/usb_host_rev7_delta.txt only; no device-side code.

1. WHAT WAS APPLIED
- specs/usb_host.md: R7.1 (status line, revision 6's status kept below it as history), R7.0+R7.2 after T2, R7.3 after T3, R7.4 after T5, a
  --selftest note after :949, R7.5 and R7.6 after the reader's A14 note, R7.7 as 11.2c (after revision 6's B7), K102-K113 in section 12's
  table (K101 stays reserved; K102-K113 were checked free), and the revision log's entry. Nine anchored insertions, every anchor checked
  against line number AND text before writing; 228 lines added, none removed. Script, kept as the record: docs/gate3_rev7/apply_rev7_script.py.txt.
- tests/target/read_s2.py: lineages() (links (a), (b), (c), the consumption and lost corners), T2-T6 over lineages (R7.2-R7.4, "revision 7 (R7.n)"
  comments), the joystick named by lineage (0079:181c's lineage; else the first non-keyboard, non-mouse lineage meeting the unplug condition; else
  the first remaining), T4 with its disconnect condition (printed "(disconnect #<seq>)"), H22/H23 from the lineages, H32 on the joystick lineage's
  first enumeration (INFO "did not end"; INFO "re-enumerated as <VID:PID> with its descriptor asked (rdlen=<n>)"), H33's INFO "the identity before
  the change not recorded", H34's W1 over the lineage's instances, the output's first line "read_s2.py revision 7 (lineages)", the status
  line's lost= parsed. folded() hoisted to module level (used by lineages and H33). Nothing else touched.
- Self-test: (t1)-(t14) as R7.7 defines them; (m)'s H33 row amended to INFO (and "H33 CONFIRMED" forbidden); every other case's rows unchanged.

2. SELF-TEST: `python3 -I -B tests/target/read_s2.py --selftest` -> "read_s2 selftest: every case as expected" (57 PASS lines; docs/gate3_rev7/selftest_rev7.txt).
   The CMake test r0568_read runs this very command; the verify target was not run.

3. MUTANTS K102-K113 (docs/gate3_rev7/mutants_rev7.txt; runner docs/gate3_rev7/mutate_rev7.py.txt: each mutation on a scratch copy beside read_s2.py,
   --selftest run, the named case required among the failures; the unmutated run first: exit 0, no failure). All 12 KILLED by their named case:
   K102 (t1)   K103 (t1)   K104 (t4)   K105 (t1) and (m)   K106 (t7)   K107 (b) non-boot mouse and (t6)
   K108 (t5)   K109 (t8)   K110 (t11)  K111 (t12)           K112 (t13)  K113 (t14)
   (Several mutants are also killed by further cases: K102 also by (t2), (t6), (t12), (t13); K108 also by (t4), (t8), (t14).)

4. FINDINGS (recipe defects: none; readings chosen where the text allows two)
   No case needed to be stopped; no expected row was changed to match output. Readings recorded:
   F1 (t6) "the existing non-boot mouse case with its joystick replaced by (t1)'s joystick records": read as THE S2b CAPTURE with its mouse's
      if class 3/1/2 -> 3/0/0 (the keyboard and the mouse of S2b plus (t1)'s joystick records are what that capture is). The existing case
      "(b) a mouse that is not a boot mouse" stays unchanged and PASSES.
   F2 (t1)'s lineage text: the lineage line is printed "joystick={0738:2217,0079:181c} links bc" (VID:PIDs comma-joined in capture order, links as sorted
      letters, "-" for none; lineages joined by "; "); the delta writes the set as "{0738:2217, 0079:181c}". A lineage named 'device' prints its VID:PIDs joined by "/".
   F3 Records inserted by (t10)-(t12) are placed in time order (stable sort by t) before renumbering, so the capture's records stay t-monotone as wrap() drains them.
      (t12)'s Y is given times 30.3 s-100 s (between 20 s and 119 s, as the text says), its slot 4 and port 2 freed by a disconnect at 100 s before the replug on port 2.
   F4 (t5): the mouse's replug is one more enumeration with its own record block (reset, addr, hid rdlen=52, dev 1209:0002, if 3/1/2), slot 2, joined to the mouse's lineage by (a).
   F5 K108 is a hand-written mutation of T5 (the delta gives its name, not its code): T5 takes the first HID instance of any lineage after the earliest gone-detach at t > 20 s.
   F6 The text "its enumeration ended with a gone record (reason detach)" for a candidate is read as: the enumeration's gone record exists and is a detach (its position
      relative to B is not required to precede B; the candidate's addr record must).
   F7 S2's re-reading changes the TEXT of two rows (T2 prints lineages; T4 prints "(disconnect #36)" and no VID:PID) by R7.6 and R7.4; see 6.

5. S2b RE-READING (docs/gate4/s2b_reader_output_rev7.txt; the log root-owned, read in place; exit 0)
   S2 VERDICT PASS
   T2 PASS three HID lineages alive at once: mouse={046d:c05a} links -; keyboard={3151:4011} links -; joystick={0738:2217,0079:181c} links bc
   T3 PASS reports: mouse 802, keyboard 138, joystick 57801
   T4 PASS the joystick unplugged at t=119293 ms (disconnect #47)
   T5 PASS replugged: slot 3, 43447 reports after
   T6 PASS none of the three abandoned
   H22 INFO ... the replug on 2 (...);  H32 INFO rd=dropped cc=6, then re-enumerated as 0738:2217 with its descriptor asked (rdlen=49): neither CONFIRMED nor REFUTED
   H33 INFO #29 on hub=0.4: re-enumerated as 0738:2217; the identity before the change not recorded;  H34 CONFIRMED (keyboard counts 138)
   This is (t1)'s expectation, row for row. The revision 6 reading (s2b_reader_output.txt, FAIL (T4, T5)) stays as it is.

6. S2 RE-READING (docs/gate3_rev7/s2_reread_rev7.txt; --demo si --kbd no; exit 1)
   Compared against the revision 6 reader itself: `git show 079c6445:.../read_s2.py` placed beside the revision 7 one (so its relative paths resolve; removed after) and run
   on the same log, flags and arguments. Every row and every verdict is identical (S2 VERDICT FAIL (T3, T5); T3 FAIL "no reports from keyboard, joystick"; T5 FAIL; H32 INFO
   "revision 5 capture"; H33 INFO "a folded change not acted on (#35); ... (#48)"; H34 NOT SEPARABLE) except the TEXT of two rows, as R7.4 and R7.6 prescribe:
   T2 now lists the lineages ("joystick={0079:181c} links a") instead of the VID:PIDs, T4 now says "(disconnect #36)" in place of "(0079:181c)". Nothing else differs (diff of the two outputs: 2 hunks); the first line of the revision 7 output is the new revision line.
