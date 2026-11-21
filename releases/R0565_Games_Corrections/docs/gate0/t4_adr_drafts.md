R0565 GATE 0 - TASK 4: DRAFT ADR TEXTS, FOR FRANCESCO'S RATIFICATION (NOT RATIFIED)
2026-11-21. Opus 5.5. DRAFTS ONLY: nothing here is appended to docs/adr/ until he ratifies, and Gate 1
rewrites each into its final form (with the blind Gate 2's conditions) before that. Numbering follows
the ADRs as they stand on main; ADR-0022 A1 is R0561's (ratified 2026-11-15, held, not merged), so the
CIA draft is A2.

Common to every draft (the base-plus-patch procedure, ADR-0023 A1; reference/README.md):
- the Frozen Reference is corrected by ONE new patch file under reference/corrections/ (R0565's; or one
  per mechanism, question Q1), cut against the named commit plus every earlier correction INCLUDING
  R0563's (whose freeze is running now), applied strictly; MANIFEST.sha256 regenerated; the tag
  frozen-reference-r0565; golden/ regenerated-and-compared (the differences explained, t3);
- the new machine (src/machine, include/aminds) takes the same rule in the same release;
- every comment, header and register row that states the old rule is annotated, never silently
  rewritten (frozen text is only annotated).

=====================================================================================================
DRAFT 1 - ADR-0031 AMENDMENT A3: THE STARTING DSKLEN WRITE CLOSES THE WORDSYNC GATE (bug A, Pang)
=====================================================================================================
A3.1 Why. Pang's loader writes DSKLEN $4000, waits ~92 ms with the motor running, then starts a
  WORDSYNC read; a sync mark that passed under the head during the wait has already opened the gate
  (dsk_synced is set at every match and not cleared by the arming or starting write, D1/D3 and A2's
  code comment), so the first word transferred is mid-sector and the load fails (survey 4.1).
A3.2 The decision. The DSKLEN write that STARTS the transfer (bit 15 set in this write and in the
  previous one, node0192 step 4) clears the WORDSYNC gate: with ADKCON WORDSYNC set, no word is
  transferred until a match seen AFTER that write, and the matching word itself is not transferred
  (A2's rule, unchanged). A match seen while the controller is disarmed or merely armed opens nothing.
  DSKSYN in INTREQ is unchanged: set at every match, independent of WORDSYNC, of arming and of DMACON
  (node0195; F-DK4).
  [Alternative shape A1, the survey's experiment - the gate latches only while the transfer is active
  - is equivalent for every sequence through a disarming write; it differs only for a start written
  over a running transfer, where A3 re-arms the wait as WinUAE does. Gate 1 records the choice.]
A3.3 Sources. node0195 ("no data is transferred until a word is found ... On read, DMA will start
  with the following word"); node0194 (WORDSYNC "enables synchronizing and starting of DMA on disk
  read of a word"); node0192 (the start sequence). Hypothesis-grade: WinUAE 975a167c disk.cpp
  DISK_start re-arms dma_enable at every start; vAmiga 7ae95310 enters WAIT at the start write and
  leaves it only on a match seen in WAIT (t2 A).
A3.4 What changes. One line in the DSKLEN start branch of am_chipset.c (both trees) and the comment
  it contradicts (":2027-2033 ... deliberately NOT cleared on the arming write" - annotated: the
  starting write now clears it).
A3.5 Acceptance. Pang reaches the city map and plays (host, machine and Reference, Oracle epsilon = 0);
  a host test: a sync passing while disarmed, then a start - the first transferred word follows the
  first post-start match; the acceptance set's goldens re-compared (t3: the expected effect).
A3.6 Register. The survey's row R-DM-GAMES gains "A fixed"; no new convention.

=====================================================================================================
DRAFT 2 - ADR-0022 AMENDMENT A2: THE SERIAL PORT'S OUTPUT MODE (bug B, Double Dragon, Shinobi)
=====================================================================================================
A2.1 Why. Double Dragon and Shinobi acknowledge every key by setting CRA = $57 (SPMODE output,
  continuous Timer A started), writing SDR and polling ICR bit 3 (SP) until the byte is out. ADR-0022's
  documented-but-deferred list kept output mode out "with no consumer yet"; these are its consumers.
A2.2 The decision.
  (1) A write to SDR while CRA6 (SPMODE) = 1 starts a transmission when none is running: 16 Timer A
      underflows to go (node0140: "shifted out on the SP pin at 1/2 the underflow rate of Timer A ...
      After eight CNT pulses, an interrupt is generated"). A write while one is running marks the new
      byte pending ("If the serial data register was reloaded with new information prior to this
      interrupt, the new data will automatically be loaded ... and transmission will continue").
  (2) Each Timer A underflow while CRA6 = 1 and a transmission is running counts one; at the 16th,
      ICR bit 3 (SP) is raised through the existing icr_raise (so /IRQ follows the mask, node0142), and
      a pending byte starts the next 16.
  (3) CONVENTION CC-R0565-B1 (Q5): an SDR write with Timer A stopped or in one-shot mode arms the
      count all the same; it advances only on underflows that occur (node0140 states the required
      set-up, continuous and started, not what happens without it). [WinUAE drops the byte; vAmiga
      keeps it: the dissent, recorded.]
  (4) CONVENTION CC-R0565-B2: CRA6 1 -> 0 abandons a running transmission and its pending byte
      (vAmiga's reading; the sources are silent).
  (5) THE PIN LEVEL IS NOT DRIVEN FROM THE DATA: SP keeps R0419's CC-37 (SPMODE = 1 pulls it low),
      so the keyboard sees exactly what it sees today. With the games' data byte 0 this is the
      documented level ("SP will remain at the level of the last data bit"); for other data it is
      CC-37's stated narrowing, unchanged, its trigger unchanged. CNT as an output is not modelled
      (no consumer on the A500's CIA-A: the keyboard clocks its own CNT).
  (6) Two CIA fields, the underflows left and the pending flag; reset to 0 (node0153 "All other
      registers are reset to zero"). The 16 is node0140's arithmetic; vAmiga's 15 is the dissent.
A2.3 Sources. node0140, node013E, node0146, node0147, node0142, node0141; the keyboard handshake
  nodes 0172/0173/0198 (R0419's). Hypothesis-grade: WinUAE cia.cpp (16 underflows, continuous only,
  START required at the write); vAmiga CIA.cpp (15 + ~4 cycles; neither required) - t2 B.
A2.4 What changes. am_cia.c (SDR write, the TA-underflow path of am_cia_e_tick, the CRA write for (4))
  and include/aminds/am_cia.h (two fields), both trees. ADR-0022's deferral list item "SDR shifting ...
  Output mode remains deferred" is annotated DISCHARGED. Dependency: R0561's lazy CIA (held) must count
  these underflows in its catch-up if it lands later (named in its register row).
A2.5 Acceptance. Double Dragon and Shinobi take a key press and go on (host, Oracle epsilon = 0); host
  tests of (1)-(4): the SP bit 16 underflows after the write, the pending reload, stopped/one-shot,
  the abandon; Kickstart's own keyboard handshake unchanged (Workbench golden, t3).

=====================================================================================================
DRAFT 3 - ADR-0016 AMENDMENT A1: CHIP RAM REPEATS THROUGH $1FFFFF (bug C, Toki; H-M2 re-decided)
=====================================================================================================
A1.1 Why. Toki's trainer is copied to $0F0000 and the game is patched to JMP there; the model drops
  the writes and returns $0000 (D1's table: "$080000-$0FFFFF UNMAPPED ... deliberately left undecoded",
  "$100000-$1FFFFF UNMAPPED, Reserved"), and the game crashes (t1 s.1). H-M2's trigger "Historical
  Validation" has fired.
A1.2 The decision. With the reference configuration's 512 KB of chip RAM, a CPU access in $080000-
  $1FFFFF is a chip RAM access at (address AND $07FFFF), timing class ARBITRATED, in both directions.
  H-M2 ("no mirrors") is re-decided for this range only; every other window keeps it.
  [Gate 1 question: whether the untimed storage helpers (instruments, never DMA) decode it the same
  way - recommended yes, one decode.]
A1.3 Evidence class (Francesco's, Q2). No primary source states the decode; node00D3 names the range
  "Extended chip RAM" and "Reserved. Do not use.", node0005 gives the A500's Fat Agnus 512 KB of chip
  RAM. Original software (ADR-0036 A1 class): the Toki crack runs its trainer from $0F0000 - consistent
  with the repeat, and equally with 1 MB of chip RAM (its stated limit). Hypothesis-grade: WinUAE
  975a167c and vAmiga 7ae95310 both repeat 512 KB of chip RAM through $1FFFFF for an OCS A500 (t2 C).
  Convention with a hardware trigger: an original-hardware read of $080000 on a 512 KB OCS A500.
A1.4 What changes. am_memory.c's resolver (both trees); ADR-0016 D1's table rows for $080000-$0FFFFF
  and $100000-$1FFFFF annotated; H-M2's register rows (CORRECTNESS_CAMPAIGN_STATE.md:394,
  CUSTOM_CHIPSET_MILESTONE_STATE.md:584, HISTORICAL_BOOT_MILESTONE_STATE.md:197) annotated.
A1.5 Acceptance. Toki plays (Oracle epsilon = 0); a host test of the decode at $080000, $0FFFFE,
  $100000, $1FFFFE (read back what was written at the masked chip address; ARBITRATED timing).

=====================================================================================================
DRAFT 4 - ADR-0026 AMENDMENT A3: IN HIRES THE LAST FETCH UNIT IS WHOLE AT DDFSTOP $D8 (bug D)
=====================================================================================================
A3.1 Why. Lionheart's trainer screen lays out 88-byte hires rows (DDFSTRT $30, DDFSTOP $D8, modulo
  0): 44 words. The model fetches 43, by D3's "fact 4" (the hires extra unit "suppressed when it would
  start past the $D8 clamp", R0410), and the text is garbled (t1 s.4).
A3.2 The decision. In hires the unit after the stop is always fetched, also when it starts past $D8:
  the clamp bounds the STOP, and the stop's pair completes. Word counts follow node0072's formula
  everywhere: hires words = (DDFSTOP - DDFSTRT)/4 + 2 (44 for $30/$D8, 50 for $18/$D8). A1's rounding
  is unchanged. The window then ends at $E0 for a stop of $D8; ADR-0026's bound "a clamped window
  always ends by $DF (lores) or $DB (hires)" becomes "$DF in both"; hpos $00-$17 stay free for the
  68000 (the denial-loop argument is unchanged).
A3.3 Sources and weighing (Francesco's, Q4). node0072: "DDFSTRT = DDFSTOP - (4 * (word count - 2)) for
  high resolution" - the formula; node0085: "In high resolution mode the maximum here is 49 words,
  because the rightmost limit remains ($D8) and only one word is fetched at this limit" - the dissent,
  which D3 followed. Original software: Lionheart A's trainer needs the formula's count. Hypothesis-
  grade: WinUAE and vAmiga fetch 44 and 50 (t2 D). Convention with a hardware trigger: an original-
  hardware capture of a $18-$D8 hires line (49 or 50 words).
A3.4 What changes. bpl_ddf_window's hires clause and its comment block (both trees), am_ep_bpl_class
  follows by calling it; D3's fact 4 and the "$DB" sentences annotated.
A3.5 Acceptance. Lionheart's trainer text reads cleanly (Oracle epsilon = 0); the acceptance suite's
  group-5 cases re-stated: hires $3C/$D4 = 40 (unchanged), $38/$D4 = 41 (unchanged), $30/$D8 = 44 (was
  43), $18/$D8 = 50 (was 49).

=====================================================================================================
DRAFT 5 - ADR-0011 AMENDMENT A1: THE ADDRESS-ERROR FRAME'S PC IS ADVANCED PAST THE WORDS CONSUMED
          (bug E, Shinobi)
=====================================================================================================
A1.1 Why. Shinobi raises a deliberate address error (TST.L $0001.W) and RTEs through the frame; the
  model stacks the instruction's own address (+0) and the game loops forever (t1 s.2a).
A1.2 The decision. A DATA-access address error stacks, as its program counter, the address of the
  first instruction word NOT yet consumed when the faulting access is made (the opcode word plus the
  extension words already read). For TST.L $0001.W at X: X+4. The instruction-fetch trigger (an odd
  PC) keeps today's value (the UM's "vicinity" clause). IR stays the disclosed placeholder (ADR-0010).
A1.3 Sources. UM 6.3.9.1 (p.6-16): "advanced 2-10 bytes beyond the address of the first word of the
  instruction that made the reference"; 6.3.10 (p.6-19): the address error stacks the same; 6.2.4
  (p.6-11): "unpredictable and may be incremented" - the general sentence the specific one bounds. +0
  is outside 2-10: a primary-source correction. WHICH value in 2..10 is a convention: WinUAE's rule
  (words fetched before the fault; X+4 here) recommended; Moira's per-mode table (-2 for d16(An),
  d8(An,Xn), PC-relative; +2 for byte/word -(An)) is the recorded dissent (Q6).
A1.4 What changes. am_cpu_raise_address_error's PC operand and, for the data wrappers, a count of the
  instruction words consumed at the fault - NEW CPU STATE (or an argument threaded through the
  handlers): Gate 3 on Opus (rule 13). ADR-0011's paragraph ":105-110" and the campaign row
  CORRECTNESS_CAMPAIGN_STATE.md:460 ("out of scope on documentary grounds") annotated.
A1.5 Acceptance. Shinobi passes its first protection (Oracle epsilon = 0); a host test per addressing
  mode family (abs.W/abs.L/(An)/d16(An)/(An)+/-(An)/d8(An,Xn)/PC-relative, read and write) pinning the
  stacked PC; the CPU validation corpus re-run (the stacked PC was excluded from it - its 47,389-frame
  SSW/access-address result must stay 100 %).

=====================================================================================================
DRAFT 6 - ADR-0087 (NEW): THE MC68000 TRACE EXCEPTION (bug F, Last Ninja 3)
=====================================================================================================
Status: PROPOSED (R0565 Gate 0). Supersedes nothing; amends ADR-0009's entry table ("9 (Trace): no
  code generates it yet") and sits beside ADR-0023 A2/A3 (the boundary poll).
1 Context. SR's T bit is stored and never acted on. Last Ninja 3's protection decrypts itself with a
  trace-vector decoder (t1 s.3b); without the exception it runs encrypted words and dies.
2 Decision.
  D1 T is sampled when an instruction STARTS. If it was set, a trace exception follows that
     instruction's completion: SR copied, S set, T cleared, vector 9, the short frame (PC of the next
     instruction, SR), 34 (4/3) clocks (UM 6.3.8, Table 8-14).
  D2 No trace after an instruction that is illegal (vector 4), privileged (8), line-A/F (10/11), or
     aborted by an address or bus error, or by reset (UM 6.3.8).
  D3 If the instruction forces its own exception (TRAP, TRAPV, CHK, divide by zero), that exception is
     processed first and the trace after it - the trace frame stacks the handler's first address (UM
     6.3.8's TRAP example; WinUAE/Moira agree).
  D4 A pending interrupt at the boundary is processed AFTER the trace (UM 6.3.8): the trace frame is
     stacked first and the interrupt's on top, so the interrupt handler runs first and the trace
     handler after its RTE. Composition with ADR-0023 A2/A3's poll (CC-41) is Gate 1's to state.
  D5 An SR write that sets T is not itself traced; one that clears T is (consequence of D1; WinUAE and
     Moira, stated so it is tested). RTE likewise.
  D6 A traced STOP: the trace exception ends the stop, stacking the PC after STOP (PRM, STOP: "A trace,
     interrupt, or reset exception causes the processor to resume instruction execution. A trace
     exception occurs if instruction tracing is enabled ... when the STOP instruction begins").
3 Sources. UM 6.3.8 (pp.6-15/6-16), Table 6-3 (trace in group 1), Table 8-14 (p.8-11: Trace 34(4/3));
  PRM Figure 1-8 (SR), STOP (PDF p.539), Appendix B vector 9. Hypothesis-grade: WinUAE 975a167c
  (newcpu.cpp do_specialties, MakeFromSR_x, exception_check_trace) and Moira 7ae95310 (Moira.cpp
  327-344, MoiraExceptions_cpp.h 445-458) - t2 F.
4 Consequences. A per-instruction test of the T bit sampled at the start (hot path: one branch per
  instruction); the trace entry's bus cycles on the timed path (34 clocks); the Reference corrected
  (am_cpu.c, and the boundary order in am_machine.c/am_bus.c if D4 needs it). NEW CPU MECHANISM:
  Gate 2 blind on Opus, Gate 3 on Opus.
5 Acceptance. Last Ninja 3's decoder runs and the game starts (Oracle epsilon = 0); host tests of D1-D6
  each with its frame, PC, SR and clock count; the acceptance set unchanged (no title of it sets T -
  t3 measures it).

=====================================================================================================
DRAFT 7 - ADR-0040 AMENDMENT A1 AND ADR-0025 AMENDMENT (D4): VPOSW WRITES THE FRAME FLOP; A
          NON-INTERLACED WRAP KEEPS IT (bug G, Shinobi)
=====================================================================================================
A1.1 Why. Shinobi's second protection polls the beam for line 312; in the model a non-interlaced PAL
  field is always short (0..311), so the game stops itself (t1 s.2b). On the original machine Kickstart
  1.3 itself sets the long-frame bit at boot: graphics.library at $FCAF84-$FCAF90 reads VPOSR, ORs
  $8000 and writes VPOSW (decoded from the ROM at stated offsets; the probe logs that one write at field
  105 in both boots it watched, Shinobi's and Workbench 1.3's), and with LACE clear nothing toggles it afterwards.
A1.2 The decision.
  G1 VPOSW ($DFF02A) bit 15 writes the frame flop (LOF) at once (a CPU write; the Copper cannot write
     below $40, node0052 (COPCON danger bit), Gate 1 to cite); the
     current field's length is the flop's value at its wrap. VPOSW's other bits and VHPOSW stay
     unclaimed (ADR-0025 D4's reason - the counters must not move Master Machine Time - holds for them
     and not for the flop).
  G2 A field wrap with LACE clear KEEPS the flop (C-IL3 re-decided: it no longer forces 0). With LACE
     set the flop toggles as before (C-IL2).
  G3 The reset value stays 0 (I-6's value): the boot fields are short until a VPOSW write.
A1.3 Sources. node0045 (VPOSW: "Write vertical most significant bit (and frame flop)", LOF bit 15);
  node015F ("VPOSW Write only Bits same as VPOSR"; V8 "Allows PAL line counts (313)"); node004D
  (toggling is interlace's). Original Commodore software (ADR-0036 A1 class): Kickstart 1.3's VPOSW
  write at $FCAF90. Hypothesis-grade: WinUAE (VPOSW writes LOF, reset 0, toggles only with LACE) and
  vAmiga (VPOSW writes LOF; long at reset) - t2 G. Evidence class for G2/G3 Francesco's (Q3).
A1.4 What changes. am_timing.c's wrap (both trees); the VPOSW claim (decode table and a write path to
  the flop through the bus seam - the memory holds no clock, ADR-0025 Alternative B; Gate 1 designs
  it); ADR-0025 D4 annotated (VPOSW's bit 15 claimed); ADR-0040 D1/C-IL3 annotated; I-6's row
  annotated. In the new machine every consumer of the field's line count follows the flop already
  (interlace's long fields exist): Gate 1 to list them (Denise's record, the presentation, the HAL's
  field pacing - t3).
A1.5 Acceptance. Shinobi's stage plays on (Oracle epsilon = 0); a host test: VPOSW $8000 -> the next
  wrap is at line 313, LACE clear keeps it; the acceptance set's goldens regenerated (every field after
  Kickstart's write is one line longer: t3 measures and explains the differences); the board sitting
  row for the 49.92 Hz field rate (the sitting plan).

=====================================================================================================
NOT DRAFTED - THE DOUBLE-FAULT HALT (UM 6.3.10): out of scope by recommendation (Q8).
