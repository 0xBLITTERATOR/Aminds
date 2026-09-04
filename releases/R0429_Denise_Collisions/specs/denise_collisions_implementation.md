# R0429 — Technical Specification: the Denise collision implementation

**Gate:** 3 — Acceptance Test Definition and Implementation (Manifest
§5.1, §5.5, §6.5). Written BEFORE any implementation code, per §4.1.
**Branch:** `release/r0429-denise-collisions`.
**Authority (§11.1):** Manifest → `R0429_Denise_Collisions.md` →
**ADR-0039, RATIFIED by Francesco 2026-09-04** → the acceptance tests →
the code. This document adds NO decision. It restates ADR-0039's D1–D4
by D-number with the code-level rendering each one needs to compile,
inside D5's bounds, and marks **[READING]** every place the ADR was
silent or under-determined and a choice had to be made to produce
compilable code. Every [READING] takes the rendering with the **least
invented state** (§6.4) and is repeated in the Gate 3 notes for Gate 4
to review.

**Model and effort, stated rather than assumed (§7.2).** Configured
model: the `gate-new-mechanism-implementation` subagent's frontmatter
`model: opus` — the Gate Model Policy's rule-13 escalation decided once
by R0429's Gate 0 dependency analysis (*"the first pixel-derived,
software-readable machine state and the Denise window's first
read-and-clear register — Opus for Gates 2 and 3"*). This repository's
`.claude/settings.json` carries a `permissions` block and **no model
pin**; the user-level `~/.claude/settings.json` carries `"model":
"opus"`. **Neither settings file contains an `effortLevel` key**, so the
effort actually in force cannot be observed from inside the session and
is recorded as **unobserved** rather than claimed (the R0426/R0427/R0428
precedent). No fallback was observed.

**Authority boundary.** Host-testing layer only. No Bare-Metal Target
Validation is performed or simulated; the release is not declared
frozen; the branch is not merged.

---

## S-1 — What this release makes the machine do

R0427 made the machine emit a six-bit **planar code** per hires period
and R0428 an eight-bit **sprite-presence** byte per hires period. This
release consumes both, in the period that produces them, and turns them
into the one consequence of pixel generation that software can read:
CLXDAT's fifteen collision bits, accumulated per period and cleared by a
CPU read.

Two registers arrive: **CLXCON $098** (write, Denise's, Copper-writable)
selects which bitplanes take part in the presence test and with what
polarity, and whether an odd sprite joins its pair; **CLXDAT $00E**
(READ_EFFECT) returns the accumulated bits and clears them — the second
member of the class R0416 created for DSKBYTR.

Nothing else changes. `den_sprites`, `den_colour`, `bpl_tick`,
`spr_tick`, `blt_tick`, the accessor and the Display Representation are
untouched; no per-period buffer is added; `am_memory.c` gains no code.

**An unprogrammed machine reads CLXDAT = `$0001` from reset onward** —
the reset window is open (DIWSTRT = DIWSTOP = 0), CLXCON = 0 disables
every plane, so PF1–PF2 is "continuous" during reset's own twenty colour
clocks. This is a standing fact of the model, not a test artefact
(ADR-0039 Consequences; Gate 2 attempt 2's B2).

---

## S-2 — D1 rendered: the state, its C types, its reset

Two scalars in `am_chipset_t`, no arrays, no pointer (the standing
constraint):

```c
uint16_t clxcon;   /* CLXCON as written (F-CX2)                       */
uint16_t clxdat;   /* the accumulated collision bits (F-CX3)          */
```

**Position — [READING] R-2.** D1 fixes only that they are declared
*inside the Denise block, AFTER `den_hist`*, because
`test_timing_master_clock.c`'s frozen determinism assertion memcmps the
struct's prefix up to `offsetof(am_chipset_t, den_hist)`. They are
placed **immediately after `den_hist` and before `bplcon1`**: that is
the position at which the constraint is *visible to a reader* — the
comment naming the prefix boundary sits next to the field it protects —
and, `den_hist` being `uint64_t[6]` and `bplcon1`/`bplcon2` `uint16_t`,
the two words pack with no padding. Placing them at the end of the block
would have satisfied the same constraint while hiding its reason, which
§7.2 forbids.

**Reset:** two explicit lines in `am_chipset_reset`'s Denise block,
`chipset->clxcon = 0u;` and `chipset->clxdat = 0u;` (C-CX4; the block
may not memset). `tests/check_denise_structure.sh` check (13) asserts
the spelling; the suite asserts the result.

**Growth:** 4 bytes of payload. `sizeof(am_machine_t)` is written into
`src/hal/rpi4/main.c`'s `_Static_assert` and `src/hal/rpi4/mmu.h`'s
prose figure as **the compiler's own number**, read off a failing build,
never predicted (D1's own rule).

---

## S-3 — D2 rendered: two decode rows, one write case, one read-effect case

### S-3.1 The selects

Two new enumerators, continuing the enumeration (COLOR31 = 184 is the
last today):

```c
AM_CHIPSET_CUSTOM_CLXCON = 185,   /* $DFF098, write        - Denise (R0429) */
AM_CHIPSET_CUSTOM_CLXDAT = 186,   /* $DFF00E, READ EFFECT  - Denise (R0429) */
```

### S-3.2 The field macros

CLXCON's map is F-CX2's, transcribed as *shifts*, because every field is
indexed by plane or by pair and a per-bit name would be six or four
names for one rule:

```c
#define AM_CHIPSET_CLXCON_ENSP_SHIFT  12u   /* bit 12+k: pair k's ODD sprite 2k+1 */
#define AM_CHIPSET_CLXCON_ENBP_SHIFT   6u   /* bit 6+(i-1): plane i takes part    */
#define AM_CHIPSET_CLXCON_MVBP_MASK   0x003Fu /* bit i-1: plane i's match value   */
```

CLXDAT's fifteen bits are named individually, in Table 7-3's own terms
(**[READING] R-3**: the ADR says "the CLXDAT bit names" without fixing a
spelling; the pair spelling `SP01`/`SP23`/`SP45`/`SP67` is the manual's
own "sprite 0 (or 1)" written the short way, and it is the spelling
`den_collide` uses, so no macro is decorative):

| macro | bit | Table 7-3 |
|---|---|---|
| `AM_CHIPSET_CLXDAT_PF1_PF2` | 0 | even bitplanes to odd bitplanes |
| `AM_CHIPSET_CLXDAT_PF1_SP01/23/45/67` | 1–4 | odd bitplanes to sprite pair k |
| `AM_CHIPSET_CLXDAT_PF2_SP01/23/45/67` | 5–8 | even bitplanes to sprite pair k |
| `AM_CHIPSET_CLXDAT_SP01_SP23` | 9 | sprite 0 (or 1) to 2 (or 3) |
| `AM_CHIPSET_CLXDAT_SP01_SP45` | 10 | 0 (or 1) to 4 (or 5) |
| `AM_CHIPSET_CLXDAT_SP01_SP67` | 11 | 0 (or 1) to 6 (or 7) |
| `AM_CHIPSET_CLXDAT_SP23_SP45` | 12 | 2 (or 3) to 4 (or 5) |
| `AM_CHIPSET_CLXDAT_SP23_SP67` | 13 | 2 (or 3) to 6 (or 7) |
| `AM_CHIPSET_CLXDAT_SP45_SP67` | 14 | 4 (or 5) to 6 (or 7) |

Bit 15 has no name because it has no meaning: "not used", and D1 says it
is never set.

### S-3.3 The decode rows

Two rows in `am_chipset_custom_decode`, in their own R0429 block after
R0427's thirty-four (**[READING] R-4**: the ADR fixes the rows, not
their place in the switch; the table's idiom is one commented block per
release, and the block is the natural place for the "five neighbours"
comment R0427 wrote to be *corrected* rather than duplicated):

```c
case 0x0098u: select = AM_CHIPSET_CUSTOM_CLXCON;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
case 0x000Eu: select = AM_CHIPSET_CUSTOM_CLXDAT;  cls = AM_CHIPSET_CUSTOM_CLASS_READ_EFFECT; break;
```

### S-3.4 The write case

In `am_chipset_custom_write`, the direct-register class, returning
before the SET/CLR tail like every Denise register:

```c
case AM_CHIPSET_CUSTOM_CLXCON:
    chipset->clxcon = value;      /* stored WHOLE (F-CX2: every bit is a field) */
    return AM_OK;
```

There is no mask: bits 15-0 are all assigned by node0025's map, so
nothing is dead state. A Copper MOVE reaches it through
`am_chipset_custom_write_offset` unchanged — $098 ≥ $080, outside
CDANG's gate (F-CX4).

### S-3.5 The read-effect case

`am_chipset_custom_read_effect`'s DSKBYTR-only guard becomes a two-case
switch, DSKBYTR first (the class's first member, and the table's first
row):

```c
switch (reg) {
case AM_CHIPSET_CUSTOM_DSKBYTR:
    break;                     /* falls through to R0416's composition */
case AM_CHIPSET_CUSTOM_CLXDAT:
    value = chipset->clxdat;   /* RETURN, then clear - the read reports
                                * what it clears (F-CX3, node015C) */
    chipset->clxdat = 0u;
    *out_value = value;
    return AM_OK;
default:
    return AM_ERROR_INVALID_ARGUMENT;   /* the two-case contract */
}
```

`am_chipset_custom_read` — the const path — is not touched and never
clears; that is structural, and obligation 4 asserts it.

**The Copper cannot read CLXDAT** and needs no new gate: `cop_move_allowed`
refuses every offset below $040 and $00E is below it. That is the
*mechanism*; node0060's `*` is the *source fact* it reproduces (D2's
*C5*).

---

## S-4 — D3 rendered: `den_collide`, one call site, after `den_sprites`

### S-4.1 The helper and its parameters

**[READING] R-1.** D5 fixes the name, that it is `static`, and that it
has exactly one call site inside `den_tick` immediately after
`den_sprites`. The parameter list is this Gate's:

```c
static void den_collide(am_chipset_t *chipset, uint8_t code,
                        uint8_t present, int in_window);
```

Every parameter is a value the period has already computed — R0427's
planar `code`, R0428's `present` byte and the window flag — so nothing
is re-derived and no buffer is read (D1's *C6*: `den_code`/`den_spr`
keep their §21.3 publication role and gain no in-machine reader). It
returns `void`: its only effect is `chipset->clxdat |= …`.

**The window guard sits INSIDE the helper**, not at the call site
(**[READING] R-1b**): D3 step 1 states C-CX1 as a rule *of the
evaluation*, and the convention's argument — that the playfield operands
are structurally absent in the border and the narrower rule is the one
with a hardware trigger — belongs next to the code it governs, in one
place. The call is therefore unconditional and the helper returns
immediately when `in_window` is false.

### S-4.2 Step 1 — only inside the window (C-CX1)

```c
if (!in_window) {
    return;
}
```

Nothing is set: not the playfield bits, not the sprite-sprite bits.

### S-4.3 Step 2 — playfield presence (F-CX2, F-CX3, C-CX8, C-CX6)

`cpf1` is an AND over the ODD planes 1, 3, 5 that CLXCON enables, of
"this plane's code bit equals its MVBP"; `cpf2` the same over the EVEN
planes 2, 4, 6. Written as a single loop over i = 1..6 with the parity
of i choosing which accumulator a mismatch clears — one spelling of one
rule:

```c
int cpf1 = 1;   /* vacuously TRUE with no odd plane enabled  (C-CX8) */
int cpf2 = 1;   /* vacuously TRUE with no even plane enabled (C-CX8) */

for (i = 1u; i <= 6u; i++) {
    if ((clxcon & (1u << (AM_CHIPSET_CLXCON_ENBP_SHIFT + i - 1u))) == 0u) {
        continue;                       /* "Disabled bitplanes cannot
                                         * prevent collisions" */
    }
    if (((code >> (i - 1u)) & 1u) != ((mvbp >> (i - 1u)) & 1u)) {
        if ((i & 1u) != 0u) { cpf1 = 0; } else { cpf2 = 0; }
    }
}
```

Both true with CLXCON = 0 is exactly node0025's "if all bitplanes are
disabled, collisions will be continuous, regardless of the match
values". The per-playfield vacuous case (ENBP1 alone leaves PF2 present
everywhere) is the derivation labelled **C-CX8**.

`code` is R0427's BPU-masked planar code, so a plane above BPU
contributes 0 and can never match MVBP = 1 — **C-CX6**, a consequence of
R0427's masking and not a corpus statement. The display mode plays no
part: `code` is the same value in single, dual, HAM and EHB
("collision detection does not change when you select either single- or
dual-playfield mode", node015C).

The spelling is `cpf1`/`cpf2` and not `pf1`/`pf2`, which `den_tick`
already uses for `den_colour`'s dual-playfield codes — a different thing
(D3's *attempt 2 O3*).

### S-4.4 Step 3 — pair presence (F-CX5, C-CX7)

```c
for (k = 0u; k < 4u; k++) {
    sp[k] = ((present >> (2u * k)) & 1u) != 0u
            || (((present >> (2u * k + 1u)) & 1u) != 0u
                && (clxcon & (1u << (AM_CHIPSET_CLXCON_ENSP_SHIFT + k))) != 0u);
}
```

The even sprite always, the odd one only under its ENSP bit.
**Attachment plays no part** (C-CX7): `present` is R0428's per-channel
record, each channel by its own bits, and no source relates ATT to
collision.

### S-4.5 Step 4 — the fifteen bits (F-CX3)

`clxdat` is ORed, never assigned: bits accumulate until a read clears
them (C-CX2).

```
bit 0        cpf1 && cpf2
bits 1-4     cpf1 && sp[k],  k = 0..3
bits 5-8     cpf2 && sp[k],  k = 0..3
bit 9        sp0 && sp1      bit 12   sp1 && sp2
bit 10       sp0 && sp2      bit 13   sp1 && sp3
bit 11       sp0 && sp3      bit 14   sp2 && sp3
bit 15       never
```

Bit 15 is never set because the accumulated word is built out of the
fourteen named macros and bit 0; there is no masking step to forget.

**No early-out on the continuous path** (D3's *O3*): the all-disabled
case is a fidelity requirement, and the per-period cost is accepted
under §7.3. Recorded so nobody later optimises it away.

### S-4.6 The call site

In `den_tick`'s per-period loop, immediately after the `den_sprites`
call and before ADR-0037 D3's step 6 emit:

```c
merged = den_sprites(chipset, q, p, in_window, rgb, code, pf1, pf2, &present);

den_collide(chipset, code, present, in_window);
```

Every hires period is evaluated, hires and lores alike: a "pixel
position" is the playfield's finest, and a lores sprite pixel is present
in both of its periods (F-CX6 e). `tests/check_denise_structure.sh`
check (12) asserts the single site and its position after `den_sprites`.

---

## S-5 — D4 rendered: the conventions, and where each one is visible

Nothing in D4 is code by itself; each convention is asserted, by name,
in the message of the check that exercises it, so the test output — not
only this document — carries them:

| id | where it is visible |
|---|---|
| C-CX1 | `den_collide`'s window guard; group 7 |
| C-CX2 | the OR into `clxdat`; groups 1, 2 |
| C-CX3 | the suite header and group 4's message: the read sees the bits as of the end of the last completed colour clock |
| C-CX4 | the two reset lines; group 9(ii) |
| C-CX6 | group 2's plane-above-BPU case |
| C-CX7 | group 3's attached pair |
| C-CX8 | group 2's one-playfield-vacuous case |
| C-CX5 (sourced, not conventional) | group 5's dual/HAM/EHB identity |

---

## S-6 — Acceptance tests: one named group per D5 Gate 4 obligation

`tests/machine/test_denise_collisions.c`, registered in `CMakeLists.txt`
as `test_denise_collisions`, in `add_test(NAME denise_collisions …)` and
in the `verify` target. **Ten groups**, one per D5 obligation, in D5's
own order.

**How a bit is measured, once, because every group depends on it
(*[READING] R-5*).** A bus read of `$DFF00E` runs its own `bus_cycle`
*before* the value is produced, so it advances Denise by its own colour
clocks and only then returns and clears. Two consequences the oracles
are built on:

* **immediately after a bus read of `$DFF00E` returns, `clxdat` is
  exactly 0** — which is what makes the "clearing read" D5 prescribes
  work at all;
* **a second bus read is not a null measurement**: its own colour clocks
  can set bits again, which is why obligation 4 needs a CLXCON under
  which no bit can set (*attempt 3 C1*).

So: the **clearing read is always the bus read** of `$DFF00E`, exercising
the READ_EFFECT route through `am_memory.c` as the ADR requires; the
**result of a bounded number of colour clocks is read WHITE-BOX** from
`chipset.clxdat`, which costs no machine time and therefore measures a
position rather than a position plus an access. Where the obligation is
*about the read itself* (obligation 4), both reads are bus reads.

| group | D5 obligation | what it drives, and its oracle |
|---|---|---|
| 1 | **continuous** | CLXCON = 0: a clearing read, then one colour clock — bit 0 set, at BPU 0, 1 and 6 alike (node0025's "regardless of the match values"; the rule is *any in-window period*, not "any displayed pixel"). Then DIWSTOP's vertical half below the current line: a clearing read and whole lines of colour clocks leave `$0000` (C-CX1) |
| 2 | **polarity and enable** | ENBP1 with MVBP1 = 1 against a plane-1 pattern under sprite 0: bit 1 set exactly at the positions where plane 1 is 1, clear where it is 0, each position bracketed by a clearing read; MVBP1 = 0 inverts the answer; ENBP2/MVBP2 gives bit 5; a plane above BPU never matches MVBP = 1 (C-CX6) |
| 3 | **pairs and ENSP** | sprite 1 alone over an enabled plane 1: bit 1 clear with ENSP1 = 0, set with ENSP1 = 1; every pair combination for bits 9–14; an attached pair's odd channel counts by its OWN bits (C-DS4, C-CX7) |
| 4 | **read-and-clear** | CLXCON = ENBP1 + MVBP1 with no plane-1 bits and no sprite armed — one playfield ABSENT, so nothing can set: two consecutive **bus** reads, the second returns 0. With CLXCON = 0 the second returns `$0001` again (the continuous rule, measured). Bits set again after further pixels. `am_chipset_custom_read` never clears (the const path) |
| 5 | **mode independence** | the same bitplane data and the same CLXCON with DBLPF = 0 and 1, HAM, EHB: identical CLXDAT after identical colour clocks (node015C) |
| 6 | **Copper** | a Copper MOVE to $00E changes nothing (`cop_move_allowed`'s below-$040 gate, named as the offset gate and not the class); a MOVE to $098 lands in `clxcon` |
| 7 | **window** | two sprites overlapping with the window closed for the line: bit 9 stays clear and so does bit 0; the same overlap inside the window: bit 9 (C-CX1) |
| 8 | **hires** | a hires plane pattern against a lores sprite, bracketed by clearing reads: the bit set where either of the sprite pixel's two periods matches (F-CX6 e) |
| 9 | **invariance, four claims** | (i) the prefix memcmp up to `offsetof(am_chipset_t, den_hist)` over 100 NOP steps, and `den_units == 880`, re-asserted here as well as in the frozen suite; (ii) `clxdat == $0001` immediately after `am_machine_reset` and still `$0001` after 100 NOP steps; (iii) two machines driven by the same script are byte-identical after a PAL frame; (iv) the only pre-R0429 suites edited are D5's three, in the assertions D5 names |
| 10 | **structural** | `tests/check_denise_structure.sh` — this file's group 10 asserts the RUNTIME consequences and names the script |

The structural script gains **exactly three checks**:

* **(12)** `den_collide` called from exactly ONE site, inside `den_tick`,
  and that site is AFTER the `den_sprites` call in the same function;
* **(13)** the two R0429 reset lines, `clxcon` and `clxdat`, spelled
  explicitly;
* **(14)** `clxdat` is written outside reset in exactly two functions and
  no others — `den_collide` (the accumulate) and
  `am_chipset_custom_read_effect` (the clear).

**Bare-Metal Target Validation this release will eventually need**
(noted, **NOT performed** — Manifest §5.5's dual layer, and the step is
Francesco's alone): once the Platform Output milestone gives the machine
a physical display path, and once a hardware capture rig exists, a
target run must show (a) a real A500 reading `$0001` from CLXDAT on an
unprogrammed machine, which is the single strongest available check on
this release's most surprising standing fact; (b) whether a
sprite–sprite overlap in the border registers — C-CX1's own trigger, the
one convention whose answer changes an observable; (c) whether an
attached pair's odd channel really counts by its own bits under ENSP
(C-CX7); and (d) that the per-period collision evaluation still fits
Core 0's line budget on the Pi 4 (C-DN8's reopening trigger). **Nothing
in R0429 can be validated on target before that milestone exists**: this
release puts no pixel on any pin and reads no register on real silicon.

---

## S-7 — Out of scope, restated so the tests do not drift

Priority (R0428's, done). Interlace timing (LACE, LOF — its own
release). ECS and AGA collision extensions. Light pen, genlock, ZD.
Physical output. Sprite DMA sequencing. No engine order changes, no new
buffer, no change to `den_sprites`, `den_colour`, `bpl_tick`,
`spr_tick`, `blt_tick` or the accessor; `am_memory.c` gains **no code**,
only the two comment blocks D5 names.
