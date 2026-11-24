R0570 GATE 3 - THE MUTANTS M1-M21 AND THE PLANTED CHECK DEFECTS S1-S6 (spec 12.6, 12.5, 8.4, 12.10)
=================================================================================================

Command, under flock -x /home/francesco/aminds-build/.timing.lock, TMPDIR=/home/francesco/aminds-build/tmp:
  bash releases/R0570_External_Drives_Profile/tests/host/mutate_r0570.sh <work tree at c856156b>
Method: a scratch copy of src/machine, include, tools/refexport, tests and the two test directories outside every work tree; the twelve
machine units compiled once with -DAMINDS_EXT_DRIVES (-O2 -Wall -Wextra -Werror); per mutant ONE textual change of ONE unit (an anchor
found exactly once), that unit recompiled, test_xd_units relinked and run (timeout 900 s); KILLED = a non-zero exit. S1-S6 plant a
defect in a copy of the tree's text; the amended structure check must then FAIL. The unmutated copy is run first and must PASS.

Result: the unmutated copy PASSES (128 checks); 20 of 20 non-equivalent mutants KILLED; M7 declared EQUIVALENT and survives as declared
(a drive below the clock at a match is also below it at the recompute that ends the match, which refuses with the same status out of
enter_one_cck - the match's own refusal and the recompute's are redundant; both are in the ratified text, D4.7 "Every match and every
recompute REFUSES"); 6 of 6 planted defects caught.
M1-M3 are spec 12.6's three (the recompute dropped after a pins event, after an insert, after DRESB); M3 is killed only because the units'
DRESB is a bus entry testable alone (deviation V8 of the record: in the composed machine site B's recompute follows it).

History (recorded): the first run (stopped by PID) found test T1's unbounded loop (M15 hung to the timeout) and M8 not compiling; both
fixed (docs/gate3_record.md T1, T4); this is the second complete run, on the final code.

The output, verbatim:
  === R0570 mutate_r0570.sh (/home/francesco/aminds-build/r0570-gate0-wt; scratch /home/francesco/aminds-build/tmp/r0570_mutate) ===
    [PASS] the unmutated copy: test_xd_units PASSES (test_xd_units: 128 checks, 0 failed)
    [PASS] M1 KILLED (spec 12.6: the recompute dropped after a pins event): exit 1, 20 failing check(s), first:   [FAIL] DF1 is armed and the merged word follows it (the minimum of the attached drives' boundaries)
    [PASS] M2 KILLED (spec 12.6: the recompute dropped after an insert): exit 1, 1 failing check(s), first:   [FAIL] *** an insert with a stale drive schedule REFUSES (AM_ERROR_NOT_INITIALIZED): the recompute after an insert, propagated (12.6)
    [PASS] M3 KILLED (spec 12.6: the recompute dropped after DRESB): exit 1, 1 failing check(s), first:   [FAIL] *** after DRESB of the units, with no pins event behind it, the merged word is UINT64_MAX: the recompute is DRESB's own (D4.7)
    [PASS] M4 KILLED (the recompute dropped after an eject): exit 1, 1 failing check(s), first:   [FAIL] and so does an eject (the recompute after an eject)
    [PASS] M5 KILLED (the recompute dropped after the units' reset): exit 1, 2 failing check(s), first:   [FAIL] *** am_machine_reset: every motor off, every schedule disarmed, every unit's pins at its reset level, the merged word UINT64_MAX
    [PASS] M6 KILLED (B2-1: site A's loud path removed): exit 1, 2 failing check(s), first:   [FAIL] *** site A: the recompute refused, and the pins event set the merged word to the NEXT colour clock (its status is discarded by memo
    [INFO] M7 survives as expected - EQUIVALENT (D4.7: the match's own refusal removed - EQUIVALENT: a drive below the clock at a match is also below it at the recompute that ends the match, which refuses with the same status out of enter_one_cck)
    [PASS] M8 KILLED (D5: every serving drive delivers (M4 b, rejected)): exit 1, 2 failing check(s), first:   [FAIL] *** DF0 and DF1 both serving: every one of DF1's 7 boundaries is entered with deliver 0 and counted in twosel (M4 a's convention: t
    [PASS] M9 KILLED (D5.3: twosel not counted): exit 1, 2 failing check(s), first:   [FAIL] *** DF0 and DF1 both serving: every one of DF1's 7 boundaries is entered with deliver 0 and counted in twosel (M4 a's convention: t
    [PASS] M10 KILLED (D4.6: DF3's live SEL3* not read): exit 1, 3 failing check(s), first:   [FAIL] *** consequence (2): the run ended at DF3's next word boundary (at most 111 colour clocks after the rise) and was decoded
    [PASS] M11 KILLED (D4.6 / B2-2: no run end at a DF3 boundary with SEL3* high): exit 1, 2 failing check(s), first:   [FAIL] *** consequence (2): the run ended at DF3's next word boundary (at most 111 colour clocks after the rise) and was decoded
    [PASS] M12 KILLED (D4.3: the external identification not answered): exit 1, 7 failing check(s), first:   [FAIL] *** DF1 alone selected, motor off, empty, at cylinder 0: RDY* LOW (the identification, $FFFF FFFF after node0111's inversion [INF])
    [PASS] M13 KILLED (D4.4: the sense lines ANDed without the selects): exit 1, 5 failing check(s), first:   [FAIL] *** nothing selected: PA5..PA2 = 1111, every line at its pull-up (node01A9; ADR-0055 D2's row 2)
    [PASS] M14 KILLED (5.5b.3: pbon_sel3 counted without DF3): exit 1, 1 failing check(s), first:   [FAIL] *** without DF3 attached the counter does not move
    [PASS] M15 KILLED (D4.2: every drive latched on SEL0*): exit 1, 16 failing check(s), first:   [FAIL] *** SEL1* falling with MTRXD* low turns DF1's motor on, and ONLY DF1's
    [PASS] M16 KILLED (D4.5: the pins event told to DF0 only): exit 1, 23 failing check(s), first:   [FAIL] *** SEL1* falling with MTRXD* low turns DF1's motor on, and ONLY DF1's
    [PASS] M17 KILLED (D6.3: the unit not folded into the track-write stream): exit 1, 1 failing check(s), first:   [FAIL] *** DF1's stored word reaches the track-write stream as FNV(unit byte 1, word, value) (D6.3)
    [PASS] M18 KILLED (D7.2: the attached units not hashed): exit 1, 2 failing check(s), first:   [FAIL] the DF1 profile's hash differs from the DF0 profile's (DF1 is hashed)
    [PASS] M19 KILLED (D7.2 / C2-8: a unit's unit number not hashed): exit 1, 1 failing check(s), first:   [FAIL] *** the perturbation test (spec 8.4): each of the 24 hashed members of an attached unit, changed alone, and each of the three bus w
    [PASS] M20 KILLED (D5.2: the index pulse delivered with deliver 0): exit 1, 1 failing check(s), first:   [FAIL] *** deliver 0: no word reaches the data register, no index pulse reaches FLAG - and the rotation still advances
    [PASS] M21 KILLED (spec 2.3: ext_drives 4 admitted): exit 1, 1 failing check(s), first:   [FAIL] *** a profile with ext_drives 4 is REFUSED before the machine is touched (spec 2.3): no component initialised
    [PASS] S1: tests/check_drive_event_closure.sh FAILS on the planted defect (a second caller of the PBON counter): [FAIL] (6) R0570: the live SEL3* read in enter_one_cck: read 1, unit-3 guard 1, passed
    [PASS] S2: tests/check_hash_coverage.sh FAILS on the planted defect (am_drive_t.unit neither hashed nor excluded): [FAIL] (1) coverage:
    [PASS] S3: tests/check_disk_sense_structure.sh FAILS on the planted defect (the XD value not the bus's composition): [FAIL] (5) am_chipset_disk_sense's XD branch: #ifdef at '13', value = sense_bits at '' (0), #else at
    [PASS] S4: tests/check_component_observation.sh FAILS on the planted defect (the unit's xinserted set before the insert's success): [FAIL] (14) R9 (R0570): apply_unit_event's insert is not load_file, the unit's eject with xinserted cleared, the unit's insert of xspare, xi
    [PASS] S5: tests/check_bus_discipline.sh FAILS on the planted defect (the XD boundary call removed from enter_one_cck): [FAIL] (c) enter_one_cck's order is [am_chipset_tick( am_drive_word_boundary( am_bus_deliver_samples( am_bus_deliver_rows( AM_CHIPSET_AUD_OU
    [PASS] S6: tests/check_drive_event_closure.sh FAILS on the planted defect (DF3's live read removed): [FAIL] (6) R0570: the live SEL3* read in enter_one_cck: read 0, unit-3 guard 1, passed
  R0570 MUTANTS: PASS (the base passes, every mutant killed, every planted defect caught)
