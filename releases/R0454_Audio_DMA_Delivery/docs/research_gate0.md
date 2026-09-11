# R0454 — Gate 0 research record: DREQ-paced DMA delivery from the ring to the PWM FIFO

**Model in force (stated per §7.2, confirmed rather than assumed):** this
Gate ran on **Sonnet 5** (`claude-sonnet-5`, the model this session is
actually powered by — the environment states it explicitly). Checked
against the two files the No-Magic discipline names: this repository's
`.claude/settings.json` carries **only a `permissions` block, no `model`
key** (CLAUDE.md's own claim, verified rather than assumed); the
user-level `~/.claude/settings.json` carries `"model":
"claude-fable-5-1[1m]"` and **no `effortLevel` key**. So the user's
*standing* default model preference is Fable 5.1, and this Gate 0 ran on
Sonnet 5 instead — a deviation from that user-level default, not from any
release-specific pin (there is none for Historical Boot; the Machine
Timing design-phase override in CLAUDE.md is closed and does not apply
to this milestone). Under the Gate Model Policy
(`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, rules 10-11) **Sonnet is
the correct default for Gate 0 of every release**, escalation being
decided by Gate 0's own dependency analysis (rule 13) — see "Dependency
analysis and model policy" below, which recommends escalating **Gates
2-3** (not Gate 0) to Opus, matching the R0440/ADR-0048 precedent this
release document itself names. No inference is drawn here about *why*
the session runs on Sonnet against the user-level Fable default (a
subagent-level override under rule 15 is a legitimate, undocumented-here
mechanism); it is recorded as observed, per the no-silent-escalation
discipline, and is Francesco's to reconcile if it is not what he
intended.

**Protocol:** `docs/guides/GATE0_RESEARCH_PROTOCOL.md`, both families.
This release's ground truth is the **platform's** (BCM2711 datasheet +
firmware interface), exactly as R0440/ADR-0048's was — no Amiga hardware
question is decided here.

## Sources, how obtained

- **BCM2711 ARM Peripherals datasheet.** File
  `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/bcm2711.pdf`,
  **1,329,416 bytes, sha256
  `d6e16ea089a1716e80621f99a26e130a2379f0a81d945dc22e4f80dc49dcdc78`** —
  byte-identical to R0440's fetch (`releases/R0440_Display_DMA_Line_Copy/docs/sources/README.md`
  records the same size and hash), so this is the same document, not a
  re-download that could have drifted.
  - **Extraction method (no PDF tool on this host — checked: no
    `pdftotext`, `mutool`, `qpdf`, `gs`, `convert`/`pdfimages`, and no
    `PyPDF2`/`fitz`/`pdf2image` Python module):** a purpose-written
    extractor,
    `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/r0454_gate0/extract_pdf_text.py`,
    finds every `stream…endstream` block in the raw PDF, FlateDecode-
    decompresses it (`zlib.decompress`), and pulls the parenthesised
    string operands of the text-showing operators (`Tj`/`TJ`/`'`) in
    stream order (a cruder but independent method from R0440's, which
    the same document's re-derivation cross-checks). Run:
    `python3 extract_pdf_text.py bcm2711.pdf full_text.txt` →
    **244/244 streams decompressed, 0 failed**, output
    `full_text.txt` (4,241,926 characters as produced;
    7,815,861 bytes on disk as UTF-8; sha256
    `23054b94bf7638e3b86c2daa20a4086d3982e1674b24dbd4665ba83f1052e330`),
    plus a whitespace-flattened copy `full_text_flat.txt` for
    A-iv-ter/A-iv-quinquies-style context sweeps. **Neither file is
    committed** — this task's instructions permit writing exactly one
    file to the release folder (this record) and confine every other
    artifact to the session scratchpad
    (`/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/r0454_gate0/`).
    **Residual, recorded below (R-AD1):** R0440 stored its extraction
    excerpts under `releases/R0440_Display_DMA_Line_Copy/docs/sources/`;
    this record cannot do the same under the constraint it was run
    under, so reproducibility rests on the sha256 above, the extractor
    script (kept in scratch), and the exact commands quoted in every
    sweep below — Gate 1 should copy the scratch extraction (or
    re-produce it with the script, byte-for-byte reproducible from the
    same PDF) into `releases/R0454_Audio_DMA_Delivery/docs/sources/`
    when it opens the release folder for real, so the precedent holds.
  - **Ligature/encoding note (inherited from R0440):** the extractor
    decodes PDF string bytes as Latin-1; apostrophes/ligatures render as
    `Õ`/`Ò`/`Ó`/`Ê` etc. in quotations below — copied verbatim from the
    extraction, not corrected, so a diff against the raw stream bytes is
    always possible.
- **Firmware mailbox property interface** — not re-fetched. R0440 fetched
  and stored `firmware_mailbox_property_interface.md` (29,399 bytes) in
  its own `docs/sources/`; this record REUSES it by citation (Family B,
  B-iv: a settled source stands until reopened) for the one fact still
  load-bearing here — "Get DMA channels" 0x00060001, the usable-channel
  mask (F-AD9 below cites it at that path, unread-since-fetch content
  unchanged).
- **The unmerged R0440/ADR-0048 DMA driver**, read via
  `git show e6d3fec6:src/hal/rpi4/am_dma_rpi4.h` and
  `git show e6d3fec6:src/hal/rpi4/am_dma_rpi4.c` (branch head `e6d3fec6`,
  unmerged — VERIFY passed on the target, not shipped because it slowed
  the display, ADR-0048's own header). Its CB struct, address-translation
  macro, channel-selection logic and bounded-wait discipline are the
  starting shape this release's driver reuses (§6.5: proven pattern, not
  redesigned).
- **Model/HAL as they stand:** `src/hal/rpi4/am_audio_rpi4.c/.h` (the
  current SPSC ring, the polled drain, the elastic resample controller),
  `src/hal/rpi4/uart0.c/.h` (R0453's wait hook), `src/hal/rpi4/am_fb_rpi4.c/.h`
  (R0447 boot 10's wait hook, and the `dc cvac`/`dc civac` coherency
  idiom this release's buffer reuses), `src/hal/rpi4/main.c` and
  `src/hal/rpi4/guest.c` (the governor's paced loop, `DRAIN_EVERY`, the
  R-PO stages), `src/hal/rpi4/mmu.c` (`MMU_DEVICE_BASE 0xFE000000`, the
  flat identity map — RAM below 3 GiB is Normal-WB, confirming the DMA
  buffer's cache attributes and that no separate MMU work is owed).
- **Normative:** ADR-0046 (audio sink boundary, D3/D4/D5), ADR-0052
  (governor, D3's elastic controller), ADR-0048 (the DMA precedent, its
  D1-D6 and Alternatives), R0447 and R0453's release documents and target
  logs (the measured waits this release's buffer must survive), and the
  register rows quoted in "Dependency analysis" below.

## The corpus, by page count, and what the text layer surrenders (A-iv)

- **Page count:** the datasheet's own running footers ("BCM2711 ARM
  Peripherals <section> <page>") were swept and every trailing integer
  parsed: **165 distinct footer-page values, 1 through 164 plus one
  concatenation artefact (`8165`, a footer glued to an adjacent inline
  number by the crude parenthesis extractor — not a real page 8165)**.
  The document is **164 numbered pages** (`Table of Contents` lists
  chapter 13 ending at p.163, and the extraction's own last real page
  marker is 164 — consistent).
- **Streams:** 244 FlateDecode streams, all 244 decompressed without
  error; every one was searched (no stream was skipped by a chapter or
  relevance filter — A-i).
- **What the text layer surrenders vs. does not (A-ii/A-iv):** the
  parenthesis-based extractor pulls PDF text-showing strings faithfully
  for prose and tables (verified throughout the sweeps below: register
  bit tables, the DREQ peripheral map, the GPIO alt-function table all
  came through intact and matched their own running page footers). It
  does **not** distinguish an image XObject's raw sample bytes from a
  text string when both live inside the same content stream: several
  figure-bearing streams surrendered visibly garbled binary runs
  (`ÿÿÿÿÖÖÖ...`) alongside their captions — this is the extractor
  leaking bitmap data through the parenthesis heuristic, not lost text;
  it was visible and dispositioned, not silently dropped (A-iv). **21
  distinct figures exist in the whole document** (`Figure 1.` … `Figure
  21.`, swept and counted); the DMA chapter (4) has **none**; the PWM
  chapter (8) has **two — Figure 14 ("PWM block diagram") and Figure 15
  ("Serial bit transmission when M/S Mode enabled")**. **Neither figure
  was opened as an image** (A-iv-quater's discipline, adapted: this is
  one monolithic PDF, not the AHRM's per-node linked corpus, so there is
  no separate figure "node" to follow a link to — the figure is a raster
  or vector XObject embedded in the same page stream as its caption).
  **No PDF rendering tool exists on this host** (checked: `gs`,
  `convert`, `pdftoppm`, `pdfimages`, `pdf2image` — none present), so
  neither figure could be rendered and inspected pixel-by-pixel this
  session. **Judged low-risk, stated rather than silently assumed
  (A-v):** Figure 14 is captioned by an Overview paragraph that already
  states its content in prose (two independent output bit-streams, FIFO
  or M/S mode, one shared `clk_pwm`), and Figure 15 illustrates an
  M/S-mode timing case this release does not use (PWM mode with FIFO,
  not M/S, is what the shipped driver configures — R0438/R0447, `PWM_CTL`
  never sets `MSEN`). **R-AD2 below carries this forward as a residual**:
  if a Gate 2 reviewer can render the PDF, both figures should be opened
  before this record is trusted as figure-complete.

## Family A — the sweeps, shown

All content sweeps ran `LC_ALL=C /bin/grep -a` per A-iv-bis over
`full_text.txt`, or the bare-pattern-then-context-separately discipline
of A-iv-quinquies over the whitespace-flattened `full_text_flat.txt`
(`tr '\n' ' ' | tr -s ' '`) for any pattern needing more than one line of
context. Every command is quoted verbatim; every hit is dispositioned.

### Sweep 1 — `LC_ALL=C grep -a -n "DMA Controller" full_text.txt` → 39 hits
TOC (2) + chapter-4 body headers/footers (37, pages 31-62) — the whole
DMA chapter is one contiguous region; it was extracted and read as a
unit exactly as R0440 did (`full_text_flat.txt`'s chapter-4 span, pp.
31-63). **USED** — every register table in it is a finding below.

### Sweep 2 — `LC_ALL=C grep -a -n "Pulse Width Modulator" full_text.txt` → 5 hits
TOC (1: the chapter-8 heading), the peripheral-function table (§5.3, p.
80: "PWMx_0 PWM 0,1 channel 0 Pulse Width Modulator"), the chapter-8
overview (p. 127), and two running footers. **USED** — F-AD1
(Overview), and the peripheral-function table row confirms two PWM
instances exist system-wide, cross-checked below against the GPIO
alt-function table.

### Sweep 3 — `LC_ALL=C grep -a -n "DREQ" full_text.txt` → 26 hits
Every hit read. Disposition: CS-register `DREQ` state bit (bit 3, F-AD5)
— **USED**; TI-register `SRC_DREQ`/`DEST_DREQ` control bits — **USED**
(F-AD6); the §4.2.1.3 "Peripheral DREQ Signals" section header and its
table — **USED** (F-AD2, the DREQ-to-peripheral map); PWM's own `DMAC`
register's `DREQ` threshold field (Table 155) — **USED** (F-AD3); DMA4's
`DREQ_STOPS_DMA`/pause-state bits (channels 11-14, not used by this
release) — consulted, irrelevant (a different, 40-bit CB family, F-DM10
already excludes it); PCM's own `DREQ_A` register (chapter 7, a
different peripheral) — consulted, irrelevant.

### Sweep 4 — `LC_ALL=C grep -a -n "PANIC" full_text.txt` → 6 hits
PWM `DMAC` register's `PANIC` threshold field (Table 155, twice: prose +
table) — **USED** (F-AD3); DMA CS register's `PANIC_PRIORITY` field
(already found by R0440, F-DM5) — consulted, cross-referenced, not
re-derived (Family B, B-iv); PCM's own panic-signal generation (chapter
7, a different peripheral) — consulted, irrelevant (2 hits).

### Sweep 5 — context sweep for the FIFO-sizing question (flattened text)
`LC_ALL=C grep -a -o -i -E '.{40}\bFIFO\b.{40}' full_text_flat.txt | sort -u`
— every FIFO-adjacent 80-character window in the whole document, deduped
(bare-pattern-then-context, A-iv-quinquies). Read in full (≈35 unique
windows: UART, SPI, BSC, PCM and PWM FIFOs). **Disposition: the only
PWM-FIFO depth statement anywhere in this document is the chapter-8
Overview's "a FIFO storage block, which can store up to sixty-four
32-bit words"** — no other passage in the whole corpus states a PWM FIFO
depth in words or bytes. **This is a Family B finding, F-AD4 below, not
smoothed over**: the project's shipped comments and the release
document's own text (`src/hal/rpi4/guest.c:296`, HISTORICAL_BOOT_MILESTONE_STATE.md's
polled-delivery row, and this release document's own line 18) all say
"16-word PWM FIFO / 8 pairs / 144 µs", uncited to this datasheet. F-AD4
resolves what the two figures are and are not evidence of.

### Sweep 6 — `LC_ALL=C grep -a -n "8.6. Control and Status Registers" full_text.txt` and the PWM register tables it heads
Read start-to-end (pp. 129-132: `CTL`, `STA`, `DMAC`, `RNG1/RNG2`,
`DAT1/DAT2`, `FIF1`). **USED** for F-AD3 and the CTL/STA bit layout
already matching `am_audio_rpi4.c`'s `PWM_CTL_*`/`PWM_STA_*` macros
exactly (cross-checked against the shipped driver, not re-derived).

### Sweep 7 — `LC_ALL=C grep -a -o -i -E '.{200}PERMAP.{400}' full_text_flat.txt`
3 occurrences (DMA full-channel TI, DMA4 TI, and one repeat from a
running-footer wrap). Read in full. **USED** — F-AD6 (PERMAP is the
peripheral-number field, 1-31, "0 for a continuous un-paced transfer" —
the exact field R0440's memory-to-memory driver left at 0 and this
release's driver must set).

### Sweep 8 — `LC_ALL=C grep -a -o -i -E '.{300}switching.{600}' full_text_flat.txt`
5 windows. One is the release-history changelog entry itself ("Added
information about switching DMA DREQ channels", release 4, 18 Jan
2022) — this is what LED to the next sweep. The others (peripheral
switching/memory-ordering §1.3, clock-manager `FLIP`, PCM clock
switching, `PWM_STA` `BERR`) are consulted, irrelevant.

### Sweep 9 — following the changelog's own pointer: the DREQ table and its footnote
`LC_ALL=C grep -a -o -i -E '31 UART4 RX.{0,1500}' full_text_flat.txt` (the
last row of the DREQ table, printed with 1,500 characters of trailing
context to catch the footnote below it — A-iv-ter's flatten-before-
absence-claim discipline applied proactively). **This is the release's
single most load-bearing finding (F-AD2)**: DREQ channel 1 is muxed
between **DSI0** and **PWM1** by `DMA_CNTRL_MUX_2` (bit 23 of the
`PACTL_CS` register, legacy address `0x7E20_4E00`), **reset value
`0x1` — PWM1, not DSI0, is the power-on default.**

### Sweep 10 — `LC_ALL=C grep -a -o -i -E 'GPIO40.{0,300}|GPIO41.{0,300}' full_text_flat.txt`
3 windows: the GPIO pull-control register bit names (irrelevant — a
different table, `PUD` resistor select), **the §5.3 Alternative Function
Assignments table row — `GPIO40 Low PWM1_0 … GPIO41 Low PWM1_1 …`
(ALT0 column)** — **USED**, and **the §8.4 "Modes of Operation" summary *[Corrected 2026-09-11 (Gate 2 attempt 1, B-3a): that table is §8.5 "Quick Reference", p. 128; "8.4. Modes of Operation 128" is the page's running footer. §8.5 also states "PWM1 DMA is mapped to DMA channel 1 (muxed with DSI0)", a second primary statement of F-AD2. Its "DMA channel 1" is what §4.2.1.3 calls DREQ 1 (the peripheral pacing line, PERMAP = 1), not DMA engine channel 1.]*
— `GPIO40 PWM1_0 GPIO41 PWM1_1 GPIO45 PWM0_1`** — **USED**, a second,
independent confirmation inside the PWM chapter itself. Both are
primary-source, register-table statements — a strictly stronger citation
than R0438's own ("confirmed... by RPi's PhilE on the forums", a
secondary source it was reasonable to use for board bring-up but that
this Gate 0 now backs with the datasheet's own table, Family B, B-i).

### Sweep 11 — `LC_ALL=C grep -a -o -i -E 'Table 34\..{0,50}|Table 35\..{0,50}|Table 36\..{0,50}|Control Block Data Structure.{0,900}' full_text_flat.txt`
Read start-to-end. **USED** — F-AD7 (the DMA-Lite CB, Table 35, drops
only word 4/STRIDE — PERMAP/DEST_DREQ are TI-register bits, present in
every CB family including Lite) and the CONBLK_AD/ACTIVE/NEXTCONBK chain
semantics already known from R0440's F-DM1/F-DM3/F-DM5, re-read and
re-confirmed rather than merely cited (Family B, B-i: the single-source
CS/CONBLK_AD claim is re-verified against this session's own extraction,
not carried on trust alone).

### Sweep 12 — `LC_ALL=C grep -a -o -i -E 'This bit enables the DMA.{0,700}' full_text_flat.txt`
2 windows (full-channel CS.ACTIVE, DMA4's analogue). **USED** — F-AD5
confirms, word for word, R0440's F-DM5/F-DM12 reading: "This bit is
automatically cleared at the end of the complete DMA transfer, i.e.
after a NEXTCONBK = 0x0000_0000 has been loaded" — the mechanism a
circular chain exploits by never loading a zero NEXTCONBK.

### Sweep 13 — `LC_ALL=C grep -a -o -i -E 'DMA Paused State.{0,1400}' full_text_flat.txt`
1 window, read in full. **USED** — F-AD5 (the `END`/`INT` bits fire **per
control block**, not only at chain end: "`END` … Set when the transfer
described by the **current** Control Block is complete" — distinct from
`ACTIVE`, which spans the whole chain) and F-AD8 (`DREQ_STOPS_DMA`, CS
bit 5: "Indicates if the DMA is currently paused and not transferring
data due to the DREQ being inactive" — a direct hardware readback that
the engine is genuinely gated by the PWM's own pace, not stalled or
erroring).

### Sweep 14 — `LC_ALL=C grep -a -o -i -E '.{40}WAIT_RESP.{0,350}' full_text_flat.txt`
4 windows (full-channel TI, DMA4 TI, and the prose passage that
introduces the DREQ mechanism generally). **USED** — F-AD6's second
half: the datasheet's own general DREQ discussion recommends
`WAIT_RESP` precisely for "peripherals that can't provide any spare
storage for any in-flight data" — the PWM FIFO's exact shape (whatever
its true depth, F-AD4). *[Corrected 2026-09-11 (Gate 2 attempt 1, B-3b):
those words are in the DMA4 TI register's `D_DREQ` field description
(R0440 extract, p. 54), a DMA4-only table. The general §4.2.1.3 prose
makes the point in its own words: "If the peripheral is unable to do this,
the DMA WAIT_RESP mechanism can be used to ensure that only one write is in
flight at any one time" (`sources/bcm2711_4.2_dreq_table_pp61-62.txt`).
F-AD6 quotes that sentence, correctly.]*

### Sweep 15 — `LC_ALL=C grep -a -o -i -E '4\.5\. DMA LITE Engines.{0,1600}' full_text_flat.txt`
1 window, read in full. **USED** — F-AD7: Lite engines are "intended for
low bandwidth peripheral servicing" and lose only 2D-mode fields
(`TDMODE`/`STRIDE`/`YLENGTH`), `SRC_IGNORE`/`DEST_IGNORE`, and shrink
`TXFR_LEN` to 16 bits (max 65,536 bytes, no constraint at our buffer
sizes) — none of which this release's 1D, non-ignore transfer needs.

### Sweep 16 — `LC_ALL=C grep -a -o -i -E 'The DMA supports bursts under specific conditions.{0,1600}' full_text_flat.txt`
1 window (§4.3 AXI Bursts, read in full). Consulted: bursting is a
memory-side-read optimisation for large transfers; this release's writes
are single 32-bit words gated one-at-a-time by DREQ into a fixed
peripheral address, so `BURST_LENGTH` stays at its reset 0 exactly as
R0440's did, for a different but compatible reason (recorded, not
guessed — §7.2).

**No source unit returned by any sweep above is "not read."**

## Findings

- **F-AD1 — PWM chapter overview** (P1 §8.1, sweep 2): "Each PWM
  controller incorporates the following features: Two independent
  output bit-streams… Serialise mode configured to read data from a
  FIFO storage block… Both modes clocked by clk_pwm… The BCM2711 device
  has two instances of this block, named PWM0 and PWM1." **SOURCED.**

- **F-AD2 — The PWM instance driving the jack, and its DREQ number
  (SOURCED, sweeps 9-10, the release's central finding).** The shipped
  driver (`am_audio_rpi4.c`, board-confirmed R0438/R0447) uses **PWM1**
  (register base `0xFE20C800`), routed through **GPIO 40/41 at ALT0**.
  This session's own sweeps confirm that routing **directly from the
  datasheet's own tables**, independent of R0438's forum citation:
  §5.3's Alternative Function table — `"GPIO40 Low PWM1_0 … GPIO41 Low
  PWM1_1"` — and §8.4's own summary — `"GPIO40 PWM1_0 GPIO41 PWM1_1
  GPIO45 PWM0_1"` *[§8.5, not §8.4: see the correction under sweep 10]*. §4.2.1.3's DREQ-to-peripheral map (Table, sweep 9)
  gives: `"1 DSI0 / PWM1 **"`, with the footnote: `"** The alternate
  DREQs are available by changing the DMA_CNTRL_MUX bits in the
  PACTL_CS register (at address 0x7E20 4E00)… 23 DMA_CNTRL_MUX_2 This
  controls the source of DMA DREQ channel 1: 0 selects DSI0 1 selects
  PWM1 RW 0x1"`. **The reset value is `0x1` — PWM1 already owns DREQ
  channel 1 at power-on**, matching the pins the driver already uses.
  **This is the answer to release-document item 1's DREQ question: DREQ
  peripheral number 1, muxed, defaulting to PWM1.** §7.2 (No Magic)
  still asks that the driver **write** `DMA_CNTRL_MUX_2 = 1` explicitly
  at init (read-modify-write, "other bits in this register should be
  treated as reserved, and only written back with the previously read
  value" — the same discipline ADR-0048 D2 already applies to `ENABLE`)
  rather than rely silently on the reset default holding.

- **F-AD3 — The PWM's own DMA control register (SOURCED, sweep 6),
  answering item 1's "DMA-control register, its DREQ and PANIC
  thresholds and its enable".** `DMAC` at PWM offset `0x08` (so
  `PWM_BASE + 0x08`, i.e. `0xFE20C808` for PWM1): `"ENAB bit is used to
  start DMA… PANIC bits are used to determine the threshold level for
  PANIC signal going active. Default value is 7. DREQ bits are used to
  determine the threshold level for DREQ signal going active. Default
  value is 7."` Bit layout (Table 155): bit 31 `ENAB` (RW, reset 0),
  bits 15:8 `PANIC` (RW, reset `0x07`), bits 7:0 `DREQ` (RW, reset
  `0x07`). **This register is currently never written by the shipped
  driver** (`am_audio_rpi4.c` never references `PWM_BASE + 0x08`) —
  it must be, to set `ENAB = 1` (the peripheral-side DMA request gate;
  today's polled drain needs no DMA and leaves it at reset 0/disabled)
  and to confirm or adjust the `PANIC`/`DREQ` thresholds against
  whatever the true FIFO depth turns out to be (F-AD4).

- *[Re-dispositioned 2026-09-11 (Gate 2 attempt 1, C-6): **the FIFO is 64
  words**. Figure 14 was opened (the image XObject decoded from the PDF at
  the recorded sha256: `sources/bcm2711_fig14_pwm_block.png`). It labels
  the FIFO "64x32 bit fifo", between the block's `dma` port and the two
  channels. R0447 boot 2's own capture agrees: 223,142 pairs drained in
  26,885,971 / 4,096 = 6,564 drains, with the throttle wait draining
  nothing (`releases/R0447_Audio_Rate_Match/tests/target/02-R0447_target.log:11,16-20`).
  That is 34.0 pairs = 68 words per refill from an emptied FIFO, where 16
  words would admit 8. Two datasheet statements and one measurement agree;
  nothing supports 16. The "144 µs" figure (16 words) is therefore 4×
  conservative: 64 words ≈ 577 µs at 55,441.5 pairs/s. A direct VERIFY
  (the time `EMPT1` takes to set with a full FIFO) stays in Future
  implications. The finding as first written follows.]*
- **F-AD4 — The PWM FIFO's depth is NOT reliably sourced, and the
  project's carried figure needs reconciling (Family B finding, sweep
  5).** The only depth statement in the entire corpus is the Overview's
  serialiser-mode aside: `"a FIFO storage block, which can store up to
  sixty-four 32-bit words"` — 64 words, not 16. Every shipped comment
  and register-table citation elsewhere (the `FIF1` register
  description, the `STA`/`CTL` bit tables) states behaviour, not depth.
  **What the sources DO say, stated rather than left silent (A-v):** the
  64-word figure appears once, in prose, in a bullet list describing
  serial (not PWM) mode's FIFO use; the register tables never repeat or
  contradict it. The project's own carried figure — "16-word PWM FIFO
  (144 µs at 55,441 pairs/s)" — appears in `src/hal/rpi4/guest.c:296-297`,
  `HISTORICAL_BOOT_MILESTONE_STATE.md`'s polled-delivery row and this
  release document's own line 18, **with no datasheet citation attached
  to the number 16 anywhere those three carriers were checked** (a
  targeted grep of each file's surrounding comment found no source
  reference for "16"). Two explanations are both plausible and neither
  is settled by this record: (a) 16 is a widely-documented true hardware
  fact for the BCM2835/2711 PWM FIFO from outside this specific
  datasheet (the classic Broadcom PWM FIFO is 16 words deep in several
  independent third-party descriptions this session did not fetch,
  because ADR-0046's ground-truth line excludes non-platform,
  non-Manifest sources for a hardware fact of this kind), or (b) 16 was
  itself an unsourced inherited assumption that should be reconciled to
  64 (or measured). **This finding does not resolve which — it hands
  Gate 1 an open, load-bearing gap rather than silently keeping 16 or
  silently switching to 64.** Practical consequence for this release,
  stated now so it is not rediscovered at Gate 3: the FIFO-depth number
  is **not load-bearing for correctness** under a DREQ-paced,
  continuously-refilled circular buffer (unlike the polled scheme, where
  144 µs vs 577 µs decided whether a given wait caused an audible gap) —
  it matters only for tuning `PANIC`/`DREQ` thresholds and understanding
  worst-case fill latency after a cold start. See R-AD3.

- **F-AD5 — The control-block chain, and how it loops (SOURCED, sweeps
  1/11/12/13), answering item 1's "control-block format, per-transfer
  DREQ pacing… and a looping control-block chain for a circular
  buffer".** `CONBLK_AD`: `"When the ACTIVE bit is set and this address
  is non zero, the DMA will begin its transfer by loading the contents
  of the addressed CB into the relevant DMA channel registers. At the
  end of the transfer this register will be updated with the ADDR field
  of the NEXTCONBK Control Block register. If this field is zero, the
  DMA will stop… Reading this register will return the address of the
  currently active CB (in the linked list of CBs)."` `ACTIVE` (CS bit
  0): `"This bit is automatically cleared at the end of the complete DMA
  transfer, i.e. after a NEXTCONBK = 0x0000_0000 has been loaded."`
  `END` (CS bit 1, W1C): `"Set when the transfer described by the
  current Control Block is complete."` (per-CB, distinct from `ACTIVE`,
  which spans the chain). **Consequence, the design this release needs:
  a chain of N control blocks whose LAST CB's `NEXTCONBK` points back to
  an EARLIER CB (e.g. CB0) never loads a zero `NEXTCONBK`, so `ACTIVE`
  never clears — the channel free-runs the circular buffer forever,
  autonomously, with zero CPU involvement once armed.** This is exactly
  item 1's "looping control-block chain for a circular buffer", and it
  is a datasheet-stated mechanism, not an inference.

- **F-AD6 — Per-transfer DREQ pacing fields (SOURCED, sweeps 3/7/14),
  the rest of item 1.** TI register: `PERMAP` (bits 20:16, RW, reset 0):
  `"Indicates the peripheral number (1-31) whose ready signal shall be
  used to control the rate of the transfers… Set to 0 for a continuous
  un-paced transfer."` — set to **1** (F-AD2). `DEST_DREQ` (bit 6):
  `"1 = The DREQ selected by PERMAP will gate the destination writes."`
  — set (the destination is the PWM FIFO register). `SRC_DREQ` (bit 10)
  — left clear (the source is RAM, read continuously; only the
  destination write needs gating). `WAIT_RESP` (bit 3): `"When set this
  makes the DMA wait until it receives the AXI write response for each
  write… ensures that multiple writes cannot get stacked in the AXI bus
  pipeline"` — the general DREQ-mechanism prose (sweep 14, immediately
  before the DREQ table) recommends it explicitly for peripherals unable
  to "accommodate the maximum amount of data that it might receive": the
  PWM FIFO, whatever its true depth (F-AD4), is exactly that kind of
  peripheral, so **`WAIT_RESP` should be SET** — a deliberate departure
  from R0440's memory-to-memory driver, which left it clear because nothing
  there depended on write-landing order (ADR-0048 D1's "nothing else
  contends" reasoning does not hold once a small hardware FIFO is the
  destination). `DEST_INC` — **clear** (the destination is the fixed
  `PWM_FIF1` register address, never incrementing — unlike R0440's
  line-copy, whose destination incremented across framebuffer rows).
  `SRC_INC` — **set** (the source walks forward through the circular
  RAM buffer). `TDMODE`/`INTEN` — clear (linear mode, polled — no
  interrupt path is opened by this release; §4.4's error semantics are
  unchanged from R0440's reading, F-DM12).

- **F-AD7 — Channel family choice: DMA-Lite is a real, sourced
  alternative, not previously considered (SOURCED, sweeps 11/15),
  answering item 1's "which channels the firmware leaves usable".**
  R0440's F-DM10 established the firmware's usable-channel mask (tag
  `0x00060001`, reused by citation, Family B B-iv) and that channels 0-6
  are "full" (Table 34 CB, 2D-capable) while 7-10 are DMA-Lite (Table
  35, no `STRIDE`) and 11-14 are DMA4 (a different 40-bit CB, not
  usable via the same register layout). **This release needs none of
  the full channel's 2D/`STRIDE` capability** — the transfer is 1D,
  single 32-bit destination writes, `TXFR_LEN` far under the Lite
  engine's 65,536-byte cap — and §4.5's own text describes DMA-Lite as
  **"intended for low bandwidth peripheral servicing"**, which is this
  exact use case, in the datasheet's own words, more precisely than the
  full channel's description (2D transfers, memory-to-memory,
  R0440/ADR-0048's actual use). **Recommendation for Gate 1: prefer a
  DMA-Lite channel (7-10) over a full channel (0-6)** — it frees the
  full channels (especially 0/15, with their special read FIFOs, F-DM10)
  for any future memory-bandwidth-sensitive HAL need (a revisited
  display DMA, a future storage DMA), and the datasheet's own
  characterisation is the argument, not a guess. Register addressing is
  uniform across 0-10 (`0_CS…10_CS` etc., the same `Table
  39`/`Table 38` span both families at the same per-channel `0x100`
  stride) — `am_dma_rpi4.c`'s existing `dma_reg()` helper needs no
  change, only the CB struct drops word 4 (reserved, not `STRIDE`) for
  a Lite channel, and the firmware mask's bit range for channel
  selection moves from `0x7Fu` (F-DM10's `DMA_FULL_CHANNEL_MASK`) to
  bits 7-10.

- **F-AD8 — A hardware-observed pacing/pause instrument (SOURCED, sweep
  13), new relative to R0440's driver.** CS bit 5, `DREQ_STOPS_DMA`:
  `"Indicates if the DMA is currently paused and not transferring data
  due to the DREQ being inactive."` This is a direct, per-poll
  confirmation that the channel is genuinely waiting on the PWM's own
  pace (not wedged, not erroring) — a diagnostic R0440's driver had no
  use for (nothing there was DREQ-paced) and this release's bring-up
  VERIFY should read and print, alongside `CS.ERROR`/`DEBUG` exactly as
  ADR-0048 D4 already does for the display driver.

- **F-AD9 — Channel availability (REUSED by citation, Family B B-iv, not
  re-swept content-wise: the firmware interface has not changed).**
  R0440's F-DM10, the firmware's "Get DMA channels" (tag `0x00060001`,
  `firmware_mailbox_property_interface.md`, fetched and stored by that
  release): a `u32` mask, "Caller assumes that the VC has enabled all
  the usable DMA channels." This release's driver queries it exactly as
  R0440's does, at the same ordering constraint (after the audio
  device's own mailbox-free init — this release's driver has no
  competing mailbox call, unlike the framebuffer's `g_mbox` single-buffer
  hazard ADR-0048 D2 records, so the ordering constraint does not bind *[corrected 2026-09-11 (Gate 2 attempt 2, m-2): the mask query itself is a mailbox call, and ADR-0056 D1 states its ordering: once per boot, after `am_fb_rpi4_init` and before `am_audio_rpi4_init`, through the framebuffer driver's `g_mbox`]*
  here, stated so it is not silently assumed to).

- **F-AD10 — How the producer learns the engine's position (SOURCED
  register mechanism + design inference), answering item 1's "how the
  ARM reads the engine's position".** `CONBLK_AD`'s own read semantics
  (F-AD5, quoted above): reading it returns the **legacy bus address of
  the currently active CB in the linked list**. The producer therefore
  polls `CONBLK_AD`, matches the returned bus address against the known
  bus addresses of its N pre-allocated, chained CBs (the same
  `AM_DMA_RPI4_BUS`/`ARM_TO_VC_BUS` translation the display driver
  already uses) to learn **which segment of the circular buffer the
  engine is currently consuming**, and must keep its own write cursor
  at least one full segment ahead of that index at all times — the
  DMA's own hardware pointer replaces the software ring's `tail` as the
  consumer-side truth. This is a genuinely new discipline relative to
  today's `am_audio_rpi4_t` (`head`/`tail` both software-maintained);
  Gate 1 decides the segment count and size (a design trade-off: fewer,
  larger segments poll `CONBLK_AD` less often but give coarser position
  resolution; more, smaller segments are the opposite).

- **F-AD11 — The buffer depth, derived from the measured waits (item 2 —
  MEASURED figures, HYPOTHESIS for the margin arithmetic that combines
  them).** The three measured, committed figures: **G3-F1 (R0449 host
  Gate 4, `HISTORICAL_BOOT_MILESTONE_STATE.md` row 221): up to 68,241 CCK
  held inside one CPU step** — at the PAL colour-clock rate
  (3,546,895 Hz, `am_timing.h`, ADR-0046 D2's own reference) that is
  `68,241 / 3,546,895 = 0.019240 s ≈ 19.24 ms`, matching the release
  document's "~19 ms" exactly; at the shipped rate (C-AO-R1, 55,441
  pairs/s) that is **≈ 1,067 stereo pairs (≈ 2,134 words)** of audio
  that must already be staged, DMA-visible, and untouched by the CPU
  before such a step begins. **R0447's other two measured waits — the
  ~3 ms polled UART line (boot 6) and the ~1.85 ms mailbox round-trip
  (boot 10, `max_drain_gap_us` 1,846)** — are both smaller (166 and 103
  pairs respectively) and are subsumed by sizing for the 19 ms case;
  they matter only in that **R0453 already "fed" both of them under the
  polled scheme**, which this release's DMA buffer makes moot for any
  wait the HAL owns (see F-AD12) — the 19 ms case is the one no
  HAL-owned wait mechanism could ever reach, because it occurs entirely
  inside a single model step, before control returns to any HAL loop.
  **The margin arithmetic (HYPOTHESIS, Gate 1's to fix precisely):** the
  governor's own per-field cadence (~20 ms, ADR-0052 D1) is the interval
  between opportunities to refill the DMA-visible buffer in the common
  case; a stall that IS one field's worth of held bus time means the
  refill that would have anticipated it cannot have, because production
  (the tap) continues into the software ring during the stall but
  nothing drains the DMA-visible buffer forward until the step returns.
  The buffer therefore needs a **standing pre-staged margin** — not just
  a ring capacity — of at least the worst stall (19 ms / 1,067 pairs)
  **plus** one refill interval's normal drain (~20 ms / 1,108 pairs) to
  survive a stall that begins immediately after a refill has just
  brought the margin down to its steady-state target: **≈ 39 ms ≈ 2,175
  pairs as a bare minimum**, with a safety factor (jitter in the refill
  cadence itself, a second stall before the next refill) suggesting a
  target on the order of **4,096-8,192 stereo pairs (≈ 74-148 ms)** —
  conveniently on the same order as today's existing SPSC ring capacity
  (4,096). **This is not a final number** — it is the derivation Gate 1
  needs to fix the actual depth, segment count and segment size against,
  and Gate 4 measures it the way R0447 measured `final_fill`/`underruns`
  (a VERIFY, not an assumption).

- **F-AD12 — What R0453's and R0447's wait hooks become (item 5, HYPOTHESIS
  — an architectural consequence, not a register fact).** The
  `am_fb_rpi4_set_wait_hook`/`uart0_set_wait_hook` mechanism (R0447/
  R0453) exists to run the software drain **inside** a HAL-owned spin
  loop so a wait the HAL controls does not starve the tiny PWM FIFO.
  Once the DMA engine drains the FIFO autonomously from a buffer sized
  per F-AD11, **the FIFO itself can no longer starve from a CPU-side
  wait of any duration the buffer covers** — the hook mechanism's
  ORIGINAL job (feed the FIFO directly, every wait) is obsoleted for
  every wait it was built for. **It does not disappear, though**: the
  refill step (converting/resampling from the software ring into the
  DMA-visible buffer, F-AD10) still needs to run somewhere, regularly,
  and reusing the existing hook call sites (the flip's mailbox wait, the
  UART TX spin, the governor's paced throttle-wait) is the cheapest way
  to keep it topped up without adding a new poll site — so the hooks'
  callback changes from "push samples into the hardware FIFO" to "walk
  the ring forward into whichever DMA buffer segments are now safely
  behind the engine's position" (F-AD10), same call sites, different
  job. `DRAIN_EVERY` in `guest.c` most likely becomes unnecessary as a
  correctness mechanism (the 32-step/45 µs cadence existed only because
  the old FIFO emptied in 144 µs) and may revert to a coarser,
  convenience-only cadence — a Gate 1/Gate 3 decision, not fixed here.

- **F-AD13 — Underrun behaviour changes shape entirely, and needs a new
  Gate 1 decision (item 3, HYPOTHESIS).** Today's underrun policy
  (ADR-0046 D4/R1: hold the last delivered sample) is enforced **in
  software**, per drained sample, because the CPU personally writes
  every FIFO word. Under DMA, the engine reads whatever bytes physically
  sit in the buffer segment it is currently consuming — **if the
  producer has fallen behind and a segment has not been refreshed with
  new converted samples, the engine will replay whatever STALE content
  is already there**, and on the next lap of the circular chain it will
  replay it again, not hold a single "last sample" the way the software
  drain does today. This is a materially different phenomenology from
  the ratified R1 convention, not merely a relocation of the same one.
  **Two shapes for Gate 1 to choose between, neither decided here**:
  (a) redefine "hold the last sample" as a producer-side obligation —
  whenever the producer cannot supply a fresh segment in time, it writes
  the last known sample value across the not-yet-refreshed segment
  itself, so a genuine underrun still sounds like today's hold, or (b)
  accept and name the new phenomenology (stale-segment replay) as a new
  Platform Output convention, distinct from R1, with its own
  ratification. **Detection also needs a new instrument**: `PWM_STA`'s
  latched `GAPO1`/`GAPO2` (write-1-to-clear, F-AD found already in
  R0447's boot-10 record — "GAPO reads set... on both F and B... so GAPO
  is not the discriminator" under the OLD polled scheme) may become
  meaningful again under DMA, precisely because the causes that made it
  a poor discriminator under polling (any brief idle spin sets it) go
  away once the engine is continuously fed; a read-and-clear once per
  field, alongside a `CONBLK_AD`-vs-producer-cursor margin check
  (F-AD10), are the two candidate instruments — Gate 1's to specify, Gate
  4's to measure against a pre-declared reading rule (R0447/ADR-0048's
  pattern).

- **F-AD14 — Coherency discipline (item 4), REUSED by citation (Family B,
  B-iv) from R0440/ADR-0048 D1/D4/D3, unchanged in kind.** The DMA
  buffer is Normal-WB memory under the flat identity map (`mmu.c`: every
  RAM block below `MMU_DEVICE_BASE` 0xFE000000 is Normal-WB — confirmed
  by this session's own read of `mmu.c`, not merely cited), so the ARM's
  writes into it must be cleaned to the Point of Coherency
  (`dc cvac`/`dsb sy`, the exact idiom `am_fb_rpi4_flush` already uses
  and R0436 verified on the board) before the engine may read a
  just-written segment, and the control blocks themselves (ARM-written,
  engine-read) need the same treatment — R0440's F-DM11 VERIFY (`is a
  clean to the PoC sufficient for this master`) already answered this
  for the same DMA engine reading the same class of RAM on this exact
  board; it is not re-opened, only re-applied to a new buffer shape.
  One coherency difference from R0440's design: R0440's staging buffer
  was fully rewritten and re-armed every line (a clean covers the whole
  written region every time); this release's buffer is refreshed
  **incrementally**, segment by segment, while OTHER segments are
  concurrently being read by a channel that never stops — the clean
  must be scoped precisely to the segment(s) just written (never the
  whole buffer, which would needlessly re-clean segments the engine may
  currently be mid-read on) — a discipline point for Gate 1's spec, not
  a new hardware fact.

- **F-AD15 — The 1 GB / `PAGE` window dependency carries over unchanged
  (REUSED, Family B B-iv).** R0440's F-DM15 (channels 0-6 reach RAM
  through `ENABLE.PAGE`'s 1 GB window, reset 0; DMA-Lite channels 7-10
  have their own, separately-reset `PAGELITE` field, same register) —
  confirmed still true by this session's own reading of the `ENABLE`
  register's bit table during sweep 1 (not re-quoted at length here,
  Family B B-iv). Whichever channel family Gate 1 picks (F-AD7 leans
  Lite), the DMA buffer and every control block must lie below
  `0x4000_0000`, exactly as ADR-0048 D2 already requires for the
  framebuffer and its staging buffers — the audio buffer, in `.bss`
  (ADR-0016 C10, no heap on target) at the same low load address as
  every other static HAL buffer, already satisfies this by construction
  on the measured board, and Gate 3 checks it exactly as ADR-0048 D2's
  init does.

## Family B — weighing

- **B-i.** Every register fact in F-AD2/F-AD3/F-AD5/F-AD6/F-AD8 rests on
  this session's own independent read of the datasheet's register
  tables — the single authoritative source for this silicon — not
  merely carried from R0440's citations; where a fact IS carried
  (F-AD7's channel-family split, F-AD9's firmware mask, F-AD14's
  coherency idiom, F-AD15's PAGE window), it is a Family-B B-iv reuse of
  an already-resolved, still-valid record, named as such, not a fresh
  claim resting on trust alone.
- **B-ii.** No disagreement between sources on any decided point. *[Corrected 2026-09-11 (Gate 2 attempt 2, m-2): there is one. §4.2.1 lists only CS, CONBLK_AD and DEBUG as directly writable, while §4.2.1.1 and Table 45 say NEXTCONBK "can be overwritten … only safe … when paused". ADR-0056 revision 2 onward records it in Context and avoids depending on either reading: it writes no NEXTCONBK register.]*
  F-AD4 is a genuine gap (the corpus is silent-by-omission on the true
  FIFO depth, only prose-asserting a possibly-unrelated 64), not a
  disagreement between two sources both making a depth claim — recorded
  as an open finding rather than forced into a false resolution.
- **B-iii.** No count settles anything here; every register field cited
  is a single authoritative table entry, not a tally.
- **B-iv.** Four resolved facts are reused rather than re-litigated
  (F-AD7's channel taxonomy, F-AD9's firmware interface, F-AD14's
  coherency mechanism, F-AD15's PAGE window) — each named at its use,
  each still standing on its own original citation, none silently
  inherited half-stated.

## Dependency analysis and model policy recommendation (rule 10)

**Genuinely new HAL mechanism, matching and exceeding R0440/ADR-0048's
own escalation trigger.** R0440's driver was a one-shot, unpaced,
memory-to-memory copy, armed and awaited once per display line by
software (PERMAP 0, no DREQ, no chaining, `ACTIVE` polled to completion
before every arm). This release's driver is **continuously and
autonomously self-re-arming** (a circular CB chain that never loads a
zero `NEXTCONBK`), **peripheral-paced** (DREQ, a mechanism R0440's
driver never used), and **decouples the producer from the consumer via
a hardware-maintained position** (`CONBLK_AD` readback, F-AD10) instead
of software awaiting completion before every write — a materially
different control-flow shape from anything currently in the HAL, and
the underrun-policy question (F-AD13) is a genuinely new machine-visible
(Platform-Output-classified) behaviour question, not a proven pattern.
This release's own document already names the matching precedent:
**"Precedent: R0440 escalated Gates 2-3 to Opus under rule 13 (a new HAL
mechanism)."**

**Recommendation:** escalate under rule 13, exactly as R0440 did —
- Gate 0 and Gate 1 stay on **Sonnet** (planning and specification
  transcription are the same mechanical shape regardless).
- **Gate 2 (Architecture Review) and Gate 3 (Acceptance Tests +
  Implementation) run on Opus** — invoke `gate-architecture-review` and
  `gate-new-mechanism-implementation` explicitly by name (rule 15), not
  by description-matching.
- If Gate 3/4 surfaces a genuinely subtle primary-source question this
  record has not settled (F-AD4's FIFO depth, or F-AD13's underrun
  phenomenology, if either resists resolution by pattern-matching),
  escalate that ONE finding to `gate-deep-investigation` (Fable), named
  and reasoned at the point of escalation (rule 13's second bullet) —
  not pre-decided here.
- Gate 5 (freeze) stays on Sonnet.

**Batching:** this release is a **singleton**, not a batch member (rule
12 follows automatically from the new-architecture finding above) —
consistent with the release document's own integration-order note
("after R0449 and R0451 unless Gate 0 finds no overlap").

**Integration order, confirmed:** `main.c` and `guest.c` are shared,
live-editing surface with R0449 (Kickstart cold start, its own `main.c`
ROM-loading stage and `guest.c` runner) and R0451 (IACK-as-ESYNC,
`src/machine/` only per its own scope — no overlap with this release's
HAL-only files). **R0449 is not yet merged** (Gate 3 pending, per
`HISTORICAL_BOOT_MILESTONE_STATE.md` row 289: "Gate 3 of the HAL part
after R0450, R0452 and R0453 merge") — this release's own `main.c`
changes (new stage wiring, the DMA driver's init call site) should
integrate AFTER R0449 lands, exactly as the release document already
states, to avoid a merge conflict on the same file rather than a design
conflict (the two releases touch disjoint concerns within `main.c`).

## Residuals handed to Gate 1

- **R-AD1** *[RESOLVED 2026-09-11 by the session: the cited pages are stored in `docs/sources/` (chapter 8 pp. 127–132, §4.2.1.3 pp. 61–62, §5.3 pp. 79–80) with the extractor and the PDF's sha256; chapter 4 stays cited from R0440's `sources/`]* — this Gate 0 record's PDF extraction was not stored under
  `releases/R0454_Audio_DMA_Delivery/docs/sources/` (the R0440 precedent)
  because this task's instructions confined all writes but this one file
  to the session scratchpad. Owner: whoever opens Gate 1/Gate 3 for real
  in the release folder. Trigger: before Gate 2's review, copy
  `full_text.txt` (or the specific chapter/section excerpts a proper
  Gate 0 would keep, per R0440's pattern) into that `docs/sources/`
  directory, re-deriving it from the sha256-verified PDF and the quoted
  extractor script if the scratchpad has since been cleared.
- **R-AD2** *[DISCHARGED 2026-09-11: Figure 14 opened and stored (see F-AD4's re-disposition); Figure 15 is the M/S timing sketch, irrelevant to PWM mode, as read by the Gate 2 reviewer]* — Figure 14 ("PWM block diagram") and Figure 15 ("Serial bit
  transmission when M/S Mode enabled") were never opened as images (no
  PDF renderer on this host); their content was inferred safe-to-skip
  from adjacent prose and from the shipped driver's own configuration
  (PWM mode, not M/S — F-AD1's Overview paragraph already states what
  Figure 14 shows in words). Owner: Gate 2's reviewer, if a rendering
  tool is available to them. Trigger: before this record is relied upon
  as figure-complete, OR if any Gate 2/3 finding turns on PWM-block
  internal routing detail this record's prose reading might have missed.
- **R-AD3** *[RESOLVED 2026-09-11 to 64 words (F-AD4's re-disposition), pending one direct VERIFY]* — the PWM FIFO's true depth (16 words, the project's carried
  figure, vs. 64, the datasheet's one prose statement, F-AD4) is
  unresolved by this record. Owner: Gate 1 (the ADR should state which
  figure it designs against and why, or measure it) — practically
  low-priority for THIS release's correctness (F-AD4's own reasoning:
  depth doesn't gate correctness under continuous DMA refill, only
  `PANIC`/`DREQ` threshold tuning and cold-start fill latency), but the
  carried "144 µs" figure should not keep propagating uncited into
  future release documents and the state file without this reconciliation
  being done once. Trigger: the next release or ADR that states a PWM
  FIFO-empties-in figure as fact, or a target VERIFY that would let it be
  measured directly (e.g., timing how long `PWM_STA.EMPT1` takes to
  assert after `ENAB`/writes stop, cold).
- **R-AD4** — the buffer-depth margin arithmetic in F-AD11 is this Gate
  0's own derivation (HYPOTHESIS), not a measured or datasheet fact.
  Owner: Gate 1 (the ADR fixes the actual depth, segment count and
  segment size) and Gate 4 (measures `final_fill`/underrun-equivalent
  behaviour against it, R0447's pattern). Trigger: Gate 1 drafting.
- **R-AD5** — F-AD13's underrun-phenomenology choice (stale-segment
  replay vs. a producer-enforced hold) is a Platform-Output convention
  question of the same kind ADR-0046 R1 and C-AO-R1 already were, and
  per Francesco's standing classification rule (ADR-0046) belongs in the
  ADR for Francesco's ratification, not decided by this record. Owner:
  the Gate 1 ADR. Trigger: Gate 1 drafting.
- **R-AD6** *[RESOLVED 2026-09-11 by the session: not a mismatch — the Gate 0 subagent was invoked with an explicit per-invocation `model: sonnet`, the Gate Model Policy's default for a Gate before its own dependency analysis (CLAUDE.md, "Model policy in one line"); the escalation this record recommends applies from Gate 2]* — the observed model/settings mismatch noted in this
  record's header (user-level default Fable 5.1; this session ran
  Sonnet 5) is recorded, not explained. Owner: Francesco, if it was not
  an intended per-invocation override. Trigger: none from this side —
  informational only, per the no-silent-escalation discipline's
  requirement to record what is observable.

## Recommended Gate 1 shape

**A new ADR, amending ADR-0046 D3/D4 in place — not a bare amendment
document — matching the ADR-0048-amends-ADR-0044-D3 precedent exactly.**
Reasons: (1) this introduces a genuinely new HAL mechanism (the
escalation finding above) with its own Decisions/Alternatives/
Consequences structure, its own bring-up VERIFY list, and its own
ratification-worthy convention (F-AD13's underrun phenomenology, and
possibly F-AD7's channel-family choice) — the shape every prior
new-mechanism release in this HAL has used (ADR-0044→ADR-0048,
ADR-0046 standing alone). (2) It amends, rather than replaces, ADR-0046
D4's ring/buffer-policy sentence ("the device drains it at its physical
rate... on underrun the device repeats the last delivered sample") in
place, exactly as ADR-0048 amended ADR-0044 D3's draw-path sentence in
place while leaving D3's buffer/tearing policy untouched — the parts of
ADR-0046 this release does NOT touch (D1's sink boundary, D2's tap/mix,
D5's rate-match convention C-AO-R1, ADR-0052's elastic control LAW even
if its actuator moves) should say so explicitly, the same discipline
ADR-0048's header used ("Nothing in ADR-0046 changes" for that release;
here, correspondingly, D1/D2/D5/C-AO-R1 do not change). (3) A bare
"amendment to ADR-0046 D4" document, without its own Alternatives
section, would not give F-AD7's channel-family choice or F-AD13's
underrun-policy choice the explicit alternatives-considered treatment
Manifest §6.3/§7.3 expect for an architecture-touching decision — the
full ADR shape earns that discipline; a lighter amendment would not.
