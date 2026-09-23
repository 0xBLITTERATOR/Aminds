# R0495 — Gate 0 research record: the demo's audio gaps, reproduced on the host and traced to their cause

**Model in force this session: Fable (recorded per Gate Model Policy rule 14).**
Instrument: `tools/run_audiotap.c` (this release) and five scratch probes kept
outside the repository (PC histogram, bus-trace write log, instruction stream,
blit-span probe, chip-RAM dump); every number below is from a named run on the
host, Release build of `src/machine/*.c` at `ae3e54db` unless a variant is
named. Host, not board: the board's own reading (R-AUD1, 2026-09-23 sitting,
Step 2) established that in the t = 75–95 s window every delivery counter is
clean while the gaps are audible, which is what sent the question to the
machine's samples and therefore to the host, where the machine is the same
code (Manifest §14 — the HAL contributes nothing to the sample values).

Source discipline: `docs/guides/GATE0_RESEARCH_PROTOCOL.md`. Corpus consulted:
the AHRM in its ADCD 2.1 rendering (admitted 2026-09-21), node012B fetched
2026-09-23 and quoted verbatim below; node002F for DMACON; **and, after the
blind review's C-5, the whole guide** — all 745 nodes of the mirror's index
fetched 2026-09-23 into a local cache outside the repository
(`/home/francesco/ahrm_adcd21/`, numbering verified: node0011 is the
alphabetical register summary), flattened and swept for the terms this
record decides on (§4a); the MC68000 timings were not needed (§4 explains
why). Cross-check: WinUAE 5.0.0, tag `5.0.0` =
commit `975a167c7636d563db1c8b3292f690b6f30e71d2` (resolved from the tag object
on 2026-09-23), hypothesis-grade under the 2026-09-11 admission, never a code
donor. Content handling: the demo ADF and the Kickstart ROM were read in place;
no sample data, no code bytes and no disassembly listing are in this record or
in `evidence/` — the instruction streams there carry PC, cost and wait
counts with the opcode column removed.

## 1. Reproduction

`run_audiotap <rom> <adf> 5000 3500 <out> 20` (frames 3500–5000 ≈ demo
t = 70–100 s at 50 frames/s): **77 HOLD runs ≥ 20 ms, the longest 159.7 ms,
typical 79.7 ms; 0 ZERO runs.** A HOLD is a run of identical stereo pairs at
the Paula output — the machine's own samples stand still, which is what the
board's ear heard as a hole. Frames 7400–9300 (t ≈ 148–186 s, the second
window Francesco named): **42 HOLD runs, longest 319.3 ms.**
(`evidence/audiotap_summaries.md`.) The holds are periodic at 4 frames
(80 ms) or multiples: the replayer's row tick.

## 2. The replayer, read from the machine

Chip-RAM dump at frame 3805 and the bus trace of the CPU's writes (probe 2)
give the demo's music replayer without any assumption about its source:

- **Initialisation (once, frame 556):** CIA-B ICR ← $7F (all masked), CRA ←
  $08 (one-shot, stopped), **TA latch ← $014A = 330**, ICR ← $81 (TA
  unmasked), INTENA ← $E000 (SET|INTEN|EXTER). VERTB is already enabled:
  INTENA reads $6020 = INTEN|EXTER|VERTB in the window.
- **Row tick (VERTB level, every 4 frames, PC $456C–$45F4):** at $458A
  **CRA ← $19** (LOAD|RUNMODE|START — the one-shot starts). Then a loop over
  the four channels; for a channel with a new note: DMACON ← the
  *accumulated* channel mask with bit 15 clear (**CLR**, PC $45C8), then
  AUDxLC/LEN/PER writes; after the loop, the accumulated mask is stored to
  memory (PC $45EA) for the handler.
- **First EXTER (PC $4C10–$4C3A):** reads CIA-B ICR, **DMACON ← the stored
  word ($82xx: SET | DMAEN | mask)**, INTREQ ← $2000, CRA ← $19 again (a second
  one-shot of the same length).
- **Second EXTER (PC $4C3C–$4C92):** AUDxLC/LEN ← the repeat pointers,
  INTREQ ← $2000.

This is the classic two-timer Paula retrigger: DMA off, wait one timer
period so Paula sees the channel idle, DMA on, wait again, set the repeat.
**The whole channel loop — through the mask store at $45EA — must complete
before the first timer expires**; the handler reads the mask from memory,
so a late loop makes the handler set a stale mask (0 after a tick with no
new notes) and a late CLR turns off what the handler just turned on. Either
way the retriggered channels stay silent until the next row tick, 4 frames
later — the 80 ms hold; two consecutive misses give 160 ms.

**The programmed delay.** Latch 330 on the E clock (1 E-cycle = 10 CPU clocks
= 5 CCK, ADR-0022's rendering of node014D): 331 E-cycles ≈ **1,655 CCK**. The
probes saw the EXTER rise 1,656–1,687 CCK after the CRA write (step-granular:
INTREQ is sampled once per instruction, and the baseline's instructions are
long). Not the fault: the timer does what the latch says.

## 3. What happens in the model (frame 3805, `evidence/tick_traces.md`, `evidence/istream_3805.txt`)

| event | vpos | CCK after CRA |
|---|---|---|
| CRA ← $19 (PC $458A) | 3 | 0 |
| DMACON CLR ch2 (03CC→03C8) | 9 | +1,295 |
| **EXTER rises** (seen at the end of the instruction in flight) | 11 | **+1,687** |
| handler DMACON SET (→03CC) | 12 | +1,944 |
| DMACON CLR ch2+ch3 (03CC→**03C0**) — the main loop, still in ch3 | 13 | **+2,255** |

The loop that should take < 1,656 CCK takes > 2,255. The instruction stream
between the CRA write and the late CLR is **111 instructions, 269 CPU bus
cycles and 2,256 CCK inside the window itself; 112, 273 and 2,288 through
the instruction that follows the closing write, where the stream ends
(review attempt 5's M-1): 8 CCK per bus cycle for the bus-bound
majority (45 of 112 instructions at exactly 8 per cycle; 7.0–12.0 across
the stream, 8.4 on average)** (`istream_3805.txt`: `cost=8` for one bus
cycle, 16 for two, 24 for three, 41 for five; the review's C-1 corrected the
draft's "270, every one of them"). A 68000 bus cycle is 4 CPU clocks =
2 CCK; the other 6 CCK per access are three refused CPU-eligible slots. The refuser is the blitter: a
**62 × 255-word A→D copy (BLTCON0 $09F0), started at vpos 301 of every frame
and running until vpos ≈ 220 of the next** (`evidence/blit_spans_3804_3805.txt`)
— the demo's full-screen buffer copy — with **BLTPRI = 0** (DMACON $03CC =
DMAEN|BPLEN|COPEN|BLTEN|AUD2|AUD3, bit 10 clear). The tick runs at vpos 3–15,
inside that blit.

So the model's CPU obtains **one access per four CPU-eligible slots (one per
8 CCK)** against a nasty-off blit, exactly as ADR-0036 D7 specifies and
`tests/machine/test_blitter.c:1454–1491` asserts ("ONE ACCESS PER FOUR EVEN
SLOTS ... six colour clocks").

## 4. The rule, at the source

node012B (AHRM 6, *Blitter Operations and System DMA*), verbatim:

> "During a horizontal scan line (about 63 microseconds), there are 227.5
> "color clocks", or memory access cycles. **A memory cycle is approximately
> 280 ns in duration.**"

> "The 68000 uses only the even-numbered memory access cycles. The 68000
> spends about half of a complete processor instruction time doing internal
> operations and the other half accessing memory. Therefore, the allocation
> of alternate memory cycles to the 68000 makes it appear to the 68000 that
> it has the memory all of the time, and it will run at full speed."

> "Some 68000 instructions do not match perfectly with the allocation of even
> cycles and cause cycles to be missed. If cycles are missed, the 68000 must
> wait until its **next available memory slot** before continuing."

> "If DMAF_BLITHOG is a 0, the DMA manager will monitor the 68000 cycle
> requests. If the 68000 is unsatisfied for **three consecutive memory
> cycles**, the blitter will release the bus for **one cycle**."

ADR-0036 D7 (docs/adr/0036-blitter.md:632–697) reads "three consecutive
memory cycles" as **three consecutive CPU-eligible (even) slots** — its own
words: "The CPU-eligible slots are the even CCKs (H-3; `AM_SLOT_CPU_ELIGIBLE`),
so 'three consecutive memory cycles' means three consecutive CPU-eligible
slots" — and so yields the fourth even slot: 6 CCK of denial per grant.
`src/machine/am_chipset.c:7317–7325` restates it and `:7400–7414` implements
it (the monitor counts only at CPU-eligible clocks; the bus reports a denial
only in the even-slot `steal_wait++` branch, `src/machine/am_bus.c:561–600`,
and an odd-slot wait "is the grid, not a refusal").

**That reading is not the node's.** The node defines its unit two paragraphs
earlier: a memory cycle is one 280 ns colour clock. Three consecutive memory
cycles are three colour clocks — half of what D7 charges. D7 did not weigh the
definition; it inherited H-3's parity rule and re-scaled the count to it. The
release rule's purpose (one cycle for the 68000) is defeated if the
released cycle can fall on a parity the 68000 may not use, which under a
literal count it would half the time. *(The draft also read the node's "the
68000 must wait until its next available memory slot" as "not its next even
slot"; the blind review's B-2 showed the sentence's own paragraph — "do not
match perfectly with the allocation of even cycles" — presupposes the even
allocation. Withdrawn.)* The node ALSO says "The 68000 uses only the
even-numbered memory access cycles" and draws Figure 6-10 — the "normal
68000 cycle", odd half internal, even half memory; that is F-6, and the
amendment's A2.3 deviates from it as a named convention (C-BL22) rather
than reading it away.

The MC68000 instruction timings are not in question: with 8 CCK per bus cycle
every instruction in the stream is bus-bound and its internal cycles are
hidden; the 273 bus cycles are the model's own count (ADR-0035's prefetch
rendering included), and nothing in the argument depends on their exactness.

### 4a. The corpus sweep (Family A, after the review's C-5)

Flattened text of all 745 nodes, case-insensitive:

| term | nodes | disposition |
|---|---|---|
| "memory cycle" | 002A, 0048, 0049, 0005, 011B, 0123, 012B, 025D, 0272 | **002A: "(memory cycles are 280 ns.)"** — a second statement of the unit; 0048/0049: the Copper's cycles in memory cycles; 0005, 011B, 0123: the phrase in passing; 025D, 0272: index entries |
| "BLITHOG" | 012B, 025F, 0264 | 012B the rule; the others index entries |
| "blitter-nasty" / "blitter nasty" | 002F, 012B, 0170, 024E | **0170: BLTPRI = 1 "the blitter has full (instead of partial) priority over the 680x0"** — "partial" is the nasty-off share; 024E index |
| "unsatisfied", "release the bus", "three consecutive" | 012B only | the rule is stated once in the manual |
| "even-numbered" / "even cycles" | 002A, 0048, 012B | **002A and 0048 put the Copper on ODD cycles and display/audio/disk/refresh/sprites on EVEN; 012B and Figure 6-9 the reverse** — the manual's parity labels are figure conventions, already recorded as ADR-0015's F-13 |
| "BLTPRI" | 002F, 0170, 024B | as above; 024B index |

Nothing in the sweep states the released cycle's parity; the two nodes that
name the unit agree (280 ns).

## 5. The experiment: two renderings of the literal rule, on the host

Two scratch variants of `am_bus.c`/`am_chipset.c` (kept outside the
repository; each is a few dozen lines in `blt_tick` and the bus's denial
loop, restated in the release document):

- **V1** — count every colour clock during which the CPU's pending access is
  unsatisfied (the bus reports the odd-slot wait too); release at the next
  **CPU-eligible** slot once the count reaches 3. The 68000 stays on even
  slots (F-6). Effect: one access per **6 CCK** against a busy blit.
- **V2** — the same count; release the next **open** slot whatever its
  parity (not refresh, not taken by disk/audio/sprite, not claimed by
  bitplanes or the Copper), and let the 68000 take that one released odd
  slot. Effect: one access per **4–5 CCK**.

| run | baseline | V1 | V2 |
|---|---|---|---|
| tick 3805: CRA → last CLR of the loop (CCK) | 2,255 | 1,396 | 1,200 |
| tick 7581 (four channels retriggered): CRA → mask store at $45EA (CCK) | not traced | **1,967** — of which 243 are the EXTER handler that fired at +1,709 because the timer had already expired; the loop's last body instruction begins at +1,661 and the store would land at ≈ +1,690 without the interrupt (`istream_v1_7581.txt:107–118`) | **1,454** (275 bus cycles up to the store's first clock, 278 through it: 5.3 CCK each) |
| timer (CRA → EXTER as seen, CCK) | 1,687 | 1,658 | 1,656 |
| HOLD runs ≥ 20 ms, frames 3500–5000 | **77** (longest 159.7 ms) | 0 | 0 |
| HOLD runs ≥ 20 ms, frames 7400–9300 | **42** (longest 319.3 ms) | **1** (160.1 ms, frame 7581) | **0** |
| `tests/machine/test_blitter.c` against the variant | 214 checks pass | not run | 212 pass, **2 FAIL**: the two BLTPRI = 0 assertions (`:1481`, `:1486`) — the released cycle now costs 3 colour clocks, not 6 |

V1 halves the denial and clears the first window; on the four-channel tick
it misses the timer by **0–40 CCK** (≈ +1,690 against 1,655–1,690 — the
draft's "1,967 against 1,655" counted the handler the miss itself caused;
review B-3), a margin inside the model's event-accuracy class for a
contended bus (ADR-0013). V2 clears both windows with ≈ 200 CCK (12 %) of
margin on the heaviest traced tick. **The two variants are committed as
`evidence/variant_v1.patch` and `evidence/variant_v2.patch`** against the
pre-R0496 tree (`a2e57586`), so the experiment is reproducible (review C-3).

## 6. Cross-check (hypothesis-grade): WinUAE 5.0.0

`custom.cpp`, `dma_cycle()` (the CPU's wait for a chip-bus slot), comment
and code at the pinned commit:

> "// blitter not in nasty mode = CPU gets one cycle if it has been waiting
> // at least 4 cycles (all DMA cycles count, not just blitter cycles, even
> // blitter idle cycles do count!)"

`blt_info.nasty_cnt` is set to 1 at the request and incremented once per
**colour clock** waited (`do_cycles(1 * CYCLE_UNIT)`), at any parity; the CPU
takes the first slot whose `cycle_line_slot` is free with no parity test.
`include/custom.h:49`: `#define BLIT_NASTY_CPU_STEAL_CYCLE_COUNT 3` (the draft
wrote `include/blitter.h:49`, which at that commit is a declaration — review
B-1).
`blitter.cpp:1734`: with BLTPRI clear and `nasty_cnt >= 3` the blitter marks
the cycle `CYCLE_PIPE_CPUSTEAL` and does not use it. WinUAE thus counts in
colour clocks and lets the CPU use the released cycle at either parity — the
V2 shape, one step more generous (the CPU's access phase floats in WinUAE at
all times; V2 floats it only for the released cycle). Weight: a secondary
cross-check consistent with the node's literal reading; it decides nothing
on its own.

## 7. Evidence class of the demo itself

Under the 2026-09-10 admission, original software's behaviour on original
hardware is secondary evidence, gross outcome only. The gross outcome here
would be "this demo's music plays without 80–320 ms dropouts on an A500 with
Kickstart 1.3" — a claim this record does **not** make on its own authority:
no capture from real hardware is in the record. It is put to Francesco with
the amendment (§8): his own recollection of the demo on his A500, or a real-
hardware capture he trusts, would admit it; without it the amendment stands
on node012B's definition and the cross-check alone.

## 8. Disposition

- **Not a Platform Output fault** (R-AUD1 second reading confirmed: the
  samples themselves), **not R0481's fast path** (the gap is DMA off), **not
  the CIA timer** (latch 330 → ≈ 1,655 CCK, as programmed).
- **A Custom Chipset erratum against ADR-0036 D7 / C-BL2:** the nasty-off
  release rule is rendered at twice the source's unit. Reopening trigger met
  by evidence other than the one D7 named (a hardware trace): the source's own
  definition, an original program that depends on the literal rate, and the
  cross-check.
- **Proposed amendment: ADR-0036 A2** — count in colour clocks; release the
  next open slot; the 68000 may take the released slot at either parity
  (V2). Rationale for V2 over V1 in the amendment's alternatives.
- Ratification is Francesco's (§6.3: a ratified convention re-decided). The
  fix is a separate release after ratification (§28.3), with
  `test_blitter.c:1454–1491` amended where the assertion lives and a new
  acceptance test in the fix release's own `tests/`.
