# ADR-0095 - The unpaced image: capacity above real time, measured on the shipped machine with the governor's wait removed

Status: **FROZEN 2026-12-14 (R0589)** (his "a: congela e unisci (Recommended)"); previously RATIFIED by Francesco 2026-12-14, "a: ratifico (Recommended)" (revision 2), with Q1 "a: no, solo registrato (Recommended)" (K recorded, no bar), Q2 "a: solo l'attesa (Recommended)" (the tool removes ONLY the governor's wait) and Q3 "a: tre corse, una per titolo (Recommended)" (R0590's sitting: three U runs, State of the Art 270 s, Capricorn One 205 s, Workbench 1.3 200 s, built at R0590's commit after R0591); releases/R0589_Unpaced_Capacity/docs/gate1/risposte_ratifica.txt.
Number: 0095 is the next free (docs/adr ended at 0094 on main 2c89f06c; re-checked at placing, 2026-12-14).
Model: drafted on Sonnet 5.5 (Gate 1); Gate 2 blind on Opus 5.5 (PASS WITH CHANGES, F1-F22 applied, docs/gate2/review.txt, applied.txt); placed at Gate 3 by the gate-new-mechanism-implementation subagent on Opus 5.5 (his R0588 Q4 "a: Opus per il meccanismo nuovo (Recommended)"). No fallback observed.
Release: R0589 (releases/R0589_Unpaced_Capacity/), branch r0589-gate0. Specification: specs/unpaced_capacity.md revision 2 (cited "AU-n", "AT-n").
Placement: the text below "THE RATIFIED TEXT" is releases/R0589_Unpaced_Capacity/docs/gate1/adr_draft.txt revision 2 VERBATIM, its own header lines (which say PROPOSED / NOT RATIFIED, true when written) included as history. Section 0095.G3 at the end records what Gate 3 settled inside the ratified rules (the items the ADR deferred to Gate 3) and is not a change of them.


## THE RATIFIED TEXT (revision 2, verbatim)

ADR-0095 - The unpaced image: capacity above real time, measured on the shipped machine with the governor's wait removed (DRAFT, revision 2: the blind Gate 2's changes F1-F20 applied, docs/gate2/applied.txt)

Status: PROPOSED, a release-local draft (R0589 Gate 1, Sonnet 5.5, 2026-12-14; revision 2 after the blind Gate 2 on Opus, verdict PASS WITH CHANGES, docs/gate2/review.txt). NOT RATIFIED. It is placed in docs/adr/ at Gate 3 (R0566/R0567's practice for ADR-0088/0089) after
  a blind Gate 2 on Opus and his ratification. No src/ is written before both (Manifest 6.3; STATE_OF_THE_ART_MILESTONE_STATE.md, "Standing constraints").
Date: 2026-12-14 (revision 2: 2026-12-14).
Release: R0589 (the unpaced tool, clause K of State of the Art). Base: main 2c89f06c. Number: ADR-0095 is the next free (docs/adr ends at 0094; no remote branch carries a higher one).
Serves: Roadmap v2.4 section 9B State of the Art: "the machine's capacity above real time, unpaced, for the acceptance set"; ADR-0079 A-Q3 (c) (the unpaced harness, realised here as
  ONE arm); ADR-0083 D1.8 (the unpaced capacity is this milestone's, no bar).
Amends: nothing ratified. Annotates (at Gate 3, in place, text not removed): ADR-0079 A-Q3 (c) "realised by ADR-0095, one arm"; ADR-0083 D1.8 "read by ADR-0095"; ADR-0078's
  declared-text chain (one more layer) and tests/check_cores_default.sh CD7's exemption list (one more entry). Not amended: ADR-0072, ADR-0056, ADR-0084, ADR-0085.
Grades: [read] / [record] / [inferred] / [proposal] as in the research record (docs/gate0_research.txt, which this draft cites as G0 section n); every file:line is on main 2c89f06c.
His words that stand as premises (not reopened): Q3 "a: si', R0589 dopo la seduta (Recommended)" = "Solo la macchina consegnata, misurata a 1,8 GHz, con la frequenza scritta accanto ai
  numeri. E' cio' che chiede la Roadmap."; Q4 "a: Opus per il meccanismo nuovo (Recommended)" (R0588 docs/gate0/risposte.txt, copied in docs/gate0/risposte.txt).

CONTEXT
1. The shipped machine is paced by ONE decision: gov_field_at's busy-wait loop, main.c:1714-1732, whose exit test is `(int64_t)(now - deadline) >= 0` at :1730-1732 (G0 1.2). The loop's
   body (the audio producer's drain) runs at least once per field because the test follows it; a field that overran leaves after that one iteration (G0 1.5). Machine time is the cck
   count (Manifest 17.2): removing the wait changes how fast fields come, not what a step computes.
2. A paced run cannot show capacity: the governor holds ratio at 100. Where a title is not paced the ratio already is the capacity (ADR-0079 D7.5). On today's machine no unpaced
   image exists: gov_field_measure (main.c:1646) is the bring-up stage's variant, compiled out of every Kickstart image (:1638) (G0 1.6).
3. The Roadmap asks for the figure for State of the Art, Capricorn One and Workbench 1.3. Components on Cores could say only a floor (Capricorn One's heavy phase, 1.044, against the
   paced Reference at R0540) and "no figure" for the other two (COMPONENTS_ON_CORES_MILESTONE_STATE.md:414).
4. A new HAL mechanism at the governor is Manifest 6.3's case: this ADR, a blind Gate 2, his ratification, then code.

DECISIONS

D1 - The option. A build option AMINDS_UNPACED (macro AM_CORES_UNPACED, F6: the AM_CORES* name keeps main.c inside tests/r0542_frozen_view.py's mechanism (1), so no main.c declared
  layer is needed, as R0562's AM_CORES_C0P and R0568-R0578's AM_CORES_USB*; only the board CMakeLists takes a declared layer), OFF by default, never turned ON by a computed default, NOT a
  deny term of the cores, USB or drives defaults (the image is the shipped configuration plus the option). ONE closed-world refusal (F2, FATAL_ERROR naming R0589, one message naming the
  FIRST mismatch): AMINDS_UNPACED=ON is refused unless every option of the shipped configuration's computed chain has its shipped value - AMINDS_SMP_CORES, AMINDS_FLIP_CORE,
  AMINDS_FLIP_CUT, AMINDS_USB_HOST, AMINDS_USB_KBD, AMINDS_USB_PTR, AMINDS_USB_PAD, AMINDS_USB_PAD2, AMINDS_EXT_DRIVES, AMINDS_DISK_MENU, AMINDS_R0583_SIMD_NEON ON and AMINDS_KICKSTART_ROM
  set, the predicate S (_aminds_usb_default plus the chain, CMakeLists.txt:364-403) true, AMINDS_LAYOUT default, and AMINDS_BOARD_HASH, AMINDS_CORES_K (and _ALLP, _PROBE),
  AMINDS_CORES_FORCE_WAIT, AMINDS_CORE0_PROBE, AMINDS_USB_PROBE, AMINDS_FLIP_DIAG, AMINDS_FLIP_CAL, AMINDS_ENGINE_PROFILE, AMINDS_NO_MUSIC, AMINDS_SMP_BARRIER, AMINDS_SUBSTRATE_PROBE,
  AMINDS_VSYNC_ALIGN, AMINDS_VSYNC_PROBE, AMINDS_BRINGUP_STAGES OFF ("one instrument per image" is part of the condition; Gate 3 re-reads the matrix at the code commit and the rule stays
  "every option of the chain at its shipped value", so an option added later is covered). Also refused unless AMINDS_IMAGE_NAME matches ^r[0-9]{4}-u- and does not contain "shipped" (the name
  is embedded in the kernel, CMakeLists.txt:559-598, so this closes the cache door (i) and the renamed-copy door (ii) together) [proposal; R0562's refusals and ADR-0089 D2.2 are the
  pattern]. The image name is r0590-u-<title> (F15: the images are built at R0590's commit, D6). Its banner holds " unpaced=on" after " core0-probe=on" and before " disk-menu=on"
  (CMakeLists.txt:529-532's slot); the reader demands the FULL shipped banner token set plus unpaced=on. There is NO separate boot line (F14: the banner token and the delivery guard's
  strings carry the identity; one fewer src/hal line).

D2 - What is unpaced: the one decision, and nothing else. Under AM_CORES_UNPACED gov_field_at's loop (main.c:1714-1732) runs its body ONCE, reads cntpct (a volatile asm, kept so the ON path stays the overrun path; the value is discarded explicitly, because a set-but-unused `now` is a -Werror failure, CMakeLists.txt:49-53, F20) and leaves unconditionally. gov_deadline is
  still computed and the lead still sampled (their cost is the shipped machine's; G0 2 Q-U1 (vii)). Unchanged, by construction: the machine, Denise on core 1 and every wait the
  schedule already has (the queue-full wait is how a bound on core 1 shows in the ratio), the cut and the publication, the clean on core 2, the USB core, the disk and the drives,
  the audio producer and the elastic controller (which keep running; the ring drops and counts, am_audio_rpi4.c:436, so the output is wrong and is not a result of K), the status
  line's grammar, the boot, the governor's priming and its /KBRST re-anchor. Core 0 never waits for core 2 or the ring (G0 2 Q-U1 (i), (ii)); at a machine faster than the display
  cdrop/fdrop/frep rise and are READ AS CAPACITY FACTS, not defects (one stated bias: a dropped field skips one publication, a few tens of cycles, [inferred]).
  At the level of core 0's code path this is the SAME WORK AS AN OVERRUN PACED FIELD (the body once, a cntpct read, leave; the ON form is that path minus one compare and one taken branch); as a
  statement about the pipeline's state per field it is NOT: a paced machine enters each field with core 1 caught up (it idled in wfe during the wait), an unpaced one with whatever backlog it
  has (up to the 256-record queue, a full audio ring, often no free flip buffer). That IS the definition of the figure (F12): the SUSTAINED-OVERRUN THROUGHPUT OF THE SHIPPED PIPELINE =
  min(core 0, core 1, contention). This image cannot attribute it to core 0 or core 1 (the "cores:" block is printed only in the H, W and K images, guest.c:1388); full-queue waits are
  invisible in it. The reading says so. Rejected: removing the drain, the audio sink or the presentation (not the shipped machine; his R0588 Q3 "Solo la macchina consegnata"); a wait on the ring
  or on core 2 (a pacing); reuse of gov_field_measure (a stage function).

D3 - Determinism and the Oracle (the heart of the review; F1, F3). The wall-clock reads of the Kickstart image were re-derived by Gate 2 over every HAL unit (review section 2). The only
  ones reachable from inside am_machine_step are the cores schedule's deadline hooks: board_cores.c:24-46 bc_cntpct = am_cores_clock_t.now, called at src/machine/am_bus.c:2238, :2255, :2269 (every
  core-0 wait). Their effects are (i) a FATAL halt (AM_ERROR_WORKER_STALLED after 5,400,000 ticks = 100 ms with no progress, or 54,000 = 1 ms for the lock; board_cores.h:18-19) and (ii) the
  instrument words fqw_t / mw_t / ww_t / wait_max, which are hash-excluded (guest.c:1238-1240; ADR-0080 N9). Never a different machine value. Every other read decides something HAL-only or
  printing-only (the deadline, the lead sample, the card-stop durations whose only decision is gov_prime(), the PMU, the statistics). The removed test decides WHEN ks_field returns, not
  what a step computes. Claim, as it holds: GIVEN NO INPUT AND NO HALT, the unpaced image publishes at every barrier the same state as the paced image built from the same machine source.
  Three reasons: the step's inputs are the machine's state, the events handed over at boundaries (none, below) and the cores schedule's interleaving; the interleaving does not reach published
  state (ADR-0080 D9/D11, the host pthread proof runs the board's code); and it has been MEASURED on the board under adversarial interleavings - the W image adds an LFSR delay of up to 4,697
  ticks before each step call on core 1 at depth 32 and passed the board Oracle at epsilon = 0 over about 138,175 full-queue waits (state file, row R-FQ-BOARD).
  INPUT is a precondition, not a detail: arrival time feeds the machine in EVERY board image (events are handed to the models at the first field boundary after core 0 polls them, main.c:4194,
  :4225; kbd_input_poll every 32 steps through ks_drain, main.c:3347-3365), so which machine field receives an event depends on the wall clock, and unpacing changes that mapping as pacing
  jitter already does. Hence "no input" (D5) and the INPUT invalidity class (spec AU-5, defined on tokens this image prints). Idle traffic is a machine no-op, read at three places:
  AM_KBD_EV_STATUS is ignored (am_kbd_model.c:371-379); "btn 0" and "sw 0" while the button/switch is up change nothing (am_pointing_model.c:332-333); an ATTACHED status clears refused_make,
  which no idle state reads (am_input_port.c:97-107).
  The board Oracle is NOT offered on the unpaced image: the hash image H is refused with the flip core (refusal (16), CMakeLists.txt:841-842) and is not the shipped machine, and it is paced
  by the 115,200-baud UART (board_hash.c counts bh_drops; R0588's H run ended DAMAGED at field 14,126): an unpaced H would be neither the shipped machine nor a capacity. WHAT the existing
  board Oracle rows prove for the unpaced image (State of the Art 14,126 fields on 2026-12-14, Workbench 1.3 13,109 at R0584, King's Quest I 14,279 at R0586, Rainbow Islands 10,011 at R0585):
  the machine SOURCE, compiled by this toolchain with these flags, under the flip-off H configuration - the strength at which the project already lets an H Oracle stand for the shipped F image.
  They do NOT prove "the same machine code": under -flto (CMakeLists.txt:76) a change to gov_field_at can change inlining and layout across the program, so the ON binary is a different
  binary (R-UNP-LAYOUT). The identity proof of D6 proves the OFF images, not the ON image's code. To state where the two differ, a PC test (spec AT-2b) disassembles the ON and OFF ELFs,
  normalises addresses and LISTS the functions whose bodies differ (expected: only the function(s) containing gov_field_at's loop; any machine function that differs is reported, not
  failed, and stated in the reading). The twin witness (D3 (d)) is taken under his Q4 (a) at no extra boot: R0590's paced F run on State of the Art is of the same commit (D6), so the status
  tokens frame, pc, dmacon, bplcon0, color00, max_step_cck and the dsk block are compared at equal t (they are machine reads at a step boundary chosen by machine time, guest.c:1237, with
  color00 read after am_bus_cores_quiesce, guest.c:1241-1274; the hidden coupling is pinned by a check, F16). New register row R-UNP-ORACLE records that no hash stream is taken from the
  unpaced image and why.

D4 - The unit and the clock (F9, F10, F4, F11). The unit is the status window's own `ratio` (machine seconds per wall second x 100, integer, per 5 machine seconds; guest.c:1254-1275,
  ratio = round(100 * (d_cck / CCK_HZ_PAL) / (d_t / f)), CCK_HZ_PAL = 3,546,895, f = CNTFRQ_EL0 = 54 MHz): 130 = 1.30 times real time. No status token is added (his option, domande Q3 b, is
  dominated: the lead already carries microsecond wall information, A6). The reading, per title: all windows from t=5 and the headline over t >= 30: MEDIAN, MINIMUM, the WORST PHASE named
  from the data, and the RUN MEAN, exact: mean = T_machine / (T_machine - lead_final), from the governor's lead (lead = deadline - now = the machine seconds the run is ahead of the wall clock
  since the prime, main.c:1437-1446, :1697-1705; positive and growing while ratio > 100; microsecond exact, no integer rounding; int64 intermediate, the worst lead about 270 - 270/r s, safe).
  A card stop of 19,967 us or more calls gov_prime and resets the lead to about 0 (main.c:3394-3396, :3624-3626): the reader detects a fall of the lead while ratio > 100 and prints
  "re-anchored at t=..", it is not damage. The per-window consistency tolerance between lead and ratio is DERIVED, not calibrated: +-0.5 point of ratio rounding gives +-0.5 * 500 / ratio^2 s
  (14.8 ms at 130); window jitter +-|e| <= one maximum step (max_step_cck about 45,210 CCK = 12.7 ms); at most one field of misalignment between the aw and status windows,
  20 ms * (1 - 100/ratio) (4.6 ms at 130); about +-32 ms per window at 130 (spec AU-7).
  Resolution: the integer rounding is +-0.5 point at every ratio (+-0.50 % relative at 1.00, +-0.38 % at 1.30); nothing changes at any threshold. What is coarse near 1.0 is the MARGIN above
  real time (capacity 1.03 is "3 +- 0.5 points", a 17 % relative error on the margin); the run mean from the lead is the exact figure.
  The clock witness: pmu `cyc` (guest.c:1351-1368; core 0's PMCCNTR delta) and CLOCK = cyc x ratio / 500 per second, expected about 1.8e9. Derived: the true clock is cyc * ratio_exact /
  (100 * (5 + e)); the formula sets e = 0 and ratio_exact = ratio, so its relative error is at most |e|/5 + 0.5/ratio = 0.25 % + 0.38 % at 130, 0.25 % + 0.50 % at 100: UNDER 0.8 %, about +-14
  MHz at 1.8 GHz; the reader PRINTS this bound beside CLOCK. A CLOCK under 1.65 GHz (the midpoint of 1.5 and 1.8, R0588's F reader's 8.25e9 / 5 s) makes the capture BOOST-REFUSED
  (repeated). THROTTLED, one rule, written in both texts: ANY throttled word != 0 anywhere in a capture makes it INVALID THROTTLED and the capture is repeated (as R0588's F reader and
  R-FLIP-POWER; the token is the full 32-bit firmware word, main.c:2836-2847, whose bits 17-19 are "has occurred since boot" and stay set, main.c:805-806, so a per-window exclusion would be
  wrong). THERMAL: the unpaced image draws MORE SoC power than the paced one (core 1 loses its per-field wfe idle, smp_den_worker.S:51, and runs continuously) at 1.8 GHz under arm_boost;
  throttled and temp_mC are read, and a throttle event is R-FLIP-POWER's trigger and is named so in the reading. The clock is written beside every figure (his Q3). The F reader's absolute
  rule (read_f_sota_r0588.py:45, cyc >= 8.25e9) is NOT valid on an unpaced capture and is embedded in the K reader only as the CONTRAST case of its test (F17). The "clock-free cost cyc/5"
  of revision 1 is DROPPED (it is CLOCK x 100 / ratio, the ratio restated; memory stalls do not scale with the clock and it counts core 0's spin in the full-queue wait); if printed at all it
  is labelled "core-0 cycles per machine second at <CLOCK>; not comparable across clocks". The reading prints the cdrop share, temp_mC, throttled, and names a FATAL by its wait
  ("FATAL wait=<name>", F12: a FATAL with wait=fq would be the first board event at the shipped depth 256 and fires R-FQ-BOARD). No speedup against the Reference is printed (one arm).

D5 - What each title runs, and with what input. No input at all (precondition of D3). [BI] lines exist only in the hash image (kbd_input.c:184-215, am_input_record.c:145), so INPUT is defined on the tokens THIS image prints (F1): the kb:/pt:/pd:/px: counters of the USB status block (usb_boot.c:1357-1449: for example kbwr, wr/rd, pt rep, pd rep, px walk, kbd_present); any increase of a counter that carries machine-bound events, first window to last, beyond the idle pattern, is INPUT. The idle pattern is calibrated on a committed paced capture taken with no input (R0588's r0588_f_sota.log) and stated BEFORE any unpaced capture is read. State of the Art from power-on
  to a window at t >= 270 (past field 12,770 + 250); Capricorn One to a window at t >= 205 (the heavy phase t = 185-200); Workbench 1.3, idle at the desktop, to a window at t >= 200.
  The stop is machine time, not wall time. [G0 2 Q-U5; the stops are ADR-0083 D1.3's and R0588's reader rule.]

D6 - Guards that keep it out of the shipped image (the point of the ADR; F2, F5, F7, F8, F19). WHY: the unpaced image deliberately breaks Manifest 4.5.1 (50 Hz pacing is a requirement of
  Historical Fidelity), so it is an INSTRUMENT BY CONSTRUCTION and must never ship; the guards protect Historical Fidelity (7.3 item 1), not convenience. The option is experimental code
  isolated under Manifest 7.6 in production source under a macro, the R0562 and R0567 precedent. Four doors can carry it into a shipped image: (i) a build directory whose cache holds ON;
  (ii) a U kernel copied under a shipped name; (iii) a source edit outside the #ifdef; (iv) a recipe that turns it on. Witnesses: (1) the cache, the banner and the NAME RULE of D1: the shipped
  configuration has AMINDS_UNPACED:BOOL=OFF and no "unpaced=on", read by the identity script on the images it builds, and the configure refuses a shipped-looking name (doors i, ii);
  (2) BYTE IDENTITY: with the option OFF every current image's kernel8.img and ELF are cmp-identical between the base and the code commit under a fixed SOURCE_DATE_EPOCH (R0576's
  build_identity shape; the edit is under #ifdef AM_CORES_UNPACED so the preprocessor erases it; no __LINE__, __FILE__ or __COUNTER__ exists in main.c or the rpi4 headers and the build has no
  -g, so both files can be cmp-identical as at R0562, R0567, R0576; doors iii, iv). The proof is built UNDER ONE IMAGE NAME and reproduces the recorded sha256 of THE SHIPPED IMAGE OF THE
  COMMIT IT IS BUILT AT, read from the state file at the time - this ADR names NO fixed shipped file (F5; R0591 lands before R0590). (3) THE DELIVERY GUARD
  check_not_shipped_r0589.sh <kernel> (`strings` finds no "unpaced=on"), made a STANDING constraint (F7): STATE_OF_THE_ART_MILESTONE_STATE.md records "every freeze that delivers a *-shipped
  image runs check_not_shipped_r0589.sh on it and records the line"; the identity script runs it on the F image it builds; register row R-UNP-DELIVERY, trigger "a shipped delivery
  without the guard's line". With the name rule it is belt and braces rather than the only lock on door (ii). THE U IMAGES ARE BUILT AT THE SAME COMMIT AS R0590's F AND H IMAGES, and
  the reading prints the build commit beside CLOCK (F5): K is the capacity of that machine. The chain: a pinned declared patch of the board CMakeLists as the next layer of
  tests/r0542_frozen_view.py (the board CMakeLists ONLY; the number is the next on main at Gate 3); the CD7 exemption "an instrument ADDED to the shipped configuration, not a deny term" with
  the reason, in tests/check_cores_default.sh (and the layer's CD1 pin); a standing structure check with --selftest mutants (R0562's P1-P9 shape); the objdump check (spec AT-2: located by a
  property that survives LTO inlining). The layout of the unpaced binary is not the shipped binary's (R0460's 6.3 % is ONE title's spread across builds of the same source), so its
  figure is the capacity OF THIS BINARY: register row R-UNP-LAYOUT and the reading's sentence (F8): "capacity of this binary (commit, name); the shipped binary's may differ by up to the
  layout lottery (R0460: 6.3 % on one title), not necessarily the same on every title; differences between titles are this binary's". The shipped image's capacity is NOT claimed, nor any
  extrapolation to 1.5 GHz, nor any speedup against the Reference.

D7 - What the acceptance reads. K is RECORDED: the three tables of D4 per title with the sentence "capacity of this binary (commit, name) at <CLOCK> GHz (+-0.8 %), no bar" (ADR-0083 D1.8), the run mean exact from the lead, and the statement that the figure is the shipped pipeline's sustained-overrun throughput which this image cannot attribute to core 0 or core 1 (F12). If he sets a bar (his Q1 c) it must carry a stated margin for the layout lottery (bar + 6.3 %) or be a bar on this binary only, said so: a pass or fail on the U binary does not certify the shipped binary. If he sets a bar
  later it is his number and an amendment of this ADR at R0590; the draft recommends none now (a bar before the numbers is a guess, ADR-0079 Alternatives 10).

D8 - The tests, before the code (Gate 3's first act; all on the PC): the structure check, the identity proof, the objdump checks (AT-2, AT-2b), the reader with its injector (every foreseen
  failure injected and shown distinguishable: SHORT, WEDGE (status lines stop with no FATAL, read as "SHORT plus no line after t=.."), DAMAGED, WRONG-IMAGE, BOOST-REFUSED normalised, THROTTLED
  (both the current and the sticky bits), INPUT (on the usb counters), FATAL, FATAL wait=fq, RE-ANCHOR, the inverse CLOCK, a banner missing a shipped token; and a synthetic capture at ratio
  130 with cyc 6.92e9 that must read CLOCK 1.8 and PASS where the F reader's absolute rule, EMBEDDED in the K reader as the contrast, would refuse it), the pins of KS_STATUS_CCK and the ratio
  expression by text (F16), the FP/SIMD scan (R-FLIP-SCAN, ADR-0078) on the unpaced ELF, the declared layer and CD1/CD7. No board run is a test of this release; the board reading is R0590's
  (his time; Bare-Metal Target Validation is his alone). R0590's run sheet puts the U rows AFTER the F and H rows, and a U failure returns R0589 to Gate 3 without voiding F or H (F21).

ALTERNATIVES (considered, not recommended)
 A1. Two arms, the Frozen Reference too (his Q3 b): needs R-REF-IMG-SIZE decided (the Reference's board image does not build: main.c:195 asserts the Reference's sizeof), the corrected
     Reference built as base plus patches (ADR-0023 A1) and two purpose-built images; the Roadmap asks for one machine's capacity; ADR-0083 D1.8 judges nothing. His Q3 chose one arm.
 A2. An estimate from the paced machine's slack (R0558's pace-wait counts, R0562's core-0 probe [C0P_PACE]): a bound on core 0 only, not an unpaced figure (his Q3 c): not chosen.
 A3. Unpace the hash image H and read an Oracle with it: refused by D3 (not the shipped machine; the UART binds).
 A4. Remove more (the audio drain, the presentation) to measure the machine alone: the figure would not be the shipped machine's; it would be a number nobody can ship.
 A5. A runtime switch (a config.txt key) instead of a build option: puts the mechanism in the shipped image, which his standing constraint forbids ("It never enters the shipped image").
 A6. An exact wall_us token in the status line: an edit to guest.c under the macro and a re-pinned grammar. DOMINATED (F10): the governor's lead already gives the run's mean capacity
     exactly, T_machine / (T_machine - lead_final), with no new token.
 A7. The lead-based exact capacity as the ONLY figure: kept as the run mean beside the median and minimum, not alone (the per-window ratio is what names a worst phase).

CONSEQUENCES
 + K gets a figure on the shipped machine at the shipped clock; the milestone can close.
 + The shipped image is provably unchanged (identity) and carries no trace of the option.
 - A new option, one conditional in main.c, one CMake block: small, and the precedents' guards add their cost (tests and layers) rather than risk.
 - The figure is of an image whose layout differs from the shipped one (R-UNP-LAYOUT); the audio of the run is garbage; the margin above real time near 1.0 is coarse (the run mean is exact).
 - One more option in a matrix of about 30, one more refusal block, one more declared layer (CMakeLists only), and the delivery guard is a recurring obligation (R-UNP-DELIVERY).
 - No hash stream from the unpaced image (R-UNP-ORACLE).

REGISTER ROWS (proposed, opened at ratification)
 R-UNP-LAYOUT  the unpaced binary's layout is not the shipped binary's; K's figure is the capacity of that binary; closes: never (a stated limit) or when a layout-stable method exists.
 R-UNP-ORACLE  no hash stream is taken from the unpaced image (UART bound, flip core off in H); the evidence is structure + existing rows + the ON/OFF function diff + the W image's board
               Oracle under random delays + the twin witness. In U runs R-QUEUE-WAIT-READING's trigger ("a full-queue wait on any title") is UNOBSERVABLE, and a FATAL wait=fq fires R-FQ-BOARD.
 R-UNP-REFARM  the Reference arm was not built (his Q3 a); R-REF-IMG-SIZE stays in the Reference's residual register, unchanged.
 R-UNP-READER  the F reader's absolute cyc rule does not apply at ratio != 100; the K reader's normalised rule is the standing one; the F reader is annotated only once it is on main.
 R-UNP-DELIVERY  every shipped delivery runs check_not_shipped_r0589.sh; trigger "a shipped delivery without the guard's line".

MODEL AND REVIEW (his Q4 a): this draft on Sonnet; Gate 2 BLIND on Opus (done: PASS WITH CHANGES, F1-F22; no change to D2 or to the architecture, so a second Opus pass is not needed and the
 coordinator checks the application against the list, docs/gate2/applied.txt); Gate 3 on Opus; Gates 4 and 5 on Sonnet. Gate 3 annotates ADR-0079 A-Q3 (c), ADR-0083 D1.8 and STATE_OF_THE_ART_MILESTONE_STATE.md (the standing delivery guard).


## 0095.G3 Gate 3 placement notes (2026-12-14, Opus 5.5) - what the ADR deferred to Gate 3, settled inside its rules

G3.1 (F1) THE COUNTERS THAT DEFINE INPUT. Calibrated on R0588's no-input F capture of State of the Art (the NUL-stripped copy of logs/r0588_f_sota.log, committed as
  releases/R0589_Unpaced_Capacity/tests/target/fixtures/r0588_f_sota_capture.txt, sha256 e88b7bfc...057a; 55 windows t=5..275). INPUT (each constant over the whole no-input capture; any
  increase first window to last is INPUT): kb.rep, kb.edge, kb.fr, kb.mnt, pt.rep, pt.fr, pt.mnt, pd.chg, pd.mnt, px.mnt, px.p2on, px.p2off, px.p2sw, aw.kbd_host, aw.dm_opens. THE IDLE PATTERN
  (each grows with wall time and is a machine no-op, D3's three places): usb.ev, usb.polls, usb.x, kb.kbwr, kb.wr, kb.rd, pt.floor, pt.stat, pd.rep, aw.kbd_packets, aw.wire_rd. One stated limit:
  an event before the first window cannot be told from a device's own mount-time report; a non-zero first window is printed as a NOTE, not judged. The reader's --calibrate prints the pattern
  and its --selftest re-reads it from the committed capture.
G3.2 (F2) THE CLOSED WORLD, RE-READ AT THE CODE COMMIT. The matrix differs from the draft's list in three ways, all within D1's rule "every option of the chain at its shipped value":
  AMINDS_FLIP_DIAG no longer exists (removed at R0546's freeze), so it is not named; AMINDS_SMP (ON), AMINDS_SMP_FAULT_TEST (OFF), AMINDS_VSYNC_LEAD_US ("0") and AMINDS_SUBSTRATE_PROBE_SKIP
  (empty) are inputs of the chain the draft did not list, and are named; "AMINDS_R0583_SIMD_NEON" is the variable R0583_SIMD_NEON (computed from the input AMINDS_SIMD_NEON). The computed
  defaults themselves (_aminds_cores_default, _aminds_flip_default, _aminds_flip_cut_default, _aminds_menu_default, _aminds_usb_default and its chain, _aminds_xd_default) are read too, each
  required ON, which makes "an option added later is covered" true by construction for any deny term of any of them. The refusal sits right after the board-hash option (the last input
  declared), so it names the first mismatch before any older refusal reads the combination; where an older refusal reads it first (R0535's substrate probe with AMINDS_SMP, R0449's engine
  profile with the ROM) the combination is refused there. The name rule's "does not contain shipped" is read case-folded. check_r0589_structure.py U6 holds the lists closed against the
  file's AMINDS_* inputs; U2 configures 32 mismatches and 5 names.
G3.3 (F6) main.c takes no declared layer: its one edit is `#ifdef AM_CORES_UNPACED` ... `#else` (the base's exit test) ... `#endif`, which the frozen view's mechanism (1) resolves OFF
  (check_r0589_structure.py U4). The board CMakeLists takes the TWENTY-EIGHTH layer (R0589_DECLARED in tests/r0542_frozen_view.py, the very first to come off; recut_declared_r0589.sh). Two
  readers that resolve only their own blocks (R0567's check_usbp_structure.sh (a), R0568's check_usbh_structure.sh (a)) were amended by name to resolve AM_CORES_UNPACED in main.c as they
  resolve AM_CORES_USB_KBD (R0573's precedent).
G3.4 (F7) THE STANDING DELIVERY GUARD: its text for the state file is releases/R0589_Unpaced_Capacity/docs/gate3/state_file_guard_line.txt (the coordinator writes it to main).
G3.5 (F20) the cntpct read is kept as the volatile asm and its value discarded by `(void)now;`; AT-2 locates the wait in the ELF by the drain call it makes (it is inlined into
  ks_field under LTO) and by its compare windows (`mrs Xa, cntpct_el0; cmp Xa, Xb; b.cond`), check_elf_r0589.py.
G3.6 ONE ITEM CARRIED TO HIM, NOT DECIDED HERE: the K reader adds one INVALID class the ADR does not list, NO-FLIP (a status line saying "flip: refused" or "flip: torn": the flip core is not
  running, so the pipeline is not the shipped one), as R0588's F reader has it. It can only make a capture be repeated, never change a figure; whether it stands is his word. ACCEPTED by his D2 "a: tienilo (Recommended)", 2026-12-14 (Gate 5): NO-FLIP stays.
