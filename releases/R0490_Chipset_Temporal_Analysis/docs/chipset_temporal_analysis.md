# Chipset temporal analysis — Agnus, the DMA grid, the Copper, the sprites, the blitter, Paula, the CIAs, and how they couple

**DTP Research Release D (R0490), revision 19 — 2026-09-23, FROZEN**
(revisions 1–17 failed their blind reviews on 7, 6, 5, 6, 5, 7, 3, 5, 6,
5, 2, 4, 3, 3, 1, 1 and 2 blocking findings; attempt 18, on revision 18,
returned PASS WITH CONDITIONS — two conditions and two minors, applied as
this revision; `docs/gate2_blind_review.md`. The instrument is revision
17's.) Model in force this
session: Fable (read from the session, not assumed; the Gate Model Policy's
default for a research release is the main session — recorded per rule 14).
Evidence classes as the brief defines them: **[M]** measured (run named), **[C]** read from the code at the cited line (R0485's own extra class, kept where R0485's rows are quoted),
**[D]** derived from the source at the line cited, **[I]** inferred from
evidence, **[E]** estimated, **[H]** hypothesis. Every host figure is a host
figure; nothing here was run on the board.

Reads: `R0485/docs/temporal_model_inventory.md` (the stage order, §3; the
per-participant inventory, §7; the cost shares, §6), `R0486/docs/
adr0054_generalisation.md` (properties P1–P5 of exact deferral), `R0487/
docs/mc68000_temporal_analysis.md` (the CPU side, Class A — its granted-cycle
table is §5 `:242`, its stolen-clock lower bound §5 `:259` and §7.1). This
release does not restate them; it measures what they left as [D] or [I] for the
chipset — **how far apart, in colour clocks, the participants actually
are** on real software — and classifies each participant on that evidence.
A citation pass over this revision was made before review (DTP-3): every
line number below was re-read on 2026-09-23 at HEAD.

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
That splits the blitter into two things: **the slot stream** (when it holds
the bus — immediate, Class A, and 2.7 of its 14.3 host points) and **the
work per slot** (the minterm, the shifts, the pointer walk — the other ~12
points, deferrable to the next observation on the measured software, Class
B established, with a flush set this release enumerates). The **Copper** is
confirmed as the machine's event generator and is cheap — 0–54 MOVEs a
frame, Workbench's 54 MOVEs and 6 WAITs agreeing with its lists read
statically from chip RAM; **bitplane DMA**'s data is already deferred
through Denise's log (R0446) and its claim is Class A; **Paula audio**'s
only output is a
sample every 64 clocks and its inputs change under ten times a frame —
Class B with a seven-item flush set whose measured items fire under twenty times a frame, but little deferrable
mass beyond the countdown R0481 already skips; **the CIAs, the disk, the
serial port** are cheap and coarse (Class B), and **the sprites** cheap and
immediate (Class A: each word flushes Denise). One race was measured
and is the kind of thing that decides designs: on the Workbench boot the
bitplane fetch read a word **8 colour clocks** after the blitter's
line-mode dot wrote it — a deferred blitter must flush on a bitplane fetch
into its pending destination, the same shape as Denise's flush-on-input
(P1). Whether any of the Class B work is also Class C or D (another core)
is not decided here: the bound that decides it is a join latency this
track has not measured (F-D7, [H]).

## 1. The instrument [M]

`releases/R0490_Chipset_Temporal_Analysis/tools/run_chipdep.c` (the
machine's public API and R0396's bus trace; **no `src/` change** —
`am_chipset.c` is compiled with its two storage accessors renamed by `-D`,
and the wrappers record each access before calling the real one; the CPU's
accesses come from `AM_BUS_TRACE_CYCLE` records drained per step). Events
are merged in machine-time order per step, DMA before the CPU at the same
clock (ADR-0015 D4's order). For every chip-RAM word it keeps the last
writer and the last reader with their clock, and on each access records
the distance to the other participant's last access — **RAW** (X wrote,
Y read next) and **WAR** (X read, Y wrote next; the table is read as "the
writer Y must not run early") — in buckets ≤1, ≤4, ≤16, ≤64, ≤227 (a
line), ≤2,270 (ten lines), ≤70,824 (a PAL frame), and beyond; it also records
the blitter's **self-RAW** (the blitter reading a word it wrote itself:
self-overlap or a dependent later blit). It counts every custom-register
write by the CPU (bus trace) and by the Copper — decoded from the Copper's
own fetches at `cop_pc`, the IR1/IR2 phase taken from `cop_state` recorded
at the fetch (FETCH1 reads IR1, FETCH2 reads IR2; `cop_tick` advances the
state after the read). *Revision 2 kept a private phase flag that started
on whatever word the window opened at; its Workbench decode was one word
out of phase for the whole window and reported 31 MOVEs to < $080 a frame
that do not exist — revision 3's decode of the KS screen window (54 MOVEs,
6 WAITs) was checked against the two Copper lists read statically from
chip RAM at COP1LC `$00420` and COP2LC `$100C8` at frame 3500: the first
list holds 20 MOVEs and 2 WAITs — 18 MOVEs, `WAIT $0C01`, `MOVE $08A`
(COPJMP2), then a `MOVE $1FE` and a `WAIT $FFFF` that never execute
because the COPJMP2 strobe restarts the fetch at COP2LC — so it
contributes 19 MOVEs and 1 WAIT; the second holds 35 MOVEs and 5 WAITs;
19 + 35 = 54 and 1 + 5 = 6, none below $080, and `$1FE` appears in no
capture.* A CDANG-blocked MOVE to < $080 would be counted as a MOVE and
reported separately. It counts every
custom-register read by the CPU, the Copper's MOVE/WAIT/SKIP, the
blitter's busy clocks, DMACONR reads by the blitter's state (`blt_busy`,
`blt_zero`), CPU writes to $040–$074 while the blitter is busy, the CPU's
ESYNC cycles, CIA accesses, and CPU byte accesses to chip RAM.

**Attribution and its limits, stated.** A DMA access is attributed to the
engine whose pointer register equals the address at the call (`bpl_pt[n]`,
`cop_pc`, `spr_pt[n]`, `aud_ptr[n]`, `dsk_pt`, and — only while `blt_busy`,
which BLTSIZE sets before the first fetch (`blt_start`, `:6775–6796`, the
set at `:6788`) —
`blt_pt[0..2]` for reads, `blt_d_addr` or line mode's `blt_pt[3]` for
writes). A bitplane pointer is a candidate only for a plane BPLCON0's BPU
field admits (`bplcon0 >> 12 & 7`; a plane above BPU is not fetched, and
its stale pointer was the main source of ambiguity in revisions 2–3 —
the blitter's A/B source on the heavy phase equalling the stale `bpl_pt`
of planes 3–5 on a two-plane display). An address still matching **two or
more** engines' pointers (one KS boot read matched three: its loser cells
sum to 29 against 28 resolutions) is resolved **at the step's end by pointer movement**:
the one candidate whose pointer moved off the address is the reader. That
rule has a stated bias — an engine that does not advance its pointer on a
fetch (line mode's C pointer moves only when the pixel leaves the word or
the line steps vertically, `am_chipset.c:7061–7107` — the horizontal case
at `:7061–7086`, the BLTCMOD step at `:7100–7106`; an A/B fetch under a
modulo that re-reads the word) is rejected against one that does — and it
decided 483 reads on 4-plane, **all to the blitter** (the stale loser a
`bpl_pt` for 441 of them and `cop_pc` for 42), and 28 on KS boot, all to
the bitplane (the instrument prints every resolution's winner and loser:
`blt/bpl=441 blt/cop=42` on 4-plane; `bpl/cop=4 bpl/spr=8 bpl/aud=5
bpl/blt=12` on KS boot). **Unresolved, counted, and taking part in the tables
as the reader "`amb`" (stamped on the word, in RAW and in WAR): heavy 0,
4-plane 0, intro 0, KS screen 0, KS boot 3 reads in 1,000 frames**
(`bpl/blt`, two of them with both pointers moved). The instrument logs
every sub-line event with its clock and address (87 in this window, all
printed): the three are at `$0C5B8`,
`$09458` and `$0E688`, each followed by the blitter's D write of the same
word (row `amb → blt`; the log names the write's kind): `$09458` and
`$0E688` **3 clocks** later through `blt_pt[3]` with BLTCON1 LINE set —
line mode's dot, C-fetch, IDLE, IDLE, D-write; `$0C5B8` **5 clocks** later
through `blt_d_addr` with LINE clear — an area blit writing D over a word
its C channel read (an in-place operation; five clocks because a slot in
between was not the blitter's). Each of the three writes is followed by
the bitplane's read of the same word **35, 8 and 11 clocks later** (rows
of `blt → bpl`); a bitplane fetches a given word once per line at most
(227 clocks apart, unless two planes share a pointer, which Workbench's do
not), so the earlier read of the same word was not the bitplane's — the
three unresolved reads were the blitter's own C fetches, and the display's
fetch came after the write: the beam race is the 8-clock RAW, not these. (Revision 1 attributed such reads to the
bitplane and reported a 3-clock WAR; revisions 2–3 dropped them, which hid
the stamp — attempt 2 B-5, attempt 3 B-4; revision 4 said "each 3 clocks"
and "all to the bitplane" — attempt 4 B-1, B-2.) The Copper decode takes every fetch at `cop_pc` that the
step's end did not resolve to ANOTHER engine (the 42 `cop/blt` reads on
4-plane that went to the blitter and the 4 `cop`-candidate reads on KS boot
that went to the bitplane are not decoded), and its
IR1/IR2 phase is the Copper's own state at the fetch; an ungated decode
gives the same MOVE/WAIT/SKIP counts in all five windows, so the gate
changes nothing here and is right by construction (KS screen's one
ambiguous read a frame, at vpos 12 outside the display window, is the
Copper's fetch at a `cop1lc` a stale `bpl_pt` equalled; the BPU rule now
removes it before resolution). **A third failure mode is undetectable by
construction: exactly one pointer matched and it was the wrong engine's.**
Two engines' fetch counts have an independent derivation and both
reconcile to the word: the Copper's chip-RAM reads are exactly 2 × (MOVE +
WAIT) in every window (10 / 34 / 2 / 120 / 118 against 5 / 17 / 1 / 60 /
59 instructions), and the bitplane's reads are the display's geometry
(KS screen 20,480 = 2 planes × 40 words × 256 lines of a hires Workbench;
heavy 12,144 = 2 planes × 22 words × 276 lines — from the demo's own
registers at frame 9300: DIWSTRT `$2281` / DIWSTOP `$36C1` give VSTART 34,
VSTOP 310 (V8 the complement of V7), 276 lines; DDFSTRT `$28` / DDFSTOP
`$D0` give (208 − 40) / 8 + 1 = 22 lores words; BPLCON0 `$2000`, two
planes). **The blitter — 38,102 of heavy's 50,809 DMA accesses — has no
such independent derivation**; its attribution rests on the pointer match
while busy and on the absence of unknowns, which is a weaker check, and
the headline blitter figures carry that caveat. Unknown (matching nothing): **0 reads, 0
writes** in every window. The busy measure is **step-granular**: the
clocks of steps that began and ended busy. The instrument counts
**accesses**, not obtained slots: an IDLE slot of the template
(`am_chipset.c:7259–7260`) holds the bus and touches no memory, so the slot
stream itself is not measured here (C-1 of the review; a limit). CPU byte
accesses to chip RAM are **counted and excluded from the distance tables**
(heavy 10,429 a window ≈ 10 a frame; 4-plane 20,739; intro 32,812; KS
screen 60; KS boot 7,229): a byte access stamps only half a word and a
RAW/WAR it produced against the other half would be spurious, so the
tables are exact at word granularity for word accesses and silent on
bytes — a byte-granular race, if one existed, would not be in them (a
limit; the counts say how much traffic that is). DMACONR reads are classified by
`blt_busy`/`blt_zero` **sampled at the end of the step** that made the
read — a step is one instruction, so a read made inside a step in which
`blt_busy` or `blt_zero` changed (a blit starting, ending, or clearing
BZERO) may be classified at the wrong end; the instrument counts those
reads: **48.0 a frame on heavy** (47,973 of 1,014,772), 0.4 on KS boot, 0
elsewhere.

Trace records dropped: 0 in every window; DMA event buffer overflow: 0.

Five windows, chosen for the phases the project already measures — the
same windows as R0484/R0485/R0487 where they exist, so that figures are
comparable across releases; every figure below carries its window and its
environment, which is what DTP-4 requires:

| window | software | frames | what it is |
|---|---|---|---|
| **heavy** | Capricorn One | 9250–10250 | the heaviest phase: lores, two planes (R0484 `gate0_profile.md` §2), four audio channels (its §3b), the blitter running |
| **4-plane** | Capricorn One | 7000–9000 | four planes, blitter and CPU both writing |
| **intro** | Capricorn One | 2236–2300 | the interlaced pictures (R0488's window 2236–2247 extended to 64 frames), no blitter |
| **KS screen** | Kickstart 1.3 + Wb13_1.adf | 3500–4500 | the Workbench screen, idle |
| **KS boot** | Kickstart 1.3 + Wb13_1.adf | 500–1500 | the boot: disk, blitter line mode and area, the CPU drawing |

Captures: `docs/chipdep_{demo_heavy,demo_4plane,demo_intro,ks_screen,ks_boot}.txt`
(revision 17's instrument, unchanged at revision 18 — the release document
and the README name each revision's additions; every bucket prints its raw
count, every
sub-line event is logged with its clock and kind — 87 on the boot window,
none elsewhere, the total printed regardless of the 4,096-line cap — and
the register categories are totalled exactly rather than summed from
rounded cells).

## 2. What was measured [M, host]

### 2.1 Chip-RAM accesses per frame, by participant

| window | cpu r/w (word accesses; bytes excluded) | bpl r | cop r | spr r | aud r | dsk w | blt r/w | blitter busy (step-granular) |
|---|---|---|---|---|---|---|---|---|
| heavy | 9,198 / 18 | 12,144 | 10 | 0 | 553 | 0 | 19,051 / 19,051 | **74.9 %** of clocks |
| 4-plane | 14,795 / 1,774 | 6,400 | 34 | 0 | 295 | 0 | 14,113 / 9,880 | 48.1 % |
| intro | 18,193 / 7 | 22,400 | 2 | 0 | 494 | 0 | 0 / 0 | 0 |
| KS screen | 16 / 1 | 20,480 | 120 | 78 | 0 | 0 | 0 / 0 | 0 |
| KS boot | 427 / 19 | 19,943 | 118 | 76 | 0 | 290 | 359 / 504 | 2.9 % |

(A PAL frame is 70,824 clocks.) On the heavy phase the DMA engines make
50,809 chip-RAM accesses a frame (blitter 38,102, bitplane 12,144, audio
553, Copper 10) and the CPU is granted 11,588 cycles on top (this
release's own bus-trace count; R0487 §5's table, `:242`, gives the same
workload as one grant per 6.11 clocks, 70,824 / 6.11 ≈ 11,592): 62,397
accesses and cycles in 70,824 clocks, **88 % — the bus is close to
saturation [I: accesses, not obtained slots, are what the instrument
counts; the IDLE slots of the blitter's template hold the bus too, so the
true occupancy is higher and unmeasured here]**, which is why the CPU's
cycles cost it at least 26.8 % stolen clocks (R0487 §5 `:259` — a lower
bound, its counter runs only while a CPU access is pending).

### 2.2 Distances between participants — the RAW / WAR tables

**RAW: X wrote a word, Y read it next.** Per frame, with the minimum
distance in colour clocks (rows with fewer than 0.05 events a frame
omitted except the `amb → blt` residue, kept because §1 discusses it; the
captures carry them all):

| window | pair | per frame | min | ≤ 1 line | ≤ 10 lines | ≤ frame | > frame |
|---|---|---|---|---|---|---|---|
| heavy | **blt → bpl** | 11,161 | **36,756** | 0 | 0 | 54 | 11,107 |
| 4-plane | cpu → blt | 3,255 | 2,897 | 0 | 0 | 1,440 | 1,816 |
| 4-plane | blt → bpl | 6,390 | 101,002 | 0 | 0 | 0 | 6,390 |
| KS boot | **blt → bpl** | 19,929 | **8** | 14 events in 1,000 frames (3 at ≤ 16, 2 at ≤ 64, 9 at ≤ 227) | 2.8 | 49 | 19,877 |
| KS boot | blt → cpu | 304 | 812 | 0 | 4.1 | 296 | 4 |
| KS boot | cpu → spr | 35 | 20,289 | 0 | 0 | <0.05 (8 events) | 35 |
| KS boot | cpu → blt | 3.7 | 1,224 | 0 | 2.1 | 1.6 | 0 |
| KS boot | cpu → bpl | 0.2 | 1,170 | 0 | <0.05 | <0.05 | 0.2 |
| KS boot | cpu → cop | 82 | 16,569 | 0 | 0 | 0.1 | 82 |
| KS boot | dsk → blt / dsk → cpu | 236 / 25 | 110,905 / 177,109 | 0 | 0 | 0 | all |
| intro, KS screen | — | **no cross-participant RAW at all** (word accesses; the intro's 513 CPU byte accesses a frame are excluded, §1) | | | | | |

**WAR: X read a word, Y wrote it next** — the writer Y cannot run *early*
(a deferral runs late, so these rows bound a run-ahead, not a run-behind):

| window | pair (reader → writer) | per frame | min | ≤ 64 | ≤ 10 lines | ≤ frame | > frame |
|---|---|---|---|---|---|---|---|
| heavy | bpl → blt | 16,518 | **53,793** | 0 | 0 | 16,465 | 54 |
| 4-plane | bpl → blt | 1,411 | 60,916 | 0 | 0 | 227 | 1,185 |
| 4-plane | **blt → cpu** | 1,626 | 120,931 | 0 | 0 | 0 | 1,626 |
| KS boot | **cpu → blt** | 49 | **19** | 0.1 (70 events) | 1.2 | 35 | 12.5 |
| KS boot | blt → cpu | 0.2 | 1,491 | 0 | <0.05 | 0.1 | 0.1 |
| KS boot | **cpu → dsk** | 179 | 90,868 | 0 | 0 | 0 | 179 |
| KS boot | blt → dsk | 88 | 30,289 | 0 | 0 | 0.4 | 88 |
| KS boot | bpl → blt | 0.5 | 1,952,316 | 0 | 0 | 0 | 0.5 |
| KS boot | bpl → cpu | 0.1 | 38,231 | 0 | 0 | <0.05 | 0.1 |
| KS boot | cop → cpu | 0.1 | 1,852 | 0 | <0.05 (1 event) | <0.05 | 0 |
| KS boot | **amb → blt** (the 3 unresolved reads: the blitter's own C fetches, §1) | 3 events in 1,000 frames | **3** | all 3 (3, 3, 5 clocks) | 0 | 0 | 0 |

**Self-RAW (the blitter reading a word it wrote itself):** heavy 18,977 a
frame, min 30,382 (each blit reads the previous frame's output of the same
buffer); 4-plane 10,849 a frame, min **146**, 5.7 a frame within a line —
a dependent later blit or a self-overlapping one, the instrument cannot
tell which; KS boot 116 a frame, min 2,559.

Three readings of these tables matter for everything below. **(i) The
data couplings between the chipset's engines and the CPU are coarse on
real software**: two windows have no cross-participant RAW at all (at
word granularity — the intro's CPU chip-RAM WRITES are mostly bytes, 268 a
frame against 7 words, which the tables exclude, §1, so its absence of
`cpu → X` rows says nothing about the CPU as a writer there; its reads are
mostly words, 18,193 against 244 bytes a frame); of the
three that do, the nearest distance is half a frame on the phase that
costs the most (heavy, 36,756), 2,897 clocks (12.8 lines) on 4-plane — where
the CPU fills buffers the blitter copies inside the same frame, 1,440 such
words a frame — and 8 clocks on KS boot. **(ii) Another participant
overwriting what the blitter has read — the case that bounds a blitter
run's *input* capture — is rare and far:** WAR blt → cpu min 120,931 on
4-plane (1,626 words a frame, all more than a frame later); on KS boot
blt → cpu min 1,491 (0.2 a frame) and **blt → dsk min 30,289 (88 a frame —
the disk refilling a track buffer the blitter had read from)**; none on
heavy. *(Revision 1 read the WAR table
backwards and cited "cpu → blt 19" for this; that row is the CPU reading a
word the blitter then overwrites 19 clocks later — a bound on the blitter
running early, which a deferral never does.)* **(iii) The exceptions are
races on the beam**, measured, not supposed: a line-mode dot read by the
bitplane fetch 8 clocks after it was written (KS boot; the Workbench
drawing a line just ahead of the beam: a `blt_pt[3]` write at `$09458`),
**14 events in 1,000 frames — and all 14, with the 3 `amb → blt` reads,
inside ONE frame** (clocks 37,560,845–37,590,055 of the run, a span of
29,210 clocks ≈ 0.4 frame, about frame 530 — the boot drawing a window
while the beam is inside it). The per-frame average, 0.014, understates
the burst by three orders of magnitude; a flush path is sized for the
burst. Any deferral of the
blitter must carry a rule for it; the rule is the one Denise already has
(R0486 P1: flush or log on input).

### 2.3 The register-path frontier per frame

Category totals as the instrument prints them exactly (its "EXACT category
totals" line — not sums of the rounded per-offset cells; "blitter"
$040–$074, "audio" $0A0–$0DF, "COLOR" $180–$1BF, "BPLPT" $0E0–$0F6, "INT/DMA"
$096–$09E), rounded here to the nearest unit:

| window | CPU register writes | Copper MOVEs (of which to < $080, CDANG-gated) | CPU register reads |
|---|---|---|---|
| heavy | **615** — blitter 600 (99.08 blits × 6 registers {BLTCON0, BLTAPTH/L, BLTDPTH/L, BLTSIZE} = 594.5, the rest 5.3 BLTCON1/AFWM/ALWM/AMOD/DMOD once a frame), audio 9, COLOR 2, INT/DMA 2, COP1LC 2 | 4 — BPL1/2PTH/L; 1 WAIT | **DMACONR 1,015**, VPOSR/VHPOSR 649 |
| 4-plane | 69 (68.7) — blitter 44, audio 9, COLOR 7, INT/DMA 8 (INTREQ $09C 7.2), COP1LC 1 | 14 — BPLPT 8, BPL1MOD/BPL2MOD 6; 3 WAIT | VPOSR/VHPOSR 613, INTREQR 6.7 |
| intro | 18 (18.1) — audio 8 (8.3), BPLPT 8, INT/DMA 2 | 0; 1 WAIT | VPOSR 1 |
| KS screen | 13 — INTENA $09A 8.6, INTREQ 1, POTGO 1, COP2LCH/L 2 | **54** — COLOR 21, sprite pointers 16, BPLPT 5, BPLCON0/1/2, DIWSTRT/STOP, DDFSTRT/STOP, BPL1/2MOD 11, COPJMP2 1; 6 WAIT; **none below $080** | 5 (VHPOSR, JOY0DAT, POTGOR, INTENAR, INTREQR, 1 each) |
| KS boot | 46 (46.5) — blitter 10, INTENA 30, INTREQ 3, POTGO 1, COP2LC 2, DSKLEN 0.2 | 53 (53.1; from frame 560 the same two lists as KS screen; at frame 520, inside the window, COP2LC is `$00276`, a zero-filled region that decodes as consecutive `MOVE $000,$0000` — the 27 sub-$080 MOVEs the instrument prints, all to $000, are the boot's first frames running that list before Intuition's takes over; read statically at frames 520 and 560 by §1's method); 6 WAIT | DMACONR 30, INTENAR/INTREQR 2.3 each, VHPOSR/JOY0DAT/POTGOR 1 each, BLTCON0/1 < 0.05 (a CPU read of a register outside `am_chipset_custom_read`'s readable set, `:1070`, which returns the window's placeholder, `$0000` (ADR-0036 D2, C-BL10) — the reads exist, they observe nothing of the blitter) |

Register-path crossings a frame (CPU writes + Copper MOVEs at or above
$080, exact): heavy **619** (618.75), 4-plane **83** (82.72), intro 18
(18.12), KS screen **67** (66.57), KS boot **100** (99.51); the only Copper
MOVEs below $080 in any window are KS boot's 0.03 a frame.

CPU ESYNC cycles per frame: heavy 2.5, 4-plane 8.2, intro 2.5, KS screen
11.8, KS boot 21.2 (CIA-A + CIA-B accesses: 1.0 / 1.0 / 1.0 / 10.8 / 18.9).

### 2.4 The blitter's two observation registers and its live inputs

DMACONR reads a frame by the blitter's state at the step's end — heavy:
**48 while busy with BZERO still 1, 848 while busy with BZERO 0, 118
idle**; KS boot: 23 / 3 / 3.4; none elsewhere (the reads made inside a
step that changed `blt_busy` or `blt_zero`, which the classification can
place at the wrong end, are **48.0 a frame on heavy** and 0.4 on KS boot;
the instrument prints which column they landed in and which flag moved
— on heavy **none in BZERO = 1, 5.2 a frame in BZERO = 0, 42.8 a frame in
idle; and the joint column × flag table: the 5.2 in BZERO = 0 are all
`blt_zero`-only steps, the 42.8 in idle are `blt_busy`-only (42.8) or both
flags (0.04), none of the `blt_zero`-only reads landed idle** — so the
BZERO = 1 column can only gain (48.2–96.2); a `blt_zero`-only step is busy
at both ends by construction (`blt_zero` moves only while a blit runs), so
the idle column can only lose (75.6–118.4); and the BZERO = 0 column can do
both (843–891); on KS boot all 0.4 landed in idle, all `blt_busy`-only). Writes to a blitter register ($040–$074) while a blit is in
progress: **by the CPU, inside a step busy at both ends, 0.00 a frame in
every window; by the Copper, 0.00 a frame in every window — the Copper
writes no blitter register at all in the five windows** (its MOVE targets
are listed in §2.3).

## 3. The participants — the brief's matrix, on the evidence

The brief's three kinds of constraint (§8, "this distinction is
mandatory") are **historical** — the Amiga's own behaviour: the slot grid,
the write path's same-clock visibility, BZERO's semantics; **Aminds-
architectural** — the model's rendering of it: the thirteen-stage tick
order, the one in-tick derivation point, the register file as a shared
structure with no latency, the flush-or-log discipline; and **execution**
— the host's or the board's cost. The systematic classification of every
constraint is Release E's (the track's plan, §4, letter E); this release
marks the kind of each verdict it makes below — a "Deferrability: none" is
tagged *(historical)* when the observation it protects is the Amiga's and
*(architectural)* when it is the model's rendering of one; a "nothing
worth it" is *(execution)*, a cost verdict. Fields, per
the brief's subsystem matrix: owner (who advances it) ·
inputs · outputs · **observation point** (where a result is first seen) ·
**slack** (clocks between production and first possible observation) ·
**dependency density** (couplings per frame on the measured software) ·
deferrability · parallelizability · synchronisation requirement ·
worst-case risk · **class** (A immediate causal / B deferrable same-core /
C deferrable and parallelizable / D conditionally parallelizable / E
rejected). One class per participant; where a further class is a
hypothesis for G/H, it is marked [H] and is not the classification.

### 3.1 Agnus — beam counters, the DMA grid, arbitration

Owner: `am_timing_tick` per colour clock (R0485 E1). Inputs: its own
counters, LACE. Outputs: `hpos`/`vpos`/`frame`, the slot parity, the
claims and `dma_slot_taken`. Observation: **every participant of the same
clock** (R0485 §3 stages a, h–l; the CPU's grant test). Slack: **zero**
[D]. Density: every clock. Deferrability: none — it *is* time
*(historical: the beam and the slot grid are Agnus's)*.
Parallelizability: none *(historical: there is one beam)*. Synchronisation
requirement: it is the
synchronisation — every other participant's clock is read from it.
**Class A.** Worst-case risk of touching it: the whole machine's
determinism. This is
the brief's §4 "master clock" and nothing in this release proposes to move
it; every deferral below keeps its slot accounting *here* and defers only
the work the slot pays for.

### 3.2 Bitplane DMA

Owner: the grid inside the DDF window (`bpl_tick`, stage h). Inputs:
DMACON, BPLCON0, DDF/DIW, BPLxPT, chip RAM. Outputs: the claim (same clock,
to the Copper, the sprites, the CPU's grant), BPLxDAT into Denise's log
(R0446, already deferred), the pointer. Observation: the claim **same
clock**; the data at Denise's flush; the pointer at a CPU read (never in
the five windows). Slack: zero for the claim, the flush for the data [D].
Density: 6,400–22,400 fetches a frame [M]; its *inputs* from other
participants are coarse (blt → bpl min 36,756 / 101,002 in the demo; cpu →
bpl 1,170 at 0.2 a frame on KS boot, none in the demo windows) with the
measured 8-clock exception on KS boot. Deferrability: **the claim is not deferrable** (it
decides who else gets the clock — *historical*, the DMA priority of the
slot grid); the fetch's *value* is already deferred
through the landing log *(architectural, R0446)*. Parallelizability: nothing beyond R0446's deferral *(execution: the fetch
itself is one RAM read per slot)*; the bitplane group is 11.2 host points [M, R0485 §6 /
`host_profile_after_r0484.md`], of which `bpl_tick` is 6.8 and the window
arithmetic `bpl_vertical_open` 2.4 and `bpl_ddf_window` 1.9 — three
self-time symbols, not parts of one another. **Class A for the claim; the
data path is already Class B by R0446** and there is nothing left of it to
move. Synchronisation requirement: none beyond the claim's own clock; the
data path's is Denise's flush (R0446). Risk: none new.

### 3.3 The Copper

Owner: its instruction stream and the beam (`cop_tick`, stage i). Inputs:
chip RAM at `cop_pc`, `vpos`/`hpos`, BBUSY, `bpl_claimed`. Outputs:
**register writes to anything** through the write path, `cop_claimed`.
Observation: a later stage of the same clock, or the CPU's next read.
Slack: **zero to one clock** [D, R0485 7.6]. Density [M]: 0–54 MOVEs and
1–6 WAITs a frame — on every window the Copper is the cheapest active
participant (2.0 host points, R0485 §6); Workbench's two lists (read
statically, §1) set the palette, the sprite and bitplane pointers, the
display window and the modulos once a frame and wait six times (one in
the first list, five in the second, the terminal WAIT included). Deferrability:
none (a MOVE is an event any participant may consume in the same clock —
*historical*: the Copper writes the register the beam is at); none needed. Parallelizability: none *(historical: one Copper, one
instruction stream on the beam)*. Synchronisation requirement: none
— it runs on the clock; it is what the others synchronise TO. **Class A — and the reason it is
Class A is the point**: the Copper is the machine's *event generator*.
Every deferred participant's flush set includes "a Copper MOVE to one of
my inputs", and the measurement says how often that fires: on the heavy
phase four times a frame (BPL pointers), on Workbench 54 times (the
palette, pointers, sprites, window, modulos). Risk: none — it stays where
it is.

### 3.4 Sprite DMA

Owner: the grid against SPRxPOS/CTL (`spr_tick`, stage j). Inputs: DMACON,
SPRxPT, `vpos`, `bpl_claimed` of the same clock, chip RAM (R0485 7.7).
Outputs: SPRxPOS/CTL/DATA/DATB through the write path — **each word flushes
Denise's pending run immediately** — and the pointer advance. Observation:
Denise, immediately (the write is the flush); the pointer at a CPU read.
Slack: immediate, zero [D]. Density [M]: 0 in the demo windows (sprites
off), 76–78 fetches a frame on Workbench (the pointer); cpu → spr RAW min
20,289 on KS boot (the pointer image written frames before it is
fetched). Deferrability: none — its output is an event Denise consumes in
the clock *(historical)*. Parallelizability: none *(execution: 1.1 points)*. Synchronisation requirement: none
beyond the clock. Cost 1.1 host points. **Class A** (its output is an
immediate event); nothing to gain. Risk: none.

### 3.5 The blitter — the participant this release is about

**Owner.** BLTSIZE starts it; then **the slot stream**: one step per
obtained slot, every step holding the bus (ADR-0036 D5), the slot obtained
by the engine order of the clock (D6, `blt_tick` last), and yielded to the
CPU after three denials when BLTPRI = 0 (D7; the mechanism at
`am_chipset.c:7395–7422` — the denial count, the release and the yield —
its rationale in the comment `:7316–7345`).

**Inputs.** BLTCONx, the pointers, modulos, masks, the size — **live
registers, read at every word**: `blt_build_sequence` (`:6690–6732`, rebuilt
per word at `:7299` and per line pixel at `:7227`) reads `blt_con0` when it
builds each word's slot sequence and `blt_area_word` (`:6829` ff.) reads
`blt_con0`, `blt_con1`, the masks and the width; ADR-0036 D2 makes $040–$074
live write registers. Per clock: `dma_slot_taken`,
BLTPRI, the CPU's denial count, the BLTEN/DMAEN gate (C-BL12 / D5, the
code's own note 4 at `:7339–7349`: a closed gate pauses the blit and
resumes it; D7's R-4 adds that the monitor keeps running above it). Per step: chip
RAM at A/B/C. *(Revision 1 said "fixed at BLTSIZE"; the source says
otherwise — attempt 1 B-3. What IS measured: writes to $040–$074 while a
blit is in progress — by the CPU in a step busy at both ends, and by the
Copper at all — **0.00 a frame in all five windows** [M, §2.4]; the CPU
measure's blind spot is the step in which a blit ENDS (busy at its start,
idle at its end) and the step in which it STARTS (the BLTSIZE step: a
write to $040–$074 after BLTSIZE inside the same instruction, a MOVEM
across the block for instance, would be mid-blit and unobserved) — two
steps a blit, ≈ 198 a frame on heavy; the Copper measure samples
`blt_busy` at the step's end too (the decode runs after the step) but is
gated on that alone, so it is blind on the ENDING step only (one a blit)
and would over-count, not miss, on the starting step — and §2.3's exact
totals show the Copper writes NO register in $040–$074 in any window, so
its gap is empty. On this software no blit's inputs move
under it, to that bound. The design consequence is
that a mid-blit register write is a flush event, not that it cannot
happen.)*

**Outputs.** Chip RAM at D (area) or `blt_pt[3]` (line mode's dot); BBUSY
and BZERO (read through DMACONR, D8); INTREQ BLIT at the end instant,
**presented in the same clock** (D8; `blt_finish`, `:7141–7146`); the
Copper's WAIT/SKIP release through BFD at the next clock (D8).

**Observation points and slack [D, M].**
- **RAM written at D → another reader.** Measured minimum: **36,756 clocks
  on the heavy phase, 101,002 on 4-plane** (the display reading the
  previous frame's buffer), **8 clocks on KS boot** (a line-mode dot ahead
  of the beam), 812 to the CPU on KS boot. Rate: 6,390–19,929 a frame, all
  but a handful more than a frame away.
- **RAM read at A/B/C ← another writer.** The blitter's *inputs* from
  others: cpu → blt RAW min 2,897 (4-plane, 3,255 a frame — the CPU fills
  a buffer the blitter copies), 1,224 on KS boot. A writer overwriting what
  the blitter has read (WAR blt → X): min 120,931 (4-plane, 1,626 a
  frame), 1,491 (KS boot, blt → cpu 0.2 a frame) and 30,289 (KS boot,
  blt → dsk 88 a frame), none on heavy.
- **BBUSY / BZERO.** DMACONR reads: **1,015 a frame on the heavy phase**
  (99 blits: ~10 a blit [D from M]), of which **48 while BZERO is still 1**,
  848 while it has cleared, 118 idle [M, step-end sampled; the 48.0 a frame
  of transition-step reads landed 0 / 5.2 / 42.8 in those columns, so the
  intervals are 48–96, 843–891 and 76–118, §2.4]; 30 on
  KS boot — 1,144 BLTSIZE writes and 26,334 busy reads in the window:
  **≈ 23 reads a blit**, a tighter poll than the demo's, 23,328 of them
  while BZERO is still 1 (the boot's blits are short and mostly
  zero-clearing, so BZERO stays 1 longer). Slack one clock [D].
- **BLIT interrupt.** One clock to the IPL, the CPU at its next boundary
  [D]. INTREQR reads: 6.7 a frame on 4-plane, 2.3 on KS boot.
- **The Copper's BFD gate.** The next clock [D]; WAITs are 1–6 a frame.
- **Register writes while busy.** 0.00 a frame, CPU and Copper [M, §2.4];
  the 99 × 6 blitter register writes a frame on the heavy phase are the
  *set-ups* (BLTCON0, the A and D pointers, then BLTSIZE, per blit).

**Dependency density.** Two densities, and they differ by orders of
magnitude. **Data, sub-frame, all pairs and both directions summed
(RAW + WAR ≤ frame buckets, raw counts over 1,000 frames):** heavy
53,608 + 16,464,536 = **16,518.1 a frame** —
nearly all of it the display reading a buffer the blitter rewrites next
frame (WAR bpl → blt, ≥ 53,793 clocks away); 4-plane 1,440 + 227 = 1,667
(≥ 2,897 away); KS boot ≈ 400 (RAW blt → cpu 300, blt → bpl 52, cpu → blt
3.7; WAR cpu → blt 36, the rest under 1), of which **87 events in 1,000
frames inside a line** (the instrument's own total): 14 RAW blt → bpl and
3 amb → blt, all in one frame (§2.2), and **70 WAR cpu → blt at 19–26
clocks** — the CPU reading a word the blitter then overwrites, at `$02060`
(40 of them) and ten more addresses on a $440 stride up to `$04AE0`,
spread across 99 % of the window (a structure the boot polls and the
blitter fills) — which bound a blitter running EARLY and are no constraint
on a deferral. **Timing:** every CPU-eligible slot while the CPU is requesting
the bus and BLTPRI = 0 — on the heavy phase the CPU is requesting for at least a quarter of the clocks
(a DMACONR poll loop, 11,588 granted cycles a frame by this release's
count, and a CPU access pending on at least 26.8 % of the phase's clocks —
the stolen-clock lower bound, R0487 §5; request occupancy itself is not
measured) and BLTPRI is 0 in every
busy step (the instrument counts busy steps with BLTPRI set: **0 of
2,838,934** on heavy, 0 in every window [M] — the measure samples busy
steps, not every clock) — so the blitter's progress and
the CPU's timing are coupled **clock by clock for three quarters of the
frame** [M].

**Deferrability — the split.** The per-clock part of `blt_tick` (2.7 host
points [M, R0485 §6]) decides *whether this clock is a blitter slot*: the
gate, the denial count, `dma_slot_taken`, the claim. That part is Class A
and stays: it is what makes the CPU's cycle land where it lands. **The end
instant follows from the slot stream alone as long as no input moves under
the blit**: the slot count is a function of BLTCON0/1 and the size at each
word (D5's template; `blt_build_sequence`), so with the registers unchanged
since BLTSIZE — the measured case — BBUSY's clear and BLIT's presentation
are known from which clocks the blitter obtained, without the data [D];
a mid-blit register write is the event that breaks this, and it is in the
flush set. The per-slot part — `blt_area_word` 7.1, `blt_step` 2.2,
`blt_minterm` 2.0, the line pixel — computes *what the slot transfers*,
and nothing observes that until: a read of D's words by another
participant (RAM), a DMACONR read while BZERO could still be 1 (BZERO is
set at BLTSIZE and cleared by the first non-zero destination word, D3 step
7 / D8; once cleared it stays cleared for the blit — so a DMACONR read
after that observes only BBUSY, which the slot stream owns), or the blit's
end (the last D write must be in RAM before the first read of it). That is
R0486's P1 (exactness by flush-or-log-on-input) and P3 (a known extent
enables run-granular work): **the blitter's work can be batched per
obtained-slot run — from one observation to the next — with the slot
stream still per clock.**

**Flush set, enumerated [D]:** (1) any chip-RAM read by another participant
of a word inside the pending D range — the bitplane fetch (measured 8
clocks on KS boot), the CPU, the Copper, the sprites, audio, disk — the run is materialised
**to the reader's clock and not beyond** (a word written past it would
hand the reader a future value; the smallest measured margin of this item
is the 8-clock RAW; the three unresolved reads of §1 are the blitter's own
C fetches and belong to no cross-participant item);
(2) any
write by another participant into the pending A/B/C source range or the D
range — the run materialised **to the writer's clock and not beyond**, as
in item 1: a source slot after the write must see the new word (the
source half — measured as WAR blt → X: min 120,931 / 1,491, none on heavy),
and a D write of the run that the reference machine landed BEFORE the
foreign write must not land after it (the destination half — a write-after-
write pair the instrument does not record: it keeps last writer and last
reader per word and reports RAW and WAR only; its rate is unmeasured, §5); (3) every DMACONR read of a blit until one finds BZERO = 0 — a deferred
blitter cannot know that BZERO has cleared without having done the
per-slot work that clears it (`:6925`, `:7016`, the fill output itself; no
cheaper test exists), so it flushes at each read until a flush finds BZERO
0, after which the blit's remaining reads observe only BBUSY; the rate is
therefore the reads made while BZERO was still 1 plus one per blit that is
read at all after BZERO clears. The reads while BZERO = 1 are 48.2 a frame
by the step-end classification; the instrument counts the reads made
inside a step that changed `blt_busy` or `blt_zero` — the reads it can
detect as misplaceable (a step in which a flag changed and changed back
compares equal at both ends and is not counted — and such steps are
common: the instrument counts **67,067 of heavy's 99,084 BLTSIZE steps in
which BZERO was set by BLTSIZE and cleared by the first non-zero word
inside the same step**, which the endpoint comparison classifies as
"only `blt_busy` changed"; and the 39 reads in steps where "both flags
moved" are all binned IDLE by the joint table — `blt_busy` 0 at the step's
end — so they are blit ENDS in which BZERO moved and the blit finished
inside the same step: two transitions in one step, the case the count
exists to show. The table prints the column, not BZERO's direction; the
reading "the first non-zero word cleared it" excludes two alternatives:
BZERO set 0 → 1 would need a blit that started AND finished in the step
(heavy's blits average 192 D words over ≈ 28.7 busy steps, so none can),
and a chipset reset inside the step clears both flags (`:877–878`) but no
reset path is exercised in the window) — **48.0 a
frame on
heavy** (47,973 of 1,014,772; 0.4 on KS boot), none of them binned as
BZERO = 1, so the true BZERO = 1 count lies between 48.2 and 96.2 a frame,
and item (3)'s rate is **at most ≈ 195 a frame** (96.2 + 99.1 blits) against
the 1,015 reads the software makes: **up to one in five** of the demo's
DMACONR reads would flush a deferred blitter, the rest observe BBUSY
only;
(4) the end instant, before BLIT is presented, so that a handler reading
the result finds it; (5) any write to a blitter register while busy, by
the CPU or the Copper (0.00 measured), a BLTSIZE write included: BLTSIZE
while busy is a **restart** (`blt_start`, `:6775–6796`, C-BL6 — the word and
row counters, `blt_a_old`/`blt_b_old`, the pending D, the line dot flag and
the denial count zeroed, BBUSY and BZERO set, in line mode `blt_a_hold`
re-derived from BLTADAT, the sequence rebuilt), so the pending blit's
REMAINING steps are discarded — but
everything its obtained slots did up to the restart clock is state the
reference machine keeps: the D words already written are in chip RAM, and
**the pointers are where the last step left them — `blt_start` never
touches `blt_pt[0..3]`** (`:6775–6796`; the restarted blit resumes from
them), and so are `blt_b_hold` (consumed by the restarted blit when USEB
is clear, `:6872–6873`) and `blt_fill_carry`, which `blt_start` leaves as
the run left them — all covered by materialising the run. So the exact rule is **materialise the run to the restart clock and
suppress the one write `blt_start` suppresses**: in AREA mode the
destination pipeline is one word deep — `blt_area_word` latches the
computed word into `blt_d_hold`/`blt_d_addr`, sets `blt_d_pending`
(`:6934–6938`) AND advances the pointers in the same call (`:6946–6956`),
while the chip-RAM write happens in a LATER D slot (`:7252–7254`) — and
`blt_start` zeroes `blt_d_pending` (`:6786`) without touching the pointers,
so on the reference machine the latched word never reaches chip RAM
(ADR-0036 D2: *"a fresh pipeline"*) but its pointer advance stands. (Three
kinds of busy step end with nothing latched, and the instrument counts
each: a **line-mode** step; a **source-less** area blit — USED without
USEA/B/C, `datapath_at_d`, `:7184`, `:7193` — which computes its word
inside the D slot that writes it, `:7249–7254`; and a **sourced blit whose
D slot is not the cycle's last** — `blt_build_sequence` pads the cycle to
2 + USEB + (USEC ∧ USED) slots, `:6720–6728`, so C+D is "C D IDLE", B+D
"B D IDLE", B+C+D "B C D IDLE", and between the D slot's write and the
next cycle's compute one slot passes with `blt_d_pending` = 0. On 4-plane
all 530,335 unlatched step ends are the source-less kind; on the boot,
of 399,059, **320,095 are the padded-cycle kind, 77,867 source-less and
1,097 line mode** — the boot's blits are mostly sourced, not fills.) A
deferred run therefore does all the per-slot work to the restart clock
(pointers included) and drops only the latched word's write — "up to the
last completed D slot" alone, as revisions 11–12 had it, would leave the
restarted blit's pointers one word behind the reference machine's. In LINE
mode there is no latched word: the dot is written to storage directly
through `blt_pt[3]` in its own D slot (`:7025`), and the line path never
calls `blt_area_word` (`:7210–7232`), so there is nothing to suppress.
Measured [M, `busy_steps … with a D word latched` in the captures]: on the
heavy phase **every** busy step ends with a word latched (2,838,934 of
2,838,934), on 4-plane 80.5 % (2,194,525 of 2,724,860), on KS boot 61.9 %
(648,588 of 1,047,647), and of its 1,097 line-mode busy steps **0** end
latched (the joint count is printed) — the suppressed word is the common
case, not the exception; (6) the BLTEN/DMAEN gate closing mid-blit (C-BL12, `:7339–7349`), which pauses
the slot stream and therefore the run's extent — its rate is bounded by
the DMACON writes made while a blit is in progress, which the instrument
counts without reading the value written: heavy 89 in 1,000 frames, 4-plane
895 in 2,000, none elsewhere (CPU, step busy at both ends; the Copper
writes DMACON in no window) — an upper bound on the gate closing, since a
DMACON write need not touch BLTEN or DMAEN; (7) **the run's own
self-overlap**: a later A/B/C fetch of a word the run's own earlier D step
wrote must see it (the ordinary scroll; self-RAW min 146 on 4-plane) — a
same-core run satisfies this by executing in order, a cross-core one by
treating the run as one unit; **(8) chipset reset** (`am_chipset_reset`,
`:865–883`: `blt_busy` and `blt_zero` cleared with the counters and the
sequence, `:877–878`; reached from the machine reset and the CPU's RESET
instruction, `am_machine.c:163`, `:504`) — no reset path touches chip RAM
(`am_memory_reset`, `am_memory.c:886–903`, sets the overlay and nothing
else), so the D words already written by the obtained slots survive the
reset on the reference machine — except, in area mode, the one word
latched in the destination pipeline, which `am_chipset_reset` zeroes with
its address and its pending flag (`:861–862`, `:867`) before it ever
reaches RAM (line mode latches nothing, item 5): the pending run is
**materialised to the reset clock with the latched word's write
suppressed** — and since the reset also zeroes the pointers, BLTCONx and
the modulos (`:346–1005`), nothing else of the run survives — R0486 P4
("reset drops the history")
applies to the blitter's *history* (its counters, sequence and pending D),
not to chip RAM, which P4's own second clause makes the condition
("the reset's zeroing of what dropped clocks would have written is what
makes the drop equivalent" — nothing zeroes chip RAM here). *(Revision 9
said "discarded, not materialised"; revision 10 said "up to the reset
clock", one word too many — attempts 9 and 10.)* A Copper
WAIT/SKIP with BFD clear does NOT flush — it reads BBUSY, which the slot
stream owns. The set's completeness is a derivation from the code's
observers and mutators [D], not a measurement; attempts 3–8 of the review
each tried to break it and added items 6, 7 and 8. A CPU read of a blitter
register cannot leak deferred state: `am_chipset_custom_read` (`:1070`)
enumerates the readable set and $040–$074 is not in it — DMACONR is the
blitter's only observation register.

**Parallelizability.** Given the split, the per-slot work of a run is a
pure function of (the registers, unchanged during the run by flush item
5; the source words at the clocks of their slots, captured or flushed by
item 2; the run's own earlier writes, item 7; the sequence of obtained
slots). It is independent of the CPU's instruction stream and of Denise
between flushes, so **it is Class B on the evidence** *(the constraints
that bind it are historical — BZERO's semantics, the slot stream's
visibility through DMACONR, the beam race — and its deferrability is an
architectural rendering, the flush-or-log discipline)* — run-granular,
same-core, exact under the flush set — and worth about 11–12 of the blitter's 14.3
host points on the heavy phase [M: the named per-slot symbols sum to 11.3
— `blt_area_word` 7.1, `blt_step` 2.2, `blt_minterm` 2.0 — and 14.3 − 2.7 =
11.6 counting the group's smaller `blt_*` symbols; the table has no fold]: the largest deferrable mass in the
machine after Denise's fill, which R0446 already took. Whether the same
work can also run on another core (Class C, or D under a margin rule) is
**[H]**: it turns on a join latency this track has not measured (F-D7) and
on the flush set's cost when implemented (F, G).

**Synchronisation requirement.** The slot stream is per clock on the main
timeline; a run's *result* must be materialised in chip RAM before the
first observer's clock. With flush-on-input the materialisation is at the
observer's clock at the latest — the same-core deferral needs no other
synchronisation. A cross-core execution would need the run's inputs frozen
and its outputs joined before that clock; the worst measured case is item
(1)'s 8-clock margin — 8 × 1/3,546,895 s ≈ **2.26 µs** of Amiga time
(`AM_TIMING_CCK_HZ_PAL`, `am_timing.h:58`), and of wall time at real speed.

**Class: B.** [H] C/D for Release G, conditional on H.

**Worst-case risk.** A missed flush is a wrong pixel or a wrong BZERO — a
silent fidelity defect, not a crash; the instrument here is the detector
(a per-step hash of chip RAM and of every DMACONR read before and after,
R0484's method). The three-denials coupling is the trap: any design that
moves *when* the blitter holds the bus changes the CPU's timing and the
BLIT clock — Class E territory *(historical: the three-denials rule is
Agnus's)*, not proposed.

### 3.6 Paula — audio

Owner: the slot grid (`AUD_SLOT0 + 2·channel`) and the period countdown
(`aud_tick`, stage d). Inputs: DMACON, ADKCON, AUDxLEN/PER/VOL/DAT/PT,
chip RAM at the pointer. Outputs: the output sample (**the HAL sink, at
most 64 clocks later**, R0485 7.10), AUDxIR, DMA requests, AUDxDAT through
the write path, the pointer. Observation: the sample at the 64-clock
boundary; the interrupt at one clock; the pointer at a CPU read. Slack:
**64 clocks** for the sample [D]. Density [M]: 295–553 fetches a frame on
the demo, 0 on Workbench;
CPU writes to $0A0–$0DF **9.0 (heavy), 8.9 (4-plane), 8.3 (intro), 0
(Workbench)** a frame (exact totals); INTREQR reads 0–6.7 a frame; **no cross-participant
RAW or WAR involving audio in any window** — the sample data was never
written inside a window. Synchronisation requirement: the 64-clock sample
boundary and the flush events below; nothing else. Deferrability: the per-clock countdown is the fast
path R0481 made (the profile's `aud_tick` 8.1 points is mostly that
arithmetic); the remaining per-slot work (fetch, volume, the mix into the
64-clock sample) is deferrable to the sample boundary with a flush set of
seven items: {a write to an AUDx register, an INTREQR/INTENAR read,
DMACON/ADKCON writes touching audio, a CPU read of AUDxPT/AUDxDAT, **another
participant writing a word a pending run will fetch** (the blitter's item
2 — R0486 S1: every DMA engine reads chip RAM and the model traps no memory
write as an input), and **chipset reset** (the pending run materialised to
the sample boundary it reached, then dropped), and **the AUDxIR instant**
(`aud_ir`, `:5135–5138`, raised on the DMA length path inside the per-slot
work — the counterpart of the blitter's item 4: the run is materialised
before the interrupt is presented, so that its clock is the reference
machine's)} — seven items; from the captures, the
first four give ≈ 9.5 a frame on heavy (audio writes 9.0, DMACON 0.5),
≈ 16 on 4-plane (8.9 + INTREQR 6.7 + DMACON 0.5), ≈ 8.6 on the intro (8.3
+ DMACON 0.3; no INTREQR read there), and on Workbench only the
INTREQR/INTENAR reads — 2.0 a frame on the screen, 4.6 on the boot — since
no audio register is written there; the fifth is **0 in every window** (no
cross-participant RAW or WAR involving audio); the sixth (reset) is not
counted by the instrument, and the seventh fires once per DMA block end —
on heavy the four channels' AUDxLEN writes total 1.4 a frame (`$0A4` 0.3,
`$0B4` 0.3, `$0C4` 0.4, `$0D4` 0.4), ≈ 70 block ends a second, ≈ 395 words
a block against the 553 fetches a frame [I, from the AUDxLEN writes'
rate; the interrupt itself is not counted]. Serial's set (§3.8) has five
items (no chip-RAM item, since serial reads no chip RAM); the disk's (§3.7) — DSKLEN,
DMACON/ADKCON disk bits, DSKSYNC writes; DSKBYTR/DSKDATR and INTREQR
reads; the DSKBLK and DSKSYN instants; the drive's word boundary; another
participant writing the buffer under DMA (cpu → dsk WAR 179 a frame on the
boot, ≥ 90,868 clocks away); reset — has at least nine; audio's seven is
the smallest among the engines that read chip RAM. Parallelizability: the
per-channel work between flushes is a pure function of registers and the
sample words. **Class B** — established by the same argument as the
blitter's *(historical constraints: the 64-clock sample cadence and the
AUDxIR instant; architectural: the flush-or-log rendering; execution: the
small mass)*, with a smaller mass: audio is 9.4 host points, of which the
countdown that stays per clock is the larger part [M for the shares, I for
the split]. [H] C for G. Risk: a sample delivered one 64-clock boundary
late is inaudible and the pitch unchanged; a missed flush on an AUDxPER
write is a wrong period for up to 64 clocks — audible as a click; the
instrument exists (R0483's row: 5,533 of 5,542 samples).

### 3.7 Paula — disk

Owner: the drive's word boundary (ADR-0061 A1), every 112 clocks [D], and
DSKLEN writes. Inputs: DMACON, DSKLEN, ADKCON, DSKSYNC, the drive's words,
chip RAM (R0485 7.11). Outputs: chip RAM through the write path (reads
from disk land in RAM), the drive's write serializer, DSKBLK and DSKSYN
into INTREQ, DSKBYTR. Observation: the RAM at the CPU's next read or
another DMA reader's next slot; the interrupt at one clock (DSKSYN raised on the
drive's boundary path outside the tick, through a caller of ADR-0023 D3's
second derivation point, `am_chipset.c:3297`). Slack: one clock
for the interrupt; the DMA slot for RAM; **112 clocks between words** [D].
Density [M]: 290 words a frame on KS boot, 0 elsewhere; dsk → blt / cpu
RAW ≥ 110,905 clocks (the track buffer is read frames later); cpu → dsk
WAR ≥ 90,868. Cost 4.1 host points *with the drive idle* — the `dsk_tick`
per-clock test, not the transfer. Deferrability: the transfer is already
coarse (a word per 112 clocks, consumed frames later); the per-clock cost
is the gate test. Parallelizability: nothing worth it at 290 words a
frame *(execution)*. Synchronisation requirement: the word boundary itself; DSKSYN's
clock. **Class B in kind, but the mass is the idle test, which is a
scheduling question (R0485 E3's coarse exits), not a parallelism one.**
Risk: DSKSYN's derivation point outside the tick (ADR-0023 D3) fixes the
interrupt's clock — untouched.

### 3.8 Paula — serial

Owner: SERDAT writes, the receive line's edges and the bit clock — a bit
every `(SERPER RATE)+1` clocks (`ser_bit_interval`, `am_chipset.c:6178–6181`,
R0485 7.12 [C]).
Inputs: SERPER, SERDAT, the line. Outputs: TBE/RBF into INTREQ, SERDATR.
Observation: SERDATR at the CPU's next read; the interrupt at one clock
[D]. Slack: one clock for the interrupt; the bit interval for the data
[D]. Density: not measured here — no window exercises the port (no
SERDAT/SERPER write and no SERDATR read appears in any capture's register
lists); cost 0.9 host points (`host_profile_after_r0484.md`), the per-clock
`ser_tick` test with the port idle. Deferrability: the shift register
could be advanced by count between flush events, its state between them
being a function of the bit clock alone — the flush set is {a SERDAT
write, a SERPER write (the bit interval is reloaded from SERPER at every
bit boundary, `ser_bit_interval`'s call sites `:6267`, `:6276`, `:6343`, so
a SERPER write changes the clock under a pending run), a SERDATR read, the
TBE/RBF interrupt instants, chipset reset} — five items [D].
Parallelizability: nothing worth it *(execution)*. Synchronisation: none
beyond the flush at those five events. Risk: a receive edge is an external input
whose clock a run must not skip. **Class B, on the inventory's fields and
the profile; not exercised by the five windows, stated as such.**

### 3.9 The CIAs

Owner: the E clock, every **5 clocks** (`AM_TIMING_E_PERIOD_CCK`), TOD at
its rate (R0485 7.13). Inputs: timer latches and control registers (CPU
writes, E-synchronised, ADR-0024), the port pins, the keyboard's serial
handshake (ADR-0034). Outputs: timer underflows, `irq_line` (PORTS/EXTER
at stage g), port outputs, the handshake's CNT/SP pulses. Observation: the
CPU's E-synchronised read at the next E cycle (ADR-0024); the IPL at stage
m of the clock the edge is seen. Slack: **5 clocks** [D]. Density [M]:
ESYNC cycles 2.5–21 a frame, CIA accesses 1–19 a frame — the CPU touches
the CIAs a few times a frame on every workload. Cost 0.7 host points.
Deferrability [D, not tested]: a timer's count between two observations is
a function of the E ticks elapsed, so a run of E ticks is a subtraction —
with three events that must land on their own clock: a timer underflow
(the IRQ edge and, for timer B counting timer A, the cascade), a TOD alarm,
and the keyboard handshake's edges (ADR-0034 D3's clocking), which an
advance-by-count must check for inside the run rather than skip. That
check is the same shape as the blitter's flush set and is not designed
here. Parallelizability: nothing worth 0.7 points *(execution)*. Synchronisation: the
E-synchronised access itself (ADR-0024) is the flush. Risk: the three
edge events above. **Class B, on the inventory's fields, the profile and
the measured access rates; the advance-by-count is a sketch, not a
design.**

### 3.10 Interrupts (INTREQ/INTENA → IPL)

Owner: every interrupt source at its own clock; `derive_ipl` at ADR-0023
D3's two derivation points — inside `am_chipset_tick` (at its tail since
ADR-0036 D8) and at the end of any INTENA/INTREQ write
(`0023:157–160`); the drive's DSKSYN path (`am_chipset.c:3297`) is a
further CALLER of the second point, not a third point.
Inputs: INTREQ, INTENA. Outputs: the IPL. Observation: the CPU at its next
instruction boundary (`am_machine.c:283`, R0485 7.14). Slack: the next
boundary — after at most one instruction's bus cycles [D]. Density [M]:
INTREQ writes 1.5 / 7.2 / 1.5 a frame on the demo's three windows (§2.3),
INTENA 8.6 (screen) and 30 (boot) on Workbench;
INTREQR reads 0–6.7 a frame. Deferrability: none — the level is sampled
by the CPU, which R0487 classified A *(historical: the IPL is the 68000's
input; architectural: the two derivation points are the model's)*.
Parallelizability: none *(historical: one IPL)*.
Synchronisation requirement: the derivation points' clocks. Risk: a
derivation moved by a clock changes when an interrupt is taken, which is
what ADR-0036 D8's move of the derive block was about. **Class A** — the
IPL is the CPU's input.

### 3.11 Inter-component register paths

Owner: a write through `am_chipset_custom_write` by the CPU, the Copper,
sprite DMA or audio DMA (R0485 §3 Fact 3.1, 7.16). Inputs: the writer's value.
Outputs: the register file; a Denise flush when the register is a Denise
input; strobes' side effects. Observation: a later stage of the same
clock, or the CPU's next read. Slack: **zero**, same clock [D]. Density
[M, §2.1, §2.3]: by the CPU and the Copper the write path is crossed
**619** times a frame on the heavy phase (the blitter set-up), **83** on
4-plane, 18 on the intro, **67** on the Workbench screen, 100 on its boot;
the two DMA writers add their words — audio DMA's AUDxDAT (`aud_deliver`,
`:5188`) 553 / 295 / 494 / 0 / 0 and sprite DMA's (`spr_deliver`, `:4794`)
0 / 0 / 0 / 78 / 76 — for totals of **1,172 / 378 / 512 / 145 / 176**.
**Every one of them is a potential flush event for any deferred
participant whose input it names**, and the tables above say which
registers: on the demo, the blitter's own and the audio words (the audio
engine's own input, so a deferred audio run would see them as its own
work); on Workbench, the Copper's palette, pointer and sprite MOVEs, the
sprite words (Denise inputs) and INTENA.
Deferrability: none — the register file is shared state with no latency
(an Aminds-architectural rendering of a historical same-clock visibility:
R0485 7.16). Parallelizability: none *(architectural: the register file is
one structure)*. Synchronisation requirement: it is the flush signal for
everything else. Risk: a write reordered across a clock
changes what a same-clock reader sees. **Class A**, by construction.

## 4. Cross-participant findings

**F-D1 [M].** *The chipset's data couplings are coarse; its timing couplings
are per clock.* Every RAW/WAR minimum between the blitter and the display
on the demo is ≥ 36,756 clocks; the CPU ↔ blitter bus coupling is per slot
whenever the CPU is on the bus. Any design that keeps the slot stream on
the main timeline and defers only the work per slot respects both.

**F-D2 [M].** *The beam race exists and is small.* blt → bpl at 8 clocks on
KS boot, 14 events in 1,000 frames inside a line (the 3 `amb` reads of §1
are the blitter's own C fetches, not part of the race). A deferred blitter's exactness
rule is flush-on-input with an address test against the pending range —
for an area blit the D set is a strided rectangle known at BLTSIZE — the
pointer adds BLTDMOD at each row's last word (`:6946–6956`), and on the
heavy phase **all 99,084 blits have BLTDMOD ≠ 0 with width and height above
1** (66 of 1,144 on the boot; **0 of 11,467 on 4-plane**, whose blits are
all contiguous), so the test is against a row-strided span or its bounding
box, not a contiguous range in general; for line mode — which the one
measured race is — the D writes walk `blt_pt[3]` by ±2 on a word crossing
and by BLTCMOD on a vertical step (`:7072–7075`, `:7081–7084`,
`:7105–7106`), so only a conservative bounding box is known at BLTSIZE and
the test is against that.

**F-D3 [M, step-end sampled].** *The DMACONR poll is the blitter's real
frontier on the demo* — 1,015 reads a frame, ten a blit — **and 843–891
of the 896–939 reads made while busy find BZERO already 0** (§2.4's
transition-step intervals: the busy total is itself a step-end figure,
896 by the classification and up to 939 if the 42.8 idle-binned
transition reads were made before their blit ended). BZERO is set at BLTSIZE,
cleared by the first non-zero destination word and stays cleared (D3 step
7, D8 [D]); after that a DMACONR read observes only BBUSY, which the slot
stream owns. This is the fact that makes run-granular blitter work viable
on exactly the software that needs it most.

**F-D4 [M, D].** *With no input moving under the blit — the measured case:
0.00 mid-blit register writes a frame by the CPU (step-granular) and 0.00
by the Copper, in all five windows — the blit's end clock is a function
of the slot stream alone.* The slot count per word follows from the
registers (D5's template, `blt_build_sequence`), so BBUSY's clear and BLIT's
presentation follow from which clocks the blitter obtained; a deferred
blitter raises BLIT on time by construction and owes only the *data* by
the flush rules. A mid-blit register write (flush item 5) is where this
stops holding, and it is the flush that restores it.

**F-D5 [M].** *The Copper is cheap and immediate; it is the flush generator,
not a candidate.* 0–54 MOVEs a frame, all consumed within the clock.

**F-D6 [M].** *Paula audio is Class B with a seven-item flush set whose measured items fire under twenty times a frame and a small
deferrable mass.* Its coupling to the rest is under ten register writes a
frame; its cost is mostly the countdown that stays per clock.

**F-D7 [H].** *A join latency, not the data, would bound any cross-core
form.* The measured worst margin is 8 clocks ≈ 2.26 µs. No measured
figure for a core-to-core hand-off on this platform exists in this
repository — the project has never measured one, and none is asserted
here. Two estimates name a hand-off and neither is a measurement:
R0487 §5.3 (`mc68000_temporal_analysis.md:280–283`) puts a cross-core
hand-off on the A72 at *"tens to a hundred nanoseconds each way … a round
trip of 40–200 ns"* [E, the class of the hardware; R0487 names Release E
to measure it, this release hands the measurement to H] — which, if borne out, is one to two orders below the
2.26 µs margin and would make the D form viable on the data side; and
`ANNEX_Latency_Budget_Platform_Output.md:61` ("presentation publication
(worker hand-off) … per line-band +2–5 ms, multi-core only"), a budget for
a whole line band's publication, not a join at the clock. An [E] does not
lift an [H]: the bound stays unmeasured. Until Release H
measures it on the board (Francesco's session; a round-trip between two
cores through the memory system, reported in µs with its convention), every
[H] C/D above stays a hypothesis and the established classes are B. The
value case is computed against the same-core Class B form first — and
R0486 B1 says both halves of what that form is worth: within one measured
run the fill is three quarters of the gain and the deferral one quarter,
and *the deferral alone*, without the fill, was measured in the research
session at a same-core LOSS (1.4 % busy_real, 2.3 % busy). A deferral is
worth what the collapsed work it enables is worth, not what it saves by
itself; for the blitter that collapsed work is the per-slot arithmetic
under a run, and it is unmeasured until a form exists (G).

## 5. What this establishes, and what it does not

Establishes [M]: the per-participant access rates, distances and register
frontiers on five real windows; the blitter's two densities; the beam
race's existence and size; the DMACONR frontier's rate and BZERO's state at
those reads (step-end sampled, with the transition-step count); the
absence of mid-blit register writes on this software, to the measure's
two-steps-a-blit blind spot; the Copper's and the audio's smallness. Establishes [D]: the
blitter's slot-stream / per-slot split, its flush set of eight, and the end
clock's independence of the data when no input moves. Establishes as the
classification: Agnus, the grid, bitplane's claim, the Copper, the sprites,
the interrupts and the register paths **A**; the blitter's per-slot work,
audio, disk, serial and the CIAs **B**. Nothing is established as C or D.

Does not establish: any board figure (all host); the slot stream's own
count (the instrument sees accesses, not IDLE slots); the flush set's cost
when implemented (F, G); whether a run-granular blitter's exactness holds
under every blit shape (the instrument for that is R0484's per-step hash,
to be run when a design exists); the fill's and line mode's per-pixel
costs in isolation (the fill is inline in `blt_area_word` and
`blt_line_pixel` is absent from the profile's symbols; `blt_minterm` alone
is isolated, 2.0 points); a
join latency (H); the rate of a foreign write INTO a pending blit's D range
(a write-after-write pair, flush item 2's destination half — not recorded
by the instrument); anything about software outside the five windows — a
demo that races the blitter against the beam on purpose would move the
minima toward F-D2's class, and the instrument would show it.

Handed to **Release E** (the HAL boundary: does the execution architecture
preserve the slot-stream / work split — the governor already owns the
field boundary and the display sink the line, R0485 E3), **F** (the graph:
the flush sets above are its edges), **G** (the candidates: the blitter's
per-slot work, B; audio, B; the [H] C/D forms of both) and **H** (the join
latency measurement and the adversarial cases: self-overlap, a mid-blit
register write, the gate closing, the beam race).
