# R0507 — *State of the Art* on the Reference, part 4: the cycles the blitter does not use

**OPENED 2026-10-01 — RELEASE CLOSED 2026-10-01 at Gate 0, no change: see the last section.** Opened as the fourth step-(2) release of the Frozen Reference
milestone, out of Francesco's reading of `r0506-bench` (*"sono sempre
presenti artefatti, sia sulle dita che lungo tutta la demo"*) and his seven
Amiberry captures of the opening hands scene. **Nothing is implemented.**
This is a Gate 0 record and a decision put to Francesco, because what it
touches is ratified core timing: ADR-0036 **C-BL1** (every entry of the
blitter's per-word slot template claims the bus, idle entries included) and
**C-BL19** (the template's length per channel mix, fill mode not charged).

## Where the fingers are

The hands are not in the first dancer scene but in the demo's **opening
scene**, frames ≈ 440–1290 on the Reference (code at `$03F000`): two dark
purple silhouettes over a navy field (`COLOR00=$102`, `COLOR01..03=$214`,
two lores planes, ring of seven 12,760-byte buffers at `$056E28`, three
pairs displayed in rotation). Amiberry draws it clean (his captures of
06:37). The Reference draws, from frame ≈ 834 to the end of the scene, a
**comb of hand outlines** on the right of the picture
(`docs/evidence/hands_comb_fullres_f1000_f1100.png`,
`hands_scene_sheet_900-1410.png`): plane 2 of every buffer pair holds the
hand's edges drawn some fifteen times at shifting positions, never filled,
never cleared (`plane_ring_frame1000_slots1-6.png`).

## The mechanism

The scene is driven by two counters the part keeps at `$3F4A8` (one per
VBLANK, in the level-3 handler that also plays the music) and `$3F4AA`
(one per **step**, in the SOFT handler raised on every odd VBLANK). The
VBLANK script at `$3F2B4–$3F396` switches phases on the first counter;
the drawing — clear, lines, fill of the current buffer pair — happens in the
step handler. Above VBLANK 580 the script clears and fills **one plane**
(`$3FBC8`, `$3FC1E`: `cmpi.w #580,$3F4A8`); the hand belongs to the steps
before that, drawn into plane 2 with its own clear (`$3FBE6`).

On the Reference the step handler takes **2.25 frames** for steps
231–262 (`soft_handler_durations_reference_690-830.txt`). A SOFT request
raised while it runs is cleared by its own exit (`move.w #4,INTREQ`), so
**every second step is lost**: 29 steps (58 VBLANKs) by frame 838
(`step_vs_vbl_counter_reference.txt`). The hand's last steps therefore run
after VBLANK 580, when the script no longer clears plane 2
(`blits_828-872_reference.txt`: 35 line blits per step into the plane-2
buffer, clear and fill 290 rows in plane 1 only). Each late step adds one
outline; the comb is the sum.

**vAmiga `7ae95310` keeps step = VBLANK/2 at every sampled frame** (298/149,
587/294, 961/481): its handler fits in two frames. Where ours goes:

| inside the step handler (profile by PC, 86 frames) | share |
|---|---|
| the instruction after the **clear's** `BLTSIZE` write (`$3FBD2`) | 19.6 % |
| the instruction after the **fill's** `BLTSIZE` write (`$3FC64`) | 18.0 % |
| the line blits' `BLTSIZE` writes (`$3FB64`, `$3FB9A`) | 9.0 % |
| vertex arithmetic (`$3F8E0–$3F970`) | ≈ 25 % |

The two big entries are the 68000 **locked out for the whole clear and the
whole fill** (580 rows × 22 words each, under `BLTPRI`): the blit runs
while the CPU waits for its next prefetch. A D-only clear and an A→D fill
use **one bus cycle in two** (Table 6-2, rows 1 and 9: `D0 - D1 -`,
`A0 - A1 D0 A2 D1`); the Reference claims the other one too.

## The convention, and what the sources say

**C-BL1** (ADR-0036, R0426): *"every entry holds a slot, idle included"*,
taken from node002F (BLTPRI *"disables /BLS pin, preventing micro from
stealing any bus cycles while blitter DMA is running"*) and node012B
(*"If DMAF_BLITHOG is a 1, the blitter will keep the bus for every available
Chip memory cycle"*). Read again for this release:

- node012B's sentence says what the blitter keeps, not that it requests
  cycles it has no transfer for; Table 6-2 (node0127) draws those cycles as
  `-` and its own caveat reads *"No competing bus activity"*. node002F says
  what BLTPRI **disables** — the /BLS slowdown request, i.e. the release
  mechanism of the nasty-off case — not that the blitter's idle cycles
  become its own. **The admitted primary text does not decide the point.**
- WinUAE 5.0.0 `975a167c` `blitter.cpp:139`: *"Blitter Idle Cycle: cycles
  that are free cycles (available for CPU) and are not used by any other
  Agnus DMA channel. Blitter idle cycle is not 'used' by blitter, CPU can
  still use it normally if it needs the bus. same in both block and line
  modes."* (hypothesis-grade cross-check).
- vAmiga `7ae95310` `SlowBlitter.cpp:1105`: an idle micro-step tests
  `busIsFree` and does **not** allocate the bus; the CPU takes it
  (`Agnus.cpp:489`). Same grade.
- The demo: a comb between the fingers of a 1992 Assembly winner would be
  a known defect; Amiberry shows none; vAmiga's steps never lag.

**A second convention surfaces with it.** In **fill mode with D and
without C** both cross-checks charge **one more idle cycle per word**
(WinUAE `blitter.cpp:177` *"Condition: If D without C: Add extra cycle"*;
vAmiga's fill programs: `A0 - - A1 D0 - A2 D1 -`, three per word for USE 9,
citing *"Errata for the Amiga Hardware Manual, October 17, 1985"* — a
Commodore document **not in the admitted corpus**; Table 6-2's first caveat
is *"No fill"*). The Reference's A→D fill costs 2 colour clocks per word
(`blt_time`: 12,932 CCK for 22 × 290); with the idle, 19,399.

## The experiment (reverted; `docs/experiment_idle_and_fill_cycles.patch`)

Rule 1: an IDLE template entry advances the blit without claiming the
slot. Rule 2: fill with D and without C adds one IDLE per word.

| | Reference (R0506) | rule 1 | rules 1 + 2 | vAmiga | board `r0506-bench` |
|---|---|---|---|---|---|
| step handler, steps 231–262 | 2.25 frames | 1.75 | 0.9–1.3 ¹ | fits | — |
| steps lost in the hands scene | 29 | 0 | 0 | 0 | — |
| plane 2 after VBLANK 580 | comb | cleared | cleared | — | comb (his report) |
| first dancer part starts (`$050000`) | 2230 | 2180 | 2140 | ≈ 2150 ² | — |
| `$04C000` part starts | 7760 | 7600 | 7520 | | |
| **end page** | **12,770** | 12,570 | **12,490** | ≈ 12,750 ² | **12,770, with the music's end** |

¹ the handler now returns while the fill still runs (the CPU gets the
fill's idle cycle), so part of the fill's time moves out of the measured
window; the step period is what matters, and it is two frames.
² vAmiga texture numbers plus its ≈ 20-frame lag; coarse.

**The contradiction he must hear.** The rules remove the local defect —
the hands scene runs in lockstep, as on vAmiga — but the whole demo then
arrives **4–5.6 seconds early**: the end page at 12,490 against the 12,770
he just watched coincide with the music's end, and against vAmiga's
≈ 12,750 **although vAmiga applies both rules**. The music is played from
the VBLANK handler, so under the rules the end page would precede the
music's end by that much. Something else in vAmiga's model is slower than
ours in the blitter-bound scenes — candidates, none measured: the
line-mode cost per pixel (ours 4.2 CCK, `-C-D` in WinUAE), the 68000's
instruction timing under contention, the main-loop trackloader. The
Reference's global agreement at 12,770 may be two errors cancelling: a CPU
starved during blits, and blits or loads that are too fast.

## What is asked of Francesco

1. **The real Amiga 500, if it is at hand** (admitted as secondary
   evidence, gross outcome only — 2026-09-10): play *State of the Art* and
   note **(a)** whether, two to three seconds into the opening hands scene,
   a ghost of hand outlines stands on the right of the picture and stays
   there; **(b)** whether the end page appears **before** the music stops,
   and by how many seconds (stopwatch); **(c)** the dragon-to-end time.
   (a) decides C-BL1; (b) decides whether the global pacing of the
   Reference or of the experiment is the one to keep.
2. **Amiberry's configuration** for the captures of this morning: is the
   CPU/blitter mode *cycle-exact*? A non-cycle-exact Amiberry runs the
   handler faster for reasons that say nothing about the hardware.
3. **The decision** (§6.3, ADR-0036 C-BL1 and C-BL19): amend now on the
   cross-check evidence and re-derive the blitter suites, or hold R0507 at
   Gate 0 until (1) is in. The release recommends holding for (1): the
   evidence for rule 1 is strong, the evidence that the rules alone give
   the right pacing is against them, and the A500 answers both in one
   sitting.

## Fallout, if ratified

The blitter acceptance suites assert C-BL1's claims per colour clock
(`test_blitter`, `test_blitter_nasty_unit`, R0496's cases, the bus-trace
sequences compared to node0127, the two Denise golden traces); the
experiment's `verify` stopped at its first failing suite
(`logs/r0507_experiment_verify.log`). Every board baseline of the
Reference moves again, as at R0506.

---

## Francesco's answer (2026-10-01, 07:26) — and the closure

*"Non ho un A500 reale; in cycle exact 1x Amiberry anche Amiberry crea gli
artefatti intorno alla mano."* Three captures of Amiberry with **CPU 68000,
"A500/A1200 or cycle exact", CPU speed 0 %, frequency 1×** show the same
comb of hand outlines the Reference draws. The clean captures of 06:37 were
taken with a faster CPU setting; they are withdrawn as evidence of the
hands scene (the record above that called Amiberry "clean" is corrected
here, not rewritten).

What this settles:

- **The Reference agrees with the strongest cross-check in its cycle-exact
  mode at the level that matters** — the demo's own behaviour — and with
  the board's global pacing (end page with the music's end, frame 12,770).
  vAmiga and non-cycle-exact Amiberry are the faster machines; their
  lockstep steps are not evidence against the Reference.
- WinUAE's comment that the 68000 may use the blitter's idle cycles and
  its extra fill idle are both in WinUAE, and WinUAE still drops the steps.
  So the two experimental rules **do not model WinUAE's machine**: with
  them the Reference ran 4–5.6 s early. Whatever balance of costs WinUAE
  carries, the Reference's C-BL1/C-BL19 balance lands on the same visible
  outcome and the same end frame. There is no primary source and no
  hardware to prefer one balance over the other.
- **Decision (Gate 0, within the release's own authority — no ratified
  convention changes): C-BL1 and C-BL19 stand. The comb between the fingers
  is the demo on a 7 MHz Amiga 500, as the best model of it shows.** The
  idle-cycle question is carried as residual **R-BL-IDLE** in the milestone
  register: owner the Reference, trigger a primary statement on the
  blitter's unused cycles under BLTPRI or a fill-mode cycle table (the 1985
  errata, if Francesco admits it), or a run on original hardware.

What remains asked of him, cheaply, with Amiberry in the same cycle-exact
setting: whether **the final scenes from t ≈ 250 s** and the artefacts he
sees *"lungo tutta la demo"* look the same there, and whether its end page
also arrives with the music's end. If they do, *State of the Art* runs on
the Reference as it runs on the best model of the hardware, and step (2) of
the milestone is complete for this title.

## Original hardware, by video (Francesco, 2026-10-01 07:40)

He points at a recording of the demo on real hardware —
<https://www.youtube.com/watch?v=SMDau8msLrY> — whose author lists *Amiga
500, ACA500+ "used mainly for RAM extension", Retrotink RGB2COMP, Magewell
Pro*. His reading of it: **the music ends a few moments before the end
page.** Evidence class: original software on original hardware, gross
outcome only (admitted 2026-09-10). **Caveat, recorded:** an ACA500+ is an
accelerator; its 68000 clock and the presence of fast RAM are not stated,
and both move exactly the timings in question. The recording cannot be
decoded on this host (no video tools), so its readings are his.

What it says, as far as it goes: the end page a few moments *after* the
music's end sits between the Reference (coincident, frame 12,770) and
`r0505-bench` (twenty seconds late), and **against the experiment**, whose
end page would come four to six seconds *before* the music. It does not
touch the comb.

Two readings still worth taking from the same video, since no real A500 is
at hand: **(a)** in the opening hands scene, ten to twenty seconds into the
demo, whether the ghost of hand outlines stands on the right of the
picture — the real machine's answer to C-BL1, bounded by the caveat;
**(b)** the music-end-to-end-page gap in seconds. Both go into R-BL-IDLE's
row as they arrive.
