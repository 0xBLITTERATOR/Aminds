R0570 GATE 3 - test_xd_units (aminds_machine_xd), the code commit c856156b's tree, one run

R0570 test_xd_units - DF1-DF3 as machine profiles (ADR-0091; aminds_machine_xd)
(a) the profile and the wiring (ADR-0091 D2, D4.1-D4.2)
  [PASS] *** the four PAL objects carry 0, 1, 2, 3 external drives and NTSC 0 (his M3 a; D2.2)
  [PASS] each external-drive object is PAL
  [PASS] *** a profile with ext_drives 4 is REFUSED before the machine is touched (spec 2.3): no component initialised
  [PASS] the DF0 profile composes
  [PASS] on the DF0 profile no external drive is wired; DF0 is
  [PASS] the merged word is UINT64_MAX with every motor off; both counters are zero
  [PASS] *** every unit is initialised whether or not it is attached: its own select bit ($10/$20/$40), external, its unit number, its pins at the reset level $87 | select, power-up posture (spec 3.2, 4.1)
  [PASS] *** every unit is initialised whether or not it is attached: its own select bit ($10/$20/$40), external, its unit number, its pins at the reset level $87 | select, power-up posture (spec 3.2, 4.1)
  [PASS] *** every unit is initialised whether or not it is attached: its own select bit ($10/$20/$40), external, its unit number, its pins at the reset level $87 | select, power-up posture (spec 3.2, 4.1)
  [PASS] DF0 keeps SEL0* ($08), is not external, unit 0, its pins $8F as before
  [PASS] the DF1 profile composes
  [PASS] DF1 alone is wired
  [PASS] the DF1-DF2 profile composes
  [PASS] DF1 and DF2 are wired, consecutive from DF1
  [PASS] the DF1-DF3 profile composes
  [PASS] DF1-DF3 are wired; the machine records the profile object
  [PASS] unit 4 does not exist
  [PASS] the DF1 profile again
  [PASS] *** a unit above the profile's ext_drives is AM_ERROR_INVALID_ARGUMENT (medium_id: 0) (spec 9.1)
(b) each drive latches MTRXD* at its OWN select's fall (Table 8-5: "Each drive will latch the motor signal at the time its select signal turns on")
  [PASS] a DF1-DF3 machine
  [PASS] pulling MTRXD* low with nothing selected turns no motor on
  [PASS] *** SEL1* falling with MTRXD* low turns DF1's motor on, and ONLY DF1's
  [PASS] DF1 is armed and the merged word follows it (the minimum of the attached drives' boundaries)
  [PASS] *** deselected, DF1 REMEMBERS its motor (Table 8-5: "The drive will 'remember' the state of its motor")
  [PASS] *** MTRXD* moving low while DF2 is already selected does nothing: only the fall of DF2's own select clocks its latch
  [PASS] SEL3* falling with MTRXD* low turns DF3's on; DF1 still remembers its own
  [PASS] *** SEL1* falling with MTRXD* HIGH turns DF1 off and disarms it (I-1); DF3 keeps spinning
  [PASS] *** a step pulse with SEL1* low steps DF1 alone: "a quick pulse" on DSKSTEP* moves the SELECTED drive's head (Table 8-5)
(c) the sense lines composed in the bus (ADR-0091 D4.4, ADR-0055 A2): the AND of the selected attached drives
  [PASS] a DF1-DF3 machine, every drive empty, motor off, at cylinder 0
  [PASS] *** nothing selected: PA5..PA2 = 1111, every line at its pull-up (node01A9; ADR-0055 D2's row 2)
  [PASS] *** DF1 alone selected, motor off, empty, at cylinder 0: RDY* LOW (the identification, $FFFF FFFF after node0111's inversion [INF]), TK0* low, CHNG* low (set at power-up, node01AA), WPRO* high - PA5..PA2 = 0010
  [PASS] DF0 alone selected: its own answer, RDY* high with the motor off (C-DK2 unchanged) - 1010
  [PASS] *** DF0 and DF1 selected together: the AND of 1010 and 0010 = 0010 [INF: two open collectors on one line]
  [PASS] DF3 alone: the same identification answer on SEL3*
  [PASS] a DF1 machine
  [PASS] *** SEL2* low on a DF1 profile selects NOTHING: DF2 is not attached, the lines stay at their pull-ups
  [PASS] the DF0 profile
  [PASS] on the DF0 profile SEL1* selects nothing (ADR-0055 D1 (i) for the reference profile)
  [PASS] and SEL0* selects DF0 exactly as before
  [PASS] a bench bus with no drive
  [PASS] *** the bench bus, SEL0* at its pull-up: $3C
  [PASS] *** the bench bus, SEL0* low: $38 (ADR-0055 D2's ratified row)
  [PASS] the bench bus, SEL1* low: $3C (no drive attached on it)
  [PASS] a NULL bus: $38, the function's stated total answer
  [PASS] the bench bus's pins event: AM_OK, nothing scheduled
(d) the identification, node01AB's 32 iterations, node0111's inversion (ADR-0091 D4.3 [INF], Context 3)
  [PASS] a DF1-DF3 machine
  [PASS] *** an attached external drive identifies as $FFFF FFFF, "Amiga standard" (node0111's table)
  [PASS] and the sequence leaves its motor latch off (step 5 latched MTRXD* high)
  [PASS] *** an attached external drive identifies as $FFFF FFFF, "Amiga standard" (node0111's table)
  [PASS] and the sequence leaves its motor latch off (step 5 latched MTRXD* high)
  [PASS] *** an attached external drive identifies as $FFFF FFFF, "Amiga standard" (node0111's table)
  [PASS] and the sequence leaves its motor latch off (step 5 latched MTRXD* high)
  [PASS] a DF1 machine
  [PASS] DF1 identifies as $FFFF FFFF
  [PASS] *** the unattached lines decode as $0000 0000, "no drive present": RDY* at its pull-up on all 32 iterations
  [PASS] the DF0 profile
  [PASS] on the DF0 profile every external line decodes as no drive present - the run byte-identical to today's (ADR-0055 D2's B-1)
  [PASS] DF0 presents RDY* high with the motor off (C-DK2, unchanged): $0000 0000
(e) reset and DRESB stop every drive (Table 8-5: "All drive motors turn off after system reset"; node01AA DRESB-)
  [PASS] a DF1-DF3 machine
  [PASS] precondition: all four motors on
  [PASS] am_machine_reset
  [PASS] *** am_machine_reset: every motor off, every schedule disarmed, every unit's pins at its reset level, the merged word UINT64_MAX
  [PASS] precondition: the four spin again and the merged word is armed
  [PASS] the guest executes RESET
  [PASS] *** the RESET instruction: DRESB stops every drive's motor, the CIA reset raises every select (site B tells every drive), the merged word UINT64_MAX
  [PASS] precondition: DF1-DF3 spin, the merged word their earliest
  [PASS] am_bus_drive_units_dresb alone
  [PASS] *** after DRESB of the units, with no pins event behind it, the merged word is UINT64_MAX: the recompute is DRESB's own (D4.7)
  [PASS] and after the units' reset alone the merged word is UINT64_MAX too
(f) the merged word: the minimum at every event, no lost boundary, every refusal loud (ADR-0091 D4.7; spec 6, 12.6)
  [PASS] a DF1 machine
  [PASS] *** right after the PRB write that armed DF1, the merged word is DF1's boundary: the pins event recomputes it
  [PASS] *** with no further event, DF1's boundaries are served (its word advances by at least 3 in 3 x 112 + 5 colour clocks): no lost boundary (12.6, the recompute after a pins event)
  [PASS] after each match the word is recomputed to DF1's next boundary
  [PASS] DF0 and DF1 spin: the merged word is the earlier of the two
  [PASS] *** over 10 x 112 colour clocks each drive's word advances by exactly 10: both schedules are served from the one word
  [PASS] *** an insert with a stale drive schedule REFUSES (AM_ERROR_NOT_INITIALIZED): the recompute after an insert, propagated (12.6)
  [PASS] and so does an eject (the recompute after an eject)
  [PASS] the schedule repaired, the recompute passes
  [PASS] *** a match that finds an attached drive whose boundary is BELOW the clock refuses, out of enter_one_cck, as the drive's own refusal (I-1) does (D4.7)
  [PASS] a fresh DF1 machine
  [PASS] *** site A: the recompute refused, and the pins event set the merged word to the NEXT colour clock (its status is discarded by memory, so the refusal must be made loud another way)
  [PASS] *** and the refusal SURFACES from enter_one_cck within one colour clock (12.6, review B2-1)
(g) two drives selected: the lowest-numbered serving drive delivers, twosel, writes not suppressed (ADR-0091 D5; spec 7)
  [PASS] a DF1 machine
  [PASS] a diskette in DF1
  [PASS] precondition: DF1 spins, its next boundary within one word
  [PASS] a serving DF1 boundary entered with deliver 0
  [PASS] *** deliver 0: no word reaches the data register, no index pulse reaches FLAG - and the rotation still advances
  [PASS] the same with deliver 1
  [PASS] *** deliver 1: the word under the head reaches the data register and word 0's index pulse reaches FLAG
  [PASS] a fresh DF1 machine
  [PASS] diskettes in DF0 and DF1
  [PASS] *** DF0 spinning but DESELECTED is not serving: DF1 alone delivers, twosel does not move (review C2-3)
  [PASS] *** DF0 and DF1 both serving: every one of DF1's 7 boundaries is entered with deliver 0 and counted in twosel (M4 a's convention: the lowest-numbered serving drive delivers)
  [PASS] *** a write with both serving is stored by BOTH drives: suppression is about reads alone
  [PASS] twosel SATURATES at UINT32_MAX (as bad_sectors does; review N-7)
(h) D-PBON (b): a SEL3* edge made by CIA-B timer A alone is not a drive event; DF3 reads its select live at its boundaries (ADR-0091 D4.6; spec 5.5b)
  [PASS] a DF1-DF3 machine
  [PASS] precondition: timer A has driven SEL3* LOW with no PRB write, and DF3's stored select still reads high
  [PASS] *** the timer-made fall latched NOTHING: it is not a drive event (the convention [CONV])
  [PASS] *** consequence (1): the fall is latched LATE, at the next PRB write, on MTRXD* as it is then (low: the motor on)
  [PASS] a fresh DF1-DF3 machine
  [PASS] precondition: a timer-made fall pending, DF3's motor off
  [PASS] the guest executes RESET (the CIA reset clears CRA: PBON off, SEL3* at its pull-up)
  [PASS] *** consequence (1): a fall pending at a RESET is LOST - DF3's motor did not change
  [PASS] a fresh DF1-DF3 machine
  [PASS] precondition: the timer raised SEL3* and lowered it again
  [PASS] *** consequence (1): a fall that follows a timer-made rise is LOST - DF3's motor unchanged
  [PASS] a fresh DF1-DF3 machine
  [PASS] a diskette in DF3
  [PASS] precondition: DF3, selected by PRB, has an open written run
  [PASS] *** the timer raised SEL3* and the run is NOT ended at the rise itself (no event)
  [PASS] *** consequence (2): the run ended at DF3's next word boundary (at most 111 colour clocks after the rise) and was decoded
  [PASS] *** reselected by the timer inside the same write, DF3 opened a SECOND run at the word it resumed on: the gap is never decoded as written (review B2-2)
  [PASS] a fresh DF1-DF3 machine
  [PASS] a diskette in DF3
  [PASS] deselected (PRB and live), DF3 stores nothing
  [PASS] *** with SEL3* held LOW by timer A, DF3's work gate opens on the live select (its stored select still says high): it stores
  [PASS] a fresh DF1-DF3 machine
  [PASS] *** pbon_sel3 counts every CIA-B CRA write with PBON set while DF3 is attached (2 of 3 writes)
  [PASS] a CRB write (PB7's timer) and a CIA-A CRA write (the parallel port's PB6) do not count
  [PASS] pbon_sel3 SATURATES at UINT32_MAX
  [PASS] a DF1-DF2 machine (no DF3)
  [PASS] *** without DF3 attached the counter does not move
(i) the hash: nothing added with no external drive attached; every hashed member of an attached unit reaches it; the unit folded first (ADR-0091 D7; spec 8)
  [PASS] the DF0 profile's barrier hash after one line
  [PASS] *** on the DF0 profile no member of the UNATTACHED units and none of the three bus words enters the hash (D7.1: every group computed as today)
  [PASS] the DF1 profile's hash differs from the DF0 profile's (DF1 is hashed)
  [PASS] *** the perturbation test (spec 8.4): each of the 24 hashed members of an attached unit, changed alone, and each of the three bus words, changes the barrier hash
  [PASS] *** DF1's stored word reaches the track-write stream as FNV(unit byte 1, word, value) (D6.3)
  [PASS] *** DF0's stored word folds exactly as R0521's tap does: (word, value), no unit byte

test_xd_units: 128 checks, 0 failed
