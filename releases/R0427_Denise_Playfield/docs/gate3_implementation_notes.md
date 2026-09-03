# R0427 — Gate 3 implementation notes (Denise, the playfield)

**Gate:** 3 — Acceptance Test Definition and Implementation, per the
Aminds Development Manifest v1.3 §5.1, §5.5, §6.5.
**Branch:** `release/r0427-denise-playfield`, four commits, **not merged**.
**Authority followed:** Manifest → `R0427_Denise_Playfield.md` →
**ADR-0037, RATIFIED by Francesco 2026-09-03** → the acceptance tests →
the code (§11.1). The ADR is the specification; nothing below overrides
it, and where it could not be followed literally the departure is named
here.

**Model and effort, stated rather than assumed (§7.2).** Configured
model: the `gate-new-mechanism-implementation` subagent's own frontmatter
`model: opus` — the Gate Model Policy's rule-13 escalation for R0427,
decided once by Gate 0's dependency analysis. This repository's
`.claude/settings.json` carries a `permissions` block and **no model
pin**; the user-level `~/.claude/settings.json` carries `"model":
"opus"`. **Neither settings file contains an `effortLevel` key** — the
same finding Gate 2 attempt 2 reported against `CLAUDE.md`'s claim — so
the effort actually applied cannot be observed from inside the session
and is recorded as **unobserved** rather than claimed. No fallback was
observed.

**Authority boundary observed.** Host-testing layer only. **No
Bare-Metal Target Validation was performed or simulated** — that step is
Francesco's alone — and **the release is NOT declared frozen**: Gate 4
and Gate 5 remain separate, explicit steps for the orchestrating
session. This branch is not merged.

---

## 1. Order of work (§4.1, §5.1)

1. **Specification first**, before any implementation code:
   `releases/R0427_Denise_Playfield/specs/denise_playfield_implementation.md`
   (commit `5521e42`). It restates ADR-0037 D1–D7 by D-number and adds
   only the code-level rendering; the two places where the ADR needed a
   reading to compile at all are marked **[READING]** there and repeated
   in §4 below. Its §S-9 defines the twelve acceptance-test groups, one
   per D8 Gate 4 obligation, and names the Bare-Metal Target Validation
   this release will eventually need without performing it.
2. **Implementation** (commit `ebec515`), inside D8's bounds.
3. **Tests written and run** (commit `f544610`), then the full `verify`.
4. These notes.

---

## 2. What was implemented, decision by decision

| ADR-0037 | where it landed |
|---|---|
| **D1** state | 15 named fields in `am_chipset_t` (10 scalars + `den_color[32]`, `den_sr[6]`, `den_hist[6]`, `den_line[2][912]`, `den_code[2][912]`), every one assigned in `am_chipset_reset`. No allocation, no pointer, so the fifteen cross-instance memcmp determinism suites cover the whole block for nothing. **`am_chipset_t` 6,176 bytes; `am_machine_t` 1,311,496 → 1,317,112 — exactly 5,616 bytes**, which is the ADR's own "≈ 5.6 KB". |
| **D2** decode | 34 `CLASS_WRITE` rows at $102, $104 and $180–$1BE (2 + 32), selects 151–184, in the table's own explicit-row idiom. BPL1DAT split out of the six-latch write case to carry the trigger. $106/$1E4/$07C (ECS) and $098/$00E (collision) untouched; no READ rows, so C-BL10 holds. |
| **D3** pixel engine | `den_tick` — the line boundary at hpos 0 publishing by swap; the four-period loop; the serializer as **two cases with the held latch `den_out`**; the per-plane history shift; the tap at `6 + 2*d` with `d` = PF1H for odd planes and PF2H for even; BPU masking at the tap with **BPU = 7 masking every plane**; the window compare at `p = 2*hpos + (q >= 2)` reusing `bpl_vertical_open`; the emit with the 912 bound. |
| **D3 step 0** | `den_load` — all six serializers refilled, `den_sr_left := 16`, called from **exactly two sites**, forward-declared beside `aud_dat_write_event` and `blt_start` for the reason those two are. |
| **D4** colour | `den_colour` — dual playfield, HAM, EHB, single, tried in that order; `code & 31` in the fall-through; the six-bit planar code returned in every mode. |
| **D5** representation | `am_display_line_t` + `am_chipset_display_line`, borrowed pointers into the buffer `den_tick` is not writing, recomputing nothing; the lifetime contract in the header comment. |
| **D6** order | `den_tick` after `spr_tick`, before `blt_tick`, with all four halves of the ordering argued at the call site; ADR-0036's structural check untouched and still green. |
| **D7** stored bits | BPLCON0's COLOR/GAUD/LPEN/LACE/ERSY and BPLCON2 bits 5-0 stored, read by nothing — asserted positively by the suite. |

Comment-only items D2/D8 enumerate, all applied to exactly the listed
sites: `am_chipset.h`'s BPLCON1/2 "NOT here" paragraph, its "pure-Denise
CONTROL register" sentence, its DIW "stored-not-consumed" line, its
`spr_armed` "until Denise" → "until R0428", its BPLCON0 field comment
above the macros, and a new R0427 chronicle entry (the dated R0410/R0412
lines left); `am_chipset.c`'s "ABSENT ON PURPOSE" note, its "until the
display release decides them" sentence, the two "There is no Denise, so
nothing here produces a pixel" block comments, its BPLCON0 write-case
comment and its DIWSTRT "dowry" comment. `test_bitplane_dma.c`'s two
DATED messages are left, with the reason. **ADR-0026 and ADR-0025 are
annotated in place, never rewritten; ADR-0028 is not touched** (R0427
discharges no F-SP11 element — attempt 2's C2).

---

## 3. THE DEVIATION GATE 4 MUST ACT ON

### D-1 — a SIXTH witness site, which D8's "exhaustive" bounds do not list

**ADR-0037 D8** names five test sites that change, calls the bounds
exhaustive, and D8 obligation 11 requires "every pre-R0427 suite green
and unmodified except the FIVE witness sites named in the bounds".

**A sixth site had to change:**
`tests/machine/test_timing_master_clock.c`, `test_machine_step_is_one_instruction`,
which since R0325 has asserted

> `memcmp(&chipset_before, &m.chipset, sizeof(chipset_before)) == 0` —
> *"stepping the machine leaves the chipset byte-for-byte unchanged —
> the per-CCK participant hook is a real call and a genuine no-op"*

over 100 NOP steps. **That sentence stops being true at R0427, and no
implementation choice could have preserved it.** Every engine behind the
per-CCK hook from R0406 to R0426 is GATED — by DMACON, by a window, by a
state machine — and a NOP step programs none of them. Denise is gated by
nothing: it emits one colour and one planar code per hires pixel period,
four per colour clock, for every colour clock the machine ever runs. A
machine displaying black is still a machine displaying, which is exactly
what Manifest §19.3 asks for.

**Why it could not be avoided.** Making `den_tick` idle for an
unprogrammed machine would (a) invent a rule the corpus does not state
and (b) break D8's own obligation 11, which requires `den_units == 80`
after `am_machine_reset` and the first published line to be 904 periods
— both of which are statements that `den_tick` runs unconditionally.

**What was done.** The assertion is **split, not deleted**, and neither
half is weaker than the whole was:

* the memcmp now runs over `offsetof(am_chipset_t, den_hist)` bytes —
  the struct's whole pre-R0427 prefix: the CIAs, Paula, the beam, the
  fetch engine, the Copper, the sprites, audio, disk, the UART, the
  ports and the blitter, all still byte-for-byte unchanged;
* a new POSITIVE assertion states that Denise's counter advanced by
  exactly the periods the elapsed colour clocks owe — `den_units == 880`
  (80 from reset's own twenty colour clocks, plus 4 × 200 for the 100
  NOP steps).

The full reasoning is written into the test file at the assertion, not
only here.

**Status: OPEN ITEM FOR GATE 4.** ADR-0037 is ratified, so amending
D8's "exhaustive" wording is not this Gate's to do. Gate 4 should decide
whether D8 gains a sixth name by annotation, and the live register
should carry the general fact that follows: **from R0427 the chipset
tick is no longer a no-op for an unprogrammed machine**, which any
future test writing a whole-chipset memcmp across time must know.

---

## 4. Renderings the ADR did not fix, and the choice made (§6.4)

Each of these had to be decided to compile at all. In every case the
rendering with the **least invented state** was taken, and each is
carried in the specification and in a code comment.

**R-1 — the field name (spec S-2).** D1's table calls the palette
`color[32]`. The field is spelled `den_color` so every Denise field
carries the engine's prefix, as `blt_*`, `spr_*`, `aud_*` and `cop_*`
do. No behaviour rides on the name; the structural check greps the
spelled name.

**R-2 — what the `den_units` bound DOES (spec S-4.2).** D3 step 6 says
the bound "is asserted explicitly" without saying what an implementation
does if it were reached. The chipset tick is INFALLIBLE by ADR-0015's
contract — it may not abort and may not lose a colour clock — so the
bound is rendered as a **guard on the store**, not as an abort or a C
`assert`: the store is skipped and `den_units` stops at 912. It is
unreachable by construction (912 = 4 × 228 is the longest line either
timing profile produces, and the hpos-0 boundary resets the counter) and
is **named as unreachable** in the code, exactly as `bpl_tick`'s own
`hpos == 0` modulo backstop is. The acceptance suite asserts the bound
holds at every colour clock of a whole PAL frame.

**R-3 — the reset spelling for the five arrays.** D1 says "every reset
line explicit" and the blitter's own check (ADR-0036 D11.7) reads that
as one unrolled line per scalar. `den_color[32]`, `den_sr[6]`,
`den_hist[6]` and the two 912-entry line buffers would be **1,876
unrolled lines**. They are zeroed by loops over their own indices
instead. The loop is not a memset in disguise — it names these fields
and no others, which is the property the rule exists to protect
(`initialized` and every engine block above must survive) — and
`check_denise_structure.sh` check (5) looks for an assignment to each
named field inside `am_chipset_reset`, whatever its index expression.

**R-4 — where the mode bits are read.** D3 says every BPLCON field is
"read at the emit period" (C-DN1). `den_tick` hoists HIRES, BPU, PF1H,
PF2H, HSTART, HSTOP and the vertical gate to the head of the colour
clock and reads BPLCON0/BPLCON2 and the palette per period inside
`den_colour`. This is **behaviourally identical**, because the only
writers that could change those registers — the Copper and the CPU —
run outside `den_tick` and therefore cannot change anything between two
periods of one colour clock. Recorded because it is a difference in
letter, not in effect.

**No ADR silence about MC68000 behaviour arose.** Nothing in this
release touches the CPU, the bus or memory (D8's own last bullet), so
there was no point at which a 68000 fact had to be guessed.

---

## 5. Gate 4 obligation 1 — how the three listings were driven, and what was substituted

D8 obligation 1 anticipated a substitution "where the CPU does not
decode an instruction". **It turned out there was none.** All three
listings were assembled from the corpus text with
`m68k-linux-gnu-as -m68000` (a development aid; the words are committed,
because `verify` must run on a clean checkout with no cross toolchain —
the R0426 procedure) and **run as programs on the model's own 68000**:

* **lores (node02CC)** — runs to completion, 4,030 instructions;
* **HAM (node02D1)** — runs to completion, 14,136 instructions;
* **hires (node02CD)** — runs its 401-block fill and then its own
  infinite `VLOOP`, which the test steps through rather than halting.

**What was substituted, exhaustively:**

1. **`BRA ....` and `BRA .....next stuff to do.....`** (lores and HAM) —
   a printed ellipsis, not an address; no assembler can encode it. Both
   become `RTS`, returning to the harness's sentinel, exactly as R0426's
   three listings did. Nothing else was changed, added or removed; the
   hires listing's `VLOOP` is kept AS PRINTED.
2. **`hw_examples.i`'s symbols** — that file is not in the Authorized
   Technical Ground Truth (§4.3.1), so its values were not transcribed
   from memory: `CUSTOM` = $DFF000 and every register offset come from
   node0060's address table; `DMAF_SETCLR` $8000, `DMAF_MASTER` $0200,
   `DMAF_RASTER` $0100 and `DMAF_COPPER` $0080 from node0170's Table
   7-6. **The reading is cross-checked, not trusted:** the HAM listing
   prints its own DMACON value as the literal `$8380`, and
   SETCLR|COPPER|RASTER|MASTER is exactly $8380.

**The hires listing's LOF branch, checked and recorded (D8's own ask).**
The model's `am_chipset_beam_read` composes VPOSR with **LOF permanently
0** (interpretation I-6, R0409) — asserted by the suite rather than
assumed. So the listing's `BPL VL1` is taken every field and BPL1PTH is
loaded with **$20050**, byte 80 of the fill, which is the substitution
D8 predicted. **The listing's LOF = 1 arm is unreachable in this model
and stays so until the interlace release** — recorded for Gate 4 and for
that release.

**The oracles, per listing.** Lores: all 320 window positions of line
100 against $FF00 serialized MSB first, plus the border and the vertical
edges (lines 43 and 244 blank — the NTSC window $F4C1 the listing
actually writes, VSTOP 244, attempt 1's B4). Hires: all 640 hires pixels
of three consecutive displayed lines against **D8's own formula** over
the listing's DBRA-true layout (401 blocks × 84 bytes, `m = 80 + 160j +
4·⌊x/32⌋`, white iff bit `31 − (x mod 32)` of `CHARLIST[⌊m/84⌋ mod 8]`).
HAM: all 320 pixels of line 100 against an **independent generator
written from the Gate 0 record's F-DN11 text**, reading the bitplane
bytes back out of chip RAM and never calling `den_colour`; plus the
first eight pixels hand-checked against Table 3-19 in the assertion
itself.

---

## 6. Test-authoring bugs found and fixed — recorded, never silently corrected

Eight, all in the new suite, all found by running it. None of them was
an implementation defect; every one was a wrong test.

1. **`compose()` does not reset.** `am_machine_init` composes but does
   not call `am_machine_reset`, so the `den_units == 80` assertion — which
   is *about* reset's twenty colour clocks — was reading an unreset
   machine and failing. Fixed by calling `am_machine_reset` explicitly
   and saying in the message what the assertion is about.
2. **The bitplane data ran out after three lines.** The DMA helper set
   BPL1MOD = 0 and the tests laid out only 64 words, so from the fourth
   displayed line the fetch read zeroed memory. Five assertions failed
   on it (the standard window, the vertical extent, both DDFSTRT tests,
   the scroll). Fixed by giving the helper a `words_per_line` argument
   and a modulo of `−2 × words_per_line`, so every displayed line
   re-reads the same words — which is also what makes a one-line
   assertion an assertion about the whole display.
3. **Two Copper WAIT words were malformed.** They were built as
   `(vpos << 8) | 0x2101` and `| 0x5101`, whose horizontal fields
   overlap the vertical one: the WAITs targeted lines 101 and 117
   instead of 100. Fixed to `| 0x0021` and `| 0x0051`.
4. **The EHB mask assertion asserted the opposite of its own sentence.**
   It claimed the $0777 mask is load-bearing and then asserted
   `((base >> 1) & 0x0888) == 0` — i.e. that the mask has nothing to do.
   Fixed to `!= 0`, which is what makes the assertion mean what it says.
5. **The odd-HSTART test could not observe anything.** It compared the
   border against an empty playfield, and COLOR00 is what BOTH select —
   so the two sides of the window's edge were identical by construction.
   Rewritten with real playfield data fetched from DDFSTRT $18 (F-BP9's
   hardware minimum), so the edge is COLOR00 → COLOR01 and the
   second-period-pair fact is actually visible.
6. **Two whole-line loops started at period 0.** Periods 0–3 of a line
   are emitted by the tick that takes the machine to hpos 0 — *before*
   the test's own colour writes land. Fixed by letting one settling line
   pass after the writes.
7. **The mid-line BPLCON1 assertion compared adjacent periods.** Under a
   one-lores-pixel delay change, periods `4w − 1` and `4w` read the same
   lores pixel of the source word, so the assertion could never see the
   change. Replaced with a phase comparison four periods apart (stable
   before, inverted at `4w`, stable after) and the Copper WAIT moved to
   hpos $50 so the MOVE lands inside the fetched region at all.
8. **An automated patch deleted a `line = line_of(&g_m)` call** in the
   hires-listing loop, so the formula was checked against a stale line.
   Restored.

---

## 7. What `verify` actually says

```
cmake --build build && cmake --build build --target verify
VERIFY_EXIT = 0
27,801 [PASS]      0 [FAIL]
153 suite/step invocations + 3 freestanding syntax checks
```

* **`test_denise_playfield`: 154 checks, all PASS**, twelve groups.
* **`tests/check_denise_structure.sh`: 7 checks, all PASS.** Each of the
  seven was **mutation-tested** against a deliberately broken copy of
  `am_chipset.c` — den_tick moved after `blt_tick`, a third `den_load`
  site, an unmasked colour store, a dropped reset line — and each caught
  its mutation. The source was restored and re-verified byte-identical.
* **`tests/check_blitter_structure.sh`: unchanged and still green** —
  ADR-0036's guard is untouched, which is why `den_tick` runs before
  `blt_tick`.
* **The RPi4 freestanding syntax check ran** and the moved
  `_Static_assert(sizeof(am_machine_t) == 1317112u)` holds.
* Every pre-R0427 suite is green. The only pre-R0427 files touched are
  the five D8 witness sites plus D-1's sixth, each a claim correction.

---

## 8. What Gate 4 should look at

1. **D-1, the sixth witness site** — the one thing outside D8's stated
   bounds. Decide whether D8 gains a sixth name by annotation, and put
   the general fact ("from R0427 the chipset tick is not a no-op") into
   the live register with an owner.
2. **R-2 and R-3**, the two renderings that make a D1/D3 sentence
   mechanical rather than literal (the bound as a guard; the arrays'
   reset as loops). Both are visible in the code and in the structural
   check; neither changes behaviour.
3. **The hires listing's unreachable LOF = 1 arm** (§5) — a fact the
   interlace release inherits, and the only place where a listing's own
   code is not fully exercised.
4. **C-DN1's CPU half** is driven in the suite by a write made *after*
   the colour clock's tick, which is where the timed bus places a CPU
   access — the same modelling ADR-0036 C-BL18 uses. The three listings
   do exercise the real CPU → bus → custom-write path for the new
   registers, so the path itself is covered; what is modelled is only
   the one-colour-clock offset.
5. **The conventions this release exercises but cannot settle** —
   C-DN1, C-DN2, C-DN3, C-DN4, C-DN5, C-DN7, C-DN9, C-DN10 — each is
   asserted with its own trigger named in the assertion message, so the
   Gate 5 register rows can be written from the test output.
6. **Performance is unmeasured**, as ADR-0037 D5 says it is: `den_tick`
   does 24 shift-and-tap steps plus four colour selections per colour
   clock, unconditionally. The whole `verify` run is unaffected
   (`test_denise_playfield` itself takes 0.33 s), but the Core 0 line
   budget on the Pi 4 is C-DN8's own reopening trigger and belongs to
   the Platform Output milestone.
7. **Bare-Metal Target Validation was not performed and must not be
   inferred from anything above.** §S-9 of the specification records
   what it will eventually have to show; the step is Francesco's alone.
