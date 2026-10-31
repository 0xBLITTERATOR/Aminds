# R-CAPRI-LINE — the dash right of the ribbon in *Capricorn One*: findings

Research record (Roadmap §6): no Gates, no Freeze, no `src/` change, no ADR. Session 2026-10-31, Opus 5.5.

**Inputs**
- Disk: `Capricorn One (Cydonia).adf`, sha256 `47d891f1…eb1e`.
- ROM: Kickstart 1.3, sha256 `ee05862d…ca53`.
- Both are read in place. No ROM or ADF bytes and no rendered pixels are committed.

## Result in one paragraph

The dash is a **model artefact of how our Denise renders BPLCON1's scroll**. It is not data the demo draws, and presentation is not involved. The demo uses a per-line Copper effect: on every line at colour clock 194 the Copper writes BPLCON1 (the next line's scroll), then DDFSTRT and DDFSTOP. On a line where the scroll jumps from 0 to 15 (`$0000` → `$00FF`), our Denise selects a tap 15 lores pixels further back in its per-plane history register (ADR-0037 D3). The last pixels of the ribbon, already shown on that line, are therefore **shown a second time**, 15 pixels to the right: that is the dash.

The two hypothesis-grade cross-checks model the scroll differently, as a **delayed load of the shift registers**. In that model a scroll change after the line's last word has been loaded and shifted out displays nothing new. They would not draw the dash, which agrees with Francesco's observation that Amiberry does not show it. The dash lies **well inside the standard display window**, so no monitor crop or emulator crop hides it.

## Evidence

**Method.** A scratch clone of `main` at `dab4d683` was built in `/home/francesco/aminds-build/research-capri-line/build-diag/`. It is instrumented by `instrumentation.patch` (this folder):
- every custom write to the display registers is logged with field, line, colour clock and writer;
- Denise's per-period state (planar code, window, BPLCON0/1, DIW) is dumped for chosen lines.

The instrumentation does not change the machine: field 3,720's hash `22bf64446b70d597` equals the earlier runs (`manifest.txt`, `manifest_r1.txt`). The full log is in `logs/r_capri_line_dbg_3719-3721.txt`, which is not committed.

**Field 3,720, line 251 (PPM row = vpos; column x = 4·hpos + q; lores position p = 2·hpos + (q ≥ 2)):**

| x | p | BPLCON1 | planar code |
|---|---|---|---|
| 744–759 | 372–379 | `$0000` | 25, 25, 24, 24, 23, 22, 22, 21: the ribbon's right end |
| 760–775 | 380–387 | `$0000` | 0 (black gap) |
| 776–789 | 388–394 | **`$00FF`**, written by the Copper at hpos 194 | 25, 24, 24, 23, 22, 22, 21: **the same pixels, 15 lores pixels later** |
| 790– | 395– | `$00FF` | 0 |

- The mode on that line is BPLCON0 `$6000` (six planes, lores, EHB) and the window is DIWSTRT/DIWSTOP `$2C81`/`$2CC1`: the standard window, HSTART 129, HSTOP 449 (lores).
- No sprite is present (presence byte 0) at the dash's pixels, so the dash is bitplane output.
- The pixel at p comes from p − 15 exactly: p388 ← p373, …, p394 ← p379.

**The Copper, every line, field 3,720.** It moves BPLCON1 at hpos 194, DDFSTRT at 198 and DDFSTOP at 202: on line 250 `$0000`/`$0098`/`$00B0`, on line 251 `$00FF`/`$0090`/`$00A8`. Each line fetches four words. The ribbon is drawn by moving the fetch window per line (coarse) and the scroll (fine), and the values for the next line are written while the current line is still inside the display window, which closes at hpos 224.5.

**Which lines show a dash, and why it moves.** Field 3,720 has about a hundred lines where the scroll increases. Only those with a large jump (here only line 251, 0 → 15) and the ribbon's edge within 15 pixels left of p388 show a dash. The ribbon's rotation moves that line up one line per field, which matches the motion he described. The dash is (ribbon end + 15) − 388 pixels long; its constant right end at column 799 is that geometry, not a window edge. **The earlier lead in the register ("the right display edge, column 799, DIWSTOP/DDFSTOP") is withdrawn.**

## What the sources say (§6.4)

**HRM (corpus `ahrm_adcd21`).** Node 0088: "Delay means that an extra word of data is fetched but not immediately displayed … For each pixel of delay, the on-screen data shifts one pixel to the right". Node 008B: bits 3-0 apply to playfield 1, bits 7-4 to playfield 2. Node 0086 says the Copper can handle the resetting "during the vertical blanking interval". **The corpus does not describe Denise's internal mechanism, and says nothing about a BPLCON1 change in mid-line.** Neither reading is primary-sourced.

**ADR-0037 D3** chose the history register "over a queue of pending loads" and calls it "the hardware's own shape — a serializer feeding a delay line whose tap the scroll register selects". It cites no source for that shape: it is a design choice. For a scroll value that is constant across a line's display, it is indistinguishable from a delayed load. Test 6 of the ADR (mid-line BPLCON1 takes effect from its colour clock, C-DN1) covers when a write takes effect, not what an increased tap re-shows.

**Cross-checks** (hypothesis-grade, pinned; read 2026-10-31, nothing copied):
- **vAmiga `7ae95310`.** `Agnus.h:25-34` says DRAW_ODD/EVEN "Starts the shift registers … to generate pixels". `AgnusRegs.cpp:372-395`: a BPLCON1 write recomputes `scrollOdd`/`scrollEven` and reschedules the draw events. `Denise.cpp:606-628`: a draw loads the shift registers only if armed by a BPL1DAT write, then disarms.
- **WinUAE 5.0.0 `975a167c`.** `custom.cpp:3086-3104` (`do_delays_3_ecs`): when the delay position reaches the scroll value and fetched data is pending, the fetched words are copied into the shifter. `custom.cpp:2971-2973`: the shifter shifts left, filling with zeros.
- In both, a scroll increase after the last load shows nothing new. A decrease would not drop pixels either, whereas our tap drops them (invisible in this scene, where the area right of the ribbon is black).
- **Amiberry** (WinUAE's chipset core): Francesco reports no dash. His cycle-exact setting for that observation is not recorded.

## Visible area

- Column 776 is hpos 194, lores position 388: pixel 259 of the standard 320-pixel window (129–448), and the dash ends at lores 399.
- This is **inside the standard window, 49 lores pixels from its right edge**, not overscan. A real monitor's or Amiberry's default crop would not hide it.
- So the dash's absence on Amiberry is a difference of chipset model, not of crop.

## Limits

- One field and one line were dumped. The other fields' dashes follow the same geometry (`dashes.txt`: start column 776 in every field, end ≤ 799), but were not dumped one by one.
- No primary source decides between the two mechanisms. The evidence that real hardware has no dash is two emulators' models plus one observation on Amiberry, all hypothesis-grade.
- The Reference renders the same dash (the Oracle is at ε = 0, and ADR-0037 is part of the Reference's Denise).

## What needs Francesco's decision

Removing the dash means changing **how Denise renders BPLCON1**: a delayed load of the shift registers instead of a tap on the history, at least for a change made in mid-line. That would be:
- a **Reference correction** by the base-plus-patch procedure (ADR-0023 A1);
- an amendment of **ADR-0037 D3** with a new convention row, since the corpus is silent;
- re-derived Denise suites, an Oracle re-baseline on the three titles, then the shipped machine.

Everything else (the fetch, the Copper, the window) stays as it is. The trigger would be the same class as R-BL-IDLE: a primary statement, or a capture on original hardware, of a mid-line BPLCON1 increase. If he prefers to act on the cross-checks, that choice is his (§6.3). Until then, R-CAPRI-LINE stands as a Reference behaviour, now explained.
