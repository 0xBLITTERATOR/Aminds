R0565 GATE 1 - CITATION CHECK OF GATE 0'S PRIMARY SOURCES (t2_sources.md, t4_adr_drafts.md)
2026-11-22. Opus 5.5. Read-only check (Manifest 6.4: a citation that does not carry its claim is BLOCKING).
Sources read in place:
- AHRM corpus /home/francesco/ahrm_adcd21/txt (node files, whitespace flattened for matching).
- MC68000UM.pdf sha256 89b690b1923f8a3cff508567090bcab0bcd07511c2deff8ffa393a08efda18e1 and M68000PRM.pdf
  sha256 06e4864b78da0e815054cead9326b7ec9914661f240fd39a455f2061ff47c4e8 (both = evidence/inputs_sha256.txt),
  at /home/francesco/aminds-build/r0565-scratch/manuals/, text extracted afresh with pypdf (not Gate 0's um.txt).
Locators: "printed p." is the page number the PDF prints; "PDF n" the physical page.
Verdicts: VERIFIED / WRONG LOCATOR / MISQUOTED / NOT CARRIED / OMITTED ADJACENT TEXT (an A-v matter) / INFERRED
(the claim is a reasoned step, not a sentence of the source: acceptable if labelled so).

=====================================================================================================
1. ONE LINE PER CITATION
=====================================================================================================
A (WORDSYNC)
 A1  node0195 "If the WORDSYNC bit ... the following word from the disk ... resync every time" ......... VERIFIED
 A2  node0195 "the DSKSYNC bit in INTREQ ... independent of the WORDSYNC enable" ......................... VERIFIED
 A3  node0194 bit 10 "enables synchronizing and STARTING OF DMA on disk read of a word" ................. MISQUOTED
     (cosmetic: the source is lower case, "enables synchronizing and starting of DMA on disk read of a word";
     Gate 0's capitals are unmarked emphasis. Quote it as written, or mark "[emphasis added]".)
 A4  node0192 "turned on twice ... 4. Write this value again into the DSKLEN register. This actually
     starts the DMA." ...................................................................................... VERIFIED
B (CIA serial output)
 B1  node0140 the whole quoted paragraph (1/2 the underflow rate; continuous mode and start; "Transmission
     will start following a write"; "After eight CNT pulses, an interrupt is generated"; reload; "SP will
     remain at the level of the last data bit transmitted"; MSB first) ................................... VERIFIED
     (16 underflows = 8 pulses x 2 is INFERRED arithmetic from "1/2 the underflow rate" and "eight CNT
     pulses"; the node does not state 16. Label it so, as t2 does.)
 B2  node013E "buffered, 8-bit synchronous shift register ... CRA6 selects input or output mode ... one
     shift register is used for the keyboard" ............................................................ VERIFIED
 B3  node0146 CRA6 "SPMODE 1 = Serial port=output (CNT is the source of the shift clock)" ................ VERIFIED
 B4  node0147 CRA bitmap (0=input / 1=output) .............................................................. VERIFIED
 B5  node0142 "Any interrupt will set the corresponding bit in the DATA register"; mask -> IR and /IRQ ... VERIFIED
 B6  node0142 "SP is bit 3" ................................................................................ WRONG LOCATOR
     node0142 lists the five sources but carries no bit numbers. The bit layout is node0143 (Read ICR:
     "D ICR IR 0 0 FLG SP ALRM TB TA", SP = D3) and node0144 (Write mask: "S/C x x FLG SP ALRM TB TA").
     Cite node0143/node0144 for bit 3.
 B7  node0141 "Both CNT and SP outputs are open drain" ................................................... VERIFIED
 B8  node0153 "All other registers are reset to zero" ..................................................... VERIFIED
     (context: the 8520's RES input pin, "A low on the RES pin resets all internal registers ... The
     timer control registers are set to zero and the timer latches to all ones. All other registers are
     reset to zero." It carries the claim that new SDR-transmit state resets to 0 only as an INFERENCE:
     the node speaks of registers; an internal transmit counter is not a named register.)
 B9  node0197 quoted as "The keyboard is interfaced to the system via the serial port" .................. MISQUOTED
     Exact: "The keyboard is interfaced to the system via the serial shift register on one of the 8520
     CIA chips. The keyboard data line (KDAT) is connected to the SP pin, the keyboard clock (KCLK) is
     connected to the CNT pin." (The claim, the wiring, is carried.)
 B10 node0198 handshake "pulsing the SP line low" ........................................................ VERIFIED
     (exact: "This handshake is issued by the processor pulsing the SP line low then high"; "at least 85
     microseconds for operation with all models")
 B11 node0172/node0173 (keyboard protocol, KDAT pulse low >= 1 us, 85 us) ................................ VERIFIED
C (chip RAM repeat)
 C1  node00D3 rows "00 0000 - 03 FFFF 256K Chip RAM ... 04 0000 - 07 FFFF 256K bytes of Chip RAM (2nd 256K
     for A500/A2000) / 08 0000 - 0F FFFF 512K Extended chip RAM (to 1 MB for A2000). / 10 0000 - 1F FFFF
     Reserved. Do not use." ................................................................................. VERIFIED
 C2  node0005 "The Fat Agnus chip has DMA access to 512K of Chip memory ... additional 512K of internal slow
     memory ... located at ($00C0 0000)"; "ECS Fat Agnus (8372A) can access up to one megabyte" ........... VERIFIED
     (adjacent, worth stating in the ADR: Table 1-1 gives the A500 "Chip RAM (base model) 512K, Maximum
     Chip RAM 1 MB"; the 1 MB maximum is ECS's, node0005's own sentence.)
 C3  "no AHRM node mentions mirroring of RAM" ............................................................... not re-swept here
     (a sweep claim; evidence/sweeps_ahrm.txt holds it; no counter-example met in the nodes read.)
D (hires DDFSTOP $D8)
 D1  node0085 "Strictly speaking, the hardware sets a rightmost limit to DDFSTOP of ($D8) ... In high
     resolution mode the maximum here is 49 words, because the rightmost limit remains ($D8) and only one
     word is fetched at this limit."; Table 3-14 "max words fetched 25 49" ................................ VERIFIED
 D2  node0072 "DDFSTRT = DDFSTOP - (8 * (word count - 1)) for low resolution / DDFSTRT = DDFSTOP - (4 *
     (word count - 2)) for high resolution" .................................................................. VERIFIED
     (arithmetic checked: ($D8-$30)/4+2 = 44; ($D8-$18)/4+2 = 50; $3C/$D4 = 40.)
 D3  node0092 (DDFSTRT/DDFSTOP bits, "bit H3 only respected in Hires Mode") ............................... VERIFIED
     (it gives no word count; "USED" only for the register format.)
E (address-error stacked PC)
 E1  "UM 6.2.4 (p.6-11): ... unpredictable and may be incremented from the address of the instruction
     that caused the error." ................................................................................. WRONG LOCATOR
     The sentence is in 6.2.5 Exception Processing Sequence, printed p.6-11 (PDF 96). 6.2.4 is Exception
     Stack Frames, printed p.6-9 (PDF 94). Page right, section wrong; t4 draft 5 A1.3 and t2 E repeat it.
     Exact: "The stacked program counter value usually points to the next unexecuted instruction.
     However, for bus error and address error, the value stacked for the program counter is unpredictable
     and may be incremented from the address of the instruction that caused the error."
 E2  UM 6.3.9.1 (printed p.6-16, PDF 101) "The value saved for the program counter is advanced 2-10 bytes
     beyond the address of the first word of the instruction that made the reference causing the bus
     error. If the bus error occurred during the fetch of the next instruction, the saved program counter
     has a value in the vicinity of the current instruction" ............................................... VERIFIED
     (the source prints an en dash, "2–10"; continues "..., even if the current instruction is a branch,
     a jump, or a return instruction.")
 E3  UM 6.3.10 (printed p.6-19, PDF 104) "The exception processing sequence is the same as that for a bus
     error, including the information to be stacked, except that the vector number refers to the address
     error vector." ............................................................................................ VERIFIED
 E4  draft 5 A1.2 "the instruction-fetch trigger (an odd PC) keeps today's value (the UM's 'vicinity'
     clause)" .................................................................................................... INFERRED
     The vicinity clause speaks of a fault "during the fetch of the next instruction" and says only "a
     value in the vicinity of the current instruction"; it does not carry "today's value" - that value is
     a convention within "vicinity", and must be stated as one.
 E5  PRM Appendix B Figure B-2 "MC68000 Bus or Address Error Exception Stack Frame" (printed p.B-3, PDF 630) VERIFIED
 E6  UM Table 8-14 "Address Error 50(4/7)" (printed p.8-11, PDF 127) ...................................... VERIFIED
F (trace)
 F1  UM 6.3.8 Tracing (printed pp.6-15 and 6-16, PDF 100-101): every sentence t2 quotes ................. VERIFIED
 F2  "The saved value of the program counter is the address of the next instruction." (p.6-16) .......... VERIFIED
 F3  UM Table 6-3 (printed p.6-9, PDF 94): group 1 "Trace / Interrupt / Illegal / Privilege - Exception
     Processing Begins before the Next Instruction" ......................................................... VERIFIED
 F4  UM Table 8-14 "Trace 34(4/3)" (printed p.8-11, PDF 127) .............................................. VERIFIED
 F5  PRM STOP (printed p.6-85, PDF 539) "A trace, interrupt, or reset exception causes the processor to
     resume instruction execution. A trace exception occurs if instruction tracing is enabled (T0 = 1, T1
     = 0) when the STOP instruction begins execution." ..................................................... VERIFIED
     (family text; the UM has no trace-and-STOP sentence: see (f).)
 F6  PRM Figure 1-8 Status Register (printed p.1-11, PDF 22), "T1 T0 ... TRACE ENABLE" ................... VERIFIED
     but it is the FAMILY SR (T1/T0, M bit). The 68000's own SR is UM 2.1.3 Figure 2-4 (printed p.2-3,
     PDF 17): "T S I2 I1 I0 X N Z V C", bit 15 "TRACE MODE"; text: "Additional status bits indicate that
     the processor is in the trace (T) mode". t2's bracket "[for the 68000 the T bit is SR bit 15]" has no
     cited carrier: cite UM Figure 2-4.
 F7  "PRM Appendix B vector 9" ................................................................................ VERIFIED, locator
     PRM Table B-1 Exception Vector Assignments (printed p.B-2, PDF 629): "9 024 Trace". The 68000's own:
     UM Table 6-2 Exception Vector Assignment (printed p.6-7, PDF 92): "9 9 36 024 SD Trace". Prefer the UM.
 F8  draft 6 D1 "the short frame (PC of the next instruction, SR)" ....................................... VERIFIED
     carriers: 6.3.8 p.6-16 (PC, SR copy); UM 6.2.5 p.6-11 "Group 1 and 2 exceptions use a short format
     exception stack frame"; PRM Figure B-1 "MC68000 Group 1 and 2 Exception Stack Frame" (p.B-3).
 F9  draft 6 D2 "No trace after an instruction that is illegal (4), privileged (8), line-A/F (10/11) ..." . PARTLY INFERRED
     6.3.8 names "illegal or privileged" and "reset, bus error, or address error". Line A/F are not named
     in 6.3.8; UM 6.3.6 (printed p.6-14) titles them "Illegal and Unimplemented Instructions" ("Word
     patterns with bits 15-12 equaling 1010 or 1111 are distinguished as unimplemented instructions, and
     separate exception vectors are assigned") and handles them with illegal instructions. Their inclusion
     is an inference from 6.3.6 (+ WinUAE/Moira); label it so.
 F10 draft 6 D3 "the trace frame stacks the handler's first address (UM 6.3.8's TRAP example)" .......... NOT CARRIED by 6.3.8
     6.3.8's example says only the order: "First, the trap exception is processed, then the trace
     exception, and finally the interrupt exception. Instruction execution resumes in the interrupt
     handler routine." The return chain that implies the trace frame's PC is the TRAP handler's first
     address is UM 6.2.3 Multiple Exceptions (printed p.6-8, PDF 93): "if simultaneous trap, trace, and
     interrupt exceptions are pending, the exception processing for the trap occurs first, followed
     immediately by exception processing for the trace and then for the interrupt. When the processor
     resumes normal instruction execution, it is in the interrupt handler, which returns to the trace
     handler, which returns to the trap execution handler." Cite 6.2.3 (the PC value is still an
     inference from "returns to the trap execution handler").
 F11 draft 6 D4 "interrupt processed AFTER the trace ... interrupt handler runs first" ................... VERIFIED
     6.3.8 ("processed before the interrupt exception"; "Instruction execution resumes in the interrupt
     handler routine") and 6.2.3 p.6-8: "if an interrupt request occurs during the execution of an
     instruction while the T bit is asserted, the trace exception has priority and is processed first.
     Before instruction execution resumes, however, the interrupt exception is also processed, and
     instruction processing finally commences in the interrupt handler routine." Also "Within group 1,
     trace has priority over external interrupts".
 F12 draft 6 D5 (SR write setting T not traced, clearing T traced) ....................................... INFERRED
     (consequence of "set (on) at the beginning of the execution of an instruction"; labelled as such.)
 F13 UM 6.2.5 "the T bit is cleared, which allows the exception handler to execute unhindered by
     tracing" (p.6-11) - an extra carrier for "T cleared" at every exception entry ........................... available
H (double fault)
 H1  UM 6.3.10 (p.6-19) "if an address error occurs during the exception processing for a bus error,
     address error, or reset, the processor is halted." ...................................................... VERIFIED
G (VPOSW / LOF)
 G1  node0045 "VPOSW 02A W A Write vertical most significant bit (and frame flop) ... USE LOF ... V8
     LOF=Long frame (auto toggle control bit in BPLCON0)" .................................................. VERIFIED
 G2  node015F Table 7-5 "Bit 15 LOF (Long-frame bit). Used to initialize interlaced displays." ... "Bit 0
     High bit of the vertical position (V8). Allows PAL line counts (313) to appear in PAL versions of the
     Amiga." ... "VPOSW Write only Bits same as VPOSR above." ............................................... VERIFIED
     (adjacent: "VHPOSW ... Used for counter synchronization with chip test patterns.")
 G3  node004D "there are also long and short fields (interlace only). In NTSC, the fields are 262, then 263
     lines and in PAL, 312, then 313 lines." .................................................................. VERIFIED
     OMITTED ADJACENT TEXT (A-v, must be weighed at Gate 1): the same node, earlier: "The vertical beam
     position can be resolved to one line, with a maximum value of 255. There are actually 262 NTSC (312
     PAL) possible vertical positions." Read alone it gives the non-interlaced PAL field 312 positions
     (the short field). It is a Copper-WAIT narrative, and "(interlace only)" makes long/short a property
     of interlace without saying which length a non-interlaced field has; but it is primary text next to
     the cited sentence that leans toward 312, and t2's G weighing does not mention it. It should be
     recorded with node0085's Table 3-13 (283 = 312 - 29) as the text that reads the other way, and G2
     (non-interlaced wrap keeps LOF) stated as the convention it is.
 G4  node018A "VPOSR: Bit 15 Long frame/short frame. 0=short frame" ...................................... VERIFIED
 G5  node0085 Table 3-13 "PAL Normal 283" displayable lines ............................................... VERIFIED
 G6  draft 7 G1 "the Copper cannot write below $40, node0052 (COPCON danger bit)" ......................... CARRIED, but by the
     wrong part of node0052. VPOSW ($02A) is in the range the Copper "cannot affect at all", not in the
     danger-bit range. See (a). Cite node0052's "$00 to $3E inclusive" sentence; drop "(COPCON danger bit)".
 G7  node02CD (hires_playfield.asm) "If LOF = 0, this is a short frame" .................................. VERIFIED
     (an INTERLACED example, BPLCON0 $9204; consistent with either non-interlaced value, as t2 says.)
Repository quotations checked in passing (not primary sources): ADR-0022 "Discharge: the MOS 8520
datasheet, if Francesco admits it as a source" (docs/adr/0022:226-227, inside convention CC-5) VERIFIED;
ADR-0022 "Output mode remains deferred ... no consumer yet" (:237-239) VERIFIED; ADR-0011 "OWN address ...
disclosed" (:105-110) VERIFIED; CORRECTNESS_CAMPAIGN_STATE.md:394 H-M2 VERIFIED; :460-462 "out of scope on
documentary grounds - the manual calls the stacked PC 'unpredictable'" VERIFIED (the sentence starts at 460);
am_cpu.c:1731 "9 (Trace): no code generates it yet" VERIFIED in both src/machine and reference/src/machine.

=====================================================================================================
2. THE SIX SPECIFIC QUESTIONS
=====================================================================================================
(a) node0052 (Using the Copper Registers / Control Register), exact:
    "The Copper can access some special-purpose registers all of the time, some registers only when a
    special control bit is set to a 1, and some registers not at all. The registers that the Copper can
    always affect are numbered $80 through $FF inclusive. ... Those it cannot affect at all are numbered
    $00 to $3E inclusive. The Copper control register is within this group ($00 to $3E). The rest of the
    registers, from $40 to $7E, are protected by a bit in the Copper control register. ... This bit, called
    CDANG (for Copper Danger Bit) protects all registers numbered between $40 and $7E inclusive."
    So VPOSW ($02A) is in "$00 to $3E": the Copper cannot write it at all, whatever CDANG holds. The claim
    "the Copper cannot write VPOSW" is carried; the attribution "(COPCON danger bit)" is not - CDANG governs
    $40-$7E only. (ECS changes this - out of scope; not checked.)
(b) node0140: yes, both. "Data is shifted out on the SP pin at 1/2 the underflow rate of Timer A." and
    "After eight CNT pulses, an interrupt is generated to indicate that more data can be sent." (also "If
    no further data is to be transmitted after the eighth CNT pulse, CNT will return high and SP will
    remain at the level of the last data bit transmitted.") The figure 16 is not written; it is the product.
(c) node0153 (Interface Signals / RES - reset input), exact: "A low on the RES pin resets all internal
    registers. The port pins are set as inputs and port registers to zero (although a read of the ports
    will return all highs because of passive pull-ups). The timer control registers are set to zero and
    the timer latches to all ones. All other registers are reset to zero." Context: the 8520's hardware
    reset input. Yes, the sentence is there.
(d) UM Table 8-14 Exception Processing Execution Times (8.12, printed p.8-11, PDF 127), exact rows:
    "Address Error 50(4/7)" and "Trace 34(4/3)" (also "Bus Error 50(4/7)", "Illegal Instruction 34(4/3)",
    "Interrupt 44(5/3)*", "TRAP Instruction 34(4/3)"). The intro (p.8-10/8-11): "The numbers of clock
    periods include the times for all stacking, the vector fetch, and the fetch of the first instruction of
    the handler routine."
(e) Yes. UM 6.3.8, printed p.6-16 (PDF 101): "The vector number is generated to reference the trace
    exception vector, and the current program counter and the copy of the status register are saved on the
    supervisor stack. On the MC68010, the format/offset word is also saved on the supervisor stack. The
    saved value of the program counter is the address of the next instruction. Instruction execution
    commences at the address contained in the trace exception vector."
(f) The UM has NO sentence on trace and STOP. 6.3.8 does not mention STOP; the UM mentions STOP only as
    privileged (6.3.7 list), in its timing tables ("STOP 4(0/0)"), and in the processing-states
    introduction to section 6 (printed p.6-1): "A special case of the normal state is the stopped state,
    resulting from execution of a STOP instruction. In this state, no further memory references are made."
    The trace-ends-STOP rule rests on the PRM's STOP page alone (printed p.6-85, PDF 539, quoted at F5),
    family text written with T1/T0; ADR-0087 D6 must cite the PRM and say it is the family description.

=====================================================================================================
3. SUMMARY OF WHAT GATE 1 MUST FIX IN THE TEXTS
=====================================================================================================
1. ADR-0011 A1 (and t2 E): "UM 6.2.4 (p.6-11)" -> "UM 6.2.5 (p.6-11)".
2. ADR-0022 A2 (and t2 B): SP = ICR bit 3 -> cite node0143/node0144, not node0142; node0197's quote
   corrected; node0153 reset-to-zero for the transmit counter labelled an inference.
3. ADR-0087 D3: cite UM 6.2.3 (p.6-8) for the trace frame returning to the trap handler, not 6.3.8 alone.
4. ADR-0087 D2: line-A/F labelled an inference from UM 6.3.6 (p.6-14).
5. ADR-0087: cite UM Figure 2-4 (p.2-3) for the 68000's T bit (bit 15) and UM Table 6-2 (p.6-7) for vector 9.
6. ADR-0087 D6: the PRM STOP text is the only carrier (the UM is silent); say so.
7. ADR-0040 A1 G1: node0052's "$00 to $3E inclusive ... cannot affect at all", not "(COPCON danger bit)".
8. ADR-0040 A1 weighing: record node004D's "262 NTSC (312 PAL) possible vertical positions" as adjacent
   primary text read the other way, beside Table 3-13.
9. node0194 quoted in its own case.
10. ADR-0011 A1.2: the odd-PC case's value is a convention inside "in the vicinity", not carried by the UM.
