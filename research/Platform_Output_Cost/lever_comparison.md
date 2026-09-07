# The two remaining RTF-3 recovery levers — a comparison for Francesco

**2026-09-07, after R0440.** Research note (Roadmap §6): no Gates, no
freeze. It sets one decision in front of Francesco — which lever to try
next, or in what order — with the projected numbers and the risks
side by side. Every projection is labelled as such; the measurements it
rests on are the R-PO captures (`findings.md`) and the per-class PMU
profile (`pmu_profile.md`, session 2). Projections are computed with the
frozen R0375 method (38.000 s of Amiga time; ratio = 38000 ms / wall_ms;
the busy guest is the normative referent, per Francesco's ruling).

## Where we are

RTF-3's target is **busy + output ≥ 1.25×**. Measured, reference config
(force_turbo, cool, throttled=0x0), busy guest:

| configuration | ratio | wall (s) | note |
|---|---:|---:|---|
| busy, no output (`none`) | **1.25×** | 30.40 | the baseline; RTF-3's line, exactly |
| + display, direct efficient fill | 1.17× | 32.48 | Δ display = **2.08 s** |
| + display + audio, direct | **1.16×** | 32.76 | Δ audio = 0.28 s |
| + display + audio, **R0440 DMA** | 1.14× | 33.33 | **worse** — a regression |

So with output attached we sit at **1.16×**, and the gap to close is
**+0.09× ≈ 2.36 s of wall time** (the whole Δ display + Δ audio). The
display cost is **memory-bandwidth-bound** — the efficient (batchable)
fill cost the same as the naive (per-pixel volatile) one, so it is store
*bandwidth* to the framebuffer, not instruction count.

**Two of ADR-0047's ratified recovery levers are now spent, both as
regressions:** R0439 (D2, the Denise out-of-window fast path, −5%) and
R0440 (D3, the DMA line copy, worse than the direct draw). E1 was closed
(not a scheduler's problem). What remains is a straight choice between a
**presentation-side** lever and a **model-side** one.

---

## Lever A — 16-bpp framebuffer (RGB565): halve the bytes on the direct draw

**What it is.** Amend ADR-0044 D5's mapping and `AM_FB_RPI4_REQ_DEPTH`
(32 → 16): request a 16-bit framebuffer and convert each OCS colour to
RGB565 (5-6-5) instead of XRGB8888. The direct draw stays; only the
per-pixel store shrinks from 4 bytes to 2. Framebuffer traffic per
frame: **1,141,824 → 570,912 bytes** — exactly halved. This is the one
lever that attacks the measured bandwidth directly, on Core 0, with no
DMA, no second buffer, no second master (R0440's mistake was routing the
bytes *through* DRAM twice; this simply writes half as many).

**Fidelity.** **Zero exposure.** OCS colour is 4 bits per channel (4096
colours). RGB565 gives 5/6/5 bits, and the 4→5 / 4→6 expansion is
injective — every OCS colour maps to a distinct RGB565 value, so no
colour is lost or merged (the panel could never show more than OCS
anyway). No machine state moves; the Display Representation, its
publication and C-DN1…C-DN8 are untouched. It is a §21.4 Platform Output
convention, downstream of the model.

**Projected recovery** (projection, not a claim; the target session is
the arbiter). If the display cost is linear in bytes, halving them
halves Δ display (2.08 → ~1.04 s); a fixed per-pixel conversion cost that
does not shrink makes it a little less:

| assumption | busy + output |
|---|---:|
| Δ display halves | **1.20×** |
| Δ display × 0.6 (some fixed conversion cost) | **1.19×** |

**So 16-bpp alone recovers about half the gap — it does NOT reach
1.25×.** It moves 1.16× → ~1.20×.

**Cost & risk.** One small release. Amends ADR-0044 D5 (mapping + depth)
— its own ADR and ratification, a blind Gate 2, one target boot. Risk:
low. The only unknowns are whether the firmware grants a 16-bit linear
mode on this board (a bring-up VERIFY, exactly as R0436's depth was) and
the fixed-vs-linear split of the conversion cost (the measurement
settles it). §7.3: it touches Historical Fidelity **not at all** — the
strongest possible position on the first criterion.

---

## Lever B — Denise's in-window per-CCK cost (Q-DN-COST, model side)

**What it is.** `den_tick` in the display window costs **194 cycles per
colour clock** — 33.7% of the busy run, the single largest item in the
profile. Q-DN-COST (ADR-0047 D4) is chartered to reduce it: the
per-period pixel pipeline (serializer, window compare, sprite merge,
priority, colour, three representation stores, the HAM hold). The
concrete shape is the **collapsed loop** — emit once per colour clock
outside the window instead of four times per period (ADR-0042's rejected
alternative (G), ADR-0047 A8) and/or precomputed colour paths in the
window. It makes the **busy baseline faster** (none > 1.25×), so the
output cost is absorbed by headroom rather than removed.

**Projected recovery** (projection). Cutting `den:window` by X, keeping
the direct display+audio cost:

| cut of den:window | busy `none` | busy + output |
|---|---:|---:|
| −25% | 1.365× | **1.26×** |
| −40% | 1.445× | **1.33×** |

**So a ~25% cut of this one class projects to reach 1.25× with output —
on this guest.** That "on this guest" is the whole problem (next).

**The load-bearing caveat (F-2).** The busy guest runs with **BPL1MOD 0**,
so from its fifth open line the bitplane pointer runs off into zeroed
RAM and the displayed playfield is **uniform** — which means the 194
cyc/CCK was measured with Denise's colour shortcut (`den_pf_quiet`)
active for most in-window periods. **A real bitmap display (Kickstart)
costs MORE per CCK**, so the figure Q-DN-COST would target is not the one
we have. The first thing that release owes is a **re-measure on a
non-uniform guest** (BPL1MOD −40 or a per-frame BPL1PT reload) — which is
itself a target session before any code.

**Cost & risk.** **Highest.** It touches the pixel pipeline whose every
convention (C-DN1…C-DN8, C-DS9) was decided against the Hardware Manual;
the collapsed loop is a structural trade against ratified checks (8),
(11) and C-DS9's single-guard invariant — an §6.3 change needing its own
ADR (Q-DN-COST), an equivalence proof (the 24+ Denise-state goldens
reproduced byte-for-byte), a blind Gate 2, and likely more than one
release. §7.3: this is the **most** fidelity-sensitive work in the
project.

---

## Neither alone is a sure close; together they clear it with margin

| path | busy + output (projected) | fidelity risk | releases |
|---|---:|---|---|
| 16-bpp alone | ~1.20× | none | 1, small |
| den_tick −25% alone | ~1.26× | high | ≥1, large + a re-measure first |
| **16-bpp then den_tick −25%** | **~1.30×** | none, then high | 2 |

16-bpp gets half the gap for free of fidelity risk; if the target
re-measure of 16-bpp lands short of 1.25× (as projected, ~1.20×), a
*smaller* den_tick cut than 25% then finishes it — and by then we also
have 16-bpp's real number and, from Q-DN-COST's own re-measure, den_tick's
real (non-uniform) number.

## Recommendation

**16-bpp first.** Three reasons, in the project's own priority order:

1. **§7.3 (Historical Fidelity first).** 16-bpp has zero model exposure;
   den_tick has the most. When one lever is safe and one is the riskiest
   in the project, the safe one goes first unless it cannot possibly
   help — and 16-bpp halves the exact measured cost.
2. **It is the presentation-side lever ADR-0047 D5 already names as
   Q-DN-COST's first**, "before the model side is touched."
3. **It buys information cheaply.** One small release and one boot give
   the real 16-bpp number; if that reaches the line (1.24-1.25×) it is
   *your* margin decision and we may be done, and if it lands at ~1.20×
   as projected, den_tick then has a smaller, better-understood gap to
   close — and we open Q-DN-COST with a representative guest, not the
   degenerate one.

**Not recommended: den_tick first.** It is the riskiest work in the
project, its measured target is on a non-representative workload (so it
owes a target re-measure before a line of code), and even at −25% it
only *just* reaches 1.25× on the optimistic guest.

**Also on the table, but yours (Manifest §4.5.1), not mine to open:** the
1.25× criterion itself, giving up strict real-time, `arm_freq` above
1.5 GHz (buys margin at the cost of reproducibility and thermals), or a
faster reference board (Roadmap §12's boundary). I flag them for
completeness; my engineering recommendation stays 16-bpp → re-measure →
Q-DN-COST only if still short.
