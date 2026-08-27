# R0411 — Gate 0 research record: the Copper

**The sweep, executed FIRST and shown** (over the complete 745-node
cache): COP1LC → 15 nodes, COP2LC → 10, COPJMP → 10, COPCON → 7,
COPINS → 2, COPEN → 5, SKIP → 8; chapter 2 enumerated by title
(node0048-005F, all read); the example listings (vertb/copper
sources in the Hard_examples range) triaged. Every quotation read
from the cached HTML this session.

## F-CP1 — The instruction set and its cycle costs (node0049, verbatim)

"The Copper has only three instructions": WAIT, MOVE, SKIP. "All
Copper instructions consist of two 16-bit words in sequential memory
locations. Each time the Copper fetches an instruction, it fetches
both words. **The MOVE and SKIP instructions require two memory
cycles and two instruction words each. Because only the odd memory
cycles are requested by the Copper, four memory cycle times are
required per instruction. The WAIT instruction requires three memory
cycles and six memory cycle times; it takes one extra memory cycle
to wake up.**" — cycle-exact statements: MOVE/SKIP = 2 fetches spanning 4 CCK
(the slots' PARITY is F-CP11's finding: EVEN — this gloss's rev-1
"odd-slot" reading followed the outlier); WAIT = 3 cycles spanning
6, the third being the wake-up.

## F-CP2 — MOVE (node004A, verbatim) — and SRC-2, a source conflict on the destination ranges

IR1: bit 0 = 0; bits 8-1 = DA8-1 (register destination address);
bits 15-9 "Not used, but should be set to 0". IR2: the 16 data bits.
**The destination restriction — TWO CONFLICTING STATEMENTS:**
- node004A: "Any register whose address is $20 or above. Any
  register whose address is between $10 and $20 if the Copper danger
  bit is a 1. The Copper cannot write into any register whose
  address is lower than $10."
- node0052: "The registers that the Copper can always affect are
  numbered **$80 through $FF** inclusive. Those it cannot affect at
  all are numbered **$00 to $3E** inclusive. … The rest of the
  registers, from **$40 to $7E**, are protected by … CDANG."
These are irreconcilable as printed (**SRC-2**). node0052 is the
detailed, self-consistent statement (it names COPCON's own address
as inside the never range, explains the blitter-protection
rationale, and its ranges align with Appendix B's layout); node004A
reads as a garbled or later-chipset variant. Resolution proposed to
Gate 1: **node0052's ranges**, with node004A recorded as the
dissent; trigger: hardware evidence (an ECS question may also lurk
here — ECS relaxed CDANG's floor).

## F-CP3 — WAIT (node004B, verbatim)

"causes the Copper to wait until the video beam counters are equal
to (**or greater than**) the coordinates specified. **While waiting,
the Copper is off the bus and not using memory cycles.**" IR1: bit 0
= 1; bits 15-8 = VP; bits 7-1 = HP. IR2: bit 0 = 0; bit 15 = the
blitter-finished-disable bit ("Normally, this bit is a 1"); bits
14-8 = VE; bits 7-1 = HE. Worked example: `DC.W $9601,$FF00` waits
for line 150 ignoring horizontal.

## F-CP4 — SKIP (node0059, verbatim)

"causes the Copper to skip the next instruction if the video beam
counters are equal to or greater than the value given." Encoding
identical to WAIT "except that bit 0 of the second instruction word
is a 1".

## F-CP5 — The comparison (node005A + node004C, verbatim)

"A position bit in instruction word 1 is used in comparing … if and
only if the corresponding enable bit in instruction word 2 is set to
1. **If the corresponding enable bit is 0, the comparison is always
true.**" And the beam side (node004C, banked at R0409/F-AG11): "The
least significant bit is not used in the comparison" — HP compares
H8-H1 only, 113 positions, 4-lores-pixel resolution. Loops: "You can
change the value in the location registers at any time … the value
in the COP1LC location registers will be restored to the Copper's
program counter at the start of the vertical blanking period."

## F-CP6 — Location registers and jump strobes (nodes 0050/0051, verbatim)

COP1LCH/L, COP2LCH/L — "high 3 bits / low 15 bits" = the 18-bit
pointer shape BPLxPT already models; written as one long word to the
H register. "When you write to a Copper strobe address, the Copper
reloads its program counter from the corresponding location
register." COPJMP1 ($088) / COPJMP2 ($08A). "The Copper can write
its own location registers and strobe addresses to perform
programmed jumps."

## F-CP7 — Start, stop, reset (nodes 0055/0056/0057, verbatim)

node0056 (read at R0407): "At power-on or reset time, you must
initialize one of the Copper location registers … before Copper DMA
is turned on" — then a strobe or the vertical blank loads the PC.
"When the screen display ends and vertical blanking starts, **the
Copper will automatically be pointed to the top of its instruction
list**" (COP1LC → PC at VB start). "No stop instruction is
provided": the idiom is WAIT for VP=$FF, HP=$FE — "**An HP of
greater than $E2 is not possible.**" COPEN = DMACON bit 7.

## F-CP8 — Bus behaviour and priority (node0048 + F-AG1, verbatim)

"The Copper is a **two-cycle processor** that requests the bus only
during **odd**-numbered memory cycles" — the SRC-family dissent
R0395's F-13 recorded (its parity labelling reverses ch. 6's; the
Copper release inherits the dissent DIRECTLY, and must now decide
which parity its fetches claim against the grid). "While the Copper
is waiting … it does not use the memory bus at all. When the WAIT
condition has been satisfied, the Copper **steals memory cycles from
either the blitter or the 680x0**." Priority: "The Copper has the
next priority" below the fixed four (F-AG1).

## F-CP9 — The COPER interrupt (node005E) — and a label discrepancy

The Copper interrupts the CPU by MOVE-ing SET|bit4 into INTREQ.
node005E's own Table 2-1 labels bit 4 "**COPEN** — Coprocessor
interrupting 680x0" — but bit 4 of INTREQ is **COPER** per
node0036's register summary (COPEN is DMACON bit 7's name). The
summary wins; node005E's label is recorded as a misprint (noted, not
numbered — the referent is unambiguous).

## F-CP10…F-CP13 — added at the Gate 2 condition pass (the first attempt's findings, read and verified)

- **F-CP10 — VP7 CANNOT BE MASKED (the mask blocker's sources,
  verbatim):** node002A: "Note that the V7 comparison cannot be
  masked." node005A (the paragraph after the one rev 1 quoted):
  "Not all of the bits in the beam counter may be masked. … **you
  can not mask the most significant bit in WAIT or SKIP
  instructions.**" node004E: "Bits 14-1 are normally set to all
  1s" — the enable field is 14 bits. node005F's table (the
  authoritative encoding, unquoted by rev 1): IR1 bit 15 = VP7, IR2
  bit 15 = BFD — there IS no VE7. And node005B's two-loop program
  is the NUMERIC case: "When the Copper is waiting for $0F and the
  vertical position is past 128 … the minimum value in the
  comparison will be $80, which is always greater than $0F." The
  corrected mask: `$8000 | (IR2 & $7F00) | (IR2 & $FE)`.
- **F-CP11 — the Copper's parity is EVEN (the F-13 resolution
  applied whole):** node012B (ch. 6, the chapter F-13 ruled FOR):
  "This effectively locks out **the 68000 (as well as the blitter
  or Copper)** from any memory access during the display" — the
  three share one class, and the 68000's is even. Figure 6-9's own
  open-box label, already transcribed in `am_chipset.h`: "Slots
  available for Blitter, Copper and 68000". node002A: the Copper
  "needs (and has) priority over only the blitter and
  microprocessor" — a relation that is VACUOUS under odd. Rev 1
  kept half of node0048's sentence and discarded the half that
  justifies it; the halves stand or fall together, and F-13 already
  ruled the sentence the outlier. Executed consequence of the odd
  reading: a 4-plane lores display locks the Copper out of the
  entire DDF window — the inverse of node012B and of node0048's own
  purpose clause.
- **F-CP12 — the strobe fires on READS (the manual's own startup
  code):** node0056, verbatim: `MOVE.W COPJMP1(a1),d0 ; Causes
  copper to load PC from COP1LC` — a READ of $DFF088; the same
  idiom in node02CC and node02D1 (only node02D2 writes). node002B's
  "When written to" is the recorded outlier, resolved on the
  manual's own executable code: ANY access strobes.
- **F-CP13 — SRC-2 completions:** node0029: COPCON "is a 1-bit
  register" and "This bit is cleared by power-on reset" — the
  copcon reset-0 is SOURCED. node0052's own "$80 through $FF"
  ceiling is contradicted by node0054's MOVEs to BPLCON0 $100 and
  COLOR00 $180 — "$80+" is the working reading, recorded. node00AC
  (ECS appendix): "In the standard chip set, if this is set, the
  Copper can access the address range from **$DFF03E** through
  $DFF07E" — a THIRD range statement ($03E not $040), and the ECS
  subtext sourced (ECS's CDANG opens everything). node0050's "end
  of vertical blanking" sentence: the recorded outlier against its
  own "at the start" one sentence earlier — reconciled by node005B
  (the end-of-VB restart is a SOFTWARE act by the graphics
  interrupt handler). node0169 sources the reload instant: line 0 =
  start of vertical blank = the frame wrap. node002A's SKIP
  parenthetical ("unless beam position has been reached") inverts
  its own headline — misprint recorded beside COPEN/COPER; and
  node002A also confirms the wake-up is a REAL bus cycle and that
  MOVE's write lands at IR2 time.

## Banked for later releases

node005C (Copper in interlace — the interlace-timing release);
node005D + the BFD bit (Copper/blitter handshake — the blitter
release); the CDANG-protected blitter registers' actual writes (the
blitter release).

## Questions handed to Gate 1

1. The Copper as chipset state: PC, halted/waiting state, the
   fetched IR1/IR2 — scalars in `am_chipset_t`; its fetches use the
   threaded storage view R0410 built (the second DMA participant —
   the infrastructure exists).
2. Slot claiming: "odd memory cycles" (F-CP8) vs the grid — the
   parity question SRC-1's neighbourhood already stresses; the
   Copper's claims join `bpl_claimed`'s single-spelling mechanism or
   get a sibling.
3. MOVE targets route through `am_chipset_custom_write`'s existing
   classes — the Copper writing INTREQ (SET/CLR) and BPLxPT
   (direct-register) exercises R0407/R0410's own paths; CDANG gates
   per SRC-2's resolution.
4. WAIT/SKIP comparison against the R0409 beam counters (VHPOSR's
   own composition; the ≥ semantics; the enable mask; H0 never
   compared).
5. The VB-start automatic COP1LC reload — the frame wrap the tick
   already observes; and COPINS ($08C — the instruction register the
   sweep found 2 nodes for) as observable state or not.
