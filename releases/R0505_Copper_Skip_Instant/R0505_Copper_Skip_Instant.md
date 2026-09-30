# R0505 — *State of the Art* on the Reference, part 2: the Copper's SKIP compares three slots after its second word

**OPENED 2026-09-30**, the second release of the Frozen Reference milestone's step (2),
under Manifest §28.3 (a validated machine-behaviour change), out of R0504's
board reading of the same day. **Owner:** the Frozen Reference milestone.
**Model in force:** Fable (rule 14; main session).

## The decision — RATIFIED by Francesco 2026-09-30 ("Ok ratifico R0505")

In the form he chose for R0504: the decision recorded here; ADR-0027 D4's
SKIP clause carries a dated pointer to this document.

> The Copper's **SKIP** evaluates its beam comparison **three Copper cycles
> after the fetch of its second word**: after IR2, two free even slots pass
> unused (the bus must be free, nothing is claimed), the comparison is made
> on the third, and the next instruction's first word is fetched on the
> fourth. The comparison itself (mask, VP7 forced, `>=`) and the
> blitter-finished gate are unchanged; **WAIT is unchanged**. In colour
> clocks: IR2 at hpos *h* → compare at *h* + 6 → next IR1 at *h* + 8.
> Convention **C-CP-A2**; trigger: a hardware trace of a SKIP's cycles.

**Grounds.** Primary: AHRM node0049 — *"The MOVE and SKIP instructions
require two memory cycles"* — the two fetches, and nothing on when the
comparison is made; the corpus is otherwise silent. Secondary,
hypothesis-grade, cited at pinned commits: **WinUAE 5.0.0 `975a167c`
`custom.cpp:10982–11010`** — states `COP_skip_in2`, `COP_skip1` (*"first /
second idle cycle. Free cycle needed, cycle not allocated"*) then `COP_skip`
(*"Check comparison. SKIP finished. Request IR1"*): the rule as decided.
**vAmiga `7ae95310` `CopperEvents.cpp:98`** evaluates the SKIP at the next
fetch and its comparator reads the beam **two cycles ahead**
(`Copper.cpp:248`, `beam.h + 0x02`) — a different rendering, one cycle
earlier than WinUAE's, with the same outcome on this demo; **the dissent is
recorded** and WinUAE's rendering is taken because it names the cycles.
Original software, gross outcome: the demo's pastel scenes are correct on
A500s and on both emulators, and wrong on the Reference for exactly this
reason (below).

## Gate 0 — what was found

R0504's board run (`releases/R0504_Line_D_Write/docs/board_sitting_2026-09-30/`)
showed the dancers, and Francesco reported artefacts and scenes not drawn
correctly. His Amiberry screenshots settled the grain and the streaks as the
demo's own. Against **vAmiga headless** (built in the scratchpad from the
pinned commit, driven through its public API, frames dumped at the same
frame numbers — a hypothesis-grade cross-check, no code taken), one scene
type differs: the **pastel scene** (t ≈ 75–85 s and 195–215 s): Amiberry
and vAmiga show black silhouettes over gradient squares; the Reference
shows noise blocks, or outlines over pale squares
(`docs/evidence/pastel_scene_aminds_before_vs_vamiga_*.png`).

The cause, traced colour clock by colour clock (the Copper's program counter
per line, then per clock, in frame 3701): the scene's Copper list is a chain
of per-line loops — `WAIT v=$80 h=$32 mask v=0` at the head, 45 colour
MOVEs, then **`SKIP v=$FF h=$08 mask v=$7F` / `MOVE COPJMP1`**, the loop
exit at line 255 — and the demo relies on the SKIP being evaluated **after**
hpos 8 of the following line: the body ends at the end of line 254, the
SKIP's IR2 is fetched at hpos 4 of line 255. The Reference compared at that
instant (hpos 4 < 8), did not skip, jumped back, and at line 256 (VP7 = 0)
the head WAIT could never match again: the chain stalled, the list's final
`MOVE COP1LC <- $051BF8` never ran, and from the next vertical blank the
frame-start segment (DIW, DDF, **the bitplane pointer reload**) was skipped
for the rest of the scene — the pointers free-ran through memory by 284 ×
44 bytes a frame (`bplpt` at frame end: `$032AB8, $06FAF8, $02CB38 …`),
which is the noise. WinUAE's SKIP compares at hpos 10 (≥ 8) and skips.

**The reverted experiment** (working tree patched with the rule above,
rebuilt, run, `git checkout`): `cop1lc` = `$051BF8` at every frame end, the
plane pointers back on their ring, the pastel scenes drawn as on vAmiga
(`docs/evidence/pastel_scene_aminds_experiment_vs_vamiga_*.png`); the
existing Copper suite unchanged, **137/0**.

**A third finding, left to its own release:** with the pastel scenes
running, the Reference's demo timeline is now **slower than vAmiga's** —
the end screen at frame > 13,000 (not reached in 13,000 frames) vs 12,750 — consistent
with the VBLANK-handler deficit already observed (110 SOFT interrupts in
251 frames where the demo's cadence gives 125). Not this release's.

Dependency analysis: no new architecture, no new CPU state — two idle
states and a moved comparison in an existing state machine (three
enumerators appended, no size change). Main session.

## Gate 1 — specification

`tests/host/test_copper_skip_instant.c` (this directory) is the
specification: with IR2 fetched at hpos 4, **T1** target h=$08 skips (the
demo's programme; the old instant did not), **T2** h=$0A skips, **T3** h=$0C
does not (the instant is one slot, not a window), **T4** the next IR1 is
fetched at hpos 12. Validated before Gate 3: 5/0 on the patched model,
T1/T2/T4 FAIL on the unpatched one. `test_copper` (137 checks) must stay
green; host `verify` green.

## Gate 3 — implementation (done)

`include/aminds/am_chipset.h`: three Copper states appended
(`SKIP_IDLE1`, `SKIP_IDLE2`, `SKIP_CMP`); `src/machine/am_chipset.c`:
`cop_execute`'s SKIP branch enters `SKIP_IDLE1`; `cop_tick` advances the
three states on free even slots, comparing in the third. Nothing else.

## Gate 4 — host

| | |
|---|---|
| this release's suite | **5 checks, 0 failures** |
| `test_copper` | 137 checks, unchanged |
| host `verify` (Release) | **rc 0, 29,677 `[PASS]`, 0 `[FAIL]`** — `logs/r0505_verify.log` |
| the demo vs vAmiga | the pastel scenes now drawn as vAmiga draws them (`docs/evidence/ratified_build_vs_vamiga.png`: frames 3750, 4000, 9750, 10250) |
| the demo's timeline | end screen at **frame 13,750** on the Reference vs **12,750** on vAmiga (`frame_status_ratified_build.txt`) — the third finding, carried to the next release |
| cross build `r0505-bench` | rc 0, `kernel8.img` 872,212 B, boot-image check 40/0 |

## Gate 4 — the board (Francesco)

`r0505-bench` (`NEXT_BENCH_SITTING.md`): the pastel scenes — black
silhouettes over gradient squares at t ≈ 75–85 s and again near the end —
by eye. Everything else as at R0504.

## Gate 4 — the board, read (2026-09-30)

`docs/board_sitting_2026-09-30/reading.md`: *"non ci sono più le schermate
piene di rumore"* — the pastel scenes are drawn. The end screen came at
t = 275 s (frame 13,772), twenty seconds after the music: R0506. `ratio`
86–93 through the first pastel scene, the board's cost of that scene.

## Gate 5 — FROZEN 2026-09-30

§32.1: the SKIP's instant as ratified, T1–T4 green; §32.2: two idle states
and a moved comparison, the decision pointed to from ADR-0027; §32.3: host
`verify` 29,677/0, `test_copper` 137, the board run above; §32.4: this
document, `docs/evidence/`, the sitting. Known limitations: the 8 % lag
(R0506, decision Francesco's); the artefacts he names at the fingers and at
t ≈ 170–175 s, examined against vAmiga in R0506's Gate 0.
