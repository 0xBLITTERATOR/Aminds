# Decision for Francesco — after the sixth blind Gate 2 (2026-10-02)

*Written for Francesco. Short on purpose; the report is
`gate2_blind_review_6.md`, the counts `register_access_counts/README.md`.*

## Where we are

The sixth review confirms that **the 68000–Blitter pair is sound and is
not to be revised again**. What still fails is the Oracle's tolerance:
with the Copper, Paula's DMA requests and the disk outside the pair, the
CPU sees four things one line late, its program-time displacement
accumulates with no reset anyone can state exactly, and the bound either
is not an upper bound or is empty — on Capricorn One, whose CPU polls the
beam 664 times a field and writes colours and plane pointers every field,
an empty bound means the Oracle would not test the CPU-driven part of the
picture at all. The disk's one-line latency is worse than a line: a
`DSKLEN` seen one barrier late can miss a sync and lose a sector (≈ 272
lines) — all three titles write `DSKLEN` 481–641 times.

## The two ways out

**A2 — the bus process (recommended).** The Copper, the audio DMA
requests, the disk DMA and the fixed-owner slot classes join the pair:
**one process runs the Reference's bus loop whole**, per colour clock
inside the line; Denise (one line behind), Paula's sample synthesis and
output, the drive mechanics and the other peripherals, and presentation
are the line-granular independent processes, with the barrier, the merge
and scanline determinism as in v2.0. Consequence: **ε = 0** — every blind
spot is gone except `CLXDAT` (two lines late through Denise's lag), which
no title of the acceptance set reads; the Oracle compares exactly and its
tolerance machinery stays unused. The whole ε apparatus, the three Oracle
amendments and Erratum E2's error-model text disappear. **Cost, stated
plainly:** v2.0's independence shrinks to what the Deterministic Temporal
Parallelism research found could move — Denise (27 % of the Reference's
host profile), audio output, presentation, plus SIMD paths on Denise; the
bus process stays serial and colour-clock-ordered inside the line, so the
multicore headroom is of the order of 1.4–1.5× on the bus-bound titles,
not the four cores. §4.4's scanline determinism and §17.3's barrier
contract stand; §17.2, §17.3's schedule, §17.6, §18.3, §19.x and §20.3–20.4
change — a **Manifest v2.1** rather than an erratum, drafted after you
confirm this reading.

**A1 — the pair only, with the loose Oracle.** Keep revision 6's shape,
apply the sixth review's W1–W7 and N1–N8 as written: a cumulative bound,
per-term effect conditions evaluated on the Reference within a ±B window,
the beam-line conversion, the disk and audio terms with their true
magnitudes, the exporter log, three Oracle amendments. Consequence: on
the demos the Frames rule near CPU events admits whole fields, and the
Oracle's power on CPU-driven display effects is what the bound leaves —
little. Keeps the Copper, Paula's requests and the disk as independent
processes.

## What I ask

One word: **A2** or **A1**. If A2, I write you the ten-line restatement of
the Manifest change for confirmation before drafting v2.1 and revision 7
of the three ADRs.
