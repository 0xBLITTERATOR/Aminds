R0570 - GATE 4: THE ACCEPTANCE RECORD, 2026-11-24
==================================================

Model in force: Sonnet 5.5 (claude-sonnet-5-5), a subagent of the coordinating session (the project's .claude/settings.json carries
no model key). The Gate Model Policy's rule 13 names Gates 2-3 for Opus; Gate 4 on Sonnet is the Release Document's own reading
(its Gates table, review N-10). Nothing was built or run by this record: it collates the evidence produced at Gate 3 (on Opus) and
his answers of this date. Nothing was run on the board; this release has no sitting.

What this record is: each acceptance item of the Release Document (Acceptance, items 1-7) with its evidence and its verdict.

THE CODE'S IDENTITY WITH THE EVIDENCE. The code commit is c856156b; the full verify and the identity's rerun ran on a2fecd8c, whose
src/, include/, tools/ and CMakeLists.txt are c856156b's (gate3_record.md, COMMITS). The branch's commits after a2fecd8c add documents
only. Checked for this record in the worktree, at HEAD, before this record's own commit:

  git diff --stat a2fecd8c HEAD -- src include tools tests CMakeLists.txt reference firmware third_party 'releases/*/tests'

printed NOTHING (exit 0): no file under any of those paths differs. The files that do differ are, all of them, documents:
EXTERNAL_DRIVES_MILESTONE_STATE.md, docs/adr/0091-external-drives-profile.md, the Release Document, the specification
(external_drives_machine.txt), docs/gate3_record.md and docs/gate3/*.md (the renames .txt -> .md and the Gate 3 records). The edits of
this Gate (the dated corrections, below) are documents too. The evidence of Gate 3 therefore stands for the tree at the freeze.

HIS ANSWERS OF 2026-11-24 TO GATE 3'S FINDINGS (verbatim, with the questions and options: docs/gate3/risposte_gate3.md):
  12.9 (R-XD-HOTLOOP): "b: spostarlo a P3 (Recommended)".
  V2 (R-XD-HASHEXT):   "a: approvo la correzione (Recommended)".
  the verify's rule:   "a: sì, va bene (Recommended)" ("due volte" read as twice for the same cause).
Dated corrections applied: spec 12.9 and 8.4; ADR-0091 D3.4 and D7.3; the Release Document's acceptance item 6 and its register line;
the state file's P3 row and the rows R-XD-HOTLOOP (owner P3) and R-XD-HASHEXT (closed). No code change: the code already does what the
corrected D7.3/8.4 say - src/machine/am_machine.c:1434 lists am_bus_t.ext in the HASH-EXCLUSIONS table by name, with the reason
(host pointers, wiring; the units they wire are hashed by content at the end of group 5, D7.2), and the attached units' group-5
appendix is under #ifdef AM_EXT_DRIVES (am_machine.c, group 5); check_hash_coverage.sh counts the state members as hashed (247 hashed,
83 excluded) and gate3_record.md's V2 records the implementation.

-----------------------------------------------------------------------------------------------------------------------------
1. The acceptance items
-----------------------------------------------------------------------------------------------------------------------------
AC-1  Identity (the differential method, B against R): without AM_EXT_DRIVES the board kernel8.img and ELFs of the shipped and
      board-hash recipes cmp-identical; the host machine objects and refexport/refexport_new identical after objcopy --strip-debug
      -R .note.gnu.build-id (12.1). Evidence: docs/gate3/identity_record.md, shipped_record.md, cck_structure.md; B = 74e5a65c,
      R = c856156b and rerun with R = a2fecd8c: F, H and boot kernel8.img and ELFs cmp-identical; F = kernel8-r0569-shipped.img
      (sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a) and cmp-identical to the delivery file (read only);
      the twelve machine objects and refexport/refexport_new identical after the strip; I2 no __LINE__/__FILE__/assert( at R;
      R0569's recipe reproducible; check_cck_structure --verify PASS (base 836a7801 / 8d83b210 unmoved). 29 of 29 rows PASS.
      MET.

AC-2  The DF0 profile with AM_EXT_DRIVES (12.2-12.4): the host Oracle at epsilon 0 on Workbench 1.3, State of the Art, Capricorn One;
      the F lines equal the goldens; the per-cycle bus trace and the barrier hash streams equal the default library's. Evidence:
      docs/gate3/oracle_record.md (G)(O)(M)(H)(T): F lines and END equal golden/ (12,800 / 12,000 / 6,000); oracle frames and audio
      against the Frozen Reference PASS at epsilon 0, every field exact; manifests byte-equal to refexport_new's; barrier streams
      cmp-identical at every barrier (4,006,295 / 3,755,160 / 1,877,895); the bus trace equal to 5,000 fields (Workbench) and 3,000
      of each demo, with the merged word's invariant held at every colour clock. MET.

AC-3  The facts: every AHRM fact ADR-0091 rests on is a passing bench test; the two-selected convention and its counter; D-PBON (b)'s
      convention, declared consequences and counter (12.5); a refusal at site A surfacing within one colour clock; the merged word's
      invariant with its mutants (12.6). Evidence: docs/gate3/units_record.md (test_xd_units, 128 checks, 0 failed, groups a-i, each
      written before the code was compiled and failing on the base: docs/gate3/tests_on_base.md); docs/gate3/mutants_record.md (20 of
      20 non-equivalent mutants killed, M1-M3 the three 12.6 names; M7 equivalent, declared; six planted check defects S1-S6 each
      caught). Caveat carried from Gate 3 (V1): the code was drafted before the test files; the tests were then written from the
      sources before any new code was compiled or run, and the mutants show they discriminate. MET.

AC-4  Kickstart 1.3 with each of the four profiles, each fact with its pass condition (D1.3 (b)); the host cost re-measured under the
      timing lock; the figures recorded, not asserted; R-XD-NUMBERS closes (12.7). Evidence: docs/gate3/kickstart_record.md: every
      pass condition holds on all six runs (one identification burst per external line at field 104, 34 select falls; unattached
      lines selected only in that burst; attached units polled after it; with Eon B in DF1, CHNG* cleared at field 486 and a track
      read above zero); free memory 887,224 / 864,112 / 840,944 / 817,808; counters twosel and pbon_sel3 0 on every run; the host cost
      at -O2 under the lock: base 17,337 ms (spread 0.04 %), XD DF0 profile +0.61 %, DF1-DF3 +2.31 %. R-XD-NUMBERS CLOSED. MET.

AC-5  Determinism: two runs of each external-drive profile identical at every barrier; the cores variant equal to the single-core one
      (12.8). Evidence: docs/gate3/oracle_record.md (D): a500_pal_df1, _df1_df2, _df1_df3 two runs cmp-identical at all 1,877,895
      barriers and in manifest; the cores schedule equal to the serial one at every barrier the serial run has (the one-line-later
      end is a property of the default libraries too, cores_end_r0570.sh, T8). MET.

AC-6  The hot loop (12.9): the object code of the XD board build compared with the default build's. NOT MET IN R0570, BY HIS ANSWER:
      "b: spostarlo a P3 (Recommended)". The XD board build does not compile (src/hal/rpi4/main.c:257 pins sizeof(am_machine_t);
      ext[3] changes it to 5,099,392 / 1,524,704) and the ratified scope excludes the edit (docs/gate3/hotloop_record.md). The
      obligation moves to P3, which edits main.c anyway to switch the drives on; R0570's acceptance no longer includes it (dated
      corrections: spec 12.9, ADR-0091 D3.4, Release Document item 6, the state file's P3 row; R-XD-HOTLOOP's owner is P3). What is
      therefore unknown after R0570: the drives' cost on the board, and rule L on Spooky Town with the option on (K1/K2), until P3.
      Not discharged; moved, with his word.

AC-7  Structure: the amended checks pass (12.10); the release-local hunk check passes and is retired at the freeze. Evidence:
      docs/gate3/structure_checks.md and gate3_record.md section 4: every amended check passes on the base clone and on the tree
      (check_bus_discipline, check_hash_coverage, check_drive_event_closure, check_disk_sense_structure; the guards that force a
      re-pin amended where they live); check_cores_structure CS1-CS10 PASS, CS7 the OFF preprocessed identity; check_xd_hunks.sh
      H1-H3 PASS (85 branches brace-balanced). The full verify: attempt 3 on a clean clone of a2fecd8c under the lock, VERIFY_EXIT=0,
      34,923 [PASS], 0 [FAIL], 2 [SKIP] by design (docs/gate3/verify_record.md; log sha256 b18b7106...). Attempts 1 and 2 stopped
      for two different non-timing causes, each fixed; his reading of the rule ("a: sì, va bene (Recommended)") makes the third
      attempt's PASS the verdict. check_xd_hunks.sh is RETIRED at the freeze (Gate 5's step, not done here). MET.

No sitting (host only): none planned, none held. No ROM or ADF byte and no ADF-derived pixel in any committed evidence (the ROM and the
ADFs were read in place at Gate 3).

-----------------------------------------------------------------------------------------------------------------------------
2. Verdict
-----------------------------------------------------------------------------------------------------------------------------
Items 1, 2, 3, 4, 5 and 7: MET. Item 6 (12.9): not R0570's by his answer; moved to P3 as an obligation. The register: R-XD-NUMBERS
closed (Gate 3); R-XD-HASHEXT closed (his V2 answer); R-XD-HOTLOOP's owner P3; R-XD-PBON, R-XD-TWOSEL, R-XD-LIGHT, R-XD-BLINK,
R-XD-525, R-XD-HOTPLUG as before.

Gate 4 does not freeze, merge or deliver anything. Next: his freeze decision (Gate 5: the freeze document, check_xd_hunks.sh retired,
R0561's register row annotated, the merge to main under CONCURRENT_RELEASE_PROTOCOL rule 4).
