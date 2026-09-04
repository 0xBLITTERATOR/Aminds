# R0431 — Technical Specification: the interlace-timing implementation

**Gate:** 3 — Acceptance Test Definition and Implementation (Manifest
§5.1, §5.5, §6.5). Written BEFORE any implementation code, per §4.1.
**Branch:** `release/r0431-interlace-timing`, cut from `main` at
`356154a`.
**Authority (§11.1):** Manifest → `R0431_Interlace_Timing.md` →
**ADR-0040, RATIFIED WITH CONDITIONS by Francesco 2026-09-04 (C-R1,
C-R2, both already written into the ADR)** → the acceptance tests → the
code. This document adds NO decision. It restates ADR-0040's D1–D6 by
D-number with the code-level rendering each one needs to compile, inside
D6's bounds, and marks **[READING]** every place the ADR was silent or
under-determined and a choice had to be made to produce compilable,
testable code. Every [READING] takes the rendering with the **least
invented state** (§6.4) and is repeated in the Gate 3 notes for Gate 4
to review.

**Model and effort, stated rather than assumed (§7.2).** Configured
model: the `gate-new-mechanism-implementation` subagent's frontmatter
`model: opus` — the Gate Model Policy's rule-13 escalation decided once
by R0431's Gate 0 dependency analysis (*"the change is to the MASTER
CLOCK's frame structure … Opus for Gates 2 and 3"*). Settings actually
read, not assumed: this repository's `.claude/settings.json` carries a
`permissions` block and **no model pin**; the user-level
`~/.claude/settings.json` carries `"model": "opus"` and
`"agentPushNotifEnabled"`, and **no `fallbackModel` and no
`effortLevel` key** — so the effort actually in force cannot be observed
from inside the session and is recorded as **unobserved** rather than
claimed (the R0426–R0429 precedent). No fallback was observed.

**Authority boundary.** Host-testing layer only. No Bare-Metal Target
Validation is performed or simulated — that step is Francesco's alone,
and obligation 11's target measurement is explicitly his (ADR-0040 D6,
execution boundary). The release is not declared frozen; Gates 4 and 5
remain separate. The branch is not merged.

---

## S-1 — What this release makes the machine do

Since R0325 the master clock has produced a fixed frame per video
standard. After this release BPLCON0's **LACE** bit reaches the clock,
and the clock carries **three flops**:

* `lace` — the interlace request, the clock's **first input from a
  participant** (one bit, published by the bus, consulted only at the
  field wrap);
* `lof` — the **field flop**: 1 while the current field is the long one
  (313 PAL / 263 NTSC lines). This is the bit VPOSR reports, replacing
  interpretation I-6's literal 0;
* `long_line` — the **NTSC line flop**: 1 while the current line is the
  228-CCK one. It replaces the `vpos & 1` parity test, because
  node004D's four-field pattern is reproducible only by a free-running
  flop (F-IL3).

With `lace` = 0 the machine is **bit-for-bit R0430's**: `lof` is forced
0 at every wrap, and a flop toggled an even number of times per field
(262 on NTSC) returns to its starting value, so line 0 is short every
frame exactly as H-1's parity convention made it. Every LACE = 0
behaviour, and therefore every frozen assertion, is unchanged.

With `lace` = 1 the field in progress completes at the length it began
with (C-IL1); from the next wrap the fields alternate short/long
(C-IL2/C-IL3); VPOSR's bit 15 reports the current field; and on NTSC
the line flop runs free across the field boundary, producing node004D's
four-field pattern and exactly **238,875 colour clocks per four fields**.

`frame` counts **fields** (C-IL5).

---

## S-2 — D1 rendered: the state, its C types, its reset

Three `uint8_t` fields at the END of `am_timing_t`, after `frame`:

```c
    uint8_t lace;        /* the INTERLACE REQUEST — BPLCON0 bit 2, published (D3) */
    uint8_t lof;         /* the FIELD FLOP — 1 = the long field (313/263)          */
    uint8_t long_line;   /* the NTSC LINE FLOP — 1 = the 228-CCK line              */
```

**[READING] R-1 — where the three fields sit.** D1 says "`am_timing_t`
gains three `uint8_t` fields" and fixes neither order nor position. They
go **last, in D1's own order**, for two reasons and no third: `int
initialized` and `am_timing_standard_t standard` open the struct and
`cck`/`hpos`/`vpos`/`frame` are the counters R0325 documented as a
block, so appending keeps every existing field at its existing offset
(nothing else in the repository reads `am_timing_t` by offset, but the
cross-instance `memcmp` determinism suites compare the whole struct and
a rearrangement would be a change with no reason); and three `uint8_t`
appended to a struct whose last member is `uint32_t frame` at offset 20
fill the existing tail padding of a struct whose alignment is 8
(`uint64_t cck`), so the growth is the compiler's arithmetic and not a
choice: **24 → 32 bytes**, +8, exactly as Gate 2 measured.

Reset: all three are zeroed by `am_timing_init` (which `memset`s the
struct) and by `am_timing_reset`, which may not `memset` — `standard`
and `initialized` survive a reset — so each gets **its own explicit
line**, in the same shape as `cck`/`hpos`/`vpos`/`frame`. Reset 0 is:

* `lace` — **sourced** (F-IL5, node0022: "LACE = Interlace enable
  (reset on power up)");
* `lof` — I-6's ratified reading, now corroborated by Table 3-13
  (F-IL2): the normal frame is the short field;
* `long_line` — H-1's inherited convention (line 0 short), C-IL4: the
  phase is unchanged, only its carrier.

`sizeof(am_machine_t)` moves with it; the figure written into
`src/hal/rpi4/main.c`'s `_Static_assert` is **read off the compiler**,
never predicted (the R0429 rule).

---

## S-3 — D2 rendered: the lengths and the tick

### S-3.1 `current_line_length`

```c
static uint16_t current_line_length(const am_timing_t *timing)
{
    if (timing->standard == AM_TIMING_STANDARD_NTSC && timing->long_line != 0u) {
        return AM_TIMING_LINE_CCK_LONG;
    }
    return AM_TIMING_LINE_CCK_SHORT;
}
```

The `(timing->vpos & 1u) != 0u` test is **replaced**, not supplemented.
PAL never consults the flop (F-AG11: all PAL lines are 227), which is
why the standard test stays first and the flop second.

### S-3.2 `frame_line_count`

```c
static uint16_t frame_line_count(const am_timing_t *timing)
{
    uint16_t base = (timing->standard == AM_TIMING_STANDARD_NTSC)
                        ? AM_TIMING_LINES_PER_FRAME_NTSC
                        : AM_TIMING_LINES_PER_FRAME_PAL;
    return (uint16_t)(base + timing->lof);
}
```

`base + lof`, with **no long-field constant** (ADR-0040 Alternative D:
no consumer, and a second spelling of "base + 1" is the defect the
E-period comment records having been bitten by).

### S-3.3 `am_timing_tick`

```c
    timing->cck += 1u;

    timing->hpos = (uint16_t)(timing->hpos + 1u);
    if (timing->hpos == current_line_length(timing)) {
        timing->hpos = 0u;
        timing->long_line = (uint8_t)(timing->long_line ^ 1u);
        timing->vpos = (uint16_t)(timing->vpos + 1u);
    }

    if (timing->vpos == frame_line_count(timing)) {
        timing->vpos = 0u;
        timing->frame += 1u;
        timing->lof = (uint8_t)(timing->lace ? (timing->lof ^ 1u) : 0u);
    }
```

**Both comparisons are made BEFORE the flop they depend on changes**,
and that is the whole of the ordering rule the tick already stated for
lines, now stated twice:

* `hpos == current_line_length(timing)` consults `long_line` for the
  line being **LEFT**; the toggle follows inside the branch;
* `vpos == frame_line_count(timing)` consults `lof` for the field being
  **LEFT**; the update follows inside the branch.

The invariant `vpos < frame_line_count()` holds again on return for a
separate reason (ADR-0040 D2, *attempt 1: C-6*): at the wrap `vpos` is 0
and every count is ≥ 262, and away from the wrap `lof` never changes.

**[READING] R-2 — the spelling of the two toggles.** D2 says "toggle"
and "`lof = lace ? !lof : 0`". `x ^ 1u` is used rather than `!x` in both
places, for one reason stated at the code: the fields are `uint8_t` and
`!x` yields `int` 0/1 which then narrows, while `x ^ 1u` is the same
value with the type visible; both are correct, and the mutation table
covers the semantics either way. The field is only ever 0 or 1 — nothing
writes any other value, and the setter normalises its argument (S-4.2).

### S-3.4 The consequences, restated as the tests will check them

* `lace` = 0: `lof` is forced 0 at every wrap (not merely left alone —
  C-IL3 is the same line of code as C-IL2), and `long_line` toggles 262
  times per NTSC field, returning to its start.
* `lace` = 1, PAL: 312, then 313, then 312 … (C-IL2's order, node004D's).
* `lace` = 1, NTSC: the four-field pattern, whose CCK total over four
  fields is 2 × 525 × 227½ = **238,875**. **A single 263-line NTSC field
  is NOT a fixed CCK total** — 59,832 or 59,833 by the line flop's phase
  at its first line — so no per-field NTSC figure is asserted anywhere
  (ADR-0040 obligation 3, Francesco's §4).

---

## S-4 — D3 rendered: the input path

### S-4.1 The chipset's predicate (`include/aminds/am_chipset.h`)

```c
static inline int am_chipset_interlace_enabled(const am_chipset_t *chipset)
{
    return (chipset->bplcon0 & AM_CHIPSET_BPLCON0_LACE) != 0u;
}
```

with `#define AM_CHIPSET_BPLCON0_LACE ((uint16_t)0x0004u) /* bit 2 */`
added beside the four consumed-field macros (node0092: "Bit 2 - LACE
(interlace enable) 1 = interlaced mode enabled"). The shape is its three
siblings' — `am_chipset_bitplane_claims`, `am_chipset_copper_claims`,
`am_chipset_blitter_claims`: a `static inline` in the header reading one
recorded scalar, under the contract "**`chipset` must be non-NULL — the
bus's own wire, established at `am_bus_init`**", stated in the header.
No NULL branch on the per-CCK path.

**[READING] R-3 — one new macro, not a bare literal.** D3 says "BPLCON0
bit 2, nothing else". The bit is spelled as a named macro beside HIRES /
HOMOD / DBLPF because that block is where BPLCON0's consumed fields are
named and an unexplained `0x0004u` in a header would be exactly the
constant §7.2 forbids. LACE therefore **moves out of the
"stored and not consumed" sentence and into the named set**, which is
the header edit D6 requires anyway.

### S-4.2 The clock's setter and query (`am_timing.h` / `.c`)

```c
am_status_t am_timing_set_interlace(am_timing_t *timing, int enabled);
am_status_t am_timing_field_is_long(const am_timing_t *timing, int *out_long);
```

* the setter rejects NULL and an uninitialized clock like every other
  entry point, stores `lace = enabled ? 1u : 0u` (**any non-zero
  argument is the request**, the C convention, so the stored field is
  always 0 or 1), and **advances nothing**;
* the query is the third §15.7 observability query, in the two others'
  exact shape, and leaves `*out_long` unmodified on error — which is why
  `am_timing.h`'s "**Both** leave `*out` unmodified on error" becomes
  "**All three**".

### S-4.3 The bus's step (0) (`src/machine/am_bus.c`, `enter_one_cck`)

Exactly ADR-0040 D3's code block, before `am_timing_tick`, status
propagated:

```c
    if (am_chipset_interlace_enabled(bus->chipset) != bus->timing->lace) {
        status = am_timing_set_interlace(bus->timing,
                                         am_chipset_interlace_enabled(bus->chipset));
        if (status != AM_OK) { return status; }
    }
```

Publish-on-change (ratification condition C-R2), compared **against the
clock's own `lace`** and not against a shadow held in the bus — the
reasoning is D3's and is not repeated here. `bus->timing->lace` is a
direct field read, the shape `cpu_slot_is_eligible` already established
with `bus->timing->hpos`.

**ADR-0015 Decision 4's per-CCK order becomes:** (0) the bus publishes
BPLCON0's LACE to the clock; (1) Timing; (2) every clocked participant
in the AHRM's historical priority order; (3) the CPU's pending access is
tested. `include/aminds/am_bus.h`'s transcription of the order is
amended to match, and the amendment is annotated in ADR-0015 in place
and dated.

---

## S-5 — D4 rendered: VPOSR bit 15 from the flop

`am_chipset_beam_read`'s VPOSR case obtains the field type through the
new query and propagates a non-OK status, as the function already
propagates its own:

```c
    case AM_CHIPSET_CUSTOM_VPOSR: {
        int is_long = 0;
        am_status_t status = am_timing_field_is_long(timing, &is_long);
        if (status != AM_OK) { return status; }
        chip_id = …;
        *out_value = (uint16_t)(((uint16_t)(is_long ? 1u : 0u) << 15)
                                | (uint16_t)(chip_id << 8)
                                | (uint16_t)((timing->vpos >> 8) & 0x0001u));
        return AM_OK;
    }
```

`AM_CHIPSET_VPOSR_LOF` and the I-6 comment block above it are **removed**
and replaced by a short pointer to ADR-0040 and the record. The
composition's own sentence "the literal 313 being unreachable in a
312-line model, one line, stated" **goes false** and is rewritten: 313
is reachable, and V8 is exactly the bit that lets vpos 312 be read.
The chip-ID field (I-8) and V8 are otherwise unchanged.

**[READING] R-4 — a block-scoped declaration in the switch case.** The
function is C89-shaped elsewhere (declarations at the top). The two new
locals are declared at the top of a braced `case` block rather than at
the top of the function, because the query's `int` output has no meaning
in the VHPOSR case and hoisting it would put a VPOSR-only local in a
function-wide scope. The file is compiled as C17 by the project's own
`CMakeLists.txt` and the codebase already uses braced case blocks.

---

## S-6 — D5 rendered: where each convention is visible

| convention | where it is stated in code | where it is exercised |
|---|---|---|
| C-IL1 — LACE sampled at the wrap only | the tick's field-wrap comment | new suite, group 7 |
| C-IL2 — the first field after the wrap that finds LACE = 1 is LONG | the same line (`lof ^ 1`), commented with node004D's order | groups 2, 3 |
| C-IL3 — LACE = 0 at a wrap forces the flop to 0 | the same line (the `: 0u` arm) | group 7 |
| C-IL4 — the line flop resets 0 and runs free on both standards | `am_timing.c`'s H-1 block, which stays the single place that STATES the convention | groups 1, 3 |
| C-IL5 — `frame` counts FIELDS | `am_timing.h`'s `frame` doc line | groups 2, 3 |

**H-1's comment block is re-worded, not preserved** (ADR-0040 D6,
*attempt 1: C-5*): after this release the flop is declared in
`am_timing.h`, reset in `am_timing_reset`, toggled in `am_timing_tick`
and consulted in `current_line_length`, so the block stays the **single
place that STATES the convention** and each of the other three sites
points at it. The "SINGLE home" sentence is rewritten to say exactly
that.

---

## S-7 — Bounds: every file this Gate may touch, and what it does there

ADR-0040 D6's list, rendered as line bounds read at `356154a`.

| file | site (line at HEAD) | change |
|---|---|---|
| `include/aminds/am_timing.h` | 86–96 | the frame-length note: long fields are **timing state** now, the constants are the SHORT field's, the NTSC per-frame arithmetic scoped to the short field |
| | 104–139 | the three fields; `frame`'s doc line gains C-IL5 |
| | 164–170 | "Both" → "All three"; the two new prototypes |
| `src/machine/am_timing.c` | 5–37 | H-1's block re-worded (S-6) |
| | 31–37 | `current_line_length` from the flop |
| | 39–48 | `frame_line_count` = base + `lof` |
| | 71–87 | `am_timing_reset` clears the three |
| | 89–119 | the tick (S-3.3) |
| | (new) | `am_timing_set_interlace`, `am_timing_field_is_long` |
| `src/machine/am_bus.c` | 17–47 | step (0) and its status check |
| `include/aminds/am_bus.h` | 40–46 | the per-CCK order gains step (0) |
| `include/aminds/am_chipset.h` | 121 | the opener: "interlace timing and physical output" → physical output |
| | 1259–1272 | LACE out of the stored-not-consumed sentence; `AM_CHIPSET_BPLCON0_LACE` |
| | 1488–1490 | `bplcon0`'s field doc line (consumed set) |
| | 2352–2358 | `den_done_vpos`'s "long line at ODD vpos" → the flop |
| | after 2575 | `am_chipset_interlace_enabled` |
| `src/machine/am_chipset.c` | 2887–2921 | the I-6 block and the literal → a pointer to ADR-0040 |
| | 3154–3182 | the VPOSR composition and its 313 sentence |
| | 4059–4061 | CC-21's "any VSTOP >= 312" |
| | 7375–7385 | the POT stage's 262 − 7 = 255 identity gains D6's sentence |
| `include/aminds/am_memory.h` | 406 | VPOSW/VHPOSW trigger → "a real consumer" |
| `src/hal/rpi4/main.c` | 76–102 | the `sizeof(am_machine_t)` assertion, the compiler's figure |
| `src/hal/rpi4/mmu.h` | 22–29 | the same figure in prose — **[DEVIATION D-1]**, see the Gate 3 notes: D6 names only `main.c`, and `main.c`'s own assertion message says "update the figure in this comment **and in mmu.h**, both of which state it" |
| `CMakeLists.txt` | 4 rows | the new suite: `add_executable`/`target_link_libraries`, `add_test`, the `verify` COMMAND pair, the `verify` DEPENDS list |

**Claim corrections to frozen suites — exactly and only these:**

| suite | what changes |
|---|---|
| `tests/machine/test_denise_playfield.c` | the header's INTERLACE/LOF/LACE exclusion line; the "LOF = 0, PERMANENTLY … stays so until the interlace release" assertion → **field-aware** (read LOF after the listing is running and check BPL1PT and the 640-pixel shape against the arm that LOF selects: `$20000` + 160j on a long field, `$20050` + 160j = 80 + 160j on a short one); the BPLCON0 message's "stored and not consumed" clause |
| `tests/machine/test_denise_sprites.c` | group 10's header: "byte-identical to R0427's for the three listings" → "for the two non-interlaced listings, and for the hires listing on short fields", plus one sentence stating that its hires checks are field-independent |
| `tests/machine/test_denise_collisions.c` | the exclusion line at ~114 |
| `tests/machine/test_agnus_skeleton.c` | the VPOSW message → "a real consumer"; the three I-6 citations → "LOF 0 — the short field, ADR-0040" |
| `tests/machine/test_timing_master_clock.c` | **no assertion changes** (every one runs on a bare `am_timing_t` with `lace` 0 for ever); every comment and message naming H-1 or "odd vpos"/"odd lines" as the **MECHANISM** re-worded to the flop with the same reset phase; the future-work line names R0431. The closed-form oracle **stays parity-based on purpose** (obligation 1) |
| `tests/machine/test_ports.c` | lines ~309–310 and ~318–320: "under LACE = 0" added |

**No other frozen suite changes**, and no frozen assertion moves except
the two `test_denise_playfield.c` ones the release document already
declares as validated behaviour that changes (§7.7, §34.8).

---

## S-8 — Acceptance tests: `tests/machine/test_interlace_timing.c`

One named group per ADR-0040 Gate 4 obligation 1–10. **Obligation 11
(the R0375 per-component measurement) is Gate 4's hand-off and is NOT
attempted here** — its execution is bare-metal and Francesco's alone.

| group | obligation | what it drives, and its oracle |
|---|---|---|
| 1 | **9 — the bench** | a bare `am_timing_t`, no chipset: the setter rejects NULL and an uninitialized clock and leaves the struct untouched; `am_timing_reset` clears all three; PAL with `lace` set through the setter, ticked (312 + 313) × 227 = **141,875** CCK, wraps exactly twice — after 312 lines and then after 313 — and `am_timing_field_is_long` reads **0, 1, 0** across the three fields; NTSC's flop is checked to return to 0 after a 262-line field (F-IL3's indistinguishability, at the source) |
| 2 | **2 — PAL alternation** | a composed PAL machine, BPLCON0 bit 2 written: the field in progress ends at 312; the next has **313** lines and VPOSR bit 15 = 1 read **through the bus right after VERTB**; the next 312 with LOF = 0; lines counted by observing the `vpos` wrap and cross-checked against `am_timing_lines_per_frame` |
| 3 | **3 — NTSC four fields** | a composed NTSC machine: from the **first short field after enabling**, the four fields' **last-line lengths are short, long, long, short** (node004D verbatim), the field lengths 262/263/262/263, and the four fields total **238,875 CCK**. No per-field CCK figure is asserted, deliberately (S-3.4) |
| 4 | **4 — LOF and vpos 312 in the register** | in a long PAL field at vpos 312: VPOSR bit 0 (V8) = 1 and VHPOSR's V7–V0 = **56** ($138 = 312) |
| 5 | **5 — hires_playfield.asm's two arms** | node02CD's listing (the same words `test_denise_playfield.c` carries, copied for the R0428 reason), run on the model's own 68000: it loads BPL1PTH with **$20000 on long fields and $20050 on short ones**, and displayed line j's pixels follow ADR-0037 D8.1's formula with byte offset **160j** on long fields and **80 + 160j** on short ones — both arms, in consecutive fields of one run |
| 6 | **6 — per-field events** | over one long field and one short field: the Copper's COP1LC restart, VERTB, CIA-A's TOD tick and the sprite CC-21 restart each occur **exactly once per field of either length**, while CIA-B's HSYNC-derived TOD ticks **313 times in a 313-line field**. The CIA-B clause is asserted against the model's own wiring and its message names its **dependency on hypothesis H-9** |
| 7 | **7 — C-IL1 / C-IL3** | LACE written mid-field changes nothing until the wrap (the field in progress keeps its length); LACE cleared during a long field lets it complete at 313 and every subsequent field is 312 with LOF = 0 |
| 8 | **8 — the 313th line through the Display Representation** | in a long PAL field, `am_chipset_display_line` publishes a line with `vpos` **312**, border colour at every period, under the standard window $2C81/$2CC1 |
| 9 | **10 — the Copper across fields (node005C)** | a Copper list that WAITs just after the display's first line and MOVEs SET\|COPER into INTREQ; the 68000's level-3 handler writes COP1LC to the second list and RTEs; the automatic restart at the next field's (hpos 0, vpos 0) runs the **second** list — on fields of both lengths |
| 10 | **1 — LACE = 0 invariance** | the full `verify` is the obligation; this group adds the part a suite can hold: with LACE never written, the PAL per-frame total is 70,824, the NTSC total 59,605, the NTSC line pattern is 227/228 from line 0, and `lof`/`lace` are 0 after a whole frame — the flop and the parity coincide (F-IL3) |

Every assertion message names its source — a node number, an F-ILn or a
C-ILn — in the style of every chipset suite since R0410. The suite uses
the project's `CHECK(cond, message)` macro and the `chip_write` /
`bus_read16` / `elapse` harness idioms the frozen suites established.

**Bare-Metal Target Validation this release will eventually need**
(noted, **NOT performed**, Manifest §5.5's dual layer — the step is
Francesco's alone):

1. **Obligation 11's own measurement (C-R1)**: the frozen R0375 method —
   same guest binary, same UART capture, diff against the committed
   golden `tests/execution/frozen/rulez68k.golden` — on the Raspberry
   Pi 4, producing the wall clock and the Amiga-speed multiple. Gate 4
   builds the image and hands off the exact capture and diff commands;
   the figure is Francesco's.
2. **The conventions that only hardware can settle**: C-IL1 (a
   mid-field BPLCON0 write shortening or lengthening the current field),
   C-IL2 (which field comes first after enabling), C-IL3 (a long field
   in progress when LACE is cleared), C-IL4 (H-1's phase — which, under
   LACE = 0, no beam-counter observation can reach, 262 being even).
3. **The half-line VSYNC offset** (F-IL4) and the 313th line as a
   physical output — the Platform Output milestone's, once a display
   path exists.
4. **H-9's residual** (the CIAs' TOD wiring, the TICK pin's physical
   origin), on which group 6's CIA-B clause is conditional.

---

## S-9 — Out of scope, restated so the tests do not drift

VPOSW/VHPOSW (still unclaimed — no consumer; the trigger narrows to "a
real consumer"). The half-line VSYNC offset and any physical output. ECS
(BEAMCON0, VTOTAL, LOL readback, HCENTER). Light pen. Genlock. The
Copper (no change — its per-field restart already exists). The blitter
(field-blind, node0069). No long-field constant. No optimisation and no
attribution work (obligation 11's own boundary): the touched files are
read for the unconditionally-ticked-engine pattern and any instance is
**NOTED in the Gate 3 notes and changed nowhere**.
