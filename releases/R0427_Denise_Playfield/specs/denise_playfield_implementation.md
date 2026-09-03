# R0427 — Technical Specification: the Denise playfield implementation

**Gate:** 3 — Acceptance Test Definition and Implementation (Manifest
§5.1, §5.5, §6.5). Written BEFORE any implementation code, per §4.1.
**Branch:** `release/r0427-denise-playfield`.
**Authority (§11.1):** Manifest → `R0427_Denise_Playfield.md` →
**ADR-0037, RATIFIED by Francesco 2026-09-03** → the acceptance tests →
the code. This document adds NO decision. It restates ADR-0037's D1–D7
by D-number with the code-level rendering each one needs to compile, and
marks **[READING]** every place the ADR was silent or under-determined
and a choice had to be made to produce compilable code. Every [READING]
takes the rendering with the **least invented state** (§6.4) and is
repeated in the Gate 3 notes for Gate 4 to review.

**Model and effort, stated rather than assumed (§7.2).** Configured
model: the `gate-new-mechanism-implementation` subagent's frontmatter
`model: opus` — the Gate Model Policy's rule-13 escalation decided once
by R0427's Gate 0 dependency analysis. This repository's
`.claude/settings.json` carries a `permissions` block and no model pin;
the user-level `~/.claude/settings.json` carries `"model": "opus"`.
**Neither settings file contains an `effortLevel` key**, so the effort
actually in force cannot be observed from inside the session and is
recorded as unobserved rather than claimed (the R0426 precedent, and
the Gate 2 attempt-2 reviewer's own finding about `CLAUDE.md`'s claim).
No fallback was observed.

**Authority boundary.** Host-testing layer only. No Bare-Metal Target
Validation is performed or simulated; the release is not declared
frozen; the branch is not merged.

---

## S-1 — What this release makes the machine do

Denise's playfield pipeline, from the six BPLxDAT landing latches to a
12-bit colour and a six-bit planar code **per hires pixel period**, four
periods per colour clock, kept in `am_chipset_t` as the machine's
**Display Representation** (Manifest §21.3) and read per completed line
through one accessor. No sprite pixel, no priority, no collision, no
physical output (ADR-0037 D9).

---

## S-2 — D1 rendered: the state, its C types, its reset

All of it lives in `am_chipset_t` as scalars and fixed arrays. No
pointer, no allocation (`tests/check_no_dynamic_allocation.sh`), so the
fifteen cross-instance `machine_state_equal` determinism suites cover
the whole block for nothing.

| ADR-0037 D1 name | C declaration | note |
|---|---|---|
| `bplcon1` | `uint16_t bplcon1;` | as written, whole |
| `bplcon2` | `uint16_t bplcon2;` | as written, whole |
| `color[32]` | `uint16_t den_color[32];` | **[READING R-1]** the ADR calls it `color[32]`; the field is spelled `den_color` so that every Denise field carries the engine's own prefix, as `blt_*`, `spr_*`, `aud_*` and `cop_*` do. No behaviour rides on the name; the structural check greps the spelled name. Stored `value & 0x0FFF` |
| `den_sr[6]` | `uint16_t den_sr[6];` | plane 1 at index 0 |
| `den_sr_left` | `uint8_t den_sr_left;` | 16 at a load, 0 = dry |
| `den_out` | `uint8_t den_out;` | bit (i−1) = plane i's held output |
| `den_line_vpos` | `uint16_t den_line_vpos;` | vpos latched at the line's start |
| `den_hist[6]` | `uint64_t den_hist[6];` | bit 0 = this period; tap at most bit 36 |
| `den_hold` | `uint16_t den_hold;` | last EMITTED colour, never cleared |
| `den_line[2][912]` | `uint16_t den_line[2][912];` | 12-bit colours |
| `den_code[2][912]` | `uint8_t den_code[2][912];` | six-bit planar codes |
| `den_cur` | `uint8_t den_cur;` | buffer being built |
| `den_units` | `uint16_t den_units;` | periods emitted so far |
| `den_done_vpos` | `uint16_t den_done_vpos;` | completed line's own number |
| `den_done_units` | `uint16_t den_done_units;` | completed line's length |

`912` is spelled once, as `AM_CHIPSET_DEN_LINE_PERIODS`, and it is
4 × 228 — the NTSC long line, the longest the timing profiles produce
(D3's bound).

**Reset (C-DN6).** Every field above gets its OWN LINE in
`am_chipset_reset`, zero, for the reason the five engine blocks before
it give: reset may not memset the struct (`initialized` must survive)
and one omission is a non-deterministic machine after a RESET
instruction. `check_denise_structure.sh` asserts the spelling; the
acceptance suite asserts the result.

**The one field that is NOT zero when `am_machine_reset` returns** is
`den_units` = 80 (D1's own row, *Gate 2 attempt 3 B1*): `am_machine_reset`
runs twenty colour clocks (four vector fetches = 8 CCK, then Table
8-14's 12-CCK remainder) and `enter_one_cck` ticks the timing BEFORE the
chipset, so those twenty ticks are hpos 1…20 and each emits four
periods. The buffers, `den_hist`, `den_out` and `den_hold` are still
all-zero, because the serializers are dry and `den_color[0]` is 0.

**Growth.** Measured, not estimated, and carried into
`src/hal/rpi4/main.c`'s `_Static_assert` and `src/hal/rpi4/mmu.h`'s
comment (D8 lists both files).

---

## S-3 — D2 rendered: 34 new WRITE selects and their cases

Thirty-four explicit rows in `am_chipset_custom_decode`, the table's own
idiom (C-14, and R0412's forty-eight / R0426's twenty precedent):

| offset | select | write case |
|---|---|---|
| $102 | `AM_CHIPSET_CUSTOM_BPLCON1` | `chipset->bplcon1 = value;` |
| $104 | `AM_CHIPSET_CUSTOM_BPLCON2` | `chipset->bplcon2 = value;` |
| $180 + 2n, n = 0…31 | `AM_CHIPSET_CUSTOM_COLOR00 + n` | `chipset->den_color[reg - COLOR00] = value & 0x0FFF;` |

The 32 colour selects are declared **contiguous and in address order**,
so the write case derives the index from `(reg - AM_CHIPSET_CUSTOM_COLOR00)`
— the BPLxDAT / SPRxPOS precedent, and the only property of a select's
numeric value this file has ever depended on.

$110 BPL1DAT keeps R0410's store AND gains D3's `den_load` call; $112–$11A
are unchanged. $106 BPLCON3, $1E4 DIWHIGH, $07C DENISEID, $098 CLXCON,
$00E CLXDAT are UNCHANGED (ECS / R0429). No READ row is added: all 34 are
write-only (F-DN4), and a read stays the window's placeholder (C-BL10's
owner is unchanged).

**The five witness sites** (D8, *attempt 1 B2 / attempt 2 B2*), each a
CLAIM CORRECTION and not a behaviour change, nothing else in those files
touched:

1. `test_agnus_skeleton.c` — `REG_COLOR00` → `$DFF1F6`, message reworded.
2. `test_sprite_dma.c` — the third neighbour probe `$0180` → `$01F6`.
3. `test_machine_interrupts.c` — `REG_UNCLAIMED_W` → `$DFF1F6`.
4. `test_copper.c` — `OFF_COLOR00` → `OFF_UNCLAIMED` `$01F6` at every use;
   the "vanishes because Denise does not exist yet" message reworded to
   the reserved-block reason.
5. `test_bitplane_dma.c` — `REG_BPLCON1`/`REG_BPLCON2`'s "NOT claimed"
   comments and the `***` "store nothing" assertion turned POSITIVE.

$1F6 is inside $1E6–$1FC, the twelve even offsets node0060's address
table never lists and its terminal rows declare RESERVED; $1FE is listed,
as NO-OP(NULL) (*attempt 2 C1*).

**The comment-only rewordings** D2/D8 enumerate are applied verbatim to
that list and to nothing else: `am_chipset.h`'s BPLCON1/2 "NOT here"
paragraph, its "pure-Denise CONTROL register … stays absent" sentence,
its DIW "stored-not-consumed until Denise" line, its `spr_armed` "until
Denise" → "until R0428", its BPLCON0 field comment above the macros, and
a new R0427 chronicle entry (the dated R0410/R0412 "There is still no
Denise" lines left as written); `am_chipset.c`'s "ABSENT ON PURPOSE"
note, its "keep the window's placeholder until the display release"
sentence, the two "There is no Denise, so nothing here produces a pixel"
block comments, its BPLCON0 write-case comment and its DIWSTRT "dowry"
comment. `test_bitplane_dma.c`'s two DATED messages are left, with the
reason (they describe what R0410 stored, which is still what it stores).

---

## S-4 — D3 rendered: `den_tick`, four hires periods per colour clock

`static void den_tick(am_chipset_t *chipset, const struct am_timing *timing)`.

### S-4.1 The line boundary, first, at hpos 0

```
if (timing->hpos == 0) {
    den_done_units = den_units;        /* 908 PAL, 912 NTSC long — COUNTED */
    den_done_vpos  = den_line_vpos;    /* the finished line's OWN number   */
    den_cur       ^= 1;
    den_units      = 0;
    den_line_vpos  = timing->vpos;
}
```
Nothing else resets: the serializers keep draining, `den_hist` keeps
shifting, `den_hold` keeps the last colour, `den_out` holds. The first
published line is 904 periods on both profiles because hpos 0 of line 0
is the one colour clock no engine observes (`enter_one_cck` ticks the
timing first) — an inherited structural fact, not a Denise rule.

### S-4.2 The per-period loop, q = 0…3

Read once per colour clock from `bplcon0`/`bplcon1`/`bplcon2` (C-DN1
makes every field live at the emit period; reading them at the head of
the colour clock is the same value, because the only writers that could
change them mid-colour-clock — the Copper and the CPU — run outside
`den_tick`):

* `hires` = BPLCON0 bit 15, `bpu` = bits 14-12,
  `homod` = bit 11, `dblpf` = bit 10;
* `pf1h` = BPLCON1 bits 3-0, `pf2h` = bits 7-4;
* `pf2pri` = BPLCON2 bit 6.

**Step 1 — serializer, two cases (D3 step 1, *attempt 1 B3*).**

```
if (hires || (q & 1) == 0) {              /* Case A: a pixel boundary */
    uint8_t out = 0;
    if (den_sr_left > 0) {
        for (i = 0..5) { out |= ((den_sr[i] >> 15) & 1) << i; den_sr[i] <<= 1; }
        den_sr_left -= 1;
    }                                      /* else dry (C-DN5): out = 0 */
    den_out = out;
}
/* Case B: lores, q odd — nothing; the latch holds, so a lores pixel is
   two identical periods, the sixteenth of a word included. */
```

**Step 2 — history.** `den_hist[i] = (den_hist[i] << 1) | ((den_out >> i) & 1);`

**Step 3 — delay tap and BPU masking.**
`d_i` = `pf1h` for planes 1, 3, 5 (indices 0, 2, 4), `pf2h` for planes
2, 4, 6 (indices 1, 3, 5); `b_i = (den_hist[i] >> (6 + 2*d_i)) & 1`.
The 6 is F-DN7's 1.5-colour-clock latency in hires periods (C-DN10);
`2*d` is F-DN3's delay in lores-pixel units (C-DN9). Then
`b_i = 0` for plane number > `bpu`, and **for `bpu == 7` every `b_i` = 0**
(node0068 "Value not used", C-DN3, mirroring CC-14's fetch-side refusal).

**Step 4 — window.** `p = 2*hpos + (q >= 2)` is the LORES position;
`in_window = bpl_vertical_open(chipset, timing->vpos) && p >= hstart && p < hstop`,
with `hstart` = DIWSTRT bits 7-0 and `hstop` = DIWSTOP bits 7-0 + 256
(F-DN8: H8 = 0 at start, H8 = 1 at stop). The vertical half is
`bpl_vertical_open` — the helper R0410 already carries, called, not
copied: D8 forbids a second spelling of V8 = ¬V7. If not in window,
`code = 0`, `rgb = den_color[0]`, skip to step 6.

**Step 5 — colour selection.** S-5 below (D4).

**Step 6 — emit.**
```
if (den_units < AM_CHIPSET_DEN_LINE_PERIODS) {   /* the D3 bound, asserted */
    den_line[den_cur][den_units] = rgb;
    den_code[den_cur][den_units] = code;
    den_units += 1;
}
den_hold = rgb;
```
**[READING R-2]** D3 step 6 says "`den_units` is bounded by 4 × 228 = 912
and Gate 3 asserts the bound explicitly", without saying what an
implementation does if the bound were ever reached. The chipset tick is
INFALLIBLE by ADR-0015's contract (it returns `AM_OK` on the production
path and may not abort), so the bound is rendered as a GUARD on the
store rather than as an abort or a C `assert`: the store is skipped and
`den_units` stops at 912. It is unreachable by construction — the
longest line either timing profile produces is 228 colour clocks and the
boundary at hpos 0 resets the counter — and is kept as defence, named as
unreachable (§7.2), exactly as `bpl_tick`'s `hpos == 0` modulo backstop
is. `den_hold` is updated unconditionally, because it is the pixel's
colour and not a buffer index.

---

## S-5 — D4 rendered: colour selection, four rules in order

`code = Σ b_i << (i−1)`, bit 0 = plane 1. Then, **in this order**:

1. **Dual playfield** (`dblpf`):
   `pf1 = b1 | b3<<1 | b5<<2`, `pf2 = b2 | b4<<1 | b6<<2` (plane 5 / plane 6
   most significant, F-DN10). `front`/`back` = `pf2pri ? (pf2, pf1) : (pf1, pf2)`,
   each carrying whether it is PF2. Colour = front's if front ≠ 0, else
   back's if back ≠ 0, else `den_color[0]`; a PF2 code n selects
   `den_color[n + 8]` (COLOR9–COLOR15), a PF1 code n selects `den_color[n]`
   (COLOR1–COLOR7). Code 000 is "Transparent mode" in both (Tables
   3-10/3-11); both transparent shows the background (Figure 3-12).
   Hires dual playfield has NO rule of its own: Denise serializes all six
   latches in both resolutions, and the hires limit emerges from the
   fetch pattern having no cells for planes 5 and 6 (*attempt 1 C1*).
2. **Hold-and-modify** (`homod && !dblpf && !hires && bpu >= 5` — F-DN11's
   four conditions): `ctrl = (b6<<1) | b5`, `data = code & 0xF`.
   `ctrl` 00 → `den_color[data]`; 01 → `(den_hold & 0xFF0) | data` (blue);
   10 → `(den_hold & 0x0FF) | (data << 8)` (red);
   11 → `(den_hold & 0xF0F) | (data << 4)` (green).
   With BPU = 5, `b6` is already 0 from step 3's masking — the manual's
   "automatically supplied with the value as 0".
3. **Extra half-brite** (`!homod && !dblpf && bpu == 6`):
   `rgb = den_color[code & 31]`; if `b6`, `rgb = (rgb >> 1) & 0x777`
   (C-DN4: each 4-bit component halved by one shift). No HIRES condition
   appears, and none is invented: F-DN12 states BPU = 6, HOMOD = 0,
   DBLPF = 0, and the hires impossibility is the fetch pattern's.
4. **Otherwise** (single playfield; HOMOD with its conditions unmet
   included, C-DN3): `rgb = den_color[code & 31]` — plane 6's bit
   DROPPED, `code & 31`, because Table 3-17 is five bits and the corpus
   is silent (C-DN3 names it).

`den_code` carries the SIX-BIT PLANAR CODE in every mode, before colour
lookup (F-DN15) — what R0428's merge and R0429's collisions will read.

---

## S-6 — D5 rendered: the Display Representation and its accessor

```c
typedef struct am_display_line {
    const uint16_t *colour;   /* `units` entries, 12-bit RGB           */
    const uint8_t  *code;     /* `units` entries, six-bit planar code  */
    uint16_t        units;    /* den_done_units: 904 / 908 / 912       */
    uint16_t        vpos;     /* den_done_vpos: the line's OWN number  */
} am_display_line_t;

am_status_t am_chipset_display_line(const am_chipset_t *chipset,
                                    am_display_line_t *out);
```
It returns pointers into `den_line[den_cur ^ 1]` and `den_code[den_cur ^ 1]`
and the two stamps; it RECOMPUTES NOTHING (ADR-0026 D3's "READS the
fact" discipline). **Lifetime contract (C-DN8), stated in the header
comment:** the pointers are BORROWED and valid only until the machine's
next line boundary — one line time. A consumer that holds them across a
boundary reads a buffer being rewritten. The queue that carries a line
to a presentation worker, its depth and its copy discipline are the
Platform Output ADR's, which must copy inside that window.

Before the first line boundary the accessor reports the reset state:
`units` = 0, `vpos` = 0, both pointers into buffer 1 (*attempt 4 C4*).

**Publication boundary: option (b)**, decided by Gate 2 attempt 1 and
confirmed three times — the machine rasterizes to native resolution in
the authoritative domain; the presentation layer only converts, scales
and paces. Nothing in this release implements a presentation layer.

---

## S-7 — D6 rendered: engine order, and the two `den_load` sites

`den_tick` is called in `am_chipset_tick` **after `bpl_tick`, `cop_tick`
and `spr_tick`, and before `blt_tick`**. After `bpl_tick` and `cop_tick`
are CONSTRAINTS (the plane-1 landing must serialize in its own colour
clock; a Copper MOVE at N must be seen at N). Relative to `spr_tick` it
is FREE this release and R0428 will make it a constraint. Before
`blt_tick` is DELIBERATE: `den_tick` claims nothing and touches no bus
state, and running it before keeps ADR-0036's "`blt_tick` is the last
engine call" structural check literally true — that check is not
modified.

`den_load(am_chipset_t *)` copies `bpl_dat[0..5]` into `den_sr[0..5]`
and sets `den_sr_left = 16`. It is called from **exactly two sites**:

1. `bpl_tick`, immediately after the fetched word lands in `bpl_dat[0]`
   (plane 1 — the last cell of every fetch unit in both frozen tables);
2. the BPL1DAT case of `am_chipset_custom_write`, after the store.

That is the project's FIRST direct cross-engine call, and D6 argues it
rather than leaving it as a precedent: a per-colour-clock flag would
merge a DMA landing and a same-colour-clock Copper MOVE into one load,
and node0023 triggers a conversion on EACH write (C-DN7). The
structural check asserts the two sites.

---

## S-8 — D7 rendered: what stays stored

BPLCON0's COLOR (bit 9), GAUD (bit 8), ERSY (bit 1), LPEN (bit 3),
LACE (bit 2), bits 7-4 and 0: stored whole, consumed by nothing
(F-DN13, F-DN1). BPLCON2 bits 5-0 (PF2P/PF1P): stored for R0428.
No code reads any of them. The ZD "background indicator" is derivable
from `den_code` if a genlock ever enters scope; not modelled.

---

## S-9 — Acceptance tests: one named group per D8 Gate 4 obligation

`tests/machine/test_denise_playfield.c`, registered in `CMakeLists.txt`
as `test_denise_playfield`, in `add_test(NAME denise_playfield …)` and in
the `verify` target. Twelve groups, one per D8 obligation, in D8's order:

| group | D8 obligation | oracle |
|---|---|---|
| 1 | the three chapter-3 listings as register programs | node02CC, node02CD, node02D1 — Commodore's own code, driven as the register-write sequences they perform; the hires oracle is D8's FORMULA over the listing's DBRA-true layout (401 blocks × 84 bytes, m = 80 + 160·j + 4·⌊x/32⌋); the HAM oracle is an independent generator written from F-DN11's text |
| 2 | Figure 3-4 | five planes, four columns → COLOR28, 18, 11, 6 |
| 3 | dual playfield | Tables 3-10/3-11/3-12, PF2PRI both ways, Figure 3-12, independent PF1H/PF2H |
| 4 | HAM | Table 3-19's four codes, BPU = 5 with plane-6 data, HOMOD+HIRES (C-DN3), the hold across the border (C-DN2) |
| 5 | EHB | 64 colours from 32 registers, C-DN4's halving, BPU 6 + HOMOD = HAM |
| 6 | scroll | Figure 3-24's 21-word fetch, delay 0 and 15, hires pairs (C-DN9), mid-line BPLCON1 by Copper MOVE (C-DN1) |
| 7 | window and border | COLOR00 outside, odd HSTART, the standard PAL window 129–448 × 44–299, one vertical helper (structural) |
| 8 | timing (F-DN7) | DDFSTRT $38/$3C → first pixel at lores 129; a DDF unit moves it 16 pixels; CPU write one colour clock later than a DMA landing (C-DN1) |
| 9 | mid-line COLOR change | a Copper MOVE at w changes the colour from period 4w |
| 10 | no data | BPU = 0; BPLEN off with a CPU BPL1DAT (C-DN5); planes above BPU; the sixteenth lores pixel's two periods; hires with CPU-written BPL5DAT/BPL6DAT |
| 11 | invariance | the pre-R0427 suites; two machines byte-identical after a PAL frame; no-Denise-write machine all $000; `den_units` == 80 after reset; 904 then 908 (PAL) / 912-at-vpos-1 (NTSC); the accessor's pre-boundary state |
| 12 | structural | `tests/check_denise_structure.sh` |

Group 12 is the shell script, for the reason R0426's obligation 7 was:
it is a grep-level check on the SOURCE, not on a running machine.
`check_denise_structure.sh` asserts: `den_tick` after `spr_tick` and
before `blt_tick` BY NAME; `den_load` called from exactly two sites; the
COLOR mask at the write; every D1 reset line; the `den_units` bound; and
that ADR-0036's own check is untouched.

**Bare-Metal Target Validation this release will eventually need** (noted,
NOT performed — Manifest §5.5's dual layer, and the step is Francesco's
alone): once the Platform Output milestone gives the machine a physical
display path, a target run must confirm that the per-line Display
Representation this release produces drives a real monitor with the
manual's own three listings showing the pictures chapter 3 describes,
and that the per-line video cost fits Core 0's line budget on the Pi 4
(C-DN8's own reopening trigger). Nothing in R0427 can be validated on
target before that milestone exists: this release produces no pixel on
any pin.

---

## S-10 — Out of scope, restated so the tests do not drift

Sprites' video, priority, collisions (R0428/R0429); interlace timing,
LACE, LOF (its own release); light pen; genlock; ECS (BPLCON3, DIWHIGH,
DENISEID); physical output. Read-back of the 34 new write-only registers
stays the window placeholder — C-BL10's owner is unchanged.
