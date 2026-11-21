R0565 GATE 0 - TASK 2: THE MECHANISMS, THEIR SOURCES, AND THE DEPENDENCY ANALYSIS
2026-11-21. Opus 5.5. Protocol: docs/guides/GATE0_RESEARCH_PROTOCOL.md, both families.
Labels: [established] quoted from the source; [inferred]; [hypothesis-grade] WinUAE/vAmiga at pinned
commits (WinUAE 975a167c7636d563db1c8b3292f690b6f30e71d2 = 5.0.0, vAmiga
7ae9531039c54669eb821e748220652a3854d34b - the pins of R0476 and R0563), read 2026-11-21 by a
read-only subagent (its quotes with file:line are in evidence/emulator_reading.txt); [unknown].
Corpus (A-iv): the AHRM local corpus /home/francesco/ahrm_adcd21/txt (746 nodes; node figures are
reached by links, not by text); MC68000 User's Manual MC68000UM.pdf (189 physical pages, pp.185-189
image-only, Appendix B on the M6800 interface - R0451/R0563 read them) and M68000 Family PRM
M68000PRM.pdf (646 pages, 644 with text), both re-fetched from nxp.com with the sha256 R0451 and R0563
recorded (evidence/inputs_sha256.txt). The 8520 datasheet is NOT admitted (ADR-0022 CC-5: "Discharge:
the MOS 8520 datasheet, if Francesco admits it as a source"); it was not consulted.
Sweeps: evidence/sweeps_ahrm.txt (node lists, bare matcher, flattened text) and
evidence/sweeps_um_prm.txt (page lists). Dispositions below, per mechanism (A-ii).

Seven model bugs are found (A-G). Each section: the mechanism; what the sources state (with what they
state NEXT to any silence, A-v); the hypothesis-grade cross-check; the weighing (B-i..B-iv); what
changes in the Reference and in the new machine; whether it is new architecture or CPU state.

=====================================================================================================
A. THE DISK WORDSYNC GATE IS OPENED BY A SYNC SEEN WHILE DISK DMA IS OFF (Pang)
=====================================================================================================
MECHANISM (the survey, findings.md 4.1, confirmed): am_chipset.c's word feed sets dsk_synced at every
sync match "whatever WORDSYNC says" and whether the controller is armed or not (:3293-3313);
dsk_synced is cleared on a disarming DSKLEN write and at completion and deliberately NOT on the arming
write (:2027-2033). Pang's loader writes DSKLEN $4000, waits about 92 ms with the motor on, then starts
the read: a sync that passed during the wait has already opened the gate, the first word transferred
is mid-sector, the track's last sector runs off the buffer, the checksum fails.
SOURCES [established]:
- node0195 (DSKSYNC): "If the WORDSYNC bit is enabled in ADKCON, no data is transferred until a word is
  found in the input stream that matches the word in the DSKSYNC register. On read, DMA will start with
  the following word from the disk. During disk read DMA, the controller will resync every time the
  word match is found." And: "the DSKSYNC bit in INTREQ is set when the input stream matches the
  DSKSYNC register. The DSKSYNC bit in INTREQ is independent of the WORDSYNC enable."
- node0194 (ADKCON bit 10): "WORDSYNC Value of 1 enables synchronizing and STARTING OF DMA on disk read
  of a word."
- node0192 (DSKLEN): "the DMAEN bit in the DSKLEN register must be turned on twice in order to actually
  enable the disk DMA hardware ... 4. Write this value again into the DSKLEN register. This actually
  starts the DMA."
  Read together: the match that starts the transfer belongs to a DMA that has been started; nothing
  states that a match seen before the start is remembered. What the nodes state next to that silence
  (A-v): the INTREQ flag IS set by any match, independent of WORDSYNC - a remembered event exists, and
  it is the interrupt flag, not the gate.
SWEEP (A-i/A-ii), DSKSYNC|WORDSYNC|DSKSYN, 19 nodes: USED 0192, 0194, 0195; CONSULTED, register
  tables only (no timing): 0011, 0012, 0030, 0034, 0036, 0060, 018D, 018E, 0193 (WORDEQUAL: "true only
  while the input stream matches", a separate signal), 0196 (the three disk interrupts), 016F (the
  interrupt priority figure), 01AC (an include file), 025F/0261/0285 (index pages). None says anything
  about a match seen before the start.
HYPOTHESIS-GRADE [the survey's reading, confirmed by the subagent]: WinUAE disk.cpp:4699-4706 starts
  DMA only on two bit-15 writes and calls DISK_start, which re-arms "dma_enable = (adkcon & 0x400) ? 0 :
  1" (:4511-4517); wordsync_detected sets dma_enable only while DMA is on (:4181-4206). vAmiga
  DiskControllerRegs.cpp:35-106 enters WAIT (clearFifo) at the start write; DiskController.cpp:318 moves
  to READ only on a match seen IN WAIT. Neither remembers a match seen while DMA is off. The two are
  independent implementations here (different state machines), and they agree.
WEIGHING: the rule follows the nodes' reading; the emulators only corroborate it (B-i). The current
  model's "re-arm without a clear" was a stated non-decision ("inventing a clear for it would answer a
  question no source asks", am_chipset.c:2029-2033); node0195's "DMA will start with the following
  word" now asks it.
THE CHANGE (two equivalent shapes; Gate 1 picks; the recommendation is A2):
  A1 (the survey's experiment): dsk_synced latches only while dsk_active.
  A2 (WinUAE's shape): the STARTING DSKLEN write (bit 15 twice) clears dsk_synced. Identical to A1 for
     every sequence that passes through a disarming write; it differs only for a start that re-starts
     a running transfer (bit 15 written again while active), where A2 re-arms the wait as WinUAE does.
  DSKSYN in INTREQ is unchanged (independent of WORDSYNC and of arming, node0195).
  Reference: one correction patch on am_chipset.c (one line plus the comment at :2027-2033 and the one
  at :3293-3313). New machine: the same function in src/machine/am_chipset.c.
ARCHITECTURE: no new state (dsk_synced exists), no new mechanism. Default Gate model applies.

=====================================================================================================
B. THE CIA SERIAL PORT'S OUTPUT MODE (Double Dragon; Shinobi with keys)
=====================================================================================================
MECHANISM (the survey, 4.3): the games acknowledge a key by setting CRA = $57 (SPMODE=1 output,
continuous Timer A started) and writing SDR, then poll ICR bit 3 (SP) for the end of the
transmission. am_cia.c's SDR write "still only stores" (:660-668; ADR-0022's documented-but-deferred
list, "OUTPUT mode remains deferred ... no consumer yet"), so SP never comes.
SOURCES [established]:
- node0140 (Output Mode): "In the output mode, Timer A is used as the baud rate generator. Data is
  shifted out on the SP pin at 1/2 the underflow rate of Timer A. ... To begin transmission, you must
  first set up Timer A in continuous mode, and start the timer. Transmission will start following a
  write to the serial data register. The clock signal derived from Timer A appears as an output on the
  CNT pin. The data in the serial data register will be loaded into the shift register, then shifted
  out to the SP pin when a CNT pulse occurs. ... After eight CNT pulses, an interrupt is generated to
  indicate that more data can be sent. If the serial data register was reloaded with new information
  prior to this interrupt, the new data will automatically be loaded into the shift register and
  transmission will continue. If no further data is to be transmitted after the eighth CNT pulse, CNT
  will return high and SP will remain at the level of the last data bit transmitted. SDR data is
  shifted out MSB first."
- node013E: "The serial port is a buffered, 8-bit synchronous shift register. A control bit (CRA6)
  selects input or output mode. In the Amiga system one shift register is used for the keyboard".
- node0146 (CRA6): "SPMODE 1 = Serial port=output (CNT is the source of the shift clock)".
- node0142 (ICR): SP is bit 3; "Any interrupt will set the corresponding bit in the DATA register".
- node0141: SP and CNT are open drain.
  So: 8 CNT pulses at half the underflow rate = 16 Timer A underflows from the transfer to the
  interrupt; double buffering through SDR. What the sources do NOT state, with what they state next to
  it (A-v): when exactly after the SDR write the first underflow counts (node0140: "Transmission will
  start FOLLOWING a write" - the next underflow); what a write does with Timer A stopped or one-shot
  (node0140 states only the required set-up: continuous and started); what an SPMODE change does
  mid-transmission (nothing stated); the SP level while shifting is stated (each bit, MSB first, valid
  from a falling CNT edge; the last bit held after).
SWEEP, SDR|serial data register|SPMODE|shift register, 19 nodes: USED 013E, 0140, 0141, 0146, 0147,
  (and 0142 by link, the ICR); CONSULTED-irrelevant: 003D/01A3/01A4 (Paula's UART, not the CIA), 0040
  (sprite data), 011B (blitter), 0111/01AB (external disk ID, a shift register in the drive), 012E/012F
  (the appendix index and register map), 013F (input mode - R0419's, already modelled), 0197 (the
  keyboard: "The keyboard is interfaced to the system via the serial port", the wiring R0419 used),
  01AD (figure list), 027F/0283 (index). By link from 0197: 0172/0173/0198 (the keyboard handshake,
  R0419's sources; consulted: the handshake is "pulsing the SP line low", which output mode with data 0
  produces).
HYPOTHESIS-GRADE: WinUAE cia.cpp:1634-1643 accepts the byte only if SPMODE and START are both set,
  counts 8*2 = 16 underflows in continuous mode only (:550-561) and raises SP at the 16th; a write
  during a transfer reloads at the 16th; the shifted bits are not driven to any pin; the keyboard
  handshake is seen from CRA bit 6 only (:1975-1996). vAmiga CIA.cpp:493-529, :661-665 raises SP at the
  15th underflow plus about 4 CIA cycles, needs neither START at the write nor continuous mode, does
  not drive SP from the bits either; the keyboard sees CRA6 (CIARegs.cpp:450-465). The two DISAGREE on
  the count (16 vs 15) and on the preconditions: recorded as a dissent (ADR-0060 terms).
WEIGHING: the count 16 is the node's arithmetic (8 pulses x 2 underflows per pulse); WinUAE agrees,
  vAmiga's 15 is the dissent. The preconditions are conventions either way.
THE CHANGE (proposed; the open points are questions for Francesco):
  B1 an SDR write with CRA6 = 1 starts a transmission if none is running (16 Timer A underflows to go),
     or marks the new byte pending if one is;
  B2 each Timer A underflow while CRA6 = 1 counts one; at the 16th ICR bit 3 is raised (icr_raise, so
     /IRQ follows the mask as for every source) and a pending byte restarts the count;
  B3 nothing is shifted onto a pin: the SP level keeps R0419's CC-37 (SPMODE=1 drives low), so the
     keyboard sees exactly what it sees today. With data 0 (both games) that IS the documented level;
     with other data it is CC-37's stated narrowing, unchanged;
  B4 conventions (questions): a write with Timer A stopped or one-shot still arms the count (vAmiga),
     or is dropped (WinUAE); SPMODE 1->0 mid-transmission abandons it (vAmiga clears its counter on the
     CRA write) - recommended.
  State: two new CIA fields (the underflows left, the pending flag), reset to 0 by node0153's "All other
  registers are reset to zero". Reference: a correction patch on am_cia.c and include/aminds/am_cia.h.
  New machine: the same two files (R0561's lazy CIA is held, not on main; if it lands first, its
  catch-up must count these underflows - a dependency named in the Release Document).
ARCHITECTURE: a documented mechanism of an existing chip (ADR-0022's deferral list names it), two new
  fields of CIA state, no new interface. Not "new CPU state". Default Gate model for Gate 3; the
  blind Gate 2 on Opus, as for every Reference correction (R0549-R0563 precedent).

=====================================================================================================
C. CHIP RAM IS NOT DECODED ABOVE $07FFFF (Toki)
=====================================================================================================
MECHANISM: ADR-0016 D1 leaves $080000-$0FFFFF "deliberately left undecoded in the A500 reference
config" and $100000-$1FFFFF "Reserved. Do not use." as UNMAPPED (reads $0000, writes ignored); H-M2
"no mirrors are modelled" (CORRECTNESS_CAMPAIGN_STATE.md:394; trigger: "schematics admitted as a
source by Francesco, hardware probing on the target, or Historical Validation"). Toki's trainer runs
from $0F0000 (t1 section 1).
SOURCES [established]:
- node00D3 (A1000, A500 and A2000 Memory Map): "00 0000 - 03 FFFF 256K Chip RAM ... 04 0000 - 07 FFFF
  256K bytes of Chip RAM (2nd 256K for A500/A2000) / 08 0000 - 0F FFFF 512K Extended chip RAM (to 1 MB
  for A2000). / 10 0000 - 1F FFFF Reserved. Do not use."
- node0005: "The Fat Agnus chip has DMA access to 512K of Chip memory ... but also allows an additional
  512K of internal slow memory ... located at ($00C0 0000)"; "ECS Fat Agnus (8372A) can access up to
  one megabyte of Chip memory."
  What the sources do NOT state (A-v): what a CPU access in $080000-$1FFFFF does on a machine with 512 KB
  of chip RAM. What they state next to it: the range IS the chip RAM region of the map ("Extended chip
  RAM"), the A500's chip RAM is 512 KB on an OCS Fat Agnus, and the reserved row says "Do not use", not
  "absent". No AHRM node mentions mirroring of RAM (the sweep's "mirror" hits are register mirrors).
SWEEP, chip ram|chip memory|extended chip|1F FFFF|08 0000, 31 nodes: USED 0005, 00D3; the other 29
  CONSULTED (general uses of "chip memory": DMA reach, allocation, examples, ECS/A3000; none states the
  decode of the range), each dispositioned in evidence/sweeps_ahrm.txt.
ORIGINAL-SOFTWARE EVIDENCE (the class admitted by ADR-0036 A1, on its terms): the Toki crack (sha256
  in evidence) writes its trainer to $0F0000 and patches the game to JMP there (t1 section 1, decoded
  at stated addresses). A released crack for the A500 that only works with the mirror is evidence that
  the A500 it was made on mirrored chip RAM there - indirect, and its failure mode is stated: a crack
  made for 1 MB chip machines would ALSO write to $0F0000 (on a 1 MB machine that is real RAM). This
  one evidence does not distinguish "mirror of 512 KB" from "1 MB of chip RAM"; both run Toki.
HYPOTHESIS-GRADE: WinUAE memory.cpp maps chip RAM over 32 banks of 64 KB ($000000-$1FFFFF) with the
  real size repeating (map_overlay 2693-2696, map_banks2 3408-3462; the CPU accessor masks, 581); only
  an ECS Agnus with the 1M-chip jumper maps a dummy bank there. vAmiga Memory.cpp:864-870 maps the
  pages above the chip RAM up to $1FFFFF as CHIP_MIRROR, unconditionally, served masked (:1491,
  Memory.h:54). The two agree for an OCS A500.
WEIGHING: no primary source decides; the map's own row names the range chip RAM; the emulators agree;
  the original-software evidence is consistent and does not discriminate on its own. H-M2's trigger
  ("Historical Validation") has fired: the evidence class is Francesco's (precedent R0556 Q1, R0563 Q1).
THE CHANGE (proposed): CPU accesses at $080000-$1FFFFF resolve to chip RAM at (address AND $7FFFF),
  timing class ARBITRATED (they are chip RAM cycles). Only the CPU's decode (resolve_cycle, the timed
  and untimed paths alike, as in the experiment; Gate 1 decides whether the storage sextet - used by the
  instruments, not by DMA - sees it too). Agnus's DMA pointers are not affected (their own masks).
  Reference: a correction patch on am_memory.c's window table/resolver. New machine: the same file.
  ADR-0016 D1's table rows for $080000-$0FFFFF and $100000-$1FFFFF and H-M2 change.
ARCHITECTURE: no new state; a map row. Default Gate model.

=====================================================================================================
D. THE HIRES FETCH AT DDFSTOP = $D8 IS ONE WORD SHORT OF WHAT PROGRAMS LAY OUT (Lionheart)
=====================================================================================================
MECHANISM: am_chipset.c bpl_ddf_window, "fact 4": the last unit is the one starting at the clamped
stop "plus - IN HIRES ONLY - one further unit, suppressed when it would start past the $D8 clamp",
which makes node0085's "only one word is fetched at this limit" mechanical (ADR-0026 D3, R0410; A1's
rounding, R0465). For DDFSTRT $30 / DDFSTOP $D8 hires: 43 words; Lionheart's trainer needs 44 (t1 s.4).
SOURCES [established]:
- node0085: "Strictly speaking, the hardware sets a rightmost limit to DDFSTOP of ($D8) and a leftmost
  limit to DDFSTRT of ($18). This gives a maximum of 25 words fetched in low resolution mode. In high
  resolution mode the maximum here is 49 words, because the rightmost limit remains ($D8) and only one
  word is fetched at this limit." Table 3-14: hires "max words fetched 49".
- node0072: "The relationship between data-fetch start and stop is DDFSTRT = DDFSTOP - (8 * (word
  count - 1)) for low resolution / DDFSTRT = DDFSTOP - (4 * (word count - 2)) for high resolution".
  For DDFSTRT $30, DDFSTOP $D8 hires the formula gives (($D8 - $30) / 4) + 2 = 44 words; for $18/$D8 it
  gives 50 - not node0085's 49. The two primary passages DISAGREE at the $D8 limit and agree everywhere
  else (the standard hires window $3C/$D4: 40 words, 640 pixels, under both).
- The model's rule is the formula everywhere except at $D8, where it applies node0085's exception
  ("fact 4"): a ratified reconciliation (ADR-0026 D3, R0410), which Lionheart now tests.
SWEEP, DDFSTOP|DDFSTRT|data-fetch, 35 nodes, dispositions in evidence/sweeps_ahrm.txt: USED 0072, 0085,
  0092; no other node gives a hires count at a stop of $D8.
HYPOTHESIS-GRADE: WinUAE custom.cpp - HARD_DDF_STOP $D8 (:1864), OCS hard stop at hpos $D7
  (:10325-10335), the current 8-cycle fetch unit finishes and one more full unit follows
  (one_fetch_cycle_0 :4830-4838; estimate_last_fetch_cycle :2093-2127): 44 words for $30-$D8, 50 for
  $18-$D8. vAmiga SequencerBpl.cpp: the hard stop is a signal at $D8 (:32), the stop request ends the
  unit and one last full unit follows (:208-224, :640-647): 44 and 50. Neither comments on node0085's
  sentence. They agree with each other and with the program.
ORIGINAL-SOFTWARE EVIDENCE (ADR-0036 A1 terms): Lionheart A's trainer program lays out 88-byte rows
  with modulo 0 for DDFSTRT $30 / DDFSTOP $D8 hires (t1 s.4, decoded at stated addresses): its authors
  saw a readable screen, which requires 44 words. Failure mode stated: a program can be wrong; but a
  released cracktro whose whole content is this one text screen would have been seen garbled by every
  user.
WEIGHING (Family B, B-ii): two PRIMARY passages disagree at $D8: node0072's formula (a general rule
  stated as the relationship between the two registers) and node0085's narrative maximum with its
  exception ("only one word is fetched at this limit"). The model followed node0085 at the limit.
  The original-software evidence (Lionheart's trainer at $30/$D8, 44 words) and both emulators (44 and
  50) side with the formula. Not a count (B-iii): the emulators are hypothesis-grade and do not vote;
  the program is one executable statement about one configuration; what discriminates is that the
  formula is the manual's own rule and the exception sentence is the only text against it. B-iv: the
  exception was a recorded resolution (R0410), so re-deciding it needs this new evidence explicitly -
  Lionheart is that evidence. Gate 0 recommends the formula at $D8 too (44/50) and records node0085's
  "49 ... only one word" as the dissent, with its trigger (an original-hardware observation of a
  $18-$D8 hires line). The decision re-opens a ratified rule: Francesco's (question Q4).
THE CHANGE (proposed): in hires the unit after the stop is always fetched, also when it starts at $DC
  (past the clamp) - i.e. the clamp bounds where the stop can be, and the last unit pair completes.
  The window then ends at $E0 for a stop of $D8 (hpos $DC-$DF claimed by planes 4,2,3,1 at most;
  the line is 227 CCK, $E2 last): ADR-0026's bound "a clamped window always ends by $DF (lores) or $DB
  (hires)" moves to $DF for hires as well - the 68000's twelve guaranteed slots at hpos $00-$17 are
  untouched. Reference: a correction patch on am_chipset.c (bpl_ddf_window and its comment). New
  machine: the same function (inlined into the per-colour-clock tick).
ARCHITECTURE: no new state. Default Gate model.

=====================================================================================================
E. THE ADDRESS-ERROR FRAME STACKS THE FAULTING INSTRUCTION'S OWN ADDRESS (Shinobi)
=====================================================================================================
MECHANISM: am_cpu_raise_address_error pushes cpu->pc, which data handlers never advance before their
accesses succeed: "The pushed pc in the resulting frame is the faulting instruction's OWN address ...
Real hardware pushes a less deterministic 'in the vicinity' value ... this codebase's own choice is the
more debuggable one and is disclosed" (ADR-0011 :105-110). CORRECTNESS_CAMPAIGN_STATE.md:460 put the
stacked PC "out of scope on documentary grounds - the manual calls the stacked PC unpredictable".
Shinobi's protection RTEs through the frame (t1 s.2a): with the instruction's own address it loops.
SOURCES [established]:
- UM 6.2.4 (p.6-11): "for bus error and address error, the value stacked for the program counter is
  unpredictable and may be incremented from the address of the instruction that caused the error."
- UM 6.3.9.1 (p.6-16): "The value saved for the program counter is advanced 2-10 bytes beyond the
  address of the first word of the instruction that made the reference causing the bus error. If the
  bus error occurred during the fetch of the next instruction, the saved program counter has a value
  in the vicinity of the current instruction".
- UM 6.3.10 (p.6-19): "The exception processing sequence is the same as that for a bus error,
  including the information to be stacked, except that the vector number refers to the address error
  vector."
- PRM Appendix B, Figure B-2 (PDF p.630), the MC68000 bus/address error frame (layout only).
  Weighing within the primary (B-ii): 6.2.4's "unpredictable" is the general sentence; 6.3.9.1 is the
  specific one and BOUNDS it (2-10 bytes, never 0). The campaign's "out of scope" rested on the general
  sentence only (a B2-type isolation); the model's value (+0) is outside the specific sentence.
SWEEP: UM pages with "address error": 4 8 91 92 93 94 96 100 101 102 103 104 116 127 140 (used: 96,
  101, 104 (6.3.10), 127 (Table 8-14: 50(4/7)); 4/8 contents, 91-94 the exception overview and
  priority table, 100 tracing (address error aborts a traced instruction), 102-103 the frame figure and
  the M68010 text, 116/140 timing tables: consulted, no PC value); PRM 8/9 (contents), 629/630/633
  (vector table, frame figures): consulted.
HYPOTHESIS-GRADE: for TST.L $0001.W at X both emulators stack X+4 - WinUAE gencpu.cpp counts the
  instruction words fetched before the fault (5430, 3592-3595, 3721-3729, 3267-3270; newcpu.cpp
  7587-7588; per-instruction adjustments only for SUBX/SBCD/ADDX/ABCD/CMPM/MOVE from SR and MOVE
  writes); Moira (vAmiga) stacks reg.pc at the faulting read (advanced 2 per word consumed) with a
  per-mode table (-2 for d16(An), d8(An,Xn) and the PC-relative modes, +2 for byte/word -(An))
  (MoiraExec_cpp.h:25-30, MoiraDataflow_cpp.h:836-842). They agree on this case and differ in general.
WEIGHING: "advanced 2-10 bytes" is primary and rules out +0; WHICH value in 2..10 is not stated -
  that part is a convention. Two candidate rules for Gate 1:
  E1 the address after the last instruction word consumed before the faulting access (WinUAE's rule;
     +4 here); E2 E1 with Moira's per-mode table. Recommended: E1 (one rule, within 2..10 for every
     68000 instruction, the emulator agreement on Shinobi's case); E2's table recorded as the dissent.
THE CHANGE: the data-access address-error frame pushes the PC of the next unconsumed instruction word.
  This needs a count the model does not keep: handlers do not advance cpu->pc until success, so the
  CPU must know, at the fault, how many extension words the instruction has consumed - new per-
  instruction CPU state (or a per-handler argument). The instruction-fetch case (odd PC) keeps today's
  value (the vicinity clause; Gate 1 to confirm). The IR field placeholder ($0000, ADR-0010) is NOT
  needed by any title here: unchanged. Reference: a correction patch on am_cpu.c (the primitive and the
  four data_* wrappers' callers' word count). New machine: the same.
ARCHITECTURE: NEW CPU STATE (the words-consumed count) in the 68000 model -> Gate 3 escalates to Opus
  (rule 13), Gate 2 blind on Opus.

=====================================================================================================
F. THE 68000 TRACE EXCEPTION IS NOT MODELLED (Last Ninja 3)
=====================================================================================================
MECHANISM: "9 (Trace): no code generates it yet" (am_cpu.c:1731). SR.T is stored (MOVE to SR, ORI to
SR, RTE load it; exception entry clears it) and never acted on. Last Ninja 3's trace-vector decoder
(t1 s.3b) runs off the rails.
SOURCES [established]:
- UM 6.3.8 Tracing (pp.6-15, 6-16): "If the T bit is set (on) at the beginning of the execution of an
  instruction, a trace exception is generated after the instruction is completed. If the instruction
  is not executed because an interrupt is taken or because the instruction is illegal or privileged,
  the trace exception does not occur. The trace exception also does not occur if the instruction is
  aborted by a reset, bus error, or address error exception. If the instruction is executed and an
  interrupt is pending on completion, the trace exception is processed before the interrupt exception.
  During the execution of the instruction, if an exception is forced by that instruction, the
  exception processing for the instruction exception occurs before that of the trace exception. ...
  consider the arrival of an interrupt during the execution of a TRAP instruction while tracing is
  enabled. First, the trap exception is processed, then the trace exception, and finally the interrupt
  exception." And: "After the execution of the instruction is complete and before the start of the
  next instruction, exception processing for a trace begins. A copy is made of the status register.
  The transition to supervisor mode is made, and the T bit of the status register is turned off,
  disabling further tracing. The vector number is generated to reference the trace exception vector,
  and the current program counter and the copy of the status register are saved on the supervisor
  stack. ... The saved value of the program counter is the address of the next instruction."
- UM Table 8-14 (p.8-11): "Trace 34 (4/3)".
- PRM (STOP, p.539 of the PDF): "A trace, interrupt, or reset exception causes the processor to resume
  instruction execution. A trace exception occurs if instruction tracing is enabled (T0 = 1, T1 = 0)
  when the STOP instruction begins execution." [The family text; for the 68000 the T bit is SR bit 15.]
- PRM Figure 1-8 (PDF p.22): the status register, "T1 T0 ... TRACE ENABLE".
  The rule set is fully stated: sampled at the start of an instruction, taken after it, not taken for
  illegal/privileged/aborted instructions, after the instruction's own exception, before a pending
  interrupt, frame = SR + next PC (group 1/2 short frame), cost 34(4/3).
SWEEP: UM pages with trace/tracing: 4 17 74 86 91 92 93 94 96 97 98 100 101 116 127 140 183 (used:
  93-94 (priority table, Table 6-3: trace in group 1 "Exception Processing Begins before the Next
  Instruction"), 96, 100, 101, 127; consulted: 4/17 contents and SR figure, 74/86 bus-state notes, 97-98
  interrupts, 116/140 timing tables, 183 the M68008 appendix); PRM 21/22 (SR), 539/545 (STOP/LPSTOP),
  629 (vector 9 = Trace); 92/404 (FPU, irrelevant).
HYPOTHESIS-GRADE: WinUAE newcpu.cpp (do_specialties 4723-4747, MakeFromSR_x 2502-2514,
  exception_check_trace 2535-2549) and Moira (Moira.cpp:327-344, MoiraExceptions_cpp.h:445-458) agree
  with every sentence above, and fill two gaps the UM leaves: an SR write that SETS T is not itself
  traced (T was clear at its start), one that CLEARS T is; TRAP/TRAPV/CHK/divide-by-zero keep the trace
  pending (taken right after the exception's entry, stacking the handler address - the UM's TRAP
  example); illegal/privilege/line-A/F/address/bus error drop it; a traced STOP is ended by the trace.
THE CHANGE: a trace exception after every instruction that began with T = 1 and was not illegal,
  privileged or aborted; after the instruction's own exception if any; before a pending interrupt;
  vector 9, the short frame, T cleared, S set, 34(4/3). Reference: a correction patch on am_cpu.c (the
  execute epilogue, the exception-entry cell for vector 9) and on the boundary poll's ordering in
  am_machine.c/am_bus.c if the interrupt check must follow it (Gate 1 decides where the boundary is).
  New machine: the same files.
ARCHITECTURE: A NEW CPU MECHANISM (a pending-trace condition at the instruction boundary, and its
  interplay with the interrupt poll of convention H-7 / ADR-0023 A2-A3 just re-ratified for R0563) ->
  Gate 3 on Opus; blind Gate 2 on Opus. Its own ADR (a new number, ADR-0087), since ADR-0009's
  exception-entry primitive covers entry only.

=====================================================================================================
G. VPOSW'S LONG-FRAME BIT IS IGNORED, AND A NON-INTERLACED FIELD IS FORCED SHORT (Shinobi)
=====================================================================================================
MECHANISM: (1) VPOSW ($DFF02A) is unclaimed (ADR-0025 D4: "writing the beam counters would let a
memory access move Master Machine Time backwards"), so every write is dropped, the LOF bit included;
(2) at a field wrap with LACE clear the model FORCES the field flop to 0, the short 312-line field
(am_timing.c:195, C-IL3; I-6's value, ADR-0040 D1). Shinobi polls for line 312 (t1 s.2b).
THE VPOSW WRITE THAT MATTERS [established, original Commodore system software - the ADR-0036 A1
class]: the v7 probe logs exactly one VPOSW write in the first 3,000 fields of BOTH Shinobi and
Workbench 1.3, at field 105, from Kickstart 1.3 itself (sha256 in evidence). The code, decoded from the
ROM at stated offsets ($FCAF2A-$FCAF94, graphics.library's display initialisation):
    $FCAF58 MOVE.W #$2C81,DIWSTRT / $FCAF5E MOVE.W #$F4C1,DIWSTOP / DDFSTRT $38 / DDFSTOP $D0
    $FCAF70 MOVEQ #0,D0 / MOVE.W VHPOSR,D0 / ANDI.L #$FF00 / CMPI.L #$FF00 / BEQ $FCAF70
    $FCAF84 MOVEQ #0,D0 / MOVE.W VPOSR,D0 / ORI.L #$8000,D0 / MOVE.W D0,VPOSW ; LOF := 1
    $FCAF94 RTS
  So on the original machine Kickstart 1.3 sets the long-frame bit at boot, and with LACE clear the
  flop is then never toggled: every later non-interlaced field is LONG, 313 lines (0..312). This is
  what Shinobi's protection relies on (it polls for 312 after Kickstart booted it). It is ALSO why the
  two emulators differ (t2 hypothesis-grade below): WinUAE clears LOF at a hard reset and honours the
  VPOSW write - after Kickstart's write it runs 313-line fields; vAmiga starts long at reset. Both end
  long after the Kickstart boot; the model never does.
SOURCES [established]:
- node0045 (VPOSR, VPOSW): "VPOSW 02A W A Write vertical most significant bit (and frame flop) ...
  USE LOF ... V8 ... LOF=Long frame (auto toggle control bit in BPLCON0)".
- node015F (Table 7-5): "VPOSR ... Bit 15 LOF (Long-frame bit). Used to initialize interlaced
  displays. ... Bit 0 High bit of the vertical position (V8). Allows PAL line counts (313) to appear
  in PAL versions of the Amiga." "VPOSW Write only Bits same as VPOSR above."
- node004D: "there are also long and short fields (interlace only). In NTSC, the fields are 262, then
  263 lines and in PAL, 312, then 313 lines."
- node018A (light pen): "VPOSR: Bit 15 Long frame/short frame. 0=short frame".
- node0085 Table 3-13: PAL Normal 283 displayable lines (I-6's corroboration of 312 = 283 + 29).
  Weighing within the primary: the frame flop IS writable through VPOSW (node0045, node015F) - that is
  stated, and the model's ADR-0025 D4 dropped it for a reason that applies to the counter bits only
  (bit 15 does not move machine time). "Auto toggle" belongs to LACE; nothing states that a
  non-interlaced wrap FORCES the flop to 0 (C-IL3 is a convention, ADR-0040). Table 3-13's 283 is a
  count of DISPLAYABLE lines in a "normal" frame; it does not say which value the flop holds after
  Kickstart wrote it.
SWEEP, VPOSW|VPOSR|LOF|long frame|long field|short frame, 17 nodes: USED 0045, 004D, 015F, 018A, 0085
  (by link); CONSULTED (one line each in evidence/sweeps_ahrm.txt): 0011/0060 (register lists), 00A2/00A3/00A6/00AD (ECS: VTOTAL "the number of
  lines in a field(+1) ... if the INTERLACE bit is set ... long field (+2)" - ECS programmable sync,
  not OCS), 010E/017E/0189 (light pen), 01AC (include), 0285/0289 (index), 02CD (Commodore's example:
  "If LOF = 0, this is a short frame" - reads LOF, consistent with either value).
HYPOTHESIS-GRADE: WinUAE custom.cpp - frame = maxvpos(312) + lof_store (:12569-12574); toggled at
  vsync only when LACE (:12050-12052); hard reset lof_store = 0 (:14222); VPOSW writes it
  (:7768-7770); 313 lines = 49.92 Hz, 312 = 50.08 Hz (:7030-7032, the subagent's arithmetic). vAmiga
  Agnus.cpp:114-115 "Start with a long frame", toggled only with LACE (Beam.cpp:278), VPOSW writes it
  (AgnusRegs.cpp:282-296). They disagree at power-on and agree after Kickstart's VPOSW write.
THE CHANGE (proposed):
  G1 VPOSW bit 15 writes the field flop (LOF), at once (the current field's length is decided at its
     wrap). The other VPOSW bits and VHPOSW stay unclaimed (ADR-0025 D4's reason holds for them).
  G2 a field wrap with LACE clear KEEPS the flop (C-IL3 re-decided: no forcing). With LACE set it
     toggles as today.
  G3 the reset value stays 0 (I-6's value, WinUAE's), so the boot fields are short until Kickstart's
     write at field 105 - every title that boots Kickstart then runs 313-line fields.
  Reference: a correction patch on am_timing.c (the wrap) and am_memory.c (the VPOSW claim; the decode
  map, am_chipset_custom_decode, if the claim goes through the chipset's table) - the memory may not hold
  a clock pointer (ADR-0025 Alternative B), so the write must reach the flop through the existing bus
  seam (Gate 1). New machine: the same, plus every reader of the flop that assumes a short
  non-interlaced field (the presentation's per-field line count, the HAL's field pacing) - see t3.
ARCHITECTURE: no new state (the flop exists), but a new WRITE PATH into the master clock's state and the
  largest blast radius of the seven (every field after Kickstart's boot is one line longer). Opus for
  the blind Gate 2; Gate 3 Sonnet by default unless Gate 2 says otherwise.

=====================================================================================================
H. OUT OF SCOPE, NAMED: THE DOUBLE FAULT HALTS THE 68000
=====================================================================================================
UM 6.3.10 (p.6-19): "if an address error occurs during the exception processing for a bus error,
address error, or reset, the processor is halted." The model re-enters the vector (Pang's crash on the
unfixed machine, survey 4.1). No title of the survey needs it: it changes only what a crash looks like
(a frozen machine instead of a slide). Recommended OUT of R0565, as a register row with this source as
its trigger-free ground (question Q8).
