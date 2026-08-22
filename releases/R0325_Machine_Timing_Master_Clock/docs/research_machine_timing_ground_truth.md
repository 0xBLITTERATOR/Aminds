# Machine Timing — Research Findings (Ground Truth Record)

**Kind:** Research (Aminds Strategic Roadmap v1.3, Sec 6 — no Gates, no
Freeze; produces knowledge, not a permanent engineering artifact). This
record is kept inside R0325's own `docs/` folder because R0325 is the
Release that consumes it first; later Machine Timing Releases cite it
rather than re-deriving it, the same way `am_memory.h` cites
`releases/R0003_CPU_Reset_Sequence/specs/interim_memory_model.md`.
**Milestone:** Machine Timing (Roadmap Sec 9)
**Date:** 2026-08-22
**Model:** Fable 5 at effort Max (CLAUDE.md, "Machine Timing milestone —
design-phase model override"; `/model fable` confirmed by the harness,
`effortLevel: max` confirmed in `~/.claude/settings.json`)

Everything below is taken from the Manifest's Authorized Technical Ground
Truth (Sec 4.3.1) only. Where a source is silent or internally
inconsistent, the gap is recorded as a numbered **hypothesis** (H-n), per
Manifest Sec 6.4 (No Fabricated Knowledge) — never adopted as fact. No
secondary source (including the Emu68 cross-check reference) was used.

---

## 1. Sources consulted, and how

| # | Source | Form consulted | Provenance note |
|---|--------|----------------|-----------------|
| S1 | Commodore **Amiga Hardware Reference Manual** (AHRM), 3rd ed. | HTML conversion, one node per section, fetched with `curl` (the host's WebFetch tool rejected the site's self-signed certificate) and tag-stripped. Nodes consulted: 0004, 0005 (Ch. 1 — CPU, memory system), 0048 (Ch. 2 — Copper), 004C, 004D (Ch. 2 — beam positions, clock frequencies), 012A, 012B (Ch. 6 — blitter speed, DMA time-slot allocation), 0170 (Ch. 7 — DMACON), 0036/0037, 0160–0163, 016F (Ch. 7 — interrupts), 00D3 (memory map). | Text is the AHRM's own; quotations below are verbatim from the fetched nodes. |
| S1-fig | AHRM **Figure 6-9, "DMA Time Slot Allocation / Horizontal Line"** | The figure exists only as a 2400×400 two-colour GIF in the HTML conversion. No image tooling exists on this host, so a small pure-Python GIF87a/LZW decoder was written in the scratchpad, the figure split into three 800-px PNG strips, and the strips read directly. The transcription in F-5 is from those strips. | First time this project has read this figure from source rather than from recollection. |
| S2 | Motorola/Freescale **M68000 8-/16-/32-Bit Microprocessors User's Manual** (ninth edition) | Pre-extracted text (`um.txt`, Section 5 "Signal and Bus Operation Description", Section 6 "Exception Processing", Section 8 "16-Bit Instruction Execution Times"). | **Disclosure (Sec 4.3.1 / 6.4):** the Manifest names the *Programmer's Reference Manual*; the PRM PDF available here is encrypted and cannot be text-extracted. The User's Manual is the same vendor's canonical source for bus operation and instruction timing — the PRM does not carry Section 8's timing tables at all — and is the same substitution R0324/ADR-0012 disclosed. |
| S3 | Commodore **ROM Kernel Reference Manuals** | **Not consulted for this milestone's opening.** The RKM documents the software interface (Exec, graphics, devices); nothing in the master clock, bus cycle, or DMA slot model is defined there. It becomes relevant when system software that *expects* this timing runs (VBlank servers, 50/60 Hz assumptions) — the Historical Boot milestone. Stated so the omission is a decision, not an oversight. | |

Scratchpad copies of every fetched node, the figure, its decoded strips,
and the decoder script are at
`/tmp/claude-1000/-home-francesco-projects-Aminds/<session>/scratchpad/ahrm/`
for this session only; the content that matters is transcribed below.

---

## 2. Findings

### F-1. The master clock and the CPU clock

AHRM, "Vertical Beam Position" (node004D):

> One horizontal count takes one cycle of the system clock (processor is
> twice this).
>           NTSC- 3,579,545 Hz
>           PAL - 3,546,895 Hz
>           genlocked- basic clock frequency plus or minus about 2%

AHRM, "The MC68000 and the Amiga Custom Chips" (node0004):

> The 68000's system clock speed is 7.15909 MHz on NTSC systems (USA) or
> 7.09379 MHz on PAL systems (Europe). These speeds can vary when using
> an external system clock, such as from a genlock board.

AHRM, "Blitter Speed" (node012A): "The system clock speed for NTSC Amigas
is 7.16 megahertz (PAL Amigas 7.09 megahertz). The clock for the blitter
is the system clock."

Consequences, all arithmetic on the quoted figures:

- One **colour clock (CCK)** = one horizontal count = one memory access
  cycle (F-4). CCK is the natural master unit (Manifest Sec 17.2 already
  names it).
- The **68000 clock is exactly 2 × CCK**: 2 × 3,579,545 = 7,159,090 Hz
  (7.15909 MHz, matches); 2 × 3,546,895 = 7,093,790 Hz (7.09379 MHz,
  matches). Every CPU timing figure in the User's Manual (F-9, F-10) is in
  68000 clock periods, so **one CCK = two 68000 clock periods**, and a
  4-clock 68000 bus cycle = 2 CCK. The ratio is exact; no fractional
  conversion ever arises.
- One CCK ≈ 279.4 ns (NTSC) / 281.9 ns (PAL), consistent with the AHRM's
  "approximately 280 ns" (F-4).
- Genlock variation (±2%) is a *hardware* clock variation the Manifest's
  deterministic model does not need to represent (no genlock device is in
  scope — Roadmap Sec 12).

### F-2. Horizontal line structure

AHRM, "Horizontal Beam Position" (node004C):

> The horizontal beam position has a value of $0 to $E2. [...]
> All lines are not the same length in NTSC. Every other line is a long
> line (228 color clocks, 0-$E3), with the others being 227 color clocks
> long. In PAL, they are all 227 long. The display sees all these lines as
> 227 1/2 color clocks long, while the Copper sees alternating long and
> short lines.

So:

- **PAL:** every line is **227 CCK** (positions $00–$E2).
- **NTSC:** lines alternate **227 / 228 CCK** (a long line runs $00–$E3);
  the average, 227.5, is what Ch. 6 calls "227.5 color clocks" per line
  (F-4).
- Line duration: 227 / 3,546,895 Hz = 64.0 µs (PAL); 227.5 / 3,579,545 Hz
  = 63.6 µs (NTSC) — consistent with "about 63 microseconds" (F-4).

**Not stated in the text consulted:** *which* NTSC lines are the long ones
(the phase of the alternation relative to line 0). → **H-1**.

### F-3. Vertical structure, fields, and derived frame totals

AHRM, "Vertical Beam Position" (node004D):

> There are actually 262 NTSC (312 PAL) possible vertical positions. [...]
> There are alternating long and short lines, there are also long and
> short fields (interlace only). In NTSC, the fields are 262, then 263
> lines and in PAL, 312, then 313 lines. This alternation of lines and
> fields produces the standard NTSC 4 field repeating pattern:
>       short field ending on short line
>       long  field ending on  long line
>       short field ending on  long line
>       long  field ending on short line
>       and back to the beginning...

So, **non-interlaced** (the only mode a machine with no Denise/BPLCON0 can
be in): **312 lines per frame (PAL), 262 (NTSC)**, every frame identical.
Interlace adds a long field (313/263) on alternate fields — Agnus state
(the LOF bit), i.e. Custom Chipset milestone territory.

Derived totals (arithmetic on F-1/F-2/F-3 figures; the AHRM states none of
these numbers directly, so they are *derived*, not quoted):

| Standard | CCK per frame | 68000 clocks per frame | Frame rate |
|---|---|---|---|
| PAL, non-interlaced | 312 × 227 = **70,824** | 141,648 | 3,546,895 / 70,824 = 50.08 Hz |
| NTSC, non-interlaced | 131 × 227 + 131 × 228 = **59,605** | 119,210 | 3,579,545 / 59,605 = 60.05 Hz |

These are the numbers the Manifest's "50Hz/60Hz display timing" (Sec 17.7)
resolves to in CCK, and the first numbers a master clock must reproduce
exactly.

### F-4. Memory access cycles and DMA time-slot allocation (text)

AHRM, "Blitter Operations and System DMA" (node012B):

> During a horizontal scan line (about 63 microseconds), there are 227.5
> "color clocks", or memory access cycles. A memory cycle is
> approximately 280 ns in duration. The total of 227.5 cycles per
> horizontal line includes both display time and non-display time. Of
> this total time, 226 cycles are available to be allocated to the various
> devices that need memory access.
> The time-slot allocation per horizontal line is:
>       4 cycles for memory refresh
>       3 cycles for disk DMA
>       4 cycles for audio DMA (2 bytes per channel)
>      16 cycles for sprite DMA (2 words per channel)
>      80 cycles for bitplane DMA (even- or odd-numbered slots
>           according to the display size used)

(The "80" is a four-plane, 320-pixel display: 20 words × 4 planes — see
F-7 for the six-plane and hires cases, which the same section gives as
160.)

### F-5. Figure 6-9 transcription — slot positions along the line

Read from the decoded figure (S1-fig). Numbers above the figure are colour
clocks in hex; numbers below are "high-resolution cycles" (two per CCK);
numbers inside boxes are bit-plane numbers.

| CCK range | Class | Detail from the figure |
|---|---|---|
| $00–$07 | **Memory refresh** | Four refresh slots in this region (the 280 ns scale marker sits on the first). Footnote: "This cycle 0 appears to exclude one of the memory refresh cycles. This is not the case. Actual system hardware demands certain specific values for data fetch start and display start. Therefore this timing chart has been 'adjusted' to match those requirements." The individual refresh slot indices are not legible at the figure's resolution → **H-5**. |
| $08–$0F | **Disk DMA** | Three slots. |
| $10–$17 | **Audio DMA** | Four slots, channels 0, 1, 2, 3 in order. |
| $18 | Hardware stop | "Hardware stop installed here. Data fetch cannot begin any sooner than cycle $18. This allows the user to wipe out most of the sprites (if desired, by defining an extra-wide display) but leaves the audio and disk DMA untouched." |
| $18–$37 | **Sprite DMA** | Eight sprites × two words each, sprites 0–7 in order (16 slots). |
| $38 | Normal fetch start | "Data fetch start can only be specified at even multiples of 8 clocks. This is the clock position which should be specified for the normal width display. (20 word fetch for 320 pixel, 40 word fetch for 640 pixel width)". Annotated "-2, -1" groups before $38 show an early-start display stealing sprite slots: "Some sprites are unusable if the display starts early due to an extra word(s) associated with a wide display and/or horizontal scrolling. In this case, the bit-plane DMA steals the cycles normally allocated to the sprites." |
| $38 … | **Bitplane DMA**, 8-CCK groups | Per group of eight CCK, 320-mode (lores) planes are fetched in slot order **4, 6, 2** (slots 1–3) then **3, 5, 1** (slots 5–7), leaving slots 0 and 4 free; 640-mode (hires) fetches **4, 2, 3, 1, 4, 2, 3, 1** — every slot. "Normal Res. CYCLES 5–19 same as cycle 4"; "High Res. CYCLES 8–37 same as cycle 7". |
| $40 | Fetch-completion note | "Five clocks must occur before the data fetched at a position can appear on-screen. For example, if data fetch start is $38, data will not be available for display until $45. It is available at $45 because display processing does not begin until all of the bit-planes for a particular pixel have been fetched." |
| $D8 | Hardware fetch stop | "A hardware data-fetch stop has been installed at count $D8 so as to prevent the bit-plane data fetch from overrunning the time allotted for the memory refresh or disk DMA." |
| $E0 | End of line data-fetch cycle | Labelled "End of Horizontal Line Data Fetch Cycle" (the counter itself runs to $E2/$E3 — F-2). |

Figure legend and footnotes: open boxes are "Slots available for Blitter,
Copper and 68000"; "‡ These operations only take slots if the associated
operation is being performed. Note: Copper Data Move instruction require 4
slots. Copper Data Wait instruction require 6 slots." (Slots here are the
figure's high-resolution cycles, i.e. MOVE = 2 CCK, WAIT = 3 CCK of
Copper bus time.)

### F-6. Priorities, the 68000's even-cycle rule, waiting, TAS, blitter priority

AHRM node012B:

> Disk DMA, audio DMA, display DMA, and sprite DMA all have the highest
> priority level. Display DMA has priority over sprite DMA under certain
> circumstances. Each of these four devices is allocated a group of time
> slots during each horizontal scan of the video beam. If a device does
> not request one of its allocated time slots, the slot is open for other
> uses. [...]
> The Copper has the next priority because it has to perform its
> operations at the same time during each display frame to remain
> synchronized with the display beam sweeping across the screen.
> The lowest priorities are assigned to the blitter and the 68000, in that
> order.

> The 68000 uses only the even-numbered memory access cycles. The 68000
> spends about half of a complete processor instruction time doing
> internal operations and the other half accessing memory. Therefore, the
> allocation of alternate memory cycles to the 68000 makes it appear to
> the 68000 that it has the memory all of the time, and it will run at
> full speed.
> Some 68000 instructions do not match perfectly with the allocation of
> even cycles and cause cycles to be missed. If cycles are missed, the
> 68000 must wait until its next available memory slot before continuing.
> However, most instructions do not cause cycles to be missed, so the
> 68000 runs at full speed most of the time if there is no blitter DMA
> interference.

> Avoid the TAS instruction. [...] the indivisible read-modify-write cycle
> that is used only in this instruction will not fit into a DMA memory
> access slot.

AHRM node0170 (DMACON): bit 10 **BLTPRI** — "Blitter priority. Also known
as 'blitter-nasty.' When this is a 1, the blitter has full (instead of
partial) priority over the 680x0." Bit 9 DMAEN master enable; BPLEN(8),
COPEN(7), BLTEN(6), SPREN(5), DSKEN(4), AUDxEN(3–0). And:

> The Amiga chips access Chip memory directly via DMA, rather than
> utilizing traditional bus arbitration mechanisms.

That last sentence matters architecturally: Agnus does **not** use the
68000's BR/BG/BGACK bus-arbitration protocol. From the CPU's side,
contention is experienced purely as a *longer bus cycle* — wait states
(F-9) — never as losing bus mastership.

### F-7. Bitplane DMA patterns (six-plane lores, four-plane hires)

AHRM node012B, Figures 6-11 and 6-12 (ASCII in the source):

> If the display contains four or fewer low resolution bitplanes, the
> 68000 can be granted alternate memory cycles (if it is ready to ask for
> the cycle and is the highest priority item at the time). However, if
> there are more than four bitplanes, bitplane DMA will begin to steal
> cycles from the 68000 during the display.
> During the display time for a six bitplane display (low resolution, 320
> pixels wide), 160 time slots will be taken by bitplane DMA for each
> horizontal line. [...] bitplane DMA steals 50 percent of the open slots
> that the processor might have used if there were only four bitplanes
> displayed.

Figure 6-11 (six-plane lores), one 8-slot timing cycle T…T+7:
`| - | 4 | 6 | 2 | - | 3 | 5 | 1 |`. Figure 6-12 (four-plane hires):
`| 4 | 2 | 3 | 1 | 4 | 2 | 3 | 1 |` — "effectively locks out the 68000 (as
well as the blitter or Copper) from any memory access during the display,
except during horizontal and vertical blanking." Twenty or forty words
are fetched per line per plane; scrolling adds one word per line.
"bitplane DMA takes precedence over sprite DMA."

Cross-check with F-5: in the lores pattern planes 1–4 occupy slots 1, 3,
5, 7 of each group — one parity class only — which is exactly *why* a
four-plane lores display leaves the 68000's alternate cycles untouched,
and planes 5–6 (slots 2, 6) are what steal from it.

### F-8. Where contention applies: chip and slow RAM, not ROM or fast RAM

AHRM node0005:

> Since the 680x0 only needs to access the Chip memory bus during each
> alternate clock cycle in order to run full speed, the rest of the time
> the Chip memory bus is free for other activities. [...]
> Even when such cycle stealing occurs, it only blocks the 680x0's access
> to the internal, shared memory. When using ROM or external memory, also
> known as Fast memory, the 680x0 always runs at full speed.
> [...] Since slow memory is arbitrated by the same gate that controls
> Chip memory, the custom chips can block processor access to slow memory
> in the higher resolution video modes.

So the access-timing class is a property of the **memory region** (chip /
slow = arbitrated; ROM / fast = never stalled by DMA). The region model
belongs to the Memory System milestone, which follows Machine Timing in
the Roadmap; until then the only region that exists (the interim
1024-byte store at $000000, ADR-0005) is historically chip RAM.
Whether ROM/fast accesses are still phase-aligned to the 68000's even
slots is not stated → **H-4** (moot until those regions exist).

### F-9. The 68000 bus cycle and wait states (User's Manual, Section 5)

> The standard M68000 bus cycle consists of four clock periods (eight bus
> cycle states) and, optionally, an integral number of clock cycles
> inserted as wait states. Wait states are inserted as required to allow
> sufficient response time for the external device.

Read cycle, state S4:

> If neither termination signal is asserted before the falling edge at the
> end of S4, the processor inserts wait states (full clock cycles) until
> either DTACK or BERR is asserted.

(Identical wording for the write cycle; the read-modify-write cycle used
only by TAS waits at S16 the same way — which, with F-6's TAS note,
explains why TAS cannot fit a slot.)

Therefore the model of an Amiga chip-RAM access from the CPU's side is:
a bus cycle of **4 + 2w clock periods**, where the 2w wait clocks
(w ≥ 0 whole CCK, since a wait state is a full 68000 clock and the slot
grid moves in CCK = 2 clocks) are however long Agnus withholds DTACK.

### F-10. Instruction execution times (User's Manual, Section 8)

Premise, verbatim:

> In this data, it is assumed that both memory read and write cycles
> consist of four clock periods. A longer memory cycle causes the
> generation of wait states that must be added to the total instruction
> times.
> The number of bus read and write cycles for each instruction is also
> included with the timing data. This data is shown as n(r/w) where: n is
> the total number of clock periods, r is the number of read cycles, w is
> the number of write cycles. For example, a timing number shown as 18(3/1)
> means that the total number of clock periods is 18. Of the 18 clock
> periods, 12 are used for the three read cycles (four periods per cycle).
> Four additional clock periods are used for the single write cycle, for a
> total of 16 clock periods. The bus is idle for two clock periods during
> which the processor completes the internal operations required for the
> instruction.
> NOTE: The total number of clock periods (n) includes instruction fetch
> and all applicable operand fetches and stores.

So for every instruction the source gives **totals**: n, r, w, hence
internal (bus-idle) clocks = n − 4(r + w). It does **not** give the
position of each bus cycle or of the idle clocks within the instruction,
nor does it separate the prefetch of the next instruction word from the
current instruction's own fetches (n "includes instruction fetch").
→ **H-2**.

The tables, transcribed from the source text (each cell `n(r/w)`; "+" =
add the Table 8-1 effective-address time; "—" = form does not exist):

**Table 8-1. Effective Address Calculation Times**

| Mode | Byte, Word | Long |
|---|---|---|
| Dn, An (register direct) | 0(0/0) | 0(0/0) |
| (An) | 4(1/0) | 8(2/0) |
| (An)+ | 4(1/0) | 8(2/0) |
| −(An) | 6(1/0) | 10(2/0) |
| (d16,An) | 8(2/0) | 12(3/0) |
| (d8,An,Xn)* | 10(2/0) | 14(3/0) |
| (xxx).W | 8(2/0) | 12(3/0) |
| (xxx).L | 12(3/0) | 16(4/0) |
| (d16,PC) | 8(2/0) | 12(3/0) |
| (d8,PC,Xn)* | 10(2/0) | 14(3/0) |
| #\<data\> | 4(1/0) | 8(2/0) |

\* The size of the index register (Xn) does not affect execution time.

**Table 8-2. Move Byte and Word** (rows = source, columns = destination)

| src \ dst | Dn | An | (An) | (An)+ | −(An) | (d16,An) | (d8,An,Xn) | (xxx).W | (xxx).L |
|---|---|---|---|---|---|---|---|---|---|
| Dn | 4(1/0) | 4(1/0) | 8(1/1) | 8(1/1) | 8(1/1) | 12(2/1) | 14(2/1) | 12(2/1) | 16(3/1) |
| An | 4(1/0) | 4(1/0) | 8(1/1) | 8(1/1) | 8(1/1) | 12(2/1) | 14(2/1) | 12(2/1) | 16(3/1) |
| (An) | 8(2/0) | 8(2/0) | 12(2/1) | 12(2/1) | 12(2/1) | 16(3/1) | 18(3/1) | 16(3/1) | 20(4/1) |
| (An)+ | 8(2/0) | 8(2/0) | 12(2/1) | 12(2/1) | 12(2/1) | 16(3/1) | 18(3/1) | 16(3/1) | 20(4/1) |
| −(An) | 10(2/0) | 10(2/0) | 14(2/1) | 14(2/1) | 14(2/1) | 18(3/1) | 20(3/1) | 18(3/1) | 22(4/1) |
| (d16,An) | 12(3/0) | 12(3/0) | 16(3/1) | 16(3/1) | 16(3/1) | 20(4/1) | 22(4/1) | 20(4/1) | 24(5/1) |
| (d8,An,Xn) | 14(3/0) | 14(3/0) | 18(3/1) | 18(3/1) | 18(3/1) | 22(4/1) | 24(4/1) | 22(4/1) | 26(5/1) |
| (xxx).W | 12(3/0) | 12(3/0) | 16(3/1) | 16(3/1) | 16(3/1) | 20(4/1) | 22(4/1) | 20(4/1) | 24(5/1) |
| (xxx).L | 16(4/0) | 16(4/0) | 20(4/1) | 20(4/1) | 20(4/1) | 24(5/1) | 26(5/1) | 24(5/1) | 28(6/1) |
| (d16,PC) | 12(3/0) | 12(3/0) | 16(3/1) | 16(3/1) | 16(3/1) | 20(4/1) | 22(4/1) | 20(4/1) | 24(5/1) |
| (d8,PC,Xn) | 14(3/0) | 14(3/0) | 18(3/1) | 18(3/1) | 18(3/1) | 22(4/1) | 24(4/1) | 22(4/1) | 26(5/1) |
| #\<data\> | 8(2/0) | 8(2/0) | 12(2/1) | 12(2/1) | 12(2/1) | 16(3/1) | 18(3/1) | 16(3/1) | 20(4/1) |

**Table 8-3. Move Long**

| src \ dst | Dn | An | (An) | (An)+ | −(An) | (d16,An) | (d8,An,Xn) | (xxx).W | (xxx).L |
|---|---|---|---|---|---|---|---|---|---|
| Dn | 4(1/0) | 4(1/0) | 12(1/2) | 12(1/2) | 12(1/2) | 16(2/2) | 18(2/2) | 16(2/2) | 20(3/2) |
| An | 4(1/0) | 4(1/0) | 12(1/2) | 12(1/2) | 12(1/2) | 16(2/2) | 18(2/2) | 16(2/2) | 20(3/2) |
| (An) | 12(3/0) | 12(3/0) | 20(3/2) | 20(3/2) | 20(3/2) | 24(4/2) | 26(4/2) | 24(4/2) | 28(5/2) |
| (An)+ | 12(3/0) | 12(3/0) | 20(3/2) | 20(3/2) | 20(3/2) | 24(4/2) | 26(4/2) | 24(4/2) | 28(5/2) |
| −(An) | 14(3/0) | 14(3/0) | 22(3/2) | 22(3/2) | 22(3/2) | 26(4/2) | 28(4/2) | 26(4/2) | 30(5/2) |
| (d16,An) | 16(4/0) | 16(4/0) | 24(4/2) | 24(4/2) | 24(4/2) | 28(5/2) | 30(5/2) | 28(5/2) | 32(6/2) |
| (d8,An,Xn) | 18(4/0) | 18(4/0) | 26(4/2) | 26(4/2) | 26(4/2) | 30(5/2) | 32(5/2) | 30(5/2) | 34(6/2) |
| (xxx).W | 16(4/0) | 16(4/0) | 24(4/2) | 24(4/2) | 24(4/2) | 28(5/2) | 30(5/2) | 28(5/2) | 32(6/2) |
| (xxx).L | 20(5/0) | 20(5/0) | 28(5/2) | 28(5/2) | 28(5/2) | 32(6/2) | 34(6/2) | 32(6/2) | 36(7/2) |
| (d16,PC) | 16(4/0) | 16(4/0) | 24(4/2) | 24(4/2) | 24(4/2) | 28(5/2) | 30(5/2) | 28(5/2) | 32(5/2) |
| (d8,PC,Xn) | 18(4/0) | 18(4/0) | 26(4/2) | 26(4/2) | 26(4/2) | 30(5/2) | 32(5/2) | 30(5/2) | 34(6/2) |
| #\<data\> | 12(3/0) | 12(3/0) | 20(3/2) | 20(3/2) | 20(3/2) | 24(4/2) | 26(4/2) | 24(4/2) | 28(5/2) |

(Transcription note: the (d16,PC)→(xxx).L cell reads 32(5/2) in the source
text where the pattern of its neighbours would suggest 32(6/2); transcribed
as printed, to be re-checked against the page image at R0326.)

**Table 8-4. Standard Instructions** ("the times required to perform the
operations, store the results, and read the next instruction")

| Instruction | Size | op \<ea\>,An | op \<ea\>,Dn | op Dn,\<M\> |
|---|---|---|---|---|
| ADD/ADDA | Byte, Word | 8(1/0)+ | 4(1/0)+ | 8(1/1)+ |
| | Long | 6(1/0)+** | 6(1/0)+** | 12(1/2)+ |
| AND | Byte, Word | — | 4(1/0)+ | 8(1/1)+ |
| | Long | — | 6(1/0)+** | 12(1/2)+ |
| CMP/CMPA | Byte, Word | 6(1/0)+ | 4(1/0)+ | — |
| | Long | 6(1/0)+ | 6(1/0)+ | — |
| DIVS | — | — | 158(1/0)+* | — |
| DIVU | — | — | 140(1/0)+* | — |
| EOR | Byte, Word | — | 4(1/0)*** | 8(1/1)+ |
| | Long | — | 8(1/0)*** | 12(1/2)+ |
| MULS | — | — | 70(1/0)+* | — |
| MULU | — | — | 70(1/0)+* | — |
| OR | Byte, Word | — | 4(1/0)+ | 8(1/1)+ |
| | Long | — | 6(1/0)+** | 12(1/2)+ |
| SUB | Byte, Word | 8(1/0)+ | 4(1/0)+ | 8(1/1)+ |
| | Long | 6(1/0)+** | 6(1/0)+** | 12(1/2)+ |

\+ Add effective address calculation time. Word or long only.
\* Indicates maximum basic value added to word effective address time.
\*\* The base time of six clock periods is increased to eight if the
effective address mode is register direct or immediate (effective address
time should also be added). \*\*\* Only available effective address mode
is data register direct. DIVS, DIVU: "less than 10% difference between the
best- and worst-case timings." MULS, MULU: "38+2n clocks where n is
defined as: MULU: n = the number of ones in the \<ea\>; MULS: n =
concatenate the \<ea\> with a zero as the LSB; n is the resultant number of
10 or 01 patterns in the 17-bit source; i.e., worst case happens when the
source is $5555."

**Table 8-5. Immediate Instructions**

| Instruction | Size | op #,Dn | op #,An | op #,M |
|---|---|---|---|---|
| ADDI | Byte, Word | 8(2/0) | — | 12(2/1)+ |
| | Long | 16(3/0) | — | 20(3/2)+ |
| ADDQ | Byte, Word | 4(1/0) | 4(1/0)* | 8(1/1)+ |
| | Long | 8(1/0) | 8(1/0) | 12(1/2)+ |
| ANDI | Byte, Word | 8(2/0) | — | 12(2/1)+ |
| | Long | 14(3/0) | — | 20(3/2)+ |
| CMPI | Byte, Word | 8(2/0) | — | 8(2/0)+ |
| | Long | 14(3/0) | — | 12(3/0)+ |
| EORI | Byte, Word | 8(2/0) | — | 12(2/1)+ |
| | Long | 16(3/0) | — | 20(3/2)+ |
| MOVEQ | Long | 4(1/0) | — | — |
| ORI | Byte, Word | 8(2/0) | — | 12(2/1)+ |
| | Long | 16(3/0) | — | 20(3/2)+ |
| SUBI | Byte, Word | 8(2/0) | — | 12(2/1)+ |
| | Long | 16(3/0) | — | 20(3/2)+ |
| SUBQ | Byte, Word | 4(1/0) | 8(1/0)* | 8(1/1)+ |
| | Long | 8(1/0) | 8(1/0) | 12(1/2)+ |

(\* as printed in the source; word-size only for An.)

**Table 8-6. Single Operand Instructions**

| Instruction | Size | Register | Memory |
|---|---|---|---|
| CLR | Byte, Word | 4(1/0) | 8(1/1)+ |
| | Long | 6(1/0) | 12(1/2)+ |
| NBCD | Byte | 6(1/0) | 8(1/1)+ |
| NEG | Byte, Word | 4(1/0) | 8(1/1)+ |
| | Long | 6(1/0) | 12(1/2)+ |
| NEGX | Byte, Word | 4(1/0) | 8(1/1)+ |
| | Long | 6(1/0) | 12(1/2)+ |
| NOT | Byte, Word | 4(1/0) | 8(1/1)+ |
| | Long | 6(1/0) | 12(1/2)+ |
| Scc | Byte, False | 4(1/0) | 8(1/1)+ |
| | Byte, True | 6(1/0) | 8(1/1)+ |
| TAS | Byte | 4(1/0) | 14(2/1)+ |
| TST | Byte, Word | 4(1/0) | 4(1/0)+ |
| | Long | 4(1/0) | 4(1/0)+ |

**Table 8-7. Shift/Rotate** (n = shift count)

| Instruction | Size | Register | Memory |
|---|---|---|---|
| ASR, ASL / LSR, LSL / ROR, ROL / ROXR, ROXL | Byte, Word | 6+2n(1/0) | 8(1/1)+ |
| | Long | 8+2n(1/0) | — |

\+ Add effective address calculation time for word operands.

**Table 8-8. Bit Manipulation**

| Instruction | Size | Dynamic, Register | Dynamic, Memory | Static, Register | Static, Memory |
|---|---|---|---|---|---|
| BCHG | Byte | — | 8(1/1)+ | — | 12(2/1)+ |
| | Long | 8(1/0)* | — | 12(2/0)* | — |
| BCLR | Byte | — | 8(1/1)+ | — | 12(2/1)+ |
| | Long | 10(1/0)* | — | 14(2/0)* | — |
| BSET | Byte | — | 8(1/1)+ | — | 12(2/1)+ |
| | Long | 8(1/0)* | — | 12(2/0)* | — |
| BTST | Byte | — | 4(1/0)+ | — | 8(2/0)+ |
| | Long | 6(1/0) | — | 10(2/0) | — |

\* Indicates maximum value; data addressing mode only.

**Table 8-9. Conditional Instructions**

| Instruction | Displacement | Branch Taken | Branch Not Taken |
|---|---|---|---|
| Bcc | Byte | 10(2/0) | 8(1/0) |
| | Word | 10(2/0) | 12(2/0) |
| BRA | Byte | 10(2/0) | — |
| | Word | 10(2/0) | — |
| BSR | Byte | 18(2/2) | — |
| | Word | 18(2/2) | — |
| DBcc | cc true | — | 12(2/0) |
| | cc false, count not expired | 10(2/0) | — |
| | cc false, counter expired | — | 14(3/0) |

**Table 8-10. JMP, JSR, LEA, PEA, MOVEM** (n = number of registers)

| Instr. | Size | (An) | (An)+ | −(An) | (d16,An) | (d8,An,Xn) | (xxx).W | (xxx).L | (d16,PC) | (d8,PC,Xn) |
|---|---|---|---|---|---|---|---|---|---|---|
| JMP | — | 8(2/0) | — | — | 10(2/0) | 14(3/0) | 10(2/0) | 12(3/0) | 10(2/0) | 14(3/0) |
| JSR | — | 16(2/2) | — | — | 18(2/2) | 22(2/2) | 18(2/2) | 20(3/2) | 18(2/2) | 22(2/2) |
| LEA | — | 4(1/0) | — | — | 8(2/0) | 12(2/0) | 8(2/0) | 12(3/0) | 8(2/0) | 12(2/0) |
| PEA | — | 12(1/2) | — | — | 16(2/2) | 20(2/2) | 16(2/2) | 20(3/2) | 16(2/2) | 20(2/2) |
| MOVEM M→R | Word | 12+4n(3+n/0) | 12+4n(3+n/0) | — | 16+4n(4+n/0) | 18+4n(4+n/0) | 16+4n(4+n/0) | 20+4n(5+n/0) | 16+4n(4+n/0)† | 18+4n(4+n/0) |
| | Long | 12+8n(3+2n/0) | 12+8n(3+n/0)‡ | — | 16+8n(4+2n/0) | 18+8n(4+2n/0) | 16+8n(4+2n/0) | 20+8n(5+2n/0) | 16+8n(4+2n/0) | 18+8n(4+2n/0) |
| MOVEM R→M | Word | 8+4n(2/n) | — | 8+4n(2/n) | 12+4n(3/n) | 14+4n(3/n) | 12+4n(3/n) | 16+4n(4/n) | — | — |
| | Long | 8+8n(2/2n) | — | 8+8n(2/2n) | 12+8n(3/2n) | 14+8n(3/2n) | 12+8n(3/2n) | 16+8n(4/2n) | — | — |

† printed "(4n/0)" in the source text — evidently "(4+n/0)". ‡ printed
"(3+n/0)" where every neighbouring long-size cell has "2n" — transcribed as
printed; both to be re-checked against the page image at the Release that
implements MOVEM timing. \* Index register size does not affect time.

**Table 8-11. Multiprecision**

| Instruction | Size | op Dn,Dn | op M,M |
|---|---|---|---|
| ADDX | Byte, Word | 4(1/0) | 18(3/1) |
| | Long | 8(1/0) | 30(5/2) |
| CMPM | Byte, Word | — | 12(3/0) |
| | Long | — | 20(5/0) |
| SUBX | Byte, Word | 4(1/0) | 18(3/1) |
| | Long | 8(1/0) | 30(5/2) |
| ABCD | Byte | 6(1/0) | 18(3/1) |
| SBCD | Byte | 6(1/0) | 18(3/1) |

**Table 8-12. Miscellaneous**

| Instruction | Size | Register | Memory |
|---|---|---|---|
| ANDI to CCR | Byte | 20(3/0) | — |
| ANDI to SR | Word | 20(3/0) | — |
| CHK (No Trap) | — | 10(1/0)+ | — |
| EORI to CCR | Byte | 20(3/0) | — |
| EORI to SR | Word | 20(3/0) | — |
| ORI to CCR | Byte | 20(3/0) | — |
| ORI to SR | Word | 20(3/0) | — |
| MOVE from SR | — | 6(1/0) | 8(1/1)+ |
| MOVE to CCR | — | 12(1/0) | 12(1/0)+ |
| MOVE to SR | — | 12(2/0) | 12(2/0)+ |
| EXG | — | 6(1/0) | — |
| EXT | Word / Long | 4(1/0) | — |
| LINK | — | 16(2/2) | — |
| MOVE from USP / to USP | — | 4(1/0) | — |
| NOP | — | 4(1/0) | — |
| RESET | — | 132(1/0) | — |
| RTE | — | 20(5/0) | — |
| RTR | — | 20(2/0) | — |
| RTS | — | 16(4/0) | — |
| STOP | — | 4(0/0) | — |
| SWAP | — | 4(1/0) | — |
| TRAPV | — | 4(1/0) | — |
| UNLK | — | 12(3/0) | — |

**Table 8-13. MOVEP**: Word — Register→Memory 16(2/2), Memory→Register
16(4/0); Long — 24(2/4), 24(6/0).

**Table 8-14. Exception Processing** ("include the times for all stacking,
the vector fetch, and the fetch of the first instruction of the handler
routine")

| Exception | Periods |
|---|---|
| Address Error | 50(4/7) |
| Bus Error | 50(4/7) |
| CHK Instruction | 40(4/3)+ |
| Divide by Zero | 38(4/3)+ |
| Illegal Instruction | 34(4/3) |
| Interrupt | 44(5/3)* |
| Privilege Violation | 34(4/3) |
| RESET** | 40(6/0) |
| Trace | 34(4/3) |
| TRAP Instruction | 34(4/3) |
| TRAPV Instruction | 34(5/3) |

\* The interrupt acknowledge cycle is assumed to take four clock periods.
\*\* Time from when RESET and HALT are first sampled as negated to when
instruction execution starts.

### F-11. Interrupt arrival and exception timing

User's Manual, Section 6.3.2:

> Interrupt requests arriving at the processor do not force immediate
> exception processing, but the requests are made pending. Pending
> interrupts are detected between instruction executions.

Together with Table 8-14 (Interrupt 44(5/3), IACK assumed 4 clocks) this
fixes *when* the sampler R0324/ADR-0012 left to Machine Timing must run
(at the instruction boundary, after the instruction's own time has been
charged) and, up to the acknowledge cycle's own duration, *what* a taken
interrupt costs. Caveat found at Gate 2: the 44(5/3) figure's footnote
assumes a four-clock acknowledge, whereas the Amiga's acknowledge is
autovectored and E-clock-synchronised — see H-6; and the sample point
within the last bus cycle (Figure 5-11) is H-7.

### F-12. Blitter cycle cost (for the Custom Chipset milestone)

AHRM node012A: minimum blitter cycle four ticks, maximum eight; A free, B
adds two, C or D free, both C and D add two; line mode eight per pixel;
"The clock for the blitter is the system clock." Recorded only so the
bus-timing interface designed now is known to be sufficient for it (it
is: a blitter cycle is an integral number of CCK bus slots).

### F-13. Source inconsistency to be aware of: "even"/"odd" cycle naming

Chapter 6 (F-6) says "The 68000 uses only the even-numbered memory access
cycles"; Chapter 2's Copper section (node0048) describes the Copper as a
two-cycle processor that requests one parity class of cycles and names
the *other* parity class for the fixed DMA channels — the opposite
numbering convention from Figure 6-9, where the fixed channels (refresh,
disk, audio, sprites, lores planes 1–4) sit on the odd positions. The
*structural* facts are consistent across both chapters (fixed channels on
one parity class, CPU/Copper/blitter competing for the free slots); only
the labels disagree. This matters for nothing in R0325–R0327 and is
flagged here so the Copper Release resolves it against the primary source
(and hardware evidence if the text stays ambiguous) rather than inheriting
whichever label this record happened to use.

---

## 3. Hypotheses register (Manifest Sec 6.4)

Each item is something the sources consulted do **not** settle. Each has a
documented convention (so behaviour stays deterministic and testable) and
a verification trigger. None may be silently promoted to fact.

| ID | Question | Convention adopted | Verification trigger |
|---|---|---|---|
| **H-1** | Which NTSC lines are long (228 CCK)? The AHRM says "every other line" but not the phase. | Lines with an **odd** `vpos` are long; line 0 is short. (R0325) | A primary-source statement of the phase, or the Custom Chipset milestone's beam-counter/Copper work. Display-visible behaviour is unaffected ("the display sees all these lines as 227½"); only Copper WAIT positions on long lines would be. |
| **H-2** | Where, within an instruction, do its bus cycles and its bus-idle (internal) clocks fall? Section 8 gives totals only. | Bus cycles occur in the handler's own access order, each at the earliest grant; the remainder of the documented n is charged at instruction end. (R0326/R0327) | Per-instruction bus-trace evidence (the Visual68000-derived validation track Francesco has named as a later, separate goal). Refinement is CPU-internal data, not an architecture change — see the architecture document, Sec 7. Note: the *existence* of fetch-ahead is not part of this hypothesis — see S-1 below. |
| **H-3** | At which clock of its 4-clock bus cycle must the CPU find its even CCK slot free, and how long is the wait when mis-phased? The AHRM says the CPU "must wait until its next available memory slot". | A CPU chip-bus access is granted at the first CPU-eligible (even) free slot at or after the access's start CCK; a mis-phased access therefore waits exactly one CCK (two clocks). (R0327) | Same as H-2; also the Custom Chipset milestone's DMA work, which is the first time anything but parity can deny a slot. |
| **H-4** | Are ROM / fast-RAM accesses still phase-aligned to even slots, or genuinely unconditioned? The AHRM says only that the CPU "always runs at full speed" there. | No convention needed yet — no such region exists before the Memory System milestone. | The Memory System Release that introduces ROM/fast regions. |
| **H-5** | Exact slot indices of the four refresh slots within $00–$07. | None needed before refresh DMA exists. | The Custom Chipset Release that implements memory refresh. |
| **H-6** | Duration of the Amiga's autovectored interrupt-acknowledge cycle, and the E-clock phase convention. Table 8-14's Interrupt 44(5/3) carries the footnote "The interrupt acknowledge cycle is assumed to take four clock periods"; on the Amiga the acknowledge is autovectored (VPA-terminated), and the User's Manual ties VPA cycles to the E clock, whose period is ten CPU clocks and whose power-on phase is not guaranteed (Sec 3.7, Sec 5 — quoted at Gate 2; Appendix B, autovector timing, not yet consulted). | None needed before R0327; the model must fix the E phase by a documented convention. | R0327/ADR-0014: consult Appendix B and Sec 3.7/5 directly before charging interrupt entry. |
| **H-7** | The IPL sample point relative to the instruction's last bus cycle (User's Manual Figure 5-11 shows IPL2–IPL0 sampled during the last bus cycle and "valid internally" later), i.e. which CCK's level a boundary poll sees. | Sample at the start of the step, the same CCK as the previous instruction's boundary (ADR-0013 Decision 2). (R0327) | Same bus-trace evidence as H-2; Figure 5-11 to be re-read at R0327. |

### Disclosed simplifications (Manifest Sec 17.6, not Sec 6.4)

Something the sources *do* establish, which the model deliberately does
not reproduce yet, is a disclosed simplification — an accuracy gap to be
classified and tracked, not a hypothesis.

| ID | Documented behaviour | Not modelled because | Consequence | Remedy / verification trigger |
|---|---|---|---|---|
| **S-1** | The 68000 fetches ahead: Section 8's totals "include instruction fetch"; Table 8-9's taken `Bcc.B` is 10(2/0) — two reads for an instruction with no extension word; Table 8-14 counts "the fetch of the first instruction of the handler" in each exception. The sources consulted do not describe the MC68000's queue itself (the extract's only prefetch text concerns the MC68010). | Modelling it requires prefetch state on `am_cpu_t` and changes the order in which the CPU presents bus cycles; the totals are exact without it. | Code that modifies the word(s) immediately following the executing instruction behaves differently from hardware; a bus-cycle address stream differs by one fetch. | CPU-internal (a prefetch queue as CPU execution state — ADR-0013 Decision 5's reopen condition). Trigger: a Historical Validation failure attributable to stale-fetch semantics, or bus-trace evidence. |

---

## 4. What the findings imply for the milestone (summary)

1. The master clock is an **integer CCK counter**; the CPU clock is exactly
   2 × CCK; every documented CPU timing figure converts to CCK exactly
   (F-1, F-9, F-10). No floating point, no frequency, ever enters the
   machine model — frequencies are documentation constants the platform
   layer will use for real-time pacing (Manifest Sec 17.2, 17.7).
2. Beam counters (hpos/vpos/frame) are derivable from the CCK counter with
   two small tables of historical constants (F-2, F-3), one per video
   standard, plus one conventional choice (H-1).
3. Contention is experienced by the CPU as **wait states only** (F-6,
   F-9); the CPU never loses the bus. A bus model therefore needs to
   answer one question per CPU access — "at which CCK is this access
   granted?" — and nothing else.
4. The slot model (F-4, F-5, F-7) is a **static per-line table** of slot
   classes plus dynamic enable/priority state (DMACON, BLTPRI, display
   width) — Custom Chipset data, consumed through the interface Machine
   Timing defines.
5. CPU instruction timing is **fully documented as totals** (F-10) and not
   documented as intra-instruction placement (H-2). That is the exact line
   between what this milestone can claim as cycle-accurate and what it
   must classify as event-accurate (Manifest Sec 17.6).
6. Interrupt sampling happens between instructions (F-11), which is also
   where the CPU's instruction time is known — the natural single
   boundary for the machine to poll the chipset's interrupt level.

The architecture that follows from these points is in
`machine_timing_architecture.md` (same folder).

## 5. Explicitly not used

- The Programmer's Reference Manual PDF (encrypted; see S2).
- The ROM Kernel Reference Manuals (see S3).
- Emu68 or any other emulator source (policy: secondary cross-check only,
  never primary; not needed for anything here).
- Any recollection of "well-known" Amiga timing lore not found in S1/S2 —
  in particular, the NTSC long-line phase, the refresh slot indices, and
  prefetch behaviour were all *left open* rather than filled from memory.
