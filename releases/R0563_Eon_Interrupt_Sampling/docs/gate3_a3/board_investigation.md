R0563 Gate 3 on A3 - board investigation: why rule L fails on Spooky Town at t = 10 and t = 120
================================================================================================

Date: 2026-11-21. Model in force: Fable 5.2 (claude-fable-5-2), the gate-deep-investigation subagent; no fallback observed.
Bounds: host only. Nothing was run on the board. No file under src/, reference/ or any committed file was edited. Tools, scratch
trees and builds: /home/francesco/aminds-build/r0563-a3-invest/ (not committed). The ROM and the ADF were read in place.
[2026-11-21, after the blind Gate 2 review of D-A3.8 (gate2_d_a3_8_blind_review_1.txt, C-7): this line said "This file is not
committed (the main session's)" and placed the evidence only in the scratch directory; the file was committed (87726097), and the
outputs quoted here (every "evidence/..." below) are now committed in docs/gate3_a3/evidence/investigation/, with a SHA256SUMS.txt,
copied unchanged from /home/francesco/aminds-build/r0563-a3-invest/evidence/; checked before committing: counts, hashes, figures from
the board's status lines and disassembly of the project's own code, no ROM or ADF bytes, no pixels. Fixed, not worked around.]

Sources: the four board captures in logs/ (r0563_c1_f_spooky.log = A3; stack_c2_f_spooky.log = A2 + R0564; r0564_c1_f_spooky.log
and r0564_c4_f_spooky_menu.log = the base, R0564 shipped, two boots; t10b_f1_spooky.log = R0559 F1), the two core-0 probe
captures (r0564_c2_p_spooky.log, stack_c3_p_spooky.log), the board ELFs of those images, and host runs of the base (b44ecff7) and
A3 (baa3af27). The Manifest's primary sources (AHRM, RKRM, M68000 PRM) are silent here: the question is the host processor's
behaviour, not the Amiga's. Everything about the Cortex-A72's internals below is therefore a HYPOTHESIS unless a counter the
board printed supports it.


1. CONCLUSION

(a) The emulated workload does NOT grow under CC-41 in these windows. Established on the host (section 3): in the 79 late fields
    (314-392) the base and A3 execute the same 68000 instructions at the same colour clocks in every field, take the same
    interrupts, and differ by 2 steps in 3,616,551. Hypothesis 2 of the brief is refuted.

(b) A3 is slower than the base on core 0 in almost every window of the title, not only at t = 10 and t = 120. In 57 of the 59
    windows where every boot had slack, A3's slowest field takes longer than the base's: median +264 us (+1.5 %); A2 +415 us
    (+2.5 %). The same base image booted twice differs by a median of 3 us. t = 10 and t = 120 are simply the two places where
    the base has no slack for about 79 consecutive fields, so a per-field loss adds up instead of being absorbed by the wait.
    A3 does this with the same number of instructions as the base (median -0.06 % per window). It is a loss of speed per
    instruction, which the host cannot see.

(c) What differs in the board image, found here: in A2 and in A3 the per-colour-clock function (enter_one_cck.part.0, the
    chipset tick) has the base's instruction COUNT (2,796) but not the base's CODE. Between about 260 and 460 instructions
    (two alignments of the same comparison) lie in regions the compiler shaped or placed differently, among them the audio arc path that runs on every colour clock in the period-1
    fields. Gate 3's criterion C-6 compared counts and passed.
    The cause is one source edit that has nothing to do with the tick: A2 split derive_ipl into ipl_level_of plus a wrapper.
    Shown in both directions on the board compiler:
      - A3 with the base's derive_ipl text restored: the per-CCK function has the base's structure again (scratch variant V2a);
      - the base with only that split applied and nothing else of R0563: the per-CCK function changes shape (variant V0r).

(d) Across every F image sat on Spooky Town since R0559, the shape of that one function matches the t = 10 reading:
      R0559 F1 and R0564 (two boots): same structure, placed 11,872 bytes apart, different step loop -> -1.8, -2.26, -2.26 ms
      R0559, R0559 + P1 (loop split), A2, A3 (reshaped)                                              -> -37, -33, -47, -39 ms
    This is a correlation over six images, not a proof.

Which hypothesis: hypothesis 3 of the brief (an effect of the generated code on the board), in a narrower form than "layout or
alignment": the code of the per-CCK function itself. Confidence:
  - that the workload is unchanged: high (measured);
  - that A3 is about 1.5 % slower per field across the title at equal instructions: high (board data, 59 windows, against a
    boot-to-boot spread of a few tens of us);
  - that the reshaped per-CCK function is the cause: MEDIUM, a hypothesis. It rests on (c) and (d). Not excluded: the cost is in
    the step loop that carries the poll (it also differs from the base), or both contribute;
  - the processor mechanism: UNKNOWN. The counters printed do not explain it (section 5).


2. WHAT lead_min_us, late AND THE PMU FIGURES MEASURE

Source: src/hal/rpi4/main.c gov_deadline (1285) and gov_field_at (1525-1580); src/hal/rpi4/am_audio_rs_window.c
am_audio_rs_window_lead (114-131); src/hal/rpi4/guest.c 1316-1345; src/hal/rpi4/am_pmu_rpi4.h 36-42.

- The deadline of a field is absolute: t0 + (machine colour clocks since the first field) x timer frequency / the PAL colour
  clock rate. It is never re-anchored. So lateness carries from field to field and is recovered only when later fields finish
  early.
- lead_us = deadline - now, read on core 0 at the field's end, after the field's present work. It is everything core 0 did:
  the bus process, the HAL's share, any wait on another core. lead_min_us is the window's smallest; late counts the paced
  fields with lead_us < 0.
- After the lead is read, core 0 BUSY-WAITS to the deadline (a loop of the audio drain and a timer read). It does not sleep.
- The PMU figures are core 0's and cover the whole window, the busy-wait included. cyc is always about 7.5 G (5 s at 1.5 GHz).
  inst is work plus spin. So "A3 runs fewer instructions than the base and is later" is not a contradiction: the work
  instructions are the same to within about 0.3 %, and a late machine spins less. The spin loop runs few instructions per cycle
  (a rough estimate from R0558's S1 capture at t = 5 and t = 10, assuming equal work IPC: 0.12 against 1.7 for the work), so
  inst is nearly blind to how long the work took. inst cannot be used to judge lateness.
- Of the six events counted, the status line prints inst, brmis, brpred and l1d (L1D refills). L1I refills and L1I accesses
  are counted and not printed (only their wrap counts, w=).
- The same image booted twice gives the same reading: R0564 read -2,258 / -2,860 us (t = 10 / t = 120) and -2,261 / -3,106 us.
  The reading belongs to the image, not to the boot.

Rule L's room: the base reads -2,258 us at t = 10 against the limit of -5,000 us. That is 2.74 ms over 79 fields: 35 us a
field, 0.17 % of a field, about 0.75 cycles per colour clock. At t = 120 it is 2.14 ms. A3's ordinary loss per field (264 us)
is seven times that room.


3. THE EMULATED WORKLOAD, BASE AGAINST A3 (host)

Tool: work_count.c (field_time.c's machine posture), linked against Release builds of libaminds_machine.a from git archives of
b44ecff7 and baa3af27; Spooky Town, 6,100 fields. Per field: steps, stopped-CPU steps, executed 68000 instructions, rises of
the SR interrupt mask per level, colour clocks with the blitter busy, a hash of the executed PCs and a hash of (PC, colour
clock) pairs. Output: evidence/host_work_base_vs_a3.txt.

Mapping checked: the board's status line at t = 10 prints frame=500, and its LED line "pin 0->1 at frame 392" falls where the
host's period-1 stretch ends (all four AUDxPER = 1 in fields 109-393). The t = 10 window is fields 251-500; t = 120 is 5751-6000.

                                    steps base    steps A3   68000 instr (both)  stopped steps base/A3   fields with identical (PC, cck) stream
  fields 314-392 (the late stretch)  3,616,551   3,616,553        454,724         3,161,827 / 3,161,829     79 of 79
    stopped all field (39 fields)    2,724,854   2,724,854          5,597         2,719,257 / 2,719,257     39 of 39
  t = 10 window (251-500)           10,669,322  10,669,320      1,759,662         8,909,660 / 8,909,658    220 of 250
  t = 120 window (5751-6000)        12,470,986  12,470,976        715,122        11,755,864 / 11,755,854   248 of 250
  whole run (1-6100)               191,423,851 191,422,744   51,567,435 / 51,567,446   (diff -1,118)       5,301 of 6,100

Interrupt-mask rises per level are equal in every range (whole run: 96, 172, 23,054, 0, 0, 6,648, 33,590 in both; the count
includes MOVE-to-SR, so it is an upper bound on interrupts taken, equal on both sides). Blitter-busy colour clocks: 0 in the
late stretch, 8,260,597 in both at t = 120. The 68000 does not leave STOP earlier, no handler runs more often, the Copper and
Blitter do the same work. The largest difference anywhere is 1,107 steps in 191 million.

The two windows are different kinds of load: t = 10 is the period-1 audio stretch with the 68000 mostly stopped and no blitter;
t = 120 is not period 1 at all (blitter busy 47 % of the window, the 68000 stopped for 94 % of the steps).


4. THE BOARD: A3 IS SLOWER EVERYWHERE, BY ABOUT 1.5 % A FIELD

Tool: lead_shift.py over the five F captures; output evidence/lead_shift.txt. In a window where every field met its deadline,
20,000 - lead_min_us is the core-0 time of the window's slowest field.

  59 windows with slack in every boot       lead_min minus the base's: median   mean    range        slowest field against the base
  base, second boot (the menu boot)                                      -3 us   -14   -303..+208    +0.02 %
  R0559 F1                                                              +27 us   +25   -386..+221    -0.16 %
  A2 (stack)                                                           -415 us  -439   -838..+110    +2.50 %
  A3                                                                   -264 us  -251   -450..+65     +1.50 %

A3 is behind the base in 57 of the 59 windows. It is level with it at t = 5 (Kickstart's boot, no audio) and at t = 375 (the
end). So the loss depends on what the machine is doing; it is not a flat cost per field.

At t = 10 A3 loses 37.2 ms more than the base over the 79 late fields: 471 us a field (2.4 % of a field, about 10 cycles per
colour clock). A2 loses 566 us a field there. At t = 120 the stretch is not uniformly over budget, so the same division is not
valid; A3 ends 7.7 ms below the base.

Instructions (pmu_delta.py, evidence/pmu_delta.txt, 75 windows from t = 10): A3 against the base, median -0.06 % (range -0.31
to +0.15); A2 +1.34 %. The two base boots: 0.00 %. So A3 did remove A2's instructions, as Gate 3 said, and the board is still
1.5 % slower.

One earlier reading needs correcting: C-5's host A/B was reported as "A3 -1.3 % at t = 10". The same table shows A3 at +1.00 %
on the period-1 fields 314-392 (+1.48 % on the 40 fields where the 68000 runs). Those are the fields that decide rule L, and
their room is 0.17 %.


5. WHAT THE PRINTED COUNTERS SAY ABOUT THE MECHANISM

  A3 against the base, median over 75 windows: brmis +0.75 % (two base boots: -0.12 %), brpred -0.20 %, l1d -0.99 %.

- L1D refills are not higher (t = 10: base 10.33 M, A3 10.22 M). That argues against data-cache conflicts and against false
  sharing with the other cores, which would show as refills on core 0.
- Mispredictions are slightly higher: +0.46 M at t = 10, +0.91 M at t = 120. Assuming about 15 cycles each, that is about 5 ms at
  t = 10 against 37 ms lost, and about 9 ms at t = 120 against 7.7 ms. They may account for t = 120; they do not account for
  t = 10 or for the ordinary windows (about 0.25 M more per window, against roughly 100 M cycles lost).
- The MMU maps memory in 1 GiB blocks (src/hal/rpi4/mmu.c 75-123), so TLB misses are not a candidate.
- .bss is at the same addresses in the base and A3 (the cores machine did not change size). .rodata moved by 2,048 bytes.
- What is left is on the instruction side (L1I refills, taken-branch cost, branch-target prediction) or a store/load
  interaction. None of these is printed. NOT ESTABLISHED.

The core-0 probe captures (c0p.py, evidence/c0p_base_vs_a2.txt) exist only for the base and A2, and the probe itself costs
25-47 % of a window, so they are indicative. At t = 10 A2's step bracket costs +2.7 % and the present bracket (am_bus_present,
once per step) +9.3 %, about 11 cycles a call; at t = 120, +1.6 % and +0.5 %. am_bus_present has the same instructions in both
images. Code that did not change got slower, which again points at processor state (caches, predictors) and not at added work.
There is no probe capture of A3.


6. WHAT DIFFERS IN THE BOARD IMAGE

Tools: sdiff.py (per function: the instructions compared with immediates, offsets and branch targets masked), attr.py (each
instruction attributed to its source function through the DWARF line table of a -g rebuild; the -g rebuilds of the base and A3
are byte-identical to the sat images 357b3311... and cc4d656a...). Output: evidence/hot_function_structure.txt,
hot_function_structure_history.txt, cck_function_regions_base_vs_a3.txt, cck_function_audio_regions_base_vs_a3.txt.

Base (R0564 F Spooky) against A3:
  enter_one_cck.part.0             2,796 -> 2,796 instructions; STRUCTURE DIFFERS, 456 instructions in changed regions
  guest_run_kickstart (step loop)  1,845 -> 1,920; differs, 216 (the poll's slow path and the stamps)
  am_bus_cpu_cycle                   208 ->   208; differs, 15 (the request stamp)
  am_chipset_custom_write            752 ->   808; differs (the notes; not per colour clock)
  am_bus_present, am_bus_deliver_rows, cores_spin, am_bus_settle, am_bus_instruction_boundary: same structure, offsets only
A2 against the base: the same picture (enter_one_cck.part.0 2,800, 470 in changed regions).

(sdiff.py counts 456 instructions in changed regions; the same comparison on the attributed listing, regattr.py, counts 257 in
77 regions. The two differ only in how the sequences are aligned.) Inside enter_one_cck.part.0 the changed regions belong to: derive_ipl / ipl_level_of (the 39-instruction derivation moved from
an out-of-line block at +0x934 into the fall-through path at +0x4f0, with the branch around it inverted), aud_arc (31
instructions) with aud_napnav, aud_ip, aud_ir, aud_ap, aud_attach, aud_raise_dr and aud_deliver, am_chipset_disk_input and
word_boundary, blt_step. In aud_arc two state arcs changed places: the base keeps the 101 arc near the entry and the 011
"period finished" arc further on; A3 has them the other way round. Whether that order is better or worse on the A72 is not
something the host can say.

Why the tick changed although A3 puts nothing in it: A2 rewrote derive_ipl as ipl_level_of(intreq, intena) plus a one-line
wrapper, so that the windowed poll can derive a level from substituted values. derive_ipl is inlined into the tick; the
compiler then laid out the whole function differently. Scratch variants, built with the board recipe (7 s each), never
committed:

  variant                                                         enter_one_cck.part.0 against the base
  V1   A3, its fields moved after every existing field            differs, 456 (so the offsets are not the reason)
  V2a  A3, derive_ipl's text as in the base                       SAME STRUCTURE, 24 offsets differ
  V2b  V1 + V2a                                                   SAME STRUCTURE, 2 immediates differ
  V0r  the base + only the split of derive_ipl                    differs, 237 (2,800 instructions)

V2a's machine is A3's: over 6,100 fields of Spooky Town every per-field line of work_count (steps, instructions, interrupts,
both hashes) equals A3's. V0r's equals the base's. (V2a keeps ipl_level_of for the windowed path and so carries the 14-bit
derivation twice. It is an experiment, not a proposed implementation.)

History (the -g rebuilds kept from the t = 10 research, research-t10b-g-*):
  R0559 F1 against R0564: enter_one_cck.part.0 SAME STRUCTURE (2 immediates), at a33b0 against a6210; am_bus_present and
    am_bus_cpu_cycle the same; guest_run_kickstart differs (274). Both read about -2 ms at t = 10.
  R0559 (3,020 instructions) and P1 (3,048): the loop split. Both read below -30 ms.
So two images with the same per-CCK function, at different addresses and with a different step loop, are both on time; four
images with a different per-CCK function are all late. That speaks against "placement or alignment luck" and against the step
loop as the main cause, and for the function's own code. Six images are not many, and R0559's F1 was itself accepted on one
boot.


7. OPTIONS

Nothing here is done. Each needs the main session's and Francesco's decision; the board is his.

A. One boot that tests the hypothesis: A3 with the per-CCK function compiled as the base's (V2a's idea, written properly at
   Gate 3: the tick's derivation left as the base has it). Before any boot the image is checked on the PC: enter_one_cck.part.0
   structurally identical to the shipped image's, and the machine's output identical to A3's. Reading, to declare in advance:
   t = 10 above -5,000 us confirms; below -20,000 us refutes, and the cost is then in the step loop (the poll, the stamps), which
   returns the design to Gate 1. Risk: even confirmed, A3 keeps a different step loop, and the room is 35 us a field.

B. A control boot with no CC-41 in it: V0r, the base plus the split alone. Same machine as the base by construction. If it
   reads late at t = 10, the reshaped function is the cause with nothing else in the way. It costs one boot and tells more
   about the mechanism than A does; it is not needed if A confirms.

C. An instrument: print the L1I refill and L1I access counts that the F image already counts (HAL only). One boot of the base
   and one of A3 would say whether the instruction cache is the mechanism. The print changes the image, so the hot functions
   must be checked unchanged against the uninstrumented image before it is trusted.

D. Replace C-6. Equal instruction counts did not protect the per-CCK function. A criterion that would have caught this: the
   structural comparison of enter_one_cck.part.0 (and the step loop's fast path) against the shipped image, in the manner of
   R0559's check_audio_loop_split.sh. It is a guard on a compiler's behaviour, as F1's is.

E. The margin itself. Rule L at t = 10 leaves 0.17 % of a field. Five of the seven F images sat since R0559 failed there
   (R0559, R0559 + R0562 A, P1, A2, A3; on time: F1, R0564), and none of them for added emulated work. Until core 0 has real room in the period-1 fields, any release that touches
   am_chipset.c, am_bus.c or am_machine.c can fail this window. The parked items that give room are R-CLEAN-CORE2 (2,083 cycles
   a line measured) and R0561 (about 0.5-1.6 k cycles a line estimated); A3 needs about 2,100 cycles a line back at t = 10
   just to reach the limit. This is a decision for Francesco, not a finding.

F. If CC-41's remaining cost turns out to be in the step loop, no change of representation removes it, and the decision returns
   to him: accept the reading at t = 10 and t = 120 for Eon's correction, or hold R0563 until E.

Not architectural: nothing here asks for a Gate 2 pass. Option A is a Gate 3 rework inside ratified A3 if the derivation's
text is the only change; a different placement of the fields (V2b) would touch ADR-0041 A1 D5 O5's "last bytes" rule and is
not proposed.


8. NOT ESTABLISHED

- the processor mechanism (section 5);
- that the per-CCK function's shape is the cause: a correlation over six images plus the two-way build experiment;
- how much of A3's ordinary 1.5 % belongs to the tick and how much to the step loop;
- what the late fields are on the board, field by field (the capture gives one minimum per window);
- t = 120's cause separately from t = 10's (different load; mispredictions may matter more there);
- A3 under the core-0 probe (no capture).
