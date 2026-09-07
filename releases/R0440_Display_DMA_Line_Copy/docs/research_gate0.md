# R0440 (the DMA line copy) — Gate 0 research record

**Status:** COMPLETE 2026-09-06; amended 2026-09-07 after Gate 2 attempts 1 and 2 (attempt 1: B-2 → F-DM15; B-3 → A-v and the ground-truth statement; C-1 → F-DM13; m-1/m-2/m-3/m-5/m-6. Attempt 2: B-2 the "uncached" attribution corrected with §1.2.3 stored; B-3 F-DM10 and F-DM12 rewritten to the decided mechanism — the residues a two-of-three sweep left; C-6; m-8 DDI 0487 row; m-9). **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md` — both families, applied to
this release's ground truth, which is the **platform's** (the BCM2711
datasheet and the firmware property interface), not the AHRM: no Amiga
hardware question is decided here (§21.3's pipeline is fixed and this
release changes only its last arrow's implementation on the board).
**Model in force:** project `.claude/settings.json` — `permissions`
only; the session on Fable 5.1 (Francesco's own `/model`) — Gates 0 and
1 on it, a rule-13 deviation recorded under rule 14; Gates 2 and 3 on
Opus (rule-13 escalation: a new HAL mechanism — a bus-master DMA engine
driven from the display sink).

## Scope researched

How the Pi 4 can move a completed Display-Representation line into the
VideoCore framebuffer **without Core 0 paying the DRAM traffic**: which
engine, which addresses it needs, what a transfer descriptor is, how
completion is observed, what cache maintenance the ARM owes, and which
channels the firmware leaves usable. And what the measured cost to be
removed actually is.

## Sources, three families

- **Normative (the Manifest):** §21.3 (the pipeline; "the display
  system must not bypass the recreated video hardware model" — the DMA
  copies the model's OUTPUT, downstream of the representation, and
  bypasses nothing), §14.4 (framebuffer submission is the HAL's), §1.5
  (the Pi 4's peripherals datasheet is the platform's ground truth),
  §34.5 (bare-metal validation — Francesco's), §6.3 (HAL boundaries
  change by ADR).
- **Platform ground truth, fetched and read this session** (cached in
  the session scratchpad; the text extracted from the PDF by stream
  decompression, since no PDF tool is installed — every quotation below
  is from that extraction, checked against the page markers):
  - **P1 — BCM2711 ARM Peripherals** (`datasheets.raspberrypi.com/bcm2711/bcm2711-peripherals.pdf`,
    1,329,416 bytes): **chapter 4 "DMA Controller"** (4.1 Overview; 4.2
    registers: Table 33 address map, 4.2.1.1 Control Block Data
    Structure, Tables 34/35 CB definitions, the per-channel register
    tables, the global INT_STATUS/ENABLE, the DREQ table; 4.3 AXI
    Bursts) and **§1.2.3 "ARM physical addresses"** (the datasheet's
    one "uncached" sentence about RAM's bus addresses — stored at attempt 2), **§1.2.4 "Legacy
    master addresses"** (RAM windows for DMA) and §1.3 (ordering
    precautions).
  - **P2 — the firmware Mailbox property interface** (the
    `raspberrypi/firmware` wiki, `Mailbox-property-interface.md`,
    29,399 bytes): **"Get DMA channels" 0x00060001**; the framebuffer
    tags already used by R0436 ("Allocate buffer" 0x40001 — returns the
    bus address; "Set depth" 0x48005; "Set pixel order" 0x48006).
- **ARM-side ground truth (B-3):** the cache-maintenance facts the
  design uses — `dc cvac`/`dc civac` by VA, the Point of Coherency, the
  64-byte line stride, `dsb` ordering — are the Arm Architecture
  Reference Manual's (DDI 0487, Manifest §4.3.1 as amended 2026-08-25,
  cited by `src/hal/rpi4/mmu.c:5-8`); they are not re-swept here — they
  are used exactly as R0436 used and VERIFIED them on the board
  (`am_fb_rpi4.c:395-422`, the flush the first bands capture proved
  necessary), and the one thing that remains unproven for THIS master
  — that the BCM2711's PoC for these Normal-WB Inner-Shareable mappings
  is at or beyond the point the legacy DMA reads — is a D4 VERIFY, not
  an assumption. The "64-byte line" stride is inherited from R0436's verified
  code (`am_fb_rpi4.c:402`, `:418`); the **3.6-KB-stays-in-L1
  expectation is NOT** — R0436 had no staging buffer and verified no
  residency; the Cortex-A72's L1-D size is in neither the stored corpus
  nor §4.3.1's ground truth, so it is an engineering expectation whose
  arbiter is D5's measurement (the projection is declared a range).
- **Model / HAL as they stand:** `src/hal/rpi4/am_fb_rpi4.c`
  (`fb_on_line`: per-pixel volatile stores through the cached mapping;
  `am_fb_rpi4_flush`: `dc cvac` over the whole framebuffer;
  `ARM_TO_VC_BUS`: `(p & 0x3FFFFFFF) | 0xC0000000`; the allocate's
  bus → ARM conversion `& 0x3FFFFFFF`), `src/hal/rpi4/mmu.c` (MAIR:
  Device-nGnRnE index 0, Normal WB index 1; the first three GiB Normal
  WB — the framebuffer at 0x3EADD000 is cached), `src/hal/rpi4/main.c`
  (the R0436 bands stage; the R-PO stage), `include/aminds/am_display_sink.h`
  (the boundary — untouched).
- **Measurement:** `research/Platform_Output_Cost/findings.md` — busy
  `none` 125, `+fb` 118, `+fbeff` 117, `+fb+audio` 117, `+fbeff+audio`
  116 (two boots); the efficient (non-volatile, batchable) fill cost the
  same as the naive one → **bandwidth-bound**; ADR-0047 D3's cost
  model.

## Family A — completeness (over the platform corpus)

### A-i — the sweeps, shown

Over the extracted datasheet text (327,593 characters, 167 text
streams), bare patterns with `LC_ALL=C /bin/grep -a`
(A-iv-bis/quinquies), context printed separately:

- `DMA Controller` — 37 occurrences: the TOC (2), the chapter body
  (4.1 at offset 80219; 4.2 at 82908) and the running page headers of
  pages 31-62 (the rest). Chapter 4 is the whole DMA corpus; it was
  extracted as one segment (`dma_chapter.txt`, 64,722 characters) and
  read (the stored copy `docs/sources/bcm2711_ch4_dma_controller.txt` is 64,822 bytes, pure ASCII; the 64,722 first written here was the pre-copy scratchpad count and is corrected).
- `Legacy master addresses` / `ARM physical addresses` / `Full 35-bit
  address map` — 2 each (TOC + body §1.2.2-1.2.4): read in full.
- `L2 cache` (11), `uncached` (7): the seven `uncached` hits are ONE
  in §1.2.3 ("the uncached bus address range on the VideoCore starting
  at 0x0_0000_0000") and SIX in chapter 4's ENABLE PAGE/PAGELITE
  descriptions ("the 1G uncached range C000_0000->ffff_ffff"); §1.2.4
  has none — it speaks of the VPU L2's allocating/non-allocating views.
  The `L2 cache` hits are §1.2.4's VPU-L2 windows, the DMA4 cache-hint
  fields and §4.1's prefetch mode — read.
- In P2: `Get DMA channels` (1), `Set depth` (1), `Allocate buffer`
  (1), `Set pixel order` (1) — read.

### A-ii — dispositions

| source unit | disposition |
|---|---|
| P1 §4.1 Overview | **USED** — F-DM1 (channels: 16 total, four Lite, four DMA4; CBs loaded from memory; linked lists; "the DMA controller must be set-up to use the Legacy Master addresses of the peripherals") |
| P1 §4.2 / Table 33 | **USED** — F-DM2 (channel n at 0x7e007000 + 0x100·n; channel 15 at 0x7ee05000, "exclusively used by the VPU") |
| P1 §4.2.1 / 4.2.1.1 / Table 34 | **USED** — F-DM3 (CB = 8 words, 256-bit aligned: TI, SOURCE_AD, DEST_AD, TXFR_LEN, STRIDE, NEXTCONBK, two reserved zero; only CS, CONBLK_AD, DEBUG directly writable) |
| P1 Table 35 (Lite CB) | consulted — Lite channels (7-10) drop STRIDE; not used (a full channel is chosen) |
| P1 per-channel register tables (0_CS … 0_DEBUG) | **USED** — F-DM4 (offsets CS 0x00, CONBLK_AD 0x04, TI 0x08, SOURCE_AD 0x0c, DEST_AD 0x10, TXFR_LEN 0x14, STRIDE 0x18, NEXTCONBK 0x1c, DEBUG 0x20) |
| P1 CS register bits | **USED** — F-DM5 (ACTIVE bit 0, END bit 1 W1C, INT bit 2, DREQ 3, PAUSED 4, ERROR 8, PRIORITY 19:16, PANIC_PRIORITY 23:20, WAIT_FOR_OUTSTANDING_WRITES 28, DISDEBUG 29, ABORT 30, RESET 31 W1SC) |
| P1 TI register bits | **USED** — F-DM6 (INTEN 0, TDMODE 1, WAIT_RESP 3, DEST_INC 4, DEST_WIDTH 5 "1 = Use 128-bit destination write width", DEST_DREQ 6, DEST_IGNORE 7, SRC_INC 8, SRC_WIDTH 9 "1 = Use 128-bit source read width", SRC_DREQ 10, SRC_IGNORE 11, BURST_LENGTH 15:12, PERMAP 20:16, WAITS 25:21, NO_WIDE_BURSTS 26) |
| P1 TXFR_LEN / STRIDE | **USED** — F-DM7 (XLENGTH 15:0 "Transfer Length in bytes"; YLENGTH 29:16 in 2D mode; strides signed 16-bit) — one line is 3,648 bytes: a 1D transfer |
| P1 DEBUG | consulted — LITE bit 28, VERSION 27:25, READ_ERROR/FIFO_ERROR: read back at bring-up for the diagnostic line |
| P1 INT_STATUS 0xfe0 / ENABLE 0xff0 | **USED** — F-DM8 ("Global enable bits for each DMA channel"; "Disabling whilst the DMA is operating will be fatal") and **F-DM15** (ENABLE bits 27:24 PAGE: "Set the 1G SDRAM ram page that the 30-bit DMA engines (DMA0-6) will access when addressing the 1G uncached range C000_0000->ffff_ffff … ( page<<30 \| addr[29:0] )", reset 0; 31:28 PAGELITE for DMA7-10) |
| P1 DREQ table, PERMAP, WAITS, panic | consulted, irrelevant — memory-to-memory needs no DREQ |
| P1 DMA4 register tables (11-14) | consulted, irrelevant — 40-bit addressing, a different CB layout; not chosen |
| P1 §4.3 AXI Bursts | consulted — BURST_LENGTH semantics (up to 16 beats); the driver leaves it at the default 0 and records the choice; **"DMA channel 0 and 15 are fitted with an external 128-bit 8 word read FIFO. This enables efficient memory to memory transfers to be performed"** (F-DM10's lowest-first rule prefers channel 0 on purpose) |
| P1 §4.4 Error Handling | **USED** — F-DM12: a read-response error is recorded in DEBUG (W1C) and "The DMA will clear its active flag" — an errored line is invisible to a stall counter unless CS.ERROR is sampled |
| P1 §4.1 alignment sentence | **USED** — F-DM6: "The DMA can deal with byte aligned transfers and will minimise bus traffic by buffering and packing misaligned accesses" — no source/destination alignment constraint; only the CB is 256-bit aligned |
| P1 §1.2.4 Legacy master addresses | **USED** — F-DM9 ("Software accessing RAM using the DMA engines must use legacy addresses (between 0xC000_0000 and 0xFFFF_FFFF). This accesses a 1GB window …"; the 0x0/0x8 windows are the VPU L2 allocating/non-allocating views; peripherals at 0x7Enn_nnnn, ARM-visible at 0xFEnn_nnnn in Low Peripheral mode) |
| P1 §1.2.3 ARM physical addresses | **USED** — F-DM11's adjacent statement: "The bus addresses for RAM are set up to map onto the uncached bus address range on the VideoCore starting at 0x0_0000_0000" — "uncached" on the VideoCore's side |
| DDI 0487 (the Arm ARM, §4.3.1 ground truth via `mmu.c:5-8`) | **INHERITED, not re-swept** — `dc cvac`/`dc civac` by VA, the Point of Coherency and `dsb` ordering are used exactly as R0436 used and verified them on the board; the open question (is the PoC where this master reads?) is D4's VERIFY |
| P1 §1.3 ordering precautions | consulted — the ARM does not reorder-cope; barriers around peripheral accesses (the driver's `dsb` before arming) |
| P2 Get DMA channels 0x60001 | **USED** — F-DM10 (response: u32 mask, "Bits 0-15: DMA channels 0-15 (0=do not use, 1=usable)"; "Caller assumes that the VC has enabled all the usable DMA channels") |
| P2 Allocate buffer / Set depth / Set pixel order | consulted — R0436's ground; the returned base is the framebuffer's bus address (F-DM9's alias) |

No source unit is "not read".

### A-iii / A-iv — completeness claims and the tool

The two documents were fetched whole (sizes above); the PDF's text was
extracted from every FlateDecode stream that carries text operators
(167 streams); pages whose content is only a figure are named as such
(the DMA chapter has none that bears on the registers). No claim is
made about pages outside chapter 4 and §1.2/1.3 beyond the sweeps
shown.

### A-v — what the sources DO say where they are silent

- The datasheet is silent on ARM cache maintenance around a DMA
  transfer (it is a VideoCore-side document). What it DOES say adjacent
  to it: §1.2.3 maps RAM's bus addresses "onto the uncached bus address
  range on the VideoCore starting at 0x0_0000_0000"; §1.2.4 defines that
  RAM window and, separately, the VPU L2's allocating (0x0) and
  non-allocating (0x8) views; chapter 4's ENABLE PAGE/PAGELITE
  descriptions call the RAM window "the 1G uncached range
  C000_0000->ffff_ffff". Every one of those is a statement about the
  **VideoCore's** caches; nothing in them speaks of the **ARM's** caches
  at all, and nothing states that the legacy DMA masters snoop them.
  **The design therefore ASSUMES non-coherence with the ARM's caches —
  an inference, not a statement of the source** — and proves it on the
  board (F-DM11, D4): the ARM's own clean to the PoC (DDI 0487,
  R0436-verified) before the arm, and the bands capture as the proof
  that the PoC is where this master reads.
- The datasheet does not state a transfer time for a 3.6 KB
  memory-to-memory copy. Adjacent statement: up to 16-beat AXI bursts
  and 128-bit widths (F-DM6/§4.3); the one line's budget on the target
  is 227 colour clocks ≈ 51 µs of wall time at 1.25×. The stall counter
  measures it rather than a number being assumed (F-DM12).

## Family B — weighing

- **B-i.** Every register fact rests on the datasheet's own register
  tables (P1), the single authoritative source for this silicon; the
  usable-channel mask rests on P2, the firmware's own interface, and
  is READ at boot rather than assumed. The bus alias 0xC000_0000 is
  stated by P1 §1.2.4 AND already proven on this board by R0436 (the
  framebuffer's allocate returns it; `ARM_TO_VC_BUS` spells it).
- **B-ii.** No disagreement between P1 and P2 on this release's
  questions.
- **B-iii.** No count settles anything here.
- **B-iv.** R0436's recorded VERIFY on the alias and on cache
  coherency (D4) stands and is extended, not reopened.

## Findings

- **F-DM1 — The engine and its descriptor model** (P1 §4.1): a channel
  loads an 8-word Control Block from memory and executes it; CBs can
  chain via NEXTCONBK; memory-to-memory needs no DREQ. The controller
  addresses RAM and peripherals by **legacy master addresses**.
- **F-DM2 — Where the channels are** (Table 33): channel n's registers
  at legacy 0x7e007000 + 0x100·n → ARM 0xFE007000 + 0x100·n (F-DM9's
  Low Peripheral mapping, the one `PERIPHERAL_BASE 0xFE000000` this HAL
  already uses). Channel 15 is the VPU's.
- **F-DM3 — The Control Block** (Table 34): words TI, SOURCE_AD,
  DEST_AD, TXFR_LEN, STRIDE, NEXTCONBK, reserved, reserved; 32-byte
  aligned; loaded automatically when CS.ACTIVE is set with CONBLK_AD
  pointing at it (by legacy address).
- **F-DM4 — The per-channel registers**: CS 0x00, CONBLK_AD 0x04, TI
  0x08, SOURCE_AD 0x0c, DEST_AD 0x10, TXFR_LEN 0x14, STRIDE 0x18,
  NEXTCONBK 0x1c, DEBUG 0x20; only CS, CONBLK_AD, DEBUG are written by
  software.
- **F-DM5 — CS**: ACTIVE (bit 0) starts/indicates a transfer; END (bit
  1, write-1-to-clear) marks completion; ERROR (bit 8); RESET (bit 31,
  self-clearing) resets the channel; PRIORITY/PANIC_PRIORITY set AXI
  priority; WAIT_FOR_OUTSTANDING_WRITES (bit 28).
- **F-DM6 — TI**: for a memory-to-memory line copy: SRC_INC (8) and
  DEST_INC (4) set; SRC_WIDTH (9) and DEST_WIDTH (5) set for 128-bit
  accesses; INTEN clear (polled); TDMODE clear (1D); no DREQ bits;
  BURST_LENGTH left 0 (the datasheet's default; recorded).
- **F-DM7 — TXFR_LEN**: XLENGTH = bytes; one line of the granted
  framebuffer = `width × 4` ≤ pitch (3,648 on this board; 3,648 < 2¹⁶).
  The full-channel table is silent on a zero length and the DMA4 table
  calls it illegal; the bus never delivers an empty line (`am_bus.c`'s
  own `units > 0` guard) — the driver guards it anyway (§6.4: guard,
  not guess).
- **F-DM8 — ENABLE** at 0x7e007ff0: bit n enables channel n; the
  firmware "has enabled all the usable DMA channels" (P2) — the driver
  sets the bit anyway and records it (a write that is idempotent if
  P2's assumption holds, and load-bearing if it does not).
- **F-DM9 — Addresses the engine understands**: RAM via
  0xC000_0000-0xFFFF_FFFF (the 1 GB uncached window — the physical
  address OR 0xC000_0000, which is `ARM_TO_VC_BUS`); peripherals via
  0x7Enn_nnnn (ARM 0xFEnn_nnnn).
- **F-DM10 — Which channels are ours**: the firmware's mask (tag
  0x60001); a "1" bit = usable. The driver picks the lowest usable bit
  among 0-6 (the full channels: Table 34's CB, 2D-capable, **30-bit
  engines reaching RAM through the `ENABLE.PAGE` 1 GB window — F-DM15**;
  lowest-first prefers channel 0 on purpose: its external read FIFO
  "enables efficient memory to memory transfers"); if none, the sink
  falls back to the direct draw and says so — the measurement then
  cannot be taken and the capture reports it.
- **F-DM11 — Cache maintenance owed by the ARM (VERIFY, D4-class)**:
  the staging buffer is written through the cached mapping and must be
  cleaned to the point of coherency before the channel is armed (`dc
  cvac` per 64-byte line, `dsb sy`) — the operation R0436 already
  verified for scan-out; the framebuffer must carry no dirty ARM lines
  once the DMA owns it (one clean-and-invalidate at init, and the ARM
  never writes it afterwards); the control block itself is written by
  the ARM and read by the engine — cleaned too, or placed in a
  non-cacheable mapping (the driver cleans it: no second mapping).
- **F-DM12 — Time budget (measured, not assumed)**: `CS.ACTIVE` is
  the CHANNEL's — cleared "at the end of the complete DMA transfer, i.e.
  after a NEXTCONBK = 0x0000_0000 has been loaded" — so the wait before
  EVERY arm is for the PREVIOUS line's transfer, which therefore has one
  full line time (227 colour clocks ≈ 51 µs of wall time at 1.25×) plus
  one conversion to complete; the ping-pong exists so that conversion
  overlaps the copy, and reuse of a staging buffer is safe by
  construction (its transfer completed before the previous arm). The
  driver counts the polls that found the channel busy (stalls), the
  bounded waits that expired (timeouts — the channel is reset and the
  sink falls back) and `CS.ERROR` samples (errors); §4.4: an errored
  transfer "will clear its active flag", so without the sample a failed
  line would be invisible. All three are printed per run.
- **F-DM13 — What is removed from Core 0, and what is not (stated
  honestly, C-1)**: removed — the 1.1 MB/frame framebuffer working set
  (its read-for-ownership misses, write-backs and cache pollution — the
  measured ~6%); kept — 912 cache-resident stores (the conversion), exactly three
  peripheral accesses (the poll's `CS` read, the `CONBLK_AD` write, the
  `CS` write), **and a per-line `dc cvac` + `dsb sy`
  that is a synchronous drain of the same 3,648 bytes to the PoC**,
  whose cost no stored source estimates. The audio tap (~0.8%) is
  untouched. *Projection, a RANGE*: most of the ~6% goes; busy + output
  lands at or just above 1.25×; the measurement is the arbiter, and the
  2D-batching lever (ADR-0048 alternative (I)) is the mitigation if the
  drain dominates.
- **F-DM14 — The 16-bpp alternative** (P2 Set depth; ADR-0044 D5):
  halves the bytes the ENGINE moves and the staging the CORE fills;
  once the copy is off Core 0 the engine's bandwidth is not the
  criterion's, so the halving is the next lever only if the core-side
  conversion itself proves to matter. Not taken now (the target
  configuration directly).
- **F-DM15 — The 30-bit engines and the PAGE window (B-2)**: channels
  0-6 are "the 30-bit DMA engines (DMA0-6)"; their RAM accesses through
  0xC000_0000-0xFFFF_FFFF land at `page << 30 | addr[29:0]`, with
  `ENABLE.PAGE` (bits 27:24) selecting the 1 GB page, reset 0. Every
  buffer this release hands to the engine must therefore lie below
  0x4000_0000 while PAGE stays 0 — a load-bearing dependency (the
  framebuffer at 0x3EADD000 and .bss at the low load address satisfy it
  on the measured board; `ARM_TO_VC_BUS`'s `& 0x3FFFFFFF` would alias,
  not fault, above it) — and `ENABLE` must be written read-modify-write
  ("Disabling whilst the DMA is operating will be fatal"; bits 31:28
  PAGELITE and 27:24 PAGE share the register). ADR-0048 D2 decides it
  and Gate 3 checks it.

## What Gate 1 decides (ADR-0048)

The DMA line copy as the Pi 4 sink's draw path (ADR-0044 D3's draw
path amended in place; buffer policy, mapping, geometry unchanged);
the channel choice; the descriptor; the coherency steps; the fallback;
the measurement and its pre-declared reading rule (ADR-0047 D5's step);
the bring-up VERIFY list (Francesco's).
