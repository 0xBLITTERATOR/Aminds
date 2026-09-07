# R0441 — Gate 3 implementation notes (the 16-bpp framebuffer, RGB565)

**Gate:** 3 — Acceptance Test Definition and Implementation, per the
Aminds Development Manifest v1.3 §5.1, §5.5, §6.5.
**Branch:** `release/r0441-display-16bpp`, cut from `main` at
**`ecfc8159`**. **Three commits. Not merged, not pushed.**

| commit | what |
|---|---|
| `ca035ce1` | the acceptance test FIRST, UNWIRED — `test_rgb565.c`, authored and committed before any implementation; it does not yet compile (the function it names does not exist) and is not yet in `verify` |
| `b390faa6` | the implementation (spec §1–§2) and wiring the test into `verify` |
| `36564aac` | the D6 representative busy guest — a PARALLEL research charge, its own files, changes no shipped code |
| (these notes) | Gate 3 record — written into the release folder, uncommitted at the time of writing |

**Authority followed (§11.1):** Manifest → ADR-0049 (RATIFIED
2026-09-07, D1–D8) → `specs/display_16bpp.md` → the acceptance test →
the code. C-1/C-2/C-3 (Gate 2's three conditions, already folded into the
spec) were implemented as decisions, not left to the implementer.

**Model and effort, stated not assumed (§7.2).** Configured model: the
`gate-new-mechanism-implementation` subagent's own frontmatter
`model: opus` — R0441's rule-13 escalation for an amendment to a ratified
display ADR with a bring-up VERIFY (as R0436/R0440). This repository's
`.claude/settings.json` carries a `permissions` block and no model pin /
no `fallbackModel`; the user-level `~/.claude/settings.json` carries no
`effortLevel`, so the effort actually applied is **unobserved** and
recorded as such rather than claimed. No fallback observed.

**Authority boundary observed.** Host-testing layer only. **No
Bare-Metal Target Validation was performed or simulated** — the granted
depth/pitch/order and the RGB565-vs-BGR565 byte order are Francesco's
board session (§34.5, the VERIFY list in §7 below). **The release is NOT
declared frozen**: Gates 4 and 5 remain separate, explicit steps. No
`src/machine/`, `include/aminds/`, host mock, sink boundary, `mmu.c`,
audio device, ADR-0049 or ADR-0044 change (verified,
`git diff --stat main..HEAD -- src/machine include/aminds
tests/machine/test_display_sink.c src/hal/rpi4/mmu.c` is empty).

---

## 1. Order of work (§4.1, §5.1)

1. **Acceptance test first** (`ca035ce1`): `test_rgb565.c`, committed
   unwired, compiled to prove it FAILS (`implicit declaration of
   ‘expand_12_to_rgb565’`) — the function did not exist yet.
2. **Implementation** (`b390faa6`): spec §1 (the sink) and §2 (main.c),
   then wiring the now-compiling test into `verify`.
3. **Mutation testing** (§4), one at a time on the working tree, each
   reverted, the source verified byte-identical after.
4. **The D6 parallel guest** (`36564aac`), authored alongside, not gating.
5. These notes.

## 2. What changed (spec §1–§2, ADR-0049 D1–D3, D8)

**`src/hal/rpi4/am_fb_rpi4.c`**
- `expand_12_to_rgb565` added **beside** the KEPT `expand_12_to_xrgb8888`
  (C-1 — both expansions and both store widths retained). The D1
  bit-replication: `r5=(r4<<1)|(r4>>3)`, `g6=(g4<<2)|(g4>>2)`,
  `b5=(b4<<1)|(b4>>3)`, packed `(r5<<11)|(g6<<5)|b5`. **CCR/formula
  origin:** not a CPU CCR — this is the ADR-0044 D5 `c|c<<4` 4→8
  bit-replication idiom **generalised** to 4→5 / 4→6 (D1); reused idiom,
  newly derived shifts, stated in the function comment (No Magic §7.2).
- `AM_FB_RPI4_RGB565_SWAP` compile-time BGR565 swap (D2 item 3).
- `fb_on_line` **branches on the granted `fb->depth`**: 16 → RGB565 +
  `uint16` store at `row + x*2`; else XRGB8888 + `uint32` at `row + x*4`.
  `row = fb->base + vpos * fb->pitch` (the **granted** pitch). C-1.
- `am_fb_rpi4_init` requests depth 16 (Set depth `0x48005`) + pixel order
  (Set pixel order `0x48006`) and **READS BACK** the granted depth AND
  pixel-order response words into `fb->depth` / `fb->order` (C-2 — no
  longer `fb->depth = AM_FB_RPI4_REQ_DEPTH`). New fixed response indices
  `MBOX_DEPTH_IDX 15`, `MBOX_ORDER_IDX 19` (derivation in the comment).
  Refuses a granted depth that is neither 16 nor 32.

**`src/hal/rpi4/am_fb_rpi4.h`**
- `AM_FB_RPI4_REQ_DEPTH 32u → 16u` with the D3 format-contract comment;
  new `order` struct field; RGB565 layout documented.

**`src/hal/rpi4/main.c`**
- The bands stage prints `[R0441] fb: granted depth/pitch/order/path`.
- `efficient_on_line` (the shippable fill the +fb16+audio acceptance is
  measured on) **branches on `fb->depth`** — required for correctness:
  a 4-byte store at 16-bpp would overrun the ~912×2 pitch (see D-1).
- The R-PO stage prints **BOTH thresholds, unconflated** (D4 ship gate
  `+fb16+audio ≥ 120`; D5 RTF-3 rule ≥ 1.25×) and the validity criterion
  (none flat within ±1, none below 124).

**`tools/check_rpi4_driver_syntax.sh`**: compiles+runs `test_rgb565.c`
inside `verify` (it must EXECUTE, not just syntax-check).

**Project conventions (CPU_MILESTONE_STATE.md form):**
- **MASK/MATCH:** n/a — this release adds no opcode/dispatch entry; the
  model side is untouched by construction.
- **CCR formula:** n/a as a CPU CCR; the colour-expansion formula's origin
  is stated above (reused idiom, newly-derived 4→5/4→6 shifts).
- **Fallible-operation count:** 0 new — `expand_12_to_rgb565` is total
  (pure arithmetic, no bus, no fault); `am_fb_rpi4_init` gains one refusal
  path (granted depth ∉ {16,32}) but issues no CPU-visible exception.
- **A7-aliasing:** n/a — no CPU register or stack behaviour touched.
- **PC advancement:** n/a — no instruction.
- **Test/check counts:** +1 host test (`test_rgb565.c`), one `[PASS]`
  line in `verify` (§5).

## 3. The host acceptance test (spec §3, D3)

`releases/R0441_Display_16bpp/tests/host/test_rgb565.c` `#include`s the
sink translation unit so it exercises the **real static** functions (a
change to the shipped arithmetic is what the assertions guard, not a
copy). Built with the DEFAULT (no-swap) RGB565 packing; the board
byte/bit order is a D2 VERIFY, not host-testable. Assertions:

1. **Sample colours:** `0x000→0x0000`, `0xF00→0xF800`, `0x0F0→0x07E0`,
   `0x00F→0x001F`, `0xFFF→0xFFFF`.
2. **Per-channel injectivity:** r5, g6, b5 each give 16 distinct outputs
   over their 16 inputs, and hit 0 and their per-channel max (31/63/31).
3. **Composite injectivity, EXHAUSTIVE:** all 4096 OCS colours map to
   4096 distinct RGB565 words (F-16-2 lossless — checked, not sampled).
4. **The XRGB8888 fallback is UNCHANGED (C-1):** `0xF00→0x000000FF`
   (R in the low byte), `0x00F→0x00FF0000`, `0xFFF→0x00FFFFFF`, `0x000→0`.

Result inside `verify`:
`[PASS] R0441 RGB565 mapping: 5 samples, 3 channels injective, 4096/4096
OCS distinct, XRGB8888 fallback unchanged`.

## 4. Mutation testing (§6)

Each mutation applied to the working tree one at a time, the host test
(and, for the two host-blind ones, the cross build) run, the source
reverted and verified byte-identical (`git diff --quiet` clean) after
each. Baseline before each: the test PASSES.

| # | mutation | caught by | detail |
|---|---|---|---|
| **M1** | `g6 = (g4<<2)|(g4>>1)` (shift `>>1` not `>>2`) | **host test** | g6 injectivity collisions (8,9 / 10,11 / 12,13 / 14,15) + many composite collisions |
| **M2** | `r5 = (r4<<1)` (drop `|(r4>>3)`) | **host test** | r5 STAYS injective (no r5-collision fired), but caught by samples `rgb565(0xF00)` got `0xF000`, `rgb565(0xFFF)` got `0xF7FF`, and endpoint `r5(15)=30≠31`. **Recorded: injective but not 0xF→max; caught by the sample/endpoint assertions, not by injectivity** — exactly the case the spec asked to check |
| **M3** | RGB565 field packing wrong: `(g6<<6)` not `(g6<<5)` (G in wrong bits) | **host test** | `rgb565(0x0F0)` got `0x0FC0≠0x07E0`, `rgb565(0xFFF)` got `0xFFDF`, endpoint `g6(15)=62≠63` |
| **M4** | the fb_on_line depth branch inverted (16 uses the 4-byte store) | **BOARD ONLY (D2 VERIFY)** | host test still PASSES, cross build green — the store-width branch is only exercised drawing pixels; the eight-band capture reveals it (corrupt/misaligned bands) |
| **M5** | granted-depth read-back reverted to the request echo (`fb->depth = AM_FB_RPI4_REQ_DEPTH`) | **BOARD ONLY (D2 VERIFY)** | host test still PASSES, cross build green — `init` is not exercised host-side; only if the firmware grants 32 while the code claims 16 does the mismatch appear, which is the granted-depth print + bands capture |

**Recorded honestly:** M1/M2/M3 are caught host-side by
`test_rgb565.c`; **M4 and M5 are D2 board-only VERIFYs** — the host test
covers the mapping arithmetic (its stated scope, spec §3), not the
store-width branch or the mailbox read-back, which are the board's
(bands capture / granted-depth print). This is the honest coverage
boundary, not a gap to paper over.

## 5. Verification (Gate 3/4)

| check | result |
|---|---|
| `cmake --build build --target verify` | **28,685 [PASS] / 0 [FAIL]**, exit 0. The single new line is `test_rgb565.c`'s `[PASS]`; no golden and no model suite changed |
| `test_rgb565.c` inside `verify` | compiled freestanding + RUN, PASS |
| `test_display_sink` (the host mock) | green, **file unmodified** (it tests the 12-bit line, not the format) |
| `git diff --stat main..HEAD` (shipped) | only `src/hal/rpi4/` (3 files), `tools/` (1), the release folder (the test) |
| `sizeof(am_machine_t)` | **1,319,016** — unchanged; `main.c`'s `_Static_assert` compiles green in both cross builds |
| `cmake --build build-rpi4` | **green** (only the pre-existing `-Wstringop-overflow` on `g_dump` and the RWX LOAD-segment linker note, from files this release does not alter) |
| `cmake --build build-rpi4-pmu` | **green** (same two pre-existing notes) |

**Shipped kernels — NOT byte-identical (the sink changed), recorded:**

| image | size | sha256 |
|---|---|---|
| `build-rpi4/kernel8.img` | **517,256** | `651acab0e789a1ca7cba6e0a47946a1d397d341581ca20032a6f55b1ac5a8df5` |
| `build-rpi4-pmu/kernel8.img` | **525,884** | `e43fa01d72c4f2f3d094bf3b159ba4220699c47c3b6fc377b4108c796b601aa8` |

(The pre-R0441 `main@ecfc8159` kernels were not rebuilt this session to
avoid churning the configured cross build dirs; "not byte-identical" is
by construction — the draw path and the requested depth changed. A
recorded limitation, not a gap.)

## 6. Deviations (rule 14)

**D-1 — `efficient_on_line` (main.c) was made depth-correct, which is
inside the R-PO stage's bounds and REQUIRED for correctness.** The spec
§2 lists "the R-PO stage" as a main.c change; the R-PO acceptance number
(+fb16+audio) is measured on this efficient fill, and a `uint32` store at
16-bpp would overrun the ~912×2 granted pitch and corrupt adjacent rows.
It now branches on `fb->depth` exactly as the real sink does, inlining
the RGB565 expansion as it already inlined the XRGB one (to let the
compiler batch). Recorded rather than treated as out of scope — it is a
memory-safety requirement of the very measurement D4 defines.

**D-2 — `am_fb_rpi4_t` gains one field (`order`) and the sink captures
two granted response words.** D8 authorises "expose granted
depth/pitch/order for main.c"; the pixel-order print (D2 item 3, spec §2)
needs the granted order captured, as C-2 needs the granted depth. Within
bounds; noted because it is a struct change (host `test_display_sink.c`
does not include this header, so the mock is unaffected — verified).

**D-3 — the release document, the state file, ADR-0049 and ADR-0044 are
NOT touched at Gate 3**, per the instruction. Any carry-forward is the
orchestrating session's at Gate 4/5.

**No MC68000 / Amiga hardware behaviour was uncertain (§6.4).** This
release decides no model behaviour. Every mailbox tag/bit written carries
in the stored source `releases/R0440_.../docs/sources/
firmware_mailbox_property_interface.md`: Set depth `0x00048005` ("may be
the previous depth or 0 for unsupported"), Set pixel order `0x00048006`
(state 0x0=BGR / 0x1=RGB, "must be checked"), Get pitch `0x00040008`,
Allocate `0x00040001`. No §6.4 stop-and-flag was triggered; spec and
stored source do not disagree.

## 7. Bare-Metal Target Validation this release will eventually need
(ADR-0049 D2/D4/D5 — Francesco's session, one boot)

**Bands stage — the byte/bit-order VERIFY (D2 item 3).** Expect eight
clean horizontal stripes (red, green, blue, yellow, cyan, magenta,
white, orange), and the new line:

```
[R0441] fb: granted depth=<16|32> pitch=<...> order=<RGB|BGR> path=<rgb565|xrgb8888 fallback>
```

- **A red band showing BLUE** ⇒ the board wants BGR565 ⇒ rebuild with
  `-DAM_FB_RPI4_RGB565_SWAP` and re-capture (M4/M5's board tell too).
- **`path=xrgb8888 fallback` / `depth=32`** ⇒ the firmware refused 16;
  the sink correctly falls back and the R-PO acceptance below is VOID
  (a new session), per D2 item 1.

**R-PO stage — the acceptance and the rule (D4/D5).** Expect:

```
[R-PO] fb base=0x... pitch=<...> <w>x<h>@<16|32>bpp order=<RGB|BGR>
[R-PO] EFFICIENT fill (+fb16 when depth=16): +fbeff=<N>  +fbeff+audio=<N> (vs none <N>)
        D4 SHIP GATE: +fb16+audio >=120 SHIPS, <120 NOT shipped (byte-proportionality reopened).
        D5 RTF-3 RULE: >=125 (1.25x) CLOSES RTF-3; 124-125 is Francesco's margin; below the 124 band opens Q-DN-COST (Lever B) with the D6 busy guest.
        VALIDITY (D4): the none controls must be FLAT within +/-1 and NONE below 124, else this block is VOID (new session).
```

- **Validity first:** the four `none` controls flat within ±1, none
  below 124, else the block is void and re-run in a new session.
- **D4 ship gate (Francesco's):** `+fb16+audio ≥ 120` → SHIPS; `< 120` →
  NOT shipped (sink stays 32-bpp XRGB8888), byte-proportionality
  hypothesis reopened.
- **D5 RTF-3 rule (read after D4 passes):** `≥ 1.25×` closes RTF-3;
  `1.24–1.25×` is Francesco's own recorded margin decision; below the
  1.24× band opens Q-DN-COST (Lever B) with the D6 representative guest —
  a result in `[1.20, 1.24)` both SHIPS and opens Q-DN-COST.

Nothing else. The change adds no register, bus participant, interrupt or
model-visible surface.

## 8. The D6 representative busy guest — parallel status

**AUTHORED, CALIBRATED, GOLDEN COMMITTED**, in parallel and NOT gating
this Gate (commit `36564aac`; record
`research/Representative_Busy_Guest/calibration.md`).
`tests/execution/busy_real.c` is `busy.c` with **exactly** the `BPL1MOD
0 → -40` change (verified: the two guest binaries differ in precisely 2
bytes, the immediate `0x0000→0xFFD8`). The modulo is timing-invariant, so
`DELAY_CAL=707470` needed no recalibration and the committed golden
`tests/execution/frozen/busyreal68k.golden`
(sha256 `5b1cb0db25e1c8dc5a911f3bf6c65f2dac0ee1038a9ad6c4d5f686dfbcbac7c8`)
reproduces busy68k's timeline byte for byte (134,784,170 CCK, 26,885,971
steps) — which is itself the evidence of timing-invariance. The
`busyreal68k` CMake target mirrors `busy68k`, outside `verify`.
**Lever B (Q-DN-COST) stays closed to code**: the quantitative in-window
`den_tick` re-measure on this guest is Lever B's own next step (the board
PMU, Francesco's) and is deliberately NOT done here.

## 9. What is left open

- **The target session** (§7) — Francesco's, by rule.
- **Gate 4** (bounds/hand-off) and **Gate 5** (D4's acceptance then D5's
  rule, applied to the capture) — separate, explicit steps; the release
  is NOT frozen.
- **Lever B's `den_tick` re-measure** on the D6 guest — its own next
  step, not this release's.
- **Nothing uncertain about MC68000 or Amiga hardware behaviour** — this
  release decides none; §6.4 was not triggered.
