# R0409 — Gate 0 research record: Agnus — the beam, DMACON, and the arbiter's ground truth

**Source posture, corrected at Gate 2 (the record's own erratum —
the FOURTH occurrence of the completeness failure family — after
R0404, R0407 and R0408 — and the first caused by READING SELECTION
rather than fetching):** the
COMPLETE AHRM guide is cached (745 nodes, closure verified), which
closes the *fetch* failure modes only. Revision 1 of this record
claimed that closure as if it covered reading, and six on-topic
nodes in the cache went unread — one (node018A) contradicting a
decided bit interpretation, one (node004C) answering the record's
own open question 3, one (node0022) sourcing what I-6 needed. They
are F-AG10…F-AG15 below, added at the Gate 2 condition pass. The
corrected posture sentence: **a complete cache guarantees nothing
about coverage; every register-level claim must be swept for ALL
nodes naming its register or bits, chapter exclusions
notwithstanding** (node018A's beam-register bit table lives in ch. 8
because of the light pen — a chapter-level exclusion swallowed a
register-level source).

## F-AG1 — The arbitration priority order (node012B, verbatim)

"Each device that accesses memory has a priority level assigned to
it… **Disk DMA, audio DMA, display DMA, and sprite DMA all have the
highest priority level. Display DMA has priority over sprite DMA
under certain circumstances.** Each of these four devices is
allocated a group of time slots during each horizontal scan of the
video beam. **If a device does not request one of its allocated time
slots, the slot is open for other uses.** … **The Copper has the next
priority** … **The lowest priorities are assigned to the blitter and
the 68000, in that order.**"

## F-AG2 — The line's slot budget (node012B, verbatim)

"During a horizontal scan line (about 63 microseconds), there are
**227.5 "color clocks"**, or memory access cycles. A memory cycle is
approximately 280 ns in duration. The total of 227.5 cycles per
horizontal line includes both display time and non-display time. Of
this total time, **226 cycles are available** to be allocated to the
various devices that need memory access. The time-slot allocation per
horizontal line is: **4 cycles for memory refresh; 3 cycles for disk
DMA; 4 cycles for audio DMA (2 bytes per channel); 16 cycles for
sprite DMA (2 words per channel); 80 cycles for bitplane DMA**
(even- or odd-numbered slots according to the display size used)."
Figure 6-9 (the full grid) is R0395's checked data, already frozen in
the repository.

*Consistency note, disclosed:* the model's PAL line is 227 CCK
(AM_TIMING: 227/228 alternating — the long-line mechanism), the
AHRM's "227.5" is the same physics stated as an average; R0325/R0354
already reconciled this and nothing here reopens it.

## F-AG3 — The 68000's slot parity (node012B, verbatim)

"**The 68000 uses only the even-numbered memory access cycles.** …
the allocation of alternate memory cycles to the 68000 makes it
appear to the 68000 that it has the memory all of the time, and it
will run at full speed. Some 68000 instructions do not match
perfectly with the allocation of even cycles and cause cycles to be
missed. If cycles are missed, the 68000 must wait until its next
available memory slot before continuing." — the source R0356's
eligibility loop already implements (H-3's territory: the mis-phase
wait is the open hypothesis, and the first real competitor stresses
it).

## F-AG4 — Blitter-nasty (node012B + node0170, verbatim)

DMACON bit 10 "**BLTPRI** — Blitter priority. Also known as
'blitter-nasty.' When this is a 1, the blitter has full (instead of
partial) priority over the 680x0." The partial-priority rule
(node012B, the node already quoted — rev 1 misattributed this to
"node012E-area", which is Appendix F): "If the 68000 is unsatisfied
for three consecutive memory cycles, the blitter will release the bus
for one cycle." — *deliberately NOT quoted further here: the blitter's
own release owns its detail; this release banks only the DMACON bit's
existence and meaning.*

## F-AG5 — DMACON / DMACONR (node0170 Table 7-6 + node002F, verbatim)

Addresses: **DMACON $096 W** (set/clear), **DMACONR $002 R** — DMACON's chip
column "A D P"; **DMACONR's is "A P"** (Denise does not read it — rev
1 said "all three" for both). Bits: 15 SET/CLR
("Bits written with a zero are unchanged"); 14 BBUSY (read-only); 13
BZERO (read-only); 12-11 unassigned; 10 BLTPRI; **9 DMAEN — "master
DMA enable bit. It enables the DMA for all of the channels at bits
8-0"**; 8 BPLEN; 7 COPEN; 6 BLTEN; 5 SPREN; 4 DSKEN; 3-0 AUDxEN.
Same SET/CLR protocol as INTENA/INTREQ (node0166 covers both:
"interrupt registers, as well as the DMA control register").

## F-AG6 — Processor access to chip memory / TAS (node0170, verbatim)

"The Amiga chips access Chip memory directly via DMA, rather than
utilizing traditional bus arbitration mechanisms. Therefore,
processor supplied features for multiprocessor support, such as the
68000 TAS (test and set) instruction, cannot serve their intended
purpose and **are not supported by the Amiga architecture**." — the
third independent statement of F-CC4/DS-2's ground (node012B adds:
"the indivisible read-modify-write cycle that is used only in this
instruction will not fit into a DMA memory access slot").

## F-AG7 — The beam counter registers (node015F Table 7-5 + nodes 0044/0045, verbatim)

- **VPOSR $004 R** (chip column "A(E)"): bit 15 **LOF** ("Long-frame
  bit. Used to initialize interlaced displays"), bits 14-1 unused,
  bit 0 **V8** ("Allows PAL line counts (313) to appear in PAL
  versions of the Amiga").
- **VHPOSR $006 R**: bits 15-8 = **V7-V0**, bits 7-0 = **H8-H1**.
  "**Horizontal resolution is 1/160th of the screen width**"
  (= 280 ns = one CCK: H8-H1 count colour clocks; there is no H0 in
  the register).
- **VPOSW $02A W / VHPOSW $02C W**: "Bits same as…"; the "Used for
  counter synchronization with chip test patterns" note attaches to
  **VHPOSW only** in Table 7-5 (rev 1 applied it to both).
- "The address pairs VPOSR,VHPOSR … can be read from and written to
  as long words, with the most significant addresses being VPOSR."

## F-AG8 — VERTB (node0169, verbatim; already cached at R0407)

"Bit 5, VERTB, causes an interrupt **at line 0 (start of vertical
blank)** of the video display frame. … The minimum time of vertical
blanking is 20 horizontal scan lines for an NTSC system and **25
horizontal scan lines for a PAL system. The range starts at line 0**…"
— the event is the frame wrap the master clock already produces
(`vpos` wrapping to 0), and the receiving bit is R0407's
INTREQ bit 5 (level 3), currently soft-settable only.

## F-AG9 — The refresh slots carry strobes (node0042, verbatim)

"One of the first three strobe addresses [STREQU $038 / STRHOR $03C /
STRLONG $03E] is placed on the destination address bus during the
**first refresh time slot**. The fourth [STRVBL] is used during the
**second refresh time slot of every other line to identify lines
with long counts (228)**. There are **four refresh time slots**, and
any not used for strobes will leave a null (FF) address on the
destination address bus." — the refresh slots are real bus
occupants, and the long-line identification (227/228) is theirs.

## F-AG10…F-AG15 — added at the Gate 2 condition pass (the six unread nodes, now read and verified)

- **F-AG10 (node018A, ch. 8 light pen — the beam registers' SECOND
  bit-level documentation, verbatim):** "VPOSR: Bit 15 Long
  frame/short frame. **0=short frame**; Bits 14-1 **Chip ID code. Do
  not depend on value!**; Bit 0 V8". Plus the worked example ($10500
  ⇒ V=261) confirming the composition, "Horizontal 2 low resolution
  pixels in either high or low resolution" (a third source for the
  280 ns unit), and the light-pen latch: with BPLCON0 bit 3 (LPEN)
  set, "the value in VPOSR is frozen".
- **F-AG11 (node004C, verbatim):** "All lines are not the same length
  in NTSC. Every other line is a long line (228 color clocks, 0-$E3),
  with the others being 227 color clocks long. **In PAL, they are all
  227 long.**" Also: the Copper's horizontal comparison ignores the
  least significant bit. — Answers open question 3's long-line half:
  PAL never reaches hpos 227; the NTSC alternation is confirmed as
  LENGTHS, with the PHASE (which vpos parity is long) still unstated
  → **H-1 survives, scope narrowed** (lengths sourced, phase open).
- **F-AG12 (node004D, verbatim):** "There are actually 262 NTSC (312
  PAL) possible vertical positions"; "there are also long and short
  fields (**interlace only**). In NTSC, the fields are 262, then 263
  lines and in PAL, **312, then 313 lines**." — The 312-line frame is
  the SHORT field; 313 the long one.
- **F-AG13 (node0022, verbatim):** BPLCON0 $100 W, "A D(E)"; "LACE
  =Interlace enable (**reset on power up**)"; "LPEN =Light pen enable
  (reset on power up)". — Sources I-6's CONSTANCY (no interlace at
  power-up, and BPLCON0 does not exist in the model yet) and the
  light-pen deferral's default.
- **F-AG14 (node0048, verbatim — the F-13 outlier, in the Copper's
  own chapter):** "The Copper … requests the bus only during
  **odd**-numbered memory cycles. This prevents collision with audio,
  disk, refresh, sprites, and most low resolution display DMA access,
  all of which use only the **even**-numbered memory cycles." — the
  reversed labelling R0395's F-13 resolved 2-to-1 against; the Copper
  release inherits this dissent directly.
- **F-AG15 (node015E + node012B Figure 6-10):** node015E: "when you
  are using a light pen, this same address is used to read the light
  pen position rather than the beam position." Figure 6-10's own
  ASCII labels — "odd cycle, assigned to other devices | even cycle,
  available to the 68000" — a FOURTH statement of the parity rule,
  inside a node rev 1 quoted twice without banking it.

## F-AG16…F-AG20 — the register sweep, EXECUTED (the re-attempt's blocker discharged)

The re-attempt review found that the corrective above was written and
not run. **Second erratum against this release's own Gate 0.** The
sweep, executed this session: `grep -l VPOSR` → 12 nodes, `grep -l
DMACON` → 25; every hit triaged; the on-point additions:

- **F-AG16 (node00A2, ECS appendix — the THIRD bit-level VPOSR
  documentation, and the one that resolves I-8), verbatim:**
  "VPOSR … Bit 15 14 13 12 11 10 09 08 07 06 05 04 03 02 01 00 /
  Use LOF I6 I5 I4 I3 I2 I1 I0 LOL -- -- -- -- v10 v9 V8. I0-I6
  (bits 8-14) provide the chip identification. … **8361 (regular
  NTSC) or 8370 (fat NTSC) = 10 for NTSC Agnus; 8367 (regular PAL)
  or 8371 (fat PAL) = 00 for PAL Agnus**; 8368 (hr) or 8372 (fat-hr)
  = 20 for PAL, 30 for NTSC." Reading, stated: the value set
  {00, 10, 20, 30} over a 7-bit field reads as **hexadecimal** (the
  IDs are the I5:I4 bit pair; GFXF_HR_AGNUS derives from exactly
  "20 or 30"), disclosed as a reading, not bare transcription. The
  ID field is bits 14-8 (node018A's "14-1" was the imprecise
  extent); LOL (bit 7) and v10/v9 (bits 2-1) are ECS-only fields.
- **F-AG17 (node0123), verbatim:** "A blitter done flag, also called
  the blitter busy flag, is provided as DMAF_BLTDONE (bit 14) in
  DMACONR. This flag is set when a blit is in progress." — sources
  I-7's BBUSY half.
- **F-AG18 (node0126), verbatim:** "The Zero flag is only valid
  after the blitter has completed its operation and can be read from
  bit (13) DMAF_BLTNZERO of the DMACONR register." — sources I-7's
  BZERO half (pre-blit invalidity is the register's own definition).
- **F-AG19 (node02CD, Commodore's own example code), verbatim:**
  "you check the LOF (long frame) bit in VPOSR. **If LOF = 0, this
  is a short frame** … If LOF = 1, then this is a long frame" — the
  second independent polarity corroboration for I-6.
- **F-AG20 (node00A7):** BEAMCON0 bit 11 "LOLDIS — Disable long
  line/short line toggle" — the ECS half of the long-line story;
  banked for the ECS boundary, out of OCS scope.

## The sweep's triage, PUBLISHED (third attempt, condition 6)

Sweeps executed and shown: `grep -l VPOSR` → 12 nodes; **`grep -l
VHPOSR` → 9 nodes** (two outside the VPOSR set: node0287 an index,
node02D3 below); `grep -l DMACON` → 25 nodes. Disposition of every
on-point hit not already quoted above:

- **node00AD** (ECS register map): lists `004 VPOSR chg R A` —
  VPOSR is explicitly a register CHANGED by ECS: the hard
  corroboration for I-8's ECS-only-fields premise. BANKED.
- **node0056** (Starting the Copper After Reset): "you must
  initialize one of the Copper location registers … before Copper
  DMA is turned on" — states no DMACON value (CC-13's silence
  survives) but indirectly supports channels-off at power-on. BANKED.
- **node02D3** (sprite_move.asm): `MOVE.B VHPOSR(a0),d6` —
  Commodore's own code doing a BYTE read at the even address for
  V7-V0: the lane rule's primary-source consumer. BANKED.
- node0030/0036/0037/0042/0044/0045/002F: register summaries already
  quoted. node012B/015E/015F/0169/0170/0171: already quoted.
  node0048/004C/004D/0022/018A/00A2/0123/0126/02CD/00A7: quoted as
  F-AG10…F-AG20. node0057/0075/00E0/00E1/00F2/010E/017E/0189/0192/
  0193/01AC/0285/0287/0289/025F/0264/02CC/02D1/02D2/02D9/02DE/02DF/
  02E0: DMA/beam mentions incidental to other chapters' own subjects
  (audio/disk examples, indexes, Copper listings) — nothing bearing
  on a decided value; each checked.

## What this record deliberately does NOT cover

Bitplane fetch rules and display windows (ch.3 — Denise/playfield
releases), the Copper instruction set (ch.2 — the Copper release's
own Gate 0), sprite DMA sequencing (ch.4), audio/disk DMA content
(ch.5/8), and the blitter's partial-priority detail (ch.6). All are
IN THE CACHE, complete; each successor release quotes its own.

## The open questions this hands to Gate 1 (the ADR's to decide)

1. **What the first Agnus release claims:** the beam registers
   (VPOSR/VHPOSR read from the master clock's own hpos/vpos — the
   counters already exist), DMACON with the SET/CLR mechanism R0407
   built, VERTB's wiring into INTREQ bit 5, and the refresh slots as
   the grid's first real occupants — versus deferring any of these.
2. **VPOSW/VHPOSW** (counter writes, "chip test patterns"): model or
   defer-with-name.
3. **How H8-H1 maps to `timing.hpos`** (the register exposes CCK
   position without an H0; the model's hpos IS the CCK position —
   the mapping looks exact but must be pinned against the long-line).
4. **LOF/interlace**: OCS interlace is real hardware; the reference
   configuration's display path does not exist yet — LOF's reset
   value and toggling need a decision or a named deferral.
5. **Whether DMAEN/channel enables gate anything yet** (no requester
   exists until Copper/bitplanes): plumbing-now versus
   register-only-now, and what DMACONR's read-only bits return with
   no blitter (BBUSY/BZERO).
