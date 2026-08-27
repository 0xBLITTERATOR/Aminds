# R0409 — Gate 0 research record: Agnus — the beam, DMACON, and the arbiter's ground truth

**Source posture (the three standing correctives, applied):** the
COMPLETE AHRM guide is cached — all 745 nodes, closure verified by
extraction and diff, zero unresolved references (2026-08-27; recorded
at the R0408 freeze). Nothing below can be missing for format,
link-graph, or adjacency reasons. Every quotation was read from the
cached HTML this session.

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
(node012E-area, ch.6): the blitter without nasty yields every fourth
consecutive... — *deliberately NOT quoted further here: the blitter's
own release owns its detail; this release banks only the DMACON bit's
existence and meaning.*

## F-AG5 — DMACON / DMACONR (node0170 Table 7-6 + node002F, verbatim)

Addresses: **DMACON $096 W** (set/clear), **DMACONR $002 R** — chip
column "A D P" (all three custom chips consume it). Bits: 15 SET/CLR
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
- **VPOSW $02A W / VHPOSW $02C W**: "Bits same as… Used for counter
  synchronization with chip test patterns."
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
