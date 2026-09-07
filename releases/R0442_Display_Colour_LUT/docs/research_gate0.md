# R0442 (colour LUT) — Gate 0 research record

**Status:** COMPLETE 2026-09-08. **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`. Like R0441, this release decides
**no Amiga hardware behaviour**: the Display Representation (12-bit OCS
colour, 4:4:4) and its mapping to XRGB8888 (ADR-0044 D5) are ratified and
**unchanged**. This release changes only **how** the Pi 4 sink applies that
mapping in the draw path — from an inline per-pixel arithmetic expansion to
a **precomputed 4096-entry lookup table** — producing **byte-identical
output**. Ground truth is arithmetic and the A72's own cost, plus the R0441
target finding. The model is untouched by construction. **Model in force:**
project `.claude/settings.json` — `permissions` only; the session on Opus
4.8 (Gates 0/1); Gate 2 blind on Opus (an amendment to a ratified display
ADR on the critical performance path — rule-13, as R0441).

## Why this release exists (the R0441 finding)

R0441 measured 16-bpp on the board and **refuted the byte-proportionality
hypothesis**: halving the framebuffer store bytes (32→16 bpp) did NOT reduce
the display cost (16-bpp erosion +7.7% ≥ 32-bpp's +6.8%). Combined with the
two prior regressions, three independent attempts have each excluded one
candidate for where the display cost lives:

| attempt | what it eliminated | result |
|---------|--------------------|--------|
| R-PO efficient fill | the store *coalescing* constraint (volatile→batchable) | no change (117≈118) |
| R0441 16-bpp | half the store *bytes* (and half the flush cache-lines) | no change (worse) |
| R0440 DMA | the store *off Core 0* entirely | regression |

**The decisive inference:** the store side is NOT the bottleneck. If it
were, coalescing (R-PO) or halving the bytes (R0441) or offloading the store
(R0440) would each have helped; none did. By elimination the residual is the
**per-pixel work in the draw loop that is not the store** — the source load
and the ~10-op conversion arithmetic. `expand_12_to_xrgb8888`
(`am_fb_rpi4.c:322`) does, per pixel: three shifts+masks to split the 12-bit
word, three `c|(c<<4)` replications, and a three-term pack —
~10 dependent ALU ops with a short dependency chain (r4→r8→pack). The LUT
replaces those ~10 ops with **one L1-cached indexed load**.

## The cost arithmetic — stated, and stated honestly as a hypothesis (§6.4, §7.2)

The erosion is ~7% of a ~30 s run ≈ **2.1 s of Core-0 time** attributable to
the fill. Over the run the fill writes ≈ 1900 fields × 285K pixels ≈ **541M
pixel-writes** (912 units × 313 lines, PAL, ~50 fields/s of Amiga time over
38 s). 2.1 s / 541M ≈ **3.9 ns/pixel ≈ 5.8 A72 cycles/pixel** at 1.5 GHz.

That ~5.8 cyc/pixel budget must cover: the source load, the ~10-op
conversion, the store-address computation, the store, and the loop
overhead — and, amortised across the frame, the per-frame `dc cvac` flush
(`am_fb_rpi4.c:407`), which the LUT does NOT touch; R0441's halved flush
cache-lines with no benefit argue the flush is not the dominant term. Two
honest observations, both recorded so this release is not sold on false
certainty:

1. **The conversion is a plausible but not certain share.** ~10 ALU ops on a
   3-wide out-of-order A72 is not throughput-bound in isolation (the core
   can retire far more), but the conversion carries a **dependency chain**
   per pixel and shares issue slots with the address math and the store; on
   a chain-bound inner loop, collapsing ~10 dependent ops to one load can
   plausibly remove a meaningful fraction of 5.8 cyc/pixel. **Plausible
   recovery: up to roughly half the erosion. This is the hypothesis R0442
   tests — not a projection asserted as fact.**
2. **The LUT does NOT touch the store, the store-address math, or the loop.**
   Since the three prior attempts proved the store is not the bottleneck,
   what remains is exactly the load+convert the LUT attacks — but the loop
   overhead and source load remain. So a *partial* recovery is the honest
   expectation; a full recovery would mean the conversion was nearly the
   whole residual.

**The negative result is itself informative** (as R0441's was). If the LUT
does NOT recover, the residual is not the conversion arithmetic but the
irreducible loop / source-load / scan-out overhead of a CPU-driven
full-frame fill — which redirects the next lever to **dirty-line skipping**
(attack the pixel *count* by redrawing only changed lines — a different
axis, recorded not opened here) or marks the CPU fill's floor a §4.5.1
matter.

## The design (what Gate 1 decides)

### F-LUT-1 — A 4096-entry static table, built once from the ratified mapping

`line->colour[x]` is a 12-bit OCS colour (0x0RGB), so the domain is exactly
**4096 values**. `static uint32_t g_xrgb_lut[4096];` = **16 KB in BSS** (no
heap — ADR-0016 C10 honoured; it is file-static, zero-initialised, filled at
init). `am_fb_rpi4_init` fills it: `for (c=0; c<4096; c++)
g_xrgb_lut[c] = expand_12_to_xrgb8888(c);`. `expand_12_to_xrgb8888` **stays**
(it is now the table's generator and the host-test oracle; No Magic — the
mapping is still stated arithmetic, the table is derived from it, not a
magic blob). The draw path becomes:

```c
*px = g_xrgb_lut[line->colour[x] & 0x0FFFu];
```

The `& 0x0FFF` mask is defensive (a stale/out-of-range source word can never
index out of the 4096-entry table) and documented, not magic.

### F-LUT-2 — Byte-identical output (zero fidelity exposure, §7.3)

By construction `g_xrgb_lut[c] == expand_12_to_xrgb8888(c)` for all 4096 c,
so every pixel written is bit-for-bit what main ships today. **No fidelity
question reaches the board** — the eight bands are a *coherency* check, not a
colour re-verify (unlike R0441, whose RGB565 byte-order was a genuine board
VERIFY; the LUT changes nothing the firmware or the panel sees). Host-testable
exhaustively: assert `g_xrgb_lut[c] == expand_12_to_xrgb8888(c)` over all
4096 c.

### F-LUT-3 — The table's cache residency is the mechanism's premise

16 KB fits the A72's 32 KB L1-D (and certainly the 1 MB shared L2). In
practice only the *distinct colours present on a line* are touched — not the
whole 16 KB every line — so the working set is far smaller than the table and
the indexed load is an L1 hit in the common case, ~4-cycle latency fully
pipelined across independent pixels. This is why the load is expected cheaper
than the arithmetic it replaces; it is stated as the mechanism's premise
(§7.2), and **the premise is exactly what the target measurement confirms or
refutes** — the A72 L1-D is 2-way, so a 16 KB table can occupy one way and
compete with the streaming framebuffer write-allocate for the other; if that
eviction dominated, the LUT would REGRESS, which D3's ship gate
(not-a-regression) and its failure branch (an L1-pressure the premise got
wrong) catch. The measurement is the arbiter, not this premise.

### F-LUT-4 — What the LUT does NOT change

The model (untouched by construction — `git diff` names only
`src/hal/rpi4/`, `tools/`/`CMakeLists.txt` (the host test wiring),
`docs/adr/0044` (the D5 annotation), the release folder and the state file —
never `src/machine/` or `include/aminds/`); the Display Representation and its
12-bit contract; the mapping arithmetic (ADR-0044 D5, unchanged — the table
is derived from it); the display sink boundary `am_display_sink.h`; the host
mock `test_display_sink.c` (it byte-checks the 12-bit lines, not the pixel
format); the geometry (units→columns, vpos→rows, progressive);
single-buffering and the deferrals; the flush (`dc cvac` over height×pitch,
unchanged); the depth (32-bpp XRGB8888 stays on main — R0441's 16-bpp is on
its branch, not merged, and is orthogonal: the LUT could later target the
RGB565 expansion identically if 16-bpp ever ships).

## Sources

- **The model / HAL as it stands (main):** `src/hal/rpi4/am_fb_rpi4.c`
  (`expand_12_to_xrgb8888` :322 — the mapping to make a table of;
  `fb_on_line` :351 — the per-pixel draw loop the LUT replaces one line of;
  the `am_fb_rpi4_t` struct with the granted geometry), `am_fb_rpi4.h` (the
  format contract), `include/aminds/am_display_sink.h` (the board-agnostic
  boundary — a 12-bit line in; unchanged).
- **The R0441 finding:** `research/Platform_Output_Cost/findings.md`
  (byte-proportionality refuted; the cost is per-pixel work on Core 0; the
  colour-LUT and dirty-line-skipping redirect) and
  `releases/R0441_Display_16bpp/tests/target/01-R0441_target.log`.
- **Normative (Manifest):** §21.4 (Platform Output pipelines), §14.4 (the
  HAL owns framebuffer submission), §6.3 (HAL boundaries change by ADR),
  §7.2 (the arithmetic stated), §7.3 (fidelity first — byte-identical here),
  §34.5 (bare-metal validation is Francesco's), ADR-0016 C10 (no heap — the
  table is static BSS).

## What Gate 1 decides (ADR-0050)

The LUT mechanism (F-LUT-1), its byte-identical-output guarantee and the
host oracle test (F-LUT-2), the cache-residency premise (F-LUT-3), the
pre-declared **target acceptance** (Francesco's — a `+lut+audio` threshold,
with the honest projection-uncertainty above and a failure branch that opens
dirty-line skipping), the final RTF-3 rule reading on the result, and the
ADR-0044 D5 draw-path annotation (mapping unchanged; the *mechanism* of
applying it noted as table-driven).
