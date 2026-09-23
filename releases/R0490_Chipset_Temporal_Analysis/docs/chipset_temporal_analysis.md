# Chipset temporal analysis — Agnus, the DMA grid, the Copper, the sprites, the blitter, Paula, the CIAs, and how they couple

**DTP Research Release D (R0490), revision 1 — 2026-09-23.** Model in
force this session: Fable (read from the session, not assumed; the Gate
Model Policy's default for a research release is the main session, no
escalation — recorded per rule 14). Evidence classes as the brief defines
them: **[M]** measured (run named), **[D]** derived from the source at the
line cited, **[I]** inferred, **[E]** estimated, **[H]** hypothesis. Every
host figure is a host figure; nothing here was run on the board.

Reads: `R0485/docs/temporal_model_inventory.md` (the stage order, §3; the
per-participant inventory, §7; the cost shares, §6), `R0486/docs/
adr0054_generalisation.md` (properties P1–P5 of exact deferral), `R0487/
docs/mc68000_temporal_analysis.md` (the CPU side, Class A). This release
does not restate them; it measures what they left as [D] or [I] for the
chipset — **how far apart, in colour clocks, the participants actually
are** on real software — and classifies each participant on that evidence.

## 0. The result in one paragraph

On the demo's heaviest phase the **blitter** does three quarters of the
machine's DMA work and is the first participant whose *data* coupling to
everything else is measured to be **coarse**: the display reads what the
blitter wrote no sooner than **36,756 colour clocks** later (half a frame),
the CPU never reads it, and the blitter reads nothing the CPU wrote inside
the window. Its *timing* coupling, by contrast, is **per slot**: with
BLTPRI = 0 the blitter yields a slot to a CPU that has been denied three
times (ADR-0036 D7), and the CPU polls BBUSY 1,015 times a frame — so the
blitter's *progress* is a function of the CPU's bus requests clock by
clock, and the CPU's cycle timing is a function of the blitter's grants.
That splits the blitter cleanly into two things: **the slot stream** (when
it holds the bus — immediate, Class A, cheap) and **the work per slot**
(the minterm, the shifts, the pointer walk — 12 of its 14.3 host points,
deferrable to the next observation, Class C candidate, with a flush set
that this release enumerates and that the demo hits ~1,100 times a frame
through DMACONR alone). The **Copper** is confirmed as the machine's event
generator and is cheap (4–52 MOVEs a frame); **bitplane DMA**'s data is
already deferred through Denise's log (R0446) and its claim is Class A;
**Paula audio**'s only output is a sample every 64 clocks and its inputs
change a few times a frame — Class C with the smallest flush set in the
machine, but only 1.3 host points of work beyond the countdown R0481
already skips; **the CIAs, the disk, the serial port and the sprites** are
cheap and coarse. One race was measured and is the kind of thing that
decides designs: on the Workbench boot the bitplane fetch read a word **8
colour clocks** after the blitter's line-mode dot wrote it — a deferred
blitter must flush on a bitplane fetch into its pending destination, the
same shape as Denise's flush-on-input (P1).

## 1. The instrument [M]

`tools/run_chipdep.c` (this release; the machine's public API and R0396's
bus trace; **no `src/` change** — `am_chipset.c` is compiled with its two
storage accessors renamed by `-D` and the wrappers record the access
before calling the real one; the attribution of a DMA access to its engine
is by pointer match at the call, and an access matching no pointer is
counted as UNKNOWN: **0 unknown reads and 0 unknown writes in every
window** after line mode's `blt_pt[3]` dot was added). Events are merged
in machine-time order per step, DMA before the CPU at the same clock
(ADR-0015 D4's order). For every chip-RAM word it keeps the last writer
and the last reader with their clock, and on each access records the
distance to the other participant's last access — **RAW** (write by X,
next read by Y) and **WAR** (read by X, next write by Y) — in buckets ≤1,
≤4, ≤16, ≤64, ≤227 (a line), ≤2,270 (ten lines), ≤70,908 (a frame), and
beyond. It also counts every custom-register write by the CPU (bus trace)
and by the Copper (decoded from the Copper's own fetches of IR1/IR2, so no
patch), every custom-register read by the CPU, the Copper's MOVE/WAIT/
SKIP, the blitter's busy clocks (step-granular: the clocks of steps that
began and ended busy), the CPU's ESYNC cycles and CIA accesses. Trace
records dropped: 0 in every window; DMA event buffer overflow: 0.

Five windows, chosen for the phases the project already measures (DTP-4:
the same windows as R0484/R0485/R0487 where they exist):

| window | software | frames | what it is |
|---|---|---|---|
| **heavy** | Capricorn One | 9250–10250 | the heaviest phase: lores, two planes, four audio channels, the blitter running (R0484 §2) |
| **4-plane** | Capricorn One | 7000–9000 | four planes, blitter and CPU both writing |
| **intro** | Capricorn One | 2236–2300 | the interlaced pictures (R0488's window), no blitter |
| **KS screen** | Kickstart 1.3 + Wb13_1.adf | 3500–4500 | the Workbench screen, idle |
| **KS boot** | Kickstart 1.3 + Wb13_1.adf | 500–1500 | the boot: disk, blitter line mode and area, the CPU drawing |

Captures: `docs/chipdep_{demo_heavy,demo_4plane,demo_intro,ks_screen,ks_boot}.txt`.

## 2. What was measured [M, host]

### 2.1 Chip-RAM accesses per frame, by participant

| window | cpu r/w | bpl r | cop r | spr r | aud r | dsk w | blt r/w | blitter busy |
|---|---|---|---|---|---|---|---|---|
| heavy | 9,205 / 22 | 12,147 | 10 | 0 | 553 | 0 | 19,048 / 19,051 | **74.9 %** of clocks |
| 4-plane | 14,802 / 1,777 | 6,401 | 34 | 0 | 295 | 0 | 14,112 / 9,880 | 48.1 % |
| intro | 18,437 / 276 | 22,400 | 2 | 0 | 494 | 0 | 0 / 0 | 0 |
| KS screen | 16 / 1 | 20,481 | 119 | 78 | 0 | 0 | 0 / 0 | 0 |
| KS boot | 433 / 20 | 19,944 | 117 | 76 | 0 | 290 | 359 / 504 | 2.9 % |

(A PAL frame is 70,824 clocks.) On the heavy phase the blitter alone makes
38,099 accesses a frame and the bitplane fetch 12,147 — 50,246 DMA accesses
in 70,824 clocks, with the CPU's 11,588 granted cycles on top: **the bus is
saturated**, which is why the CPU's cycles cost it 26.8 % stolen clocks
(R0487 §3; the blitter's accesses are one per obtained slot, and a blit
step holds the bus every clock it is granted, ADR-0036 D5).

### 2.2 Distances between participants — the RAW / WAR tables

**RAW: X wrote a word, Y read it next.** Per frame, with the minimum
distance in colour clocks:

| window | pair | per frame | min | ≤ 1 line | ≤ 10 lines | ≤ frame | > frame |
|---|---|---|---|---|---|---|---|
| heavy | **blt → bpl** | 11,164 | **36,756** | 0 | 0 | 58 | 11,106 |
| 4-plane | cpu → blt | 3,255 | 2,897 | 0 | 0 | 1,442 | 1,814 |
| 4-plane | blt → bpl | 6,391 | 17,643 | 0 | 0 | 0.2 | 6,390 |
| 4-plane | cpu → bpl | 0.4 | 24,364 | 0 | 0 | 0.3 | 0.1 |
| KS boot | **blt → bpl** | 19,929 | **8** | <0.05 | 2.8 | 49 | 19,877 |
| KS boot | blt → cpu | 308 | 812 | 0 | 6.2 | 297 | 4 |
| KS boot | cpu → cop | 81 | 16,569 | 0 | 0 | 0.1 | 81 |
| KS boot | cpu → spr | 35 | 20,289 | 0 | 0 | 0 | 35 |
| KS boot | cpu → blt | 3.7 | 1,224 | 0 | 2.1 | 1.6 | 0 |
| KS boot | dsk → blt / dsk → cpu | 236 / 25 | 110,905 / 177,109 | 0 | 0 | 0 | all |
| intro, KS screen | — | **no cross-participant RAW at all** | | | | | |

**WAR: X read a word, Y wrote it next** (the writer cannot run *early*):

| window | pair | per frame | min | ≤ 64 | ≤ 10 lines | ≤ frame | > frame |
|---|---|---|---|---|---|---|---|
| heavy | bpl → blt | 16,519 | **53,793** | 0 | 0 | 16,468 | 52 |
| 4-plane | bpl → blt | 1,412 | 60,916 | 0 | 0 | 229 | 1,182 |
| 4-plane | blt → cpu | 1,626 | 120,931 | 0 | 0 | 0 | 1,626 |
| KS boot | cpu → blt | 49 | **19** | 0.1 | 1.2 | 35 | 12.5 |
| KS boot | blt → dsk | 88 | 30,289 | 0 | 0 | 0.4 | 88 |
| KS boot | bpl → blt | 0.5 | 5 | <0.05 | 0 | 0 | 0.5 |

Two readings of these tables matter for everything below. **(i) The data
couplings between the chipset's engines and the CPU are coarse on real
software**: two windows have no cross-participant RAW at all; of the three
that do, the nearest distance is half a frame on the phase that costs the
most (heavy, 36,756), 2,897 clocks (12 lines) on 4-plane — where the CPU
fills buffers the blitter copies inside the same frame, 1,442 such words a
frame — and 8 clocks on KS boot. **(ii) The exceptions are races on the beam**,
and they are measured, not supposed: a line-mode dot read by the bitplane
fetch 8 clocks after it was written (KS boot; the Workbench drawing a line
just ahead of the beam), and the CPU overwriting a blitter source 19 clocks
after the blitter read it (KS boot; the CPU rewriting a buffer the blit
just consumed). Both are inside a line. Any deferral of the blitter must
carry a rule for them; the rule is the same one Denise already has (R0486
P1: flush or log on input).

### 2.3 The register-path frontier per frame

| window | CPU register writes | Copper MOVEs | CPU register reads |
|---|---|---|---|
| heavy | **615** — 99 × {BLTCON0, BLTAPTH/L, BLTDPTH/L, BLTSIZE} = 600 blitter, audio 9, COLOR 2, the rest 4 | 4 (BPL1/2PT), 1 WAIT | **DMACONR 1,015**, VPOSR/VHPOSR 650 |
| 4-plane | 68 — blitter 44, audio 10, COLOR 7, BPLPT 4, the rest 3 | 16 (of which BPL/COP pointers, COLOR), 1.5 WAIT | VPOSR/VHPOSR 613, INTREQR 6.7 |
| intro | 18 — audio 8, BPLPT 8 | 0 MOVE, 1 WAIT | VPOSR 1 |
| KS screen | 13 (INTENA/INTREQ/DSKLEN/ADKCON, audio 3) | 52.5 — COLOR 11, sprites 8.5, pointers 6.5, the rest strobes/NOPs to $000 | 5 |
| KS boot | 46 — blitter 12, the rest as KS screen | 52.5, 6.8 WAIT | DMACONR 30, INTREQR 2.3 |

(Totals computed from the captures' per-offset lists; "blitter" is $040–$074,
"audio" $0A0–$0DF, "COLOR" $180–$1BF, "BPLPT" $0E0–$0F6.)

CPU ESYNC cycles per frame: heavy 2.5, 4-plane 8.2, intro 2.5, KS screen
11.8, KS boot 21.2 (CIA-A + CIA-B accesses: 1.0 / 1.0 / 1.0 / 10.8 / 18.9).

## 3. The participants — the brief's matrix, on the evidence

Fields, per the brief's subsystem matrix: owner (who advances it) ·
inputs · outputs · **observation point** (where a result is first seen) ·
**slack** (clocks between production and first possible observation) ·
**dependency density** (couplings per frame on the measured software) ·
deferrability · parallelizability · synchronisation requirement ·
worst-case risk · **class** (A immediate causal / B deferrable same-core /
C deferrable and parallelizable / D conditionally parallelizable / E
rejected).

### 3.1 Agnus — beam counters, the DMA grid, arbitration

Owner: `am_timing_tick` per colour clock (R0485 E1). Inputs: its own
counters, LACE. Outputs: `hpos`/`vpos`/`frame`, the slot parity, the
claims and `dma_slot_taken`. Observation: **every participant of the same
clock** (R0485 §3 stages a, h–l; the CPU's grant test). Slack: **zero**
[D]. Density: every clock. Deferrability: none — it *is* time. **Class A.**
Worst-case risk of touching it: the whole machine's determinism. This is
the brief's §4 "master clock" and nothing in this release proposes to move
it; every Class C below keeps its slot accounting *here* and defers only
the work the slot pays for.

### 3.2 Bitplane DMA

Owner: the grid inside the DDF window (`bpl_tick`, stage h). Inputs:
DMACON, BPLCON0, DDF/DIW, BPLxPT, chip RAM. Outputs: the claim (same clock,
to the Copper, the sprites, the CPU's grant), BPLxDAT into Denise's log
(R0446, already deferred), the pointer. Observation: the claim **same
clock**; the data at Denise's flush; the pointer at a CPU read (never in
the five windows). Slack: zero for the claim, the flush for the data [D].
Density: 6,401–22,400 fetches a frame [M]; its *inputs* from other
participants are coarse (blt → bpl min 17,643 / 36,756 in the demo) with
the measured 8-clock exception on KS boot. Deferrability: **the claim is
not deferrable** (it decides who else gets the clock); the fetch's *value*
is already deferred through the landing log. Parallelizability: the fetch
itself is one RAM read per slot — 6.8 host points in `bpl_tick` [M, R0485
§6], of which the profile's own lines say the window arithmetic
(`bpl_vertical_open` 2.4, `bpl_ddf_window` 1.9) is the larger part, not
the read. **Class A for the claim; the data path is already Class B by
R0446** and there is nothing left of it to move. Risk: none new.

### 3.3 The Copper

Owner: its instruction stream and the beam (`cop_tick`, stage i). Inputs:
chip RAM at `cop_pc`, `vpos`/`hpos`, BBUSY, `bpl_claimed`. Outputs:
**register writes to anything** through the write path, `cop_claimed`.
Observation: a later stage of the same clock, or the CPU's next read.
Slack: **zero to one clock** [D, R0485 7.6]. Density [M]: 4–52 MOVEs and
1–7 WAITs a frame — on every window the Copper is the cheapest active
participant (2.0 host points, R0485 §6). Deferrability: none (a MOVE is
an event any participant may consume in the same clock); none needed.
Parallelizability: none. **Class A — and the reason it is Class A is the
point**: the Copper is the machine's *event generator*. Every deferred
participant's flush set includes "a Copper MOVE to one of my inputs", and
the measurement says how often that fires: on the heavy phase four times a
frame (BPL pointers), on Workbench 52 times (the palette and pointers per
line). Risk: none — it stays where it is.

### 3.4 Sprite DMA

Owner: the grid against SPRxPOS/CTL (`spr_tick`, stage j). Outputs: Denise
inputs through the write path — **each word flushes Denise's pending run
immediately** (R0485 7.7). Density [M]: 0 in the demo windows (sprites off),
76–78 fetches a frame on Workbench (the pointer). Cost 1.1 host points.
**Class A** (its output is an immediate event); nothing to gain. Risk:
none.

### 3.5 The blitter — the participant this release is about

**Owner.** BLTSIZE starts it; then **the slot stream**: one step per
obtained slot, every step holding the bus (ADR-0036 D5), the slot obtained
by the engine order of the clock (D6, `blt_tick` last), and yielded to the
CPU after three denials when BLTPRI = 0 (D7, `am_chipset.c:7316–7345`).

**Inputs.** Fixed at BLTSIZE for the whole operation: BLTCONx, the
pointers, modulos, masks, the size. Per clock: `dma_slot_taken`, BLTPRI,
the CPU's denial count. Per step: chip RAM at A/B/C.

**Outputs.** Chip RAM at D (area) or `blt_pt[3]` (line mode's dot); BBUSY
and BZERO (read through DMACONR, D8); INTREQ BLIT at the end instant,
**presented in the same clock** (D8; `blt_finish`, `:7141–7146`); the
Copper's WAIT/SKIP release through BFD at the next clock (D8).

**Observation points and slack [D, M].**
- **RAM written at D → another reader.** Measured minimum: **36,756 clocks
  on the heavy phase, 17,643 on 4-plane** (the display reading the
  previous frame's buffer), **8 clocks on KS boot** (a line-mode dot ahead
  of the beam), 812 to the CPU on KS boot. Rate: 6,391–19,929 a frame, all
  but a handful more than a frame away.
- **RAM read at A/B/C ← another writer.** The blitter's *inputs* from others:
  cpu → blt min 2,897 (4-plane, 3,255 a frame — the CPU fills a buffer the
  blitter copies); 1,224 on KS boot. WAR (a writer overwriting what the
  blitter read): cpu → blt min **19** on KS boot, 49 a frame.
- **BBUSY / BZERO.** DMACONR reads: **1,015 a frame on the heavy phase**
  (10 per blit), 30 on KS boot, none elsewhere. Slack one clock [D].
- **BLIT interrupt.** One clock to the IPL, the CPU at its next boundary
  [D]. INTREQR reads: 6.7 a frame on 4-plane, 2.3 on KS boot.
- **The Copper's BFD gate.** The next clock [D]; WAITs are 1–7 a frame.
- **Register writes while busy.** Not separately counted; the 99 × 6
  blitter register writes a frame on the heavy phase are the *set-ups*
  (BLTCON0, the A and D pointers, then BLTSIZE, per blit).

**Dependency density.** Two densities, and they differ by orders of
magnitude. **Data:** 58 sub-frame cross-participant events a frame on the
heavy phase (all ≥ 36,756 clocks away), ≈ 1,700 on 4-plane (all ≥ 2,897
away), ≈ 100 on KS boot (two of them inside a line). **Timing:** every CPU-eligible slot while the CPU is
requesting the bus and BLTPRI = 0 — on the heavy phase the CPU is *always*
requesting (a DMACONR poll loop, 11,588 granted cycles a frame, 26.8 % of
its clocks stolen, R0487 §3), so the blitter's progress and the CPU's
timing are coupled **clock by clock for three quarters of the frame** [M].

**Deferrability — the split.** The per-clock part of `blt_tick` (2.7 host
points [M, R0485 §6]) decides *whether this clock is a blitter slot*: the
gate, the denial count, `dma_slot_taken`, the claim. That part is Class A
and stays: it is what makes the CPU's cycle land where it lands, and the
BLIT interrupt's clock is a function of it alone — **the number of slots a
blit takes is fixed at BLTSIZE** (D5's template: the used channels × words
× rows, plus line mode's per-pixel sequence), so the end instant is known
from the slot stream *without* doing the data work [D]. The per-slot
part — `blt_area_word` 7.1, `blt_step` 2.2, `blt_minterm` 2.0, the line
pixel — computes *what the slot transfers*, and nothing observes that
until: a read of D's words by another participant (RAM), a DMACONR read
while BZERO could still be 1 (BZERO clears at the first non-zero D word,
D3 step 7 — so once it has cleared, later DMACONR reads observe nothing
data-dependent), or the blit's end (the last D write must be in RAM before
the first read of it). That is exactly R0486's P1 (exactness by
flush-or-log-on-input) and P3 (a known extent enables run-granular work):
**the blitter's work can be batched per obtained-slot run — from one
observation to the next — with the slot stream still per clock.**

**Flush set, enumerated [D]:** (1) any chip-RAM read by another participant
of a word inside the pending D range — the bitplane fetch (measured 8
clocks on KS boot), the CPU, the Copper, the sprites, audio, disk; (2) any
write by another participant into the pending A/B/C source range or the D
range (WAR: cpu → blt min 19); (3) a DMACONR read while `blt_zero` is 1;
(4) the end instant (before BLIT is presented, so that a handler reading
the result finds it); (5) a write to any blitter register while busy; (6)
a Copper WAIT/SKIP with BFD clear does NOT flush — it reads BBUSY, which
the slot stream owns. On the heavy phase (3) fires ~10 times a blit until
the first non-zero word, then not at all; (1) fires 58 times a frame with
≥ 36,756 clocks of margin; (2) never.

**Parallelizability.** Given the split, the per-slot work is a pure function
of (registers at BLTSIZE, the source words at the clocks of their slots,
the sequence of obtained slots). Its inputs are chip RAM the CPU or another
DMA writer can change *under* it — the WAR table says how often (19-clock
minimum on KS boot, never on the demo) — so a run's inputs must be
captured or the run must flush on such a write (P1 again). With that rule
the per-slot work of a run is independent of the CPU's instruction stream
and of Denise; it is **Class C in kind**. What it is worth is 12 of the
blitter's 14.3 host points on the heavy phase [M] — the largest deferrable
mass in the machine after Denise's fill, which R0446 already took.

**Synchronisation requirement.** The slot stream is per clock on the main
timeline; a run's *result* must be materialised in chip RAM before the
first observer's clock. With a flush-on-input rule the materialisation is
at the observer's clock at the latest — the same-core deferral (Class B)
needs no other synchronisation; a cross-core execution (Class C) needs the
run's inputs frozen and its outputs joined before that clock, and the
worst case is (1)'s 8-clock margin — 8 × 282 ns ≈ 2.3 µs of Amiga time
(a colour clock is 1/3,546,895 s, `AM_TIMING_CCK_HZ_PAL`), and at real
speed that is the wall time too — which is *of the order of the join
latency a core-to-core hand-off on this platform costs* and cannot be
promised under it [I]. **So: Class B
(same-core, run-granular) on the evidence; Class C only with a rule that
falls back to Class B when the margin is under a bound** — which is Class
D by the brief's letters. Recorded as **B, with a D candidate**.

**Worst-case risk.** A missed flush is a wrong pixel or a wrong BZERO — a
silent fidelity defect, not a crash; the instrument here is the detector
(a per-step hash of chip RAM and DMACONR reads before and after, R0484's
method). The three-denials coupling is the trap: any design that moves
*when* the blitter holds the bus changes the CPU's timing and the BLIT
clock — that is Class E territory and is not proposed.

### 3.6 Paula — audio

Owner: the slot grid (`AUD_SLOT0 + 2·channel`) and the period countdown
(`aud_tick`, stage d). Inputs: DMACON, ADKCON, AUDxLEN/PER/VOL/DAT/PT,
chip RAM at the pointer. Outputs: the output sample (**the HAL sink, at
most 64 clocks later**, R0485 7.10), AUDxIR, DMA requests, AUDxDAT through
the write path, the pointer. Observation: the sample at the 64-clock
boundary; the interrupt at one clock; the pointer at a CPU read.
Slack: **64 clocks** for the sample [D]. Density [M]: 295–553 fetches a
frame; register writes ≈ 13–20 a frame (the demo's player writes AUDxPER/
VOL/LC/LEN a few times a frame — the write list in the captures); INTREQR
reads 0–6.7 a frame; **no cross-participant RAW or WAR involving audio in
any window** — the sample data was never written inside a window.
Deferrability: the per-clock countdown is already the fast path R0481 made
(the profile's `aud_tick` 8.1 points is mostly that arithmetic); the
remaining per-slot work (fetch, volume, the mix into the 64-clock sample)
is deferrable to the sample boundary with a flush set of {a write to an
AUDx register, an INTREQR/INTENAR read, DMACON/ADKCON writes touching
audio, a CPU read of AUDxPT/AUDxDAT} — **the smallest flush set in the
machine**, single digits a frame [M]. Parallelizability: the per-channel
work between flushes is a pure function of registers and the sample words;
**Class C in kind**, but the mass is small: audio is 9.4 host points, of
which the countdown that must stay per clock (or per-slot at best) is the
larger part. Worth stating exactly rather than promising: **Class C, low
value** [M for the shares, I for the split]. Risk: a sample delivered one
64-clock boundary late is inaudible and the pitch is unchanged; a missed
flush on an AUDxPER write is a wrong period for up to 64 clocks — audible
as a click. The instrument exists (R0483's row: 5,533 of 5,542 samples).

### 3.7 Paula — disk

Owner: the drive's word boundary (ADR-0061 A1), every 112 clocks [D].
Density [M]: 290 words a frame on KS boot, 0 elsewhere; dsk → blt / cpu
RAW ≥ 110,905 clocks (the track buffer is read frames later). Cost 4.1
host points *with the drive idle* — the `dsk_tick` per-clock test, not
the transfer. Deferrability: the transfer is already coarse; the per-clock
cost is the gate test. **Class B in kind, but the mass is the idle test,
which is a scheduling question (R0485 E2's coarse exits), not a
parallelism one.** Risk: DSKSYN's derivation point outside the tick
(ADR-0023 D3) fixes the interrupt's clock — untouched.

### 3.8 Paula — serial

One clock for the interrupt, `(SERPER RATE)+1` clocks per bit [D]. Not
measured beyond the profile (0.9 host points with the CIA). **Class B**,
negligible.

### 3.9 The CIAs

Owner: the E clock, every **5 clocks** (`AM_TIMING_E_PERIOD_CCK`), TOD at
its rate. Observation: the CPU's E-synchronised access at the next E cycle
(ADR-0024); the IRQ edge at stage g. Slack: **5 clocks** [D]. Density [M]:
ESYNC cycles 2.5–21 a frame, CIA accesses 1–19 a frame — the CPU touches
the CIAs a few times a frame on every workload. Cost 0.7 host points.
Deferrability: the timers could be advanced by count at each E-synchronised
access or interrupt edge (a run of E ticks is a subtraction) — **Class B**,
and cheap already. Risk: the keyboard handshake (ADR-0034) and TOD alarms
are edge events that a run must not skip over.

### 3.10 Interrupts (INTREQ/INTENA → IPL)

Two derivation points (ADR-0023 D3), the CPU samples at its instruction
boundary. Slack: the next boundary [D]. **Class A** — the IPL is the CPU's
input, and R0487 classified the CPU A.

### 3.11 Inter-component register paths

Zero slack, same clock [D, R0485 7.16]. Density [M]: the write path is
crossed 500 times a frame on the heavy phase (the blitter set-up), 60 on
4-plane, ≈ 70 on Workbench — **every one of them is a potential flush
event for any deferred participant whose input it names**, and the tables
above say which registers: on the demo, the blitter's own; on Workbench,
the Copper's palette and pointer MOVEs. **Class A**, by construction.

## 4. Cross-participant findings

**F-D1 [M].** *The chipset's data couplings are coarse; its timing couplings
are per clock.* Every RAW/WAR minimum between the blitter and the display
on the demo is ≥ 17,643 clocks; the CPU ↔ blitter bus coupling is per slot
whenever the CPU is on the bus. Any design that keeps the slot stream on
the main timeline and defers only the work per slot respects both.

**F-D2 [M].** *The beam race exists and is small.* blt → bpl at 8 clocks,
cpu → blt WAR at 19 clocks, both on KS boot, both a handful a frame. A
deferred blitter's exactness rule is flush-on-input with an address test
against the pending range — cheap, because the range is known at BLTSIZE.

**F-D3 [M].** *The DMACONR poll is the blitter's real frontier on the demo*
— 1,015 reads a frame, ten a blit. BZERO's semantics (clears at the first
non-zero D word and stays cleared) make all but the first few of them
data-independent: once `blt_zero` is 0, a DMACONR read observes only BBUSY,
which the slot stream owns. This is the fact that makes run-granular
blitter work viable on exactly the software that needs it most. (The
1,015 reads a frame are the CPU's, R0487's bus trace; the ~10-per-blit
figure is 1,015 / 99 [D from M].)

**F-D4 [M, D].** *The blit's end clock is a function of the slot stream
alone.* The slot count is fixed at BLTSIZE (D5); the end instant, BBUSY's
clear and BLIT's presentation follow from which clocks the blitter obtained
— which the per-clock part computes without the data. A deferred blitter
therefore raises BLIT on time by construction; it only owes the *data* by
the flush rules.

**F-D5 [M].** *The Copper is cheap and immediate; it is the flush generator,
not a candidate.* 4–52 MOVEs a frame, all consumed within the clock.

**F-D6 [M].** *Paula audio is Class C with the smallest flush set and the
smallest deferrable mass.* Its coupling to the rest is a few register writes
a frame; its cost is mostly the countdown that stays per clock.

**F-D7 [I].** *The join latency, not the data, bounds cross-core execution.*
The measured 8-clock margin (≈ 2.3 µs of Amiga time, and of wall time at
real speed) is of the order of a core-to-core hand-off and cannot be
promised under it; every Class C candidate in
this release is therefore Class D — parallel when the margin allows, same-
core when it does not — and its value must be computed against the
same-core Class B form first, which R0446 showed carries most of the gain
(R0486 B1: the fill ¾, the deferral ¼).

## 5. What this establishes, and what it does not

Establishes [M]: the per-participant access rates, distances and register
frontiers on five real windows; the blitter's two densities; the beam
race's existence and size; the DMACONR frontier's rate and BZERO's
data-independence after the first non-zero word; the Copper's and the
audio's smallness. Establishes [D]: the blitter's slot-stream / per-slot
split and its flush set; the end clock's independence of the data.

Does not establish: any board figure (all host); the flush set's cost when
implemented (F, G); whether a run-granular blitter's exactness holds under
every blit shape (the instrument for that is R0484's per-step hash, to be
run when a design exists); the fills, minterms and line mode's per-pixel
sequence costs in isolation (the profile's symbols fold them); anything
about software outside the five windows — a demo that races the blitter
against the beam on purpose (a "blitter-to-screen" effect) would move the
minima toward F-D2's class, and the instrument would show it.

Handed to **Release E** (the HAL boundary: does the execution architecture
preserve the slot-stream / work split — the governor already owns the
field boundary and the display sink the line, R0485 E3), **F** (the graph:
the flush sets above are its edges), and **G** (the candidates: the
blitter's per-slot work, B with a D form; audio, C low value; nothing
else in the chipset).
