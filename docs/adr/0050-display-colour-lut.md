# ADR-0050 — The Pi 4 draw path goes table-driven: a precomputed colour LUT for the 12-bit→XRGB8888 conversion

- **Status:** **RATIFIED by Francesco, 2026-09-08 ("Ratifico").** The D4
  ship bar is the engineering default — **ships iff coherent and not a
  regression** (`+lut` ratio ≥ `+fbeff` within the ±1 band); Francesco set no
  sharper pre-declared `+lut+audio` number, so the not-a-regression rule
  governs (a free, byte-identical improvement is kept regardless of the
  magnitude of the recovery, and the recovery's size still reads D5's RTF-3
  rule). **R0442 Gate 3 opens.** Two blind Opus reviews: attempt 1 FAIL (1 BLOCKING — the
  host-oracle run mechanism as written could not execute — 2 conditions, 5
  minor; all applied, no design change); attempt 2 **PASS WITH CONDITIONS** (0
  blocking; B1 confirmed genuinely fixed, C1/C2/M1–M5 all resolved; 2
  conditions B1-a/B1-b — cite `test_rgb565.c` as git-history/unmerged, and
  flag the host test as novel to `verify` so Gate 3 proves the `-Werror`
  compile+run — both applied). `releases/R0442_Display_Colour_LUT/docs/gate2_review_attempt1.md`.
  Amends **ADR-0044 D5** in the *mechanism* only — the colour mapping
  arithmetic is unchanged and the output is byte-identical; the annotation
  records that the 32-bpp XRGB8888 draw path applies D5's mapping via a
  precomputed table instead of inline. At Gate 5 the review history moves to
  `docs/adr_history.md` and this header is cleaned.
- **Date:** 2026-09-08.
- **Release:** R0442 (Platform Output — the colour LUT). Gate 0 record:
  `releases/R0442_Display_Colour_LUT/docs/research_gate0.md` — F-LUT-1…4.
- **Discharges:** the colour-LUT lever triangulated by the R0441 target
  finding (`research/Platform_Output_Cost/findings.md`) — the first
  presentation-side lever that attacks the term the three prior attempts
  (R0439, R0440, R0441) each proved is NOT the store side, i.e. the
  per-pixel conversion work on Core 0.

## Context

RTF-3's target is busy + output ≥ 1.25×. On the reference config the busy
machine holds ~1.25× with no output and ~1.13–1.16× with it — a ~7–12%
erosion. Three ratified recovery attempts were spent and each **excluded**
one candidate for where that erosion lives (Gate 0's table): the R-PO
efficient fill excluded store *coalescing*, R0441 excluded the store *byte
count* (byte-proportionality refuted), R0440 excluded moving the store *off
Core 0*. The store side is therefore not the bottleneck. **This supersedes the
earlier provisional reading in `findings.md`** — the efficient-fill result had
tentatively concluded the cost was "memory-bandwidth-bound"; R0441 then halved
both the store bytes AND the flush cache-lines with no benefit, refuting that
provisional bandwidth reading. By elimination the
residual is the per-pixel work that is **not** the store — the source load
and `expand_12_to_xrgb8888`'s ~10-op conversion (`am_fb_rpi4.c:322`). This
release replaces that conversion, per pixel, with a single L1-cached indexed
load into a precomputed table. It is a **pure optimisation: byte-identical
output, zero fidelity exposure** — unlike R0441 (a format change with a
board VERIFY), nothing the firmware or the panel sees changes.

The honesty this ADR is built on (Gate 0, §6.4): the ~5.8 cyc/pixel budget
makes the conversion a **plausible but not certain** share of the cost, so
the LUT's benefit is a **hypothesis this release measures**, not a projection
asserted as fact. A negative result is itself informative — it refutes the
conversion-arithmetic hypothesis and redirects the next lever to dirty-line
skipping (D6). This is the same disciplined "the negative result is worth the
session" stance R0441 was run under.

## Decisions

### D1 — The mechanism: a 4096-entry static table built from the ratified mapping

`line->colour[x]` is a 12-bit OCS colour (0x0RGB); the domain is exactly
4096 values. A file-static table

```c
static uint32_t g_xrgb_lut[4096];   /* 16 KB, BSS — no heap (ADR-0016 C10) */
```

is filled once in `am_fb_rpi4_init`, AFTER `expand_12_to_xrgb8888` is
established as its generator:

```c
for (uint32_t c = 0u; c < 4096u; c++) {
    g_xrgb_lut[c] = expand_12_to_xrgb8888((uint16_t)c);
}
```

and the per-pixel draw becomes one masked indexed load:

```c
*px = g_xrgb_lut[line->colour[x] & 0x0FFFu];
```

`expand_12_to_xrgb8888` **stays** — it is now the table's generator and the
host oracle. No Magic (§7.2): the mapping is still stated arithmetic; the
table is *derived* from it at init, never a magic blob. The `& 0x0FFF` mask
is defensive (a stale or out-of-range source word can never index past the
4096-entry table) and documented. `expand_12_to_rgb565` on the R0441 branch
is untouched; if 16-bpp ever ships, the identical table technique applies to
it — noted, not done here.

### D2 — Byte-identical output, guaranteed, and asserted exhaustively host-side

By construction `g_xrgb_lut[c] == expand_12_to_xrgb8888(c)` for all 4096 c,
so every pixel written is bit-for-bit what main ships today. A new host test
`releases/R0442_Display_Colour_LUT/tests/host/test_colour_lut.c`
**`#include`s the driver** (`#include "am_fb_rpi4.c"`, reaching the `static`
`expand_12_to_xrgb8888` directly — the `#include`-the-driver technique of
`test_rgb565.c`, which exists only in git history at commit `ca035ce1`
(`releases/R0441_Display_16bpp/tests/host/test_rgb565.c`), committed unwired
and never merged; the technique is the precedent, not a running test), builds
the table by the same loop and asserts `g_xrgb_lut[c] ==
expand_12_to_xrgb8888(c)` over **all 4096 c** — an exhaustive equivalence, no
sampling. **It is enrolled in `verify` as its own CMake host executable with an
`add_test` entry — the mechanical `add_executable`/`target_link_libraries`
+`add_test` pattern `test_display_sink` uses (`CMakeLists.txt:1074`/`:2620`),
NOT via `tools/check_rpi4_driver_syntax.sh`** (that script is `-fsyntax-only`
and executes nothing, so it cannot run an assertion; R0440/R0441's own host
tests were standalone and unwired, and this release corrects that by wiring
the oracle into `verify` properly). **This is novel to `verify`: it would be
the first *executed* host test over an `src/hal/rpi4/` translation unit (the
existing host tests link the model, not the HAL), so Gate 3 must demonstrate
the hosted compile+link+run is clean under the project's `-Wall -Wextra
-Werror` — no `-Wunused-function` on the driver's statics, the inline A64 asm
assembling on the verify host — before this D2 claim is discharged.** The
board-agnostic boundary `am_display_sink.h` and the host mock
`test_display_sink.c` are **unchanged** (they test the 12-bit line, not the
pixel format). Because the output is identical, the eight-band capture is a
**coherency** check (the table filled, the draw loop wired), **not a colour
re-verify** — there is no fidelity question for the board to answer.

### D3 — The ship rule: a pure optimisation ships iff correct and not a regression

Unlike R0441 (which weighed a format change against a fidelity-neutral
threshold), R0442's output is identical, so there is nothing to trade. The
ship rule is therefore simply:

- **Ships** iff the target boot shows the eight bands **coherent** (the table
  is wired correctly) AND `+lut` is **not a regression** against the inline
  path measured in the same image (`+lut` ratio ≥ `+fbeff` ratio, within the
  ±1 validity band). A pure optimisation that is byte-identical and not
  slower is strictly an improvement to keep.
- **Not shipped** only if it regresses or miscolours (neither expected;
  recorded and branch kept as R0439/R0440/R0441, the shipped path staying the
  inline draw) — a regression would itself be a finding (the table load
  costing more than the arithmetic, i.e. an L1 pressure the residency premise
  F-LUT-3 got wrong).

### D4 — Pre-declared target measurement and acceptance (Francesco's)

**One boot, the R-PO stage, busy guest, frozen R0375 method, reference
config** (force_turbo=1, cool). The matrix is designed so ONE session
discriminates the hypothesis — the LUT's benefit is an **in-image, same-run
delta against the inline path**, so no cross-image baseline is needed
(this is the structural fix for R0441's floor mis-anchoring):

| run | what it is |
|-----|-----------|
| `none` ×4 | busy, no output — the validity control |
| `+fbeff` | the INLINE draw (`expand_12_to_xrgb8888` per pixel) — today's path, the oracle |
| `+lut` | the TABLE draw (`g_xrgb_lut[...]`) — display only |
| `+lut+audio` | table draw + audio tap — the RTF-3 figure |

**Validity: a RELATIVE floor AND the throttle gate.** The block is valid iff
**(a)** the four `none` controls are **flat within ±1 of each other** (no
decay across the session), AND **(b)** `throttled=0x0` (the primary-source
clock-not-capped word from `am_fb_rpi4_query_health`) holds **throughout the
block**. This is the R0441 fix folded in *without* dropping the clock gate:
R0441's error was a mis-anchored **absolute floor** ("none ≥ 124", pinned to
the 32-bpp image's 125) — removed here, because R0442's own code image sets
its own `none` and every reading is a same-image delta against it, so a
session-flat `none` at *any* value is a valid control. But session-flatness
alone would admit a uniformly clock-capped session (flat-but-low, e.g.
`force_turbo` not in effect), so condition (b) — the throttle word every
valid R-PO block has always gated on — stays explicit. A `none` that decays
(thermal), or any `throttled≠0`, voids the block and forces a re-run.

**The measurement of the hypothesis:** `+lut` vs `+fbeff`, same image, same
workload. `+lut` meaningfully better than `+fbeff` → the conversion
arithmetic WAS a real share of the residual (the LUT recovered it). `+lut` ≈
`+fbeff` → the conversion arithmetic is NOT the residual (refuted).

**Acceptance / ship gate:** per D3 — ships iff coherent and `+lut` ≥ `+fbeff`
(not a regression). **The honest projection (Gate 0, a range, the session is
the arbiter): partial recovery, plausibly up to about half the display
erosion; a full recovery is not expected because the loop, source load and
store the LUT does not touch remain.** Francesco's pre-declared number, if he
wants a sharper ship bar than "not a regression," is his to set here at
ratification; the engineering default proposed is the not-a-regression rule
(a free, byte-identical improvement is kept regardless of magnitude).

**Failure branch (the informative negative):** `+lut` ≈ `+fbeff` (no
recovery) → the **conversion-arithmetic hypothesis is refuted**; the LUT
still ships iff not a regression (it is free), but it recovers nothing, and
the residual is the irreducible loop / source-load / scan-out overhead of a
CPU-driven full-frame fill → **dirty-line skipping opens** (D6), a different
axis (attack the pixel *count*, not the per-pixel cost).

### D5 — The RTF-3 rule reading on `+lut+audio` (Francesco's, R0441 D5's shape)

After D4, read the RTF-3 rule on `+lut+audio`:

- **≥ 1.25×** → RTF-3 closes; R0442 freezes as the shipped output path.
- **1.24–1.25× (at the line)** → Francesco's own open, recorded margin
  decision; R0442 ships either way.
- **below the 1.24× band** → R0442 still ships (it is a free improvement if
  `+lut` ≥ `+fbeff`), and the recovery continues down the ladder: **dirty-
  line skipping** (D6) if the LUT gave real recovery (the per-pixel cost is
  now lower and cutting the pixel count compounds it), or Lever B /
  Q-DN-COST (the model-side den_tick cost, ADR-0049 D6's representative
  guest already authored) if the display side is now as low as a CPU fill
  goes. The busy guest stays the referent; no margin revisitation.

### D6 — Dirty-line skipping: recorded as the next presentation-side lever, NOT opened

If the LUT does not close the gap, the remaining presentation-side lever is
to redraw only the display lines whose 12-bit content changed since the last
frame (a per-line change stamp), cutting the pixel *count* rather than the
per-pixel cost — orthogonal to the LUT and compounding with it. It carries
real correctness design (change-detection granularity; Copper mid-frame
COLORxx rewrites must still force the affected lines) and so is **recorded,
not opened**: it lives in the live register with the trigger "R0442 measured
and busy+output still short of 1.25×" and the Platform Output track as owner.

### D7 — Bounds

`src/hal/rpi4/am_fb_rpi4.c` (the static `g_xrgb_lut`, its init fill after
`expand_12_to_xrgb8888`, and the one-line change in `fb_on_line` to index the
table; `expand_12_to_xrgb8888` kept as generator+oracle),
`src/hal/rpi4/main.c` (the R-PO stage prints the `none`/`+fbeff`/`+lut`/
`+lut+audio` matrix and D5's rule text), a new host test under the release's
`tests/host/` **wired into `verify` as its own CMake host executable +
`add_test` (as `test_display_sink` is)**, ADR-0044 (D5 draw-path annotation —
the **32-bpp XRGB8888** path is made table-driven; the mapping arithmetic
unchanged), the release folder, the state file. **No
change to `src/machine/`, `include/aminds/`, the host mock, `mmu.c`, the
audio device, the sink boundary, or the mapping arithmetic.**
`sizeof(am_machine_t)` unchanged by construction; the shipped kernel grows by
~16 KB BSS (the table) plus a few instructions — recorded, not byte-identical
(the sink changed).

## Alternatives considered and rejected

- **(A) Leave the conversion inline (do nothing).** The three prior attempts
  located the cost on the per-pixel work; declining to attack the one term
  not yet tried, when the test is zero-risk and byte-identical, forfeits
  cheap information. Rejected.
- **(B) A smaller table (e.g. per-channel 16-entry LUTs, three loads +
  pack).** Removes the replication arithmetic but keeps the pack and three
  loads — less of the chain collapsed, for a table so small (48 bytes) the
  saving over the full 16 KB table is nil on cache grounds. The full 4096
  table is one load and the whole conversion; simpler and strictly more
  collapsed. Rejected.
- **(C) Dirty-line skipping first.** Higher potential recovery on a static
  display but real correctness complexity (change detection, Copper palette
  rewrites); the LUT is the zero-risk, byte-identical test of the triangulated
  hypothesis and is the smaller correct change. Deferred behind the LUT (D6),
  not rejected.
- **(D) Precompute at build time (a `const` table in .rodata).** Possible, but
  the generator loop at init keeps the mapping arithmetic the single source of
  truth (No Magic) rather than committing 16 KB of opaque constants to the
  binary; the init cost is 4096 iterations, once. Rejected in favour of the
  init-fill.

## Consequences

- The Pi 4 draw path applies ADR-0044 D5's mapping via a 16 KB precomputed
  table; output is byte-identical; the shipped kernel grows ~16 KB BSS.
- If the target shows real recovery, RTF-3's gap narrows (possibly closes),
  and dirty-line skipping (D6) compounds it; if it shows none, the
  conversion-arithmetic hypothesis is refuted and dirty-line skipping becomes
  the lever on a different axis. Either outcome advances the RTF-3 picture for
  one zero-risk session.
- ADR-0044 D5 is annotated in place and dated (mechanism table-driven, mapping
  unchanged). The pacing release and any 16-bpp revival inherit the technique.

## Future implications

- The LUT technique is format-agnostic: an RGB565 or any future pixel format
  gets the same one-load draw path by generating its own table from its own
  expansion function.
- If both the LUT and dirty-line skipping are spent and busy+output is still
  short, the presentation side has reached the floor of a CPU-driven fill and
  the remaining levers are the model side (Q-DN-COST) and the §4.5.1 ladder
  (ADR-0049 D7) — Francesco's.
