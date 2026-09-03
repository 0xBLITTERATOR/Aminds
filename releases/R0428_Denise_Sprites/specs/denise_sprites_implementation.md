# R0428 — Technical Specification: the Denise sprite implementation

**Gate:** 3 — Acceptance Test Definition and Implementation (Manifest
§5.1, §5.5, §6.5). Written BEFORE any implementation code, per §4.1.
**Branch:** `release/r0428-denise-sprites`.
**Authority (§11.1):** Manifest → `R0428_Denise_Sprites.md` →
**ADR-0038, RATIFIED by Francesco 2026-09-03** → the acceptance tests →
the code. This document adds NO decision. It restates ADR-0038's D1–D7
by D-number with the code-level rendering each one needs to compile, and
marks **[READING]** every place the ADR was silent or under-determined
and a choice had to be made to produce compilable code. Every [READING]
takes the rendering with the **least invented state** (§6.4) and is
repeated in the Gate 3 notes for Gate 4 to review.

**Model and effort, stated rather than assumed (§7.2).** Configured
model: the `gate-new-mechanism-implementation` subagent's frontmatter
`model: opus` — the Gate Model Policy's rule-13 escalation decided once
by R0428's Gate 0 dependency analysis. This repository's
`.claude/settings.json` carries a `permissions` block and **no model
pin**; the user-level `~/.claude/settings.json` carries `"model":
"opus"`. **Neither settings file contains an `effortLevel` key**, so the
effort actually in force cannot be observed from inside the session and
is recorded as **unobserved** rather than claimed (the R0426/R0427
precedent). No fallback was observed.

**Authority boundary.** Host-testing layer only. No Bare-Metal Target
Validation is performed or simulated; the release is not declared
frozen; the branch is not merged.

---

## S-1 — What this release makes the machine do

The eight sprite channels R0412 fetches into `spr_pos`/`spr_ctl`/
`spr_data`/`spr_datb`/`spr_armed` become VISIBLE. Per channel and per
LORES pixel: a horizontal comparator against HSTART, two
parallel-to-serial converters, a two-bit colour code; per pair, the
attached four-bit code; per period, the fixed inter-sprite priority, the
five BPLCON2 playfield placements, the display-window clip, and the
merge of the winning colour into R0427's per-period `den_line`. The
Display Representation gains a third buffer, `den_spr`, one presence bit
per channel per period, which R0429's collision logic will read.

No sprite armed ⇒ the Display Representation is exactly R0427's.

---

## S-2 — D1 rendered: the state, its C types, its reset

All of it lives in `am_chipset_t` as scalars and fixed arrays. No
pointer, no allocation (`tests/check_no_dynamic_allocation.sh`), so the
seventeen cross-instance `machine_state_equal` determinism suites cover
the whole block for nothing.

| ADR-0038 D1 name | C declaration | where |
|---|---|---|
| `spr_sr_a[8]` | `uint16_t spr_sr_a[8];` | the R0412 sprite block, after `spr_state` |
| `spr_sr_b[8]` | `uint16_t spr_sr_b[8];` | idem |
| `spr_sr_left[8]` | `uint8_t spr_sr_left[8];` | idem |
| `spr_out[8]` | `uint8_t spr_out[8];` | idem |
| `den_spr[2][912]` | `uint8_t den_spr[2][AM_CHIPSET_DEN_LINE_PERIODS];` | the R0427 Denise block, after `den_code` |

**[READING] S-2a — where the five fields SIT.** D1 says "added to
`am_chipset_t`, next to R0412's `spr_*` and R0427's `den_*`" without
fixing an order. The four `spr_*` arrays go at the END of the R0412
block (so R0412's own seven arrays keep their order and offsets) and
`den_spr` immediately after `den_code` (so the three Display
Representation buffers are contiguous and the accessor's three pointers
read the same way). No behaviour rides on either choice; the struct's
SIZE does, and D1 predicts the compiler's figure.

**Growth**, by D1's own arithmetic: 2 × 912 + 8 × (2 + 2 + 1 + 1) =
1,824 + 48 = **1,872 bytes**. `sizeof(am_machine_t)` moves from
1,317,112 and the two RPi4 sites move with it — **the figure written
into `src/hal/rpi4/main.c` and `src/hal/rpi4/mmu.h` is the COMPILER's**,
read from the build, not predicted (D1's own rule; 1,318,984 expected).

**Reset** (`am_chipset_reset`): the four sprite arrays and `den_spr` are
zeroed by loops over their own indices — the **R0427 rendering R-3**,
unchanged and for the same reason (1,856 unrolled lines otherwise); the
loop names these fields and no others, which is the property the
no-memset rule protects. `check_denise_structure.sh`'s new check looks
for an assignment to each named field inside `am_chipset_reset`.

**No new register.** `spr_armed`, `spr_pos`, `spr_ctl`, `spr_data`,
`spr_datb` are R0412's, consumed as stored; `bplcon2` bits 5-0 are
R0427's, consumed here.

---

## S-3 — D2 rendered: nothing new decodes; two fields become consumed

The decode table is **not touched**. What changes is who reads what:

* `bplcon2` bits 5-3 (PF2P2-0) and 2-0 (PF1P2-0) — read by `den_sprites`
  through two new macros in `include/aminds/am_chipset.h`:
  `AM_CHIPSET_BPLCON2_PF2P_SHIFT` (3) with
  `AM_CHIPSET_BPLCON2_PF2P_MASK` ($0038) and
  `AM_CHIPSET_BPLCON2_PF1P_MASK` ($0007). `AM_CHIPSET_BPLCON2_PF2PRI`
  is R0427's and is unchanged.
* `spr_ctl[odd] & $0080` (ATT) — read through the new
  `AM_CHIPSET_SPRCTL_ATT` macro.
* SPRxCTL bit 3 (SRC-3) — still **not** consumed (F-DS12: it is ECS's
  SHSH0). The stored-not-consumed row stays.

Writes during display land immediately and take effect at the next
period (C-DS5) — no code is needed for that: `den_tick` reads the
registers per period, exactly as R0427's C-DN1 already arranges.

---

## S-4 — D3 rendered: the sprite phase inside `den_tick`

### S-4.1 One helper, one call site

```c
static uint16_t den_sprites(am_chipset_t *chipset, unsigned q, uint16_t p,
                            int in_window, uint16_t rgb, uint8_t code,
                            uint8_t pf1, uint8_t pf2, uint8_t *out_present);
```

Called from **exactly one site** — inside `den_tick`'s per-period loop,
between ADR-0037 D3's step 5 (colour selection) and step 6 (emit).
Returns the period's MERGED colour and writes the eight presence bits
through `out_present`.

**[READING] S-4a — the helper's parameter list.** D8 fixes the helper's
name, its single call site, and that it "returns the merged colour and
the presence byte"; the parameter list is this specification's. Every
parameter is a value `den_tick` has already computed for the period —
`q` (the pixel-boundary test), `p` (the lores position the comparator
needs), `in_window`, and the playfield's `rgb`/`code`/`pf1`/`pf2`. The
helper reads `chipset` for the sprite registers, `den_color[]` and
`bplcon0`/`bplcon2`, and writes only the D1 sprite scalars. Nothing is
re-derived: `p` is not recomputed, the window is not recompared, and the
odd/even playfield split is not re-extracted (D8's C2 forbids it, which
is why `den_colour` is widened in S-5).

### S-4.2 Step 1 — the pixel boundary, `q` even only

Sprites are LORES objects whatever the playfield's resolution (F-DS9),
so the boundary work runs when `(q & 1) == 0` — the two lores positions
of a colour clock are its periods 0 and 2, and `p = 2·hpos + (q >= 2)`
is exactly the position of each. On odd `q` the `spr_out[]` latches
HOLD, which is what makes a sprite pixel two identical hires periods.
**Note the difference from ADR-0037 D3 step 1's playfield case A**,
which shifts every period in HIRES: the sprite path never does, and the
condition is `(q & 1) == 0` with no `hires` term.

For each channel `n` = 0…7, in this order:

1. **Match.**
   `HSTART_n = ((spr_pos[n] & $00FF) << 1) | (spr_ctl[n] & 1)`
   — nine bits of LORES pixels (F-SP3/F-DS4). If `spr_armed[n]` **and
   `p == HSTART_n`** (offset 0 — the sprite comparator and the window
   comparator share one axis; ADR-0038 D3's B1/attempt-3-C1 derivation,
   C-DS1): `spr_sr_a[n] := spr_data[n]`, `spr_sr_b[n] := spr_datb[n]`,
   `spr_sr_left[n] := 16`. A match while the converter is still shifting
   RELOADS it (C-DS2) — the assignment is unconditional on
   `spr_sr_left`.
2. **Shift.** If `spr_sr_left[n] > 0`:
   `spr_out[n] := ((spr_sr_b[n] >> 15) & 1) << 1 | ((spr_sr_a[n] >> 15) & 1)`
   (bit 0 = DATA's bit, bit 1 = DATB's — F-DS5); then both converters
   `<<= 1` and `spr_sr_left[n] -= 1`. Else `spr_out[n] := 0` — the
   converter has emitted all sixteen and is transparent until the next
   load (F-DS3).

   The match's own pixel emits bit 15 (node00CD), which is why the load
   and the shift are in this order inside the same boundary.

**A CTL write mid-shift (C-DS10):** nothing is written here for it.
`am_chipset_custom_write`'s SPRxCTL case already clears `spr_armed`
(R0412), so no FURTHER load happens; the converters are untouched and
the current sixteen bits finish. Figure 4-13 wires the ARM latch's reset
into the load gate only; node00C8's "or to the screen" is the recorded
outlier.

**Line boundary (C-DS7):** nothing is added to `den_tick`'s hpos-0
block. The converters keep shifting across it exactly as R0427's do.

### S-4.3 Step 2 — codes and presence, EVERY period

```
present := 0
for n in 0..7: if spr_out[n] != 0 then present |= 1 << n
*out_present := present
```

Each channel's OWN code, attach or not (C-DS4), window-independent,
recorded on every period including the border. This is written before
any early return, so `den_spr` always receives it.

### S-4.4 Step 3 — the winner

Scan the four pairs `k` = 0…3 in order; within a pair the even channel
before the odd. `att_k := (spr_ctl[2k+1] & AM_CHIPSET_SPRCTL_ATT) != 0`.

* **attached**: `code4 := spr_out[2k+1] << 2 | spr_out[2k]`. If
  `code4 != 0` the pair is the winning OBJECT, colour
  `den_color[16 + code4]`, group `g := k`. The partner-absent cases fall
  out of the same arithmetic (C-DS3): even alone → 1–3 → registers
  17–19; odd alone → 4, 8, 12 → registers 20, 24, 28 (node00C6's revert
  sentence).
* **unattached**: if `spr_out[2k] != 0` the even channel wins with
  colour `den_color[16 + 4k + spr_out[2k]]`; else if
  `spr_out[2k+1] != 0` the odd channel wins with
  `den_color[16 + 4k + spr_out[2k+1]]`. Group `g := k` either way.

Scanning in this order IS "the present object with the lowest channel
number" (node0156), and the group is `channel / 2` = `k` in every case
(node0157) — one expression, not two.

If no object is present, **or** `in_window` is false (F-DS7 — the border
hides sprites too), `den_sprites` returns `rgb` unchanged and D4 is
skipped.

---

## S-5 — D4 rendered: the video priority resolver

`v1 := bplcon2 & AM_CHIPSET_BPLCON2_PF1P_MASK`,
`v2 := (bplcon2 & AM_CHIPSET_BPLCON2_PF2P_MASK) >> 3`.
**A sprite group `g` is in front of playfield PFn iff `g < vn`**
(Table 7-2).

* **Dual playfield** (`bplcon0 & DBLPF`): PF1 present iff `pf1 != 0`,
  PF2 present iff `pf2 != 0`. Let
  `pf1_blocks := (pf1 != 0) && !(g < v1)` and
  `pf2_blocks := (pf2 != 0) && !(g < v2)` — the set B of D4.
  - neither blocks → the sprite's colour;
  - only PF1 blocks → `den_color[pf1]`;
  - only PF2 blocks → `den_color[8 + pf2]`;
  - both block → `rgb` (R0427's combined colour: PF2PRI's order between
    the two playfields, unchanged).

  The one-playfield cases are node0159's own worked case and its mirror
  (Figure 7-3): PF2PRI = 1, PF2P = 010, PF1P = 000, sprite group 0 →
  PF1 blocks, PF2 does not → **PF1's own colour**, not `rgb`.
* **Single playfield**: the playfield is present iff R0427's planar
  `code != 0`, and its placement is **PF2P** (node0159's "Be careful"
  box); `v1` is not consulted. If the playfield is absent or `g < v2` →
  the sprite's colour; otherwise `rgb` (HAM and EHB included — in single
  mode the playfield's own colour IS the combined one).

### S-5.1 `den_colour`'s widened signature (D8's C2)

```c
static uint16_t den_colour(const am_chipset_t *chipset, uint8_t b,
                           uint8_t *out_code, uint8_t *out_pf1, uint8_t *out_pf2);
```

`*out_pf1`/`*out_pf2` are the dual-playfield odd/even codes in dual
mode and **0 in every other mode** — DEFINED in all modes, so D4's
single-playfield branch never reads an undefined value even though it
does not use them. `den_sprites` must NOT re-extract them from `code`:
ADR-0037 D4 step 1's odd/even split has exactly one spelling.
`den_tick`'s border branch sets `code = pf1 = pf2 = 0` itself, since
`den_colour` is not called there.

### S-5.2 The HAM hold (C-DS9) — the one change to step 6

ADR-0037 D3 step 6 becomes:

```
merged := den_sprites(..., rgb, code, pf1, pf2, &present)
if den_units < AM_CHIPSET_DEN_LINE_PERIODS:
    den_line[den_cur][den_units] := merged
    den_code[den_cur][den_units] := code        (unchanged: the PLANAR code)
    den_spr [den_cur][den_units] := present
    den_units += 1
den_hold := rgb                                  (the PLAYFIELD colour)
```

`den_hold` takes the PLAYFIELD path's colour, not the merged one — a
convention over an OVERRIDDEN sentence (node008F's "the color of the
pixel immediately to the left"), whose discriminator is the same node's
placement of the hold in "the color output circuitry" that follows the
bitplanes, plus Figure 4-13's "output to video priority" DOWNSTREAM of
it. `check_denise_structure.sh` pins the single assignment site.

With no sprite armed, `merged == rgb` at every period, so R0427's frozen
behaviour is unchanged — which is what makes obligation 10 achievable.

---

## S-6 — D5 rendered: the third buffer and the accessor's third pointer

`am_display_line_t` gains

```c
const uint8_t *sprites;   /* `units` entries, bit n = sprite n present */
```

filled by `am_chipset_display_line` from `den_spr[den_cur ^ 1]`,
recomputing nothing, under the SAME borrowed-pointer lifetime contract
C-DN8 already states for `colour` and `code`. Its reader is the host
harness: R0429's collision logic runs inside the machine and reads
`den_spr` directly (D5's C9).

**[READING] S-6a — where `sprites` sits in the struct.** D5 names the
field and its type, not its position. It goes after `code`, so the three
buffer pointers appear in the order the D1 table lists their buffers.
The struct is a value type filled by the accessor; no ABI is frozen.

---

## S-7 — D6 rendered: the order is now a CONSTRAINT

`spr_tick` before `den_tick` before `blt_tick` — **already true** in
`am_chipset_tick` and **already asserted by name** by
`check_denise_structure.sh` check (1) (D8's C10a). What changes is the
comment at the call site: the freedom ADR-0037 D6 recorded becomes the
constraint ADR-0038 D6 states, because `spr_tick` lands a line's
DATA/DATB at colour clocks $15–$33 and `den_tick` compares and shifts in
the same tick. The same holds for `cop_tick` → `den_tick`. **No code
moves.**

---

## S-8 — D7 rendered: what stays stored

SRC-3 (SPRxCTL bit 3): stored, not consumed — F-DS12's ECS explanation
stands. CLXCON $098 / CLXDAT $00E: still the window's placeholder,
R0429's. ECS sprite features: excluded. Sprite DMA sequencing,
VSTART/VSTOP, reuse, the field restart: R0412's, untouched — this
release adds no line to `spr_tick`.

---

## S-9 — Acceptance tests: one named group per D8 Gate 4 obligation

`tests/machine/test_denise_sprites.c`, registered in `CMakeLists.txt` as
`test_denise_sprites`, in `add_test(NAME denise_sprites …)` and in the
`verify` target. **Fourteen groups**, one per D8 obligation, in D8's own
order (1–11 with 9a/9b/9c between 9 and 10):

| group | D8 obligation | oracle |
|---|---|---|
| 1 | sprite_display.asm as a real program | node02D2, assembled from the corpus text and RUN on the model's 68000; the spaceship at lines 109–113, lores 192–207, colours from node00BC's own descriptor words |
| 2 | attachment | node00C6's SPRITE0/SPRITE1 data and the manual's own printed five-line picture `0000154444510000` …; the revert sentence (17–19 / 20, 24, 28) |
| 3 | fixed priority | node0156/Figure 4-11: the lower number in front; sprite 7 behind sprite 0; a transparent pixel of the front sprite shows the one behind (node00B7) |
| 4 | placements | node0159's worked case (Figure 7-3) branch by branch; Table 7-2 for every v with groups 0–3; the "Be careful" box (single playfield uses PF2P); BPLCON2 = 0 |
| 5 | clipping | F-DS7: a sprite straddling HSTART and HSTOP, and one on a line outside VSTART–VSTOP; presence recorded everywhere (D5) |
| 6 | no-data behaviour | node00BE's vertical bar (SPREN cleared mid-sprite, on the real program's machine); node00C7's manual mode (DATB then DATA), the CTL write that ends it, the POS write that moves it |
| 7 | serialization facts | F-DS3/F-DS9/F-DS13: sixteen lores pixels, two identical periods each in BOTH resolutions, the seventeenth transparent, a later POS rewrite inert, an earlier one reloading (C-DS2) |
| 8 | coordinate axis (C-DS1) | HSTART 129 = DIWSTRT $81's first window pixel; HSTART 128 clipped; SH0 = one lores pixel; **node02D3's own limits driven through the real program's sprite structure** — POS byte 64 and 215, VSTART 44…238 with VSTOP = VSTART + 6 |
| 9 | HAM hold (C-DS9) | a HAM line with and without a sprite over it: the pixels to the right are identical |
| 9a | three one-assertion cases | ATT in an EVEN CTL is inert (node003F); `den_spr` carries each channel's OWN bit under attach (C-DS4); a Copper MOVE to BPLCON2 at w changes the placement from w's first period (C-DS5/C-DS8) |
| 9b | line-end crossing (C-DS7) | a sprite matched at lores 450: the first pixels at the end of line N, the rest at positions 0… of line N+1, presence in both, no reset |
| 9c | CTL mid-shift (C-DS10) | a CTL write inside the sixteen pixels: the rest of THIS line still emitted, nothing on the next |
| 10 | invariance | the three chapter-3 listings with no sprite armed; `den_spr` all zero and the sprite state all zero, so `den_sprites` returned `rgb` at every period; two machines byte-identical after a PAL frame with sprites, display and Copper live; reset zeroes |
| 11 | structural | `tests/check_denise_structure.sh` — this file's group 11 asserts the RUNTIME consequences and names the script |

Group 11's script gains **exactly four new checks** (D8's own list; its
check (1) already asserts `spr_tick` < `den_tick` < `blt_tick`):

* **(8)** the `den_spr` bound — one assignment outside reset, inside the
  `AM_CHIPSET_DEN_LINE_PERIODS` guard;
* **(9)** the five R0428 reset lines;
* **(10)** `den_sprites` called from exactly ONE site, in `den_tick`;
* **(11)** `den_hold` assigned outside reset at exactly ONE site, from
  the PLAYFIELD colour (C-DS9).

**Bare-Metal Target Validation this release will eventually need**
(noted, **NOT performed** — Manifest §5.5's dual layer, and the step is
Francesco's alone): once the Platform Output milestone gives the machine
a physical display path, a target run must show (a) node02D2's
spaceship on a real monitor at the position and in the colours chapter 4
prints, (b) node02D3's bounce touching both window edges — the single
strongest available check on C-DS1's ±1 residual — and (c) that the
per-period sprite work (eight comparisons and shifts at each lores
boundary, four pair evaluations and one resolver per period) still fits
Core 0's line budget on the Pi 4, which is C-DN8's own reopening
trigger. **Nothing in R0428 can be validated on target before that
milestone exists**: this release produces no pixel on any pin.

---

## S-10 — Out of scope, restated so the tests do not drift

Collision (CLXCON/CLXDAT) — R0429, which reads `den_spr` and `den_code`.
SRC-3. ECS sprite features (SuperHires positioning, 70 ns sprites,
BPLCON3/4, FMODE). Interlace timing. Light pen, genlock, ZD. Physical
output. Sprite DMA sequencing, VSTART/VSTOP, reuse and the field restart
are R0412's and are not re-modelled — this release adds no line to
`spr_tick` and no row to the decode table.
