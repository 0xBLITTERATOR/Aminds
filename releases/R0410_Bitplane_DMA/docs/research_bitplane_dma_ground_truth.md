# R0410 — Gate 0 research record: bitplane DMA

**The meta-corrective governs this record from its first line: the
register sweep was executed FIRST, and is shown.** Sweeps over the
complete AHRM cache (745 nodes): BPLCON0 → 27 nodes, BPLCON1 → 11,
BPLCON2 → 11, DDFSTRT → 13, DDFSTOP → 14, DIWSTRT → 15, DIWSTOP →
14, BPL1PT → 8, BPLxPT → 9, BPL1MOD → 11, BPL2MOD → 9, BPLEN → 4.
Chapter 3 (Playfield Hardware) enumerated node0061-0099 by title; the
fetch-side nodes read in full are quoted below; the display-side
nodes (colors, priority, dual-playfield rendering) are triaged as
DENISE territory and listed at the end. Every quotation read from the
cached HTML this session.

## F-BP1 — The register set, addresses and chip columns (nodes 0022/0021/0023/0024/002C/002E, verbatim)

| reg | addr | dir | chip | role |
|---|---|---|---|---|
| BPLCON0 | $100 | W | A D(E) | control: HIRES(15), BPU2-0(14-12), HOMOD(11), DBLPF(10), COLOR(9), GAUD(8), LPEN(3), LACE(2), ERSY(1) |
| BPLCON1 | $102 | W | D | PF2H3-0 / PF1H3-0 horizontal scroll |
| BPLCON2 | $104 | W | D(E) | PF2PRI, PF2P2-0, PF1P2-0 video priority |
| DDFSTRT | $092 | W | A | "Display data fetch start (horiz. position)" |
| DDFSTOP | $094 | W | A | "Display data fetch stop" |
| DIWSTRT | $08E | W | A | "Display window start… V7-V0, H7-H0" |
| DIWSTOP | $090 | W | A | "Display window stop" (VSTOP MSB = complement of next MSB; HSTOP is actual − $100) |
| BPLxPTH/L | $0E0+ | W | A | "18-bit pointer to the address of bitplane x (x=1…6) DMA data. This pointer must be reinitialized by the processor or copper … every vertical blank time." |
| BPL1MOD/BPL2MOD | $108/$10A | W | A | "automatically added to the address at the end of each line" — odd/even planes separately |
| BPLxDAT | $110+ | W | D | "receive the DMA data fetched from RAM… six-word parallel-to-serial buffer… conversion triggered whenever bitplane #1 is written" |

The Agnus/Denise split is printed per register: fetch machinery
(pointers, modulos, DDF, DIW) is **A**; the pixel path (BPLCON1/2,
BPLxDAT's serialization) is **D**. This record's release is the A
column; the D column is banked for Denise.

## F-BP2 — The fetch window (node0072, verbatim)

"The data-fetch registers have a **four-pixel resolution** (unlike
the display window registers, which have a one-pixel resolution)."
"It is recommended that data-fetch start values be restricted to a
programming resolution of 16 pixels (**8 clocks in low resolution
mode, 4 clocks in high resolution mode**)." "There is a difference
between the value of window start and data-fetch start of **4.5
color clocks**": $81/2 − 8.5 = **$38** (normal lores DDFSTRT), $81/2
− 4.5 = **$3C** (hires); "The relationship … **DDFSTRT = DDFSTOP −
(8 × (word count − 1))** for low resolution; **DDFSTRT = DDFSTOP −
(4 × (word count − 2))** for high resolution." Normal DDFSTOP: $D0
lores, $D4 hires.

## F-BP3 — The slot cost (node012B, banked at R0409 as F-AG2/F-AG15, re-anchored here)

80 cycles/line allocated to bitplane DMA; ≤4 lores planes ride the
odd slots; "if there are more than four bitplanes, bitplane DMA will
begin to steal cycles from the 68000"; 4 hires planes need ALL 160
display-time slots (Figures 6-11/6-12, axes read at R0409). The
even-slot theft is the arbiter change this release exists to model.

## F-BP4 — BPU and the six-plane ceiling (node0068, verbatim)

BPU2-0 values 000 (none — "Shows only a background color") through
110 (six planes); "111 Value not used." (What 111 does in hardware
is UNSTATED — a silence candidate for the design.)

## F-BP5 — Modulo mechanics (nodes 0080/0073/0074)

Modulo re-points the fetch at each line's end (the 80-byte-wide
big-picture worked example, Figure 3-14); hires doubles the per-line
fetch (80 bytes); interlace doubles the modulo (node0074 — banked
for the interlace scope, with I-6's discharge living here: BPLCON0
LACE is THIS release's register even if its timing effect is not).

## F-BP6 — Scrolling interactions (node0089, verbatim)

"If horizontal scrolling is desired, then the data fetch must start
one word sooner (DDFSTRT = $0030). **Incidentally, this will disable
sprite 7.**" — a fetch-window/sprite-slot collision, banked for the
sprite release; the DDF window's freedom has documented side effects
on the fixed grid.

## F-BP7 — DIW encodings (nodes 0070/0071, verbatim)

DIWSTRT $2C81 normal NTSC (VSTART $2C, HSTART $81; "always
interpreted in low resolution, non-interlaced mode"); DIWSTOP: "the
HSTOP value you write is the actual value minus 256"; "VSTOP … the
hardware … forcing the MSB of the stop position to be the complement
of the next MSB"; normal NTSC $F4C1, PAL VSTOP $2C… (PAL DIWSTOP
$2CC1 — the PAL start/stop pair is the reference machine's).

## Triaged as Denise territory (fetch record deliberately excludes)

Color table/COLORxx (0066-0067), coloring rules (006C-006E),
dual-playfield rendering and priority (0078-007D, BPLCON2's content),
resolution's pixel meaning (0069), display enabling (0076). All
cached; Denise's own Gate 0 quotes them.

## The questions this hands to Gate 1

1. What "fetch" means with no Denise: pointers advance, modulos add,
   BPLxDAT latches (observable state), slots are STOLEN — the
   observable is the arbiter and the registers, not pixels.
2. The DDF→slot mapping: which cck positions a given
   DDFSTRT/DDFSTOP window claims, per plane count and resolution —
   the release's central table, to be derived against Figure 6-9's
   grid (R0395) and Figures 6-11/6-12.
3. BPU=111's silence; DDF windows outside the legal range
   (unstated hardware behaviour — convention candidates).
4. LACE: the register bit arrives here; its timing effect
   (312/313 alternation) is an am_timing change — model or defer
   with I-6's discharge consequences stated.
5. CC-13's trigger fires HERE (enables become load-bearing):
   BPLEN=0 mid-line, DMAEN=0 mid-fetch — what stops when.
