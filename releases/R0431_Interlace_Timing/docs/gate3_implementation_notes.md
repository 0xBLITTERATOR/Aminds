# R0431 — Gate 3 implementation notes (interlace timing: LACE, the field flop, the NTSC line flop)

**Gate:** 3 — Acceptance Test Definition and Implementation, per the
Aminds Development Manifest v1.3 §5.1, §5.5, §6.5.
**Branch:** `release/r0431-interlace-timing`, cut from `main` at
`356154a`, **five commits, not merged and not pushed** (spec; tests;
implementation; mutations/sweep/annotations/these notes; and one
amendment to these notes recording the cross build).
**Authority followed:** Manifest → `R0431_Interlace_Timing.md` →
**ADR-0040, RATIFIED WITH CONDITIONS by Francesco 2026-09-04 (C-R1,
C-R2)** → the acceptance tests → the code (§11.1). The ADR is the
specification; nothing below overrides it, and where it could not be
followed literally the departure is named here.

**Model and effort, stated rather than assumed (§7.2).** Configured
model: the `gate-new-mechanism-implementation` subagent's own frontmatter
`model: opus` — the Gate Model Policy's rule-13 escalation for R0431,
decided once by Gate 0's dependency analysis. Both settings files were
read, not assumed: this repository's `.claude/settings.json` carries a
`permissions` block and **no model pin**; the user-level
`~/.claude/settings.json` carries exactly three keys — `permissions`,
`"model": "opus"` and `agentPushNotifEnabled` — and **no `fallbackModel`
and no `effortLevel`**, so the effort actually applied cannot be
observed from inside the session and is recorded as **unobserved**
rather than claimed (the R0426–R0429 finding, now the eleventh
consecutive record of it). No fallback was observed.

**Authority boundary observed.** Host-testing layer only. **No
Bare-Metal Target Validation was performed or simulated** — that step is
Francesco's alone, and ADR-0040 obligation 11's own R0375 measurement is
explicitly his (D6, execution boundary). **The release is NOT declared
frozen**: Gate 4 and Gate 5 remain separate, explicit steps. This branch
is not merged and not pushed.

---

## 1. Order of work (§4.1, §5.1)

1. **Specification first**, before any implementation code:
   `releases/R0431_Interlace_Timing/specs/interlace_timing_implementation.md`
   (commit `fadd904`). It restates ADR-0040 D1–D6 by D-number, adds only
   the code-level rendering, and marks **[READING]** the four places the
   ADR was silent and a choice had to be made to compile at all. Its
   §S-8 defines the ten acceptance-test groups — one per D6 Gate 4
   obligation 1–10 — and names the Bare-Metal Target Validation this
   release will eventually need without performing it.
2. **Acceptance tests next** (commit `d434507`), against a surface that
   did not exist yet: `tests/machine/test_interlace_timing.c`, the six
   frozen-suite claim corrections D6 names, and the CMake registration.
   **That commit does not build on its own, deliberately** — that is
   what "define the acceptance tests before writing implementation code"
   means here, and the commit message says so (the R0428/R0429
   precedent).
3. **Implementation** (commit `0696e8e`), inside D6's bounds.
4. **Mutation testing, the two assertions it produced, the sweep, the
   ADR annotations and these notes** (commit `4d362f3`, amended by
   `26e00f5` with the cross-build fact in §9).

---

## 2. What was implemented, decision by decision

| ADR-0040 | where it landed |
|---|---|
| **D1** state | three `uint8_t` — `lace`, `lof`, `long_line` — at the END of `am_timing_t`, after `frame` (rendering R-1). Three explicit lines in `am_timing_reset`, which may not `memset`. `am_timing_t` **24 → 32 bytes**, `am_machine_t` **1,318,992 → 1,319,000**, both the COMPILER's figures, read off a host probe and confirmed by the freestanding `_Static_assert` inside `verify`. |
| **D2** lengths | `current_line_length` reads `long_line` in place of `(vpos & 1u)`; `frame_line_count` returns `base + lof` with **no long-field constant**; the tick toggles the line flop inside the line-wrap branch and updates the field flop inside the field-wrap branch, **each comparison made before the flop it depends on changes**. `lof = lace ? (lof ^ 1u) : 0u` is one line carrying C-IL1, C-IL2 and C-IL3, and its comment says which is which. |
| **D3** the input path | `am_chipset_interlace_enabled` — a `static inline` beside its three siblings, reading `bplcon0 & AM_CHIPSET_BPLCON0_LACE`, with the siblings' own non-NULL contract stated; `am_timing_set_interlace` (rejects NULL/uninitialized, normalises to 0/1, advances nothing); step (0) in `enter_one_cck`, **exactly D3's code block**, publish-on-change against `bus->timing->lace` (C-R2), status propagated; `am_bus.h`'s transcription of ADR-0015 Decision 4 amended. |
| **D4** VPOSR | the composition takes the field type from `am_timing_field_is_long` and propagates a non-OK status; `AM_CHIPSET_VPOSR_LOF` and the thirty-line I-6 block are **deleted** and replaced by a four-sentence pointer to ADR-0040. The "313 unreachable" sentence is rewritten into the opposite statement, which is now load-bearing. |
| **D5** conventions | not code by themselves: each is named in the comment of the code that implements it AND in the message of the check that exercises it, so the suite's output carries C-IL1 … C-IL5 by name. |
| **D6** bounds | §3–§6 below. |

The H-1 comment block in `am_timing.c` was **re-worded, not preserved**
(D6, *attempt 1: C-5*): it now says explicitly that it is the single
place that STATES the convention while the flop is declared, reset,
toggled and consulted elsewhere, and each of those three other sites
points at it. Its verification trigger is narrowed in the same edit ("a
primary-source statement of the phase, or hardware evidence"), with the
reason this milestone cannot reach the phase written out.

**`src/machine/am_chipset.c` gained no engine code and `am_memory.c`
gained nothing at all**, exactly as D6 predicted: no register decode, no
buffer, no field in `am_chipset_t`. What Denise sees of interlace is one
extra published line, `vpos` 312, which `den_done_vpos` already carried.

---

## 3. Deviations (rule 14)

**D-1 — `src/hal/rpi4/mmu.h` is edited although D6's bounds name only
`main.c`.** Both files state the `sizeof(am_machine_t)` figure, and
`main.c`'s own assertion message is *"am_machine_t changed size: update
the figure in this comment and in mmu.h, both of which state it"*.
Leaving mmu.h at 1,318,992 would have left a false figure in the tree on
the instruction of the very assertion that caught the change. The edit is
one number and one clause. (ADR-0037 D8 and ADR-0039 D5 both named the
two files together; ADR-0040 D6 names one, which is the omission this
deviation records.)

**D-2 — five sites corrected beyond D6's enumerated list, all inside
files D6 names, all found by the sweep.** D6's own rule is that the list
is the *expected* set and the sweep is the authority; these are what the
sweep added (details and reasons in §6's table): `am_chipset.h`'s
beam-read doc block, still saying "LOF constant 0 (interpretation I-6)";
the BPLCON0 write case's "the rest (… LACE …) still consumed by
nothing"; the audio block's "C-12/I-6 stored-not-consumed shape" label;
the POT stage's "262 boundaries after the write — one frame"; and
`test_denise_playfield.c`'s NTSC line-length message naming vpos parity
as the MECHANISM (D6 wrote that rule for `test_timing_master_clock.c`;
the same claim turned out to live in a second suite).

**D-3 — the two state files are NOT touched at Gate 3.** D6 lists them
among the files Gate 3 may touch, but every row change it specifies
(I-6 → CLOSED, the H-1 re-wording in both files, the R0427 LOF-arm row,
C-IL1–C-IL5) is described by ADR-0040's Consequences and by the release
document's own Gate plan as **Gate 5** closure text. Writing them now
would either duplicate or pre-empt that step. Recorded so Gate 5 does
not find them already done, or half done.

**No MC68000 behaviour was uncertain at any point.** This release
touches no CPU instruction, no addressing mode, no CCR and no exception:
the only 68000 code involved is Commodore's own listing and a
twelve-word interrupt handler written from the M68000 manual's
encodings. §6.4's stop-and-flag rule was therefore not triggered; every
hardware fact used is one of F-IL1–F-IL9 or a named convention
C-IL1–C-IL5.

---

## 4. Renderings the ADR did not fix, and the choice made (§6.4)

**R-1 — where the three fields sit, and what they cost.** D1 fixes
neither order nor position. They go **last, in D1's own order**: every
existing field keeps its offset (the cross-instance `memcmp` determinism
suites compare the whole struct, and a rearrangement would be a change
with no reason), and appending after `uint32_t frame` fills tail padding
in a struct whose alignment is 8. **Measured, not predicted:
`sizeof(am_timing_t)` 24 → 32 and `sizeof(am_machine_t)` 1,318,992 →
1,319,000** — three bytes of payload and five of alignment. The ADR
said "three bytes plus padding"; the figure written into the assertion
is the compiler's.

**R-2 — the toggles are `x ^ 1u`, not `!x`.** The fields are `uint8_t`;
`!x` yields `int` and narrows again on assignment, while `x ^ 1u` is the
same value with the width visible. Semantically identical for a field
that is only ever 0 or 1 — which the setter guarantees — and the
mutation table covers the behaviour either way.

**R-3 — one named macro rather than a bare literal.**
`AM_CHIPSET_BPLCON0_LACE ((uint16_t)0x0004u)` joins HIRES/BPU/HOMOD/DBLPF
in the header block that names BPLCON0's consumed fields. A bare
`0x0004u` inside a header inline would have been exactly the unexplained
constant §7.2 forbids, and naming it is what makes the *documentation*
edit true: LACE is now the fifth consumed field, and it moves out of the
"stored and not consumed" sentence.

**R-4 — a braced `case` block in `am_chipset_beam_read`.** The query's
`int` output and its status have no meaning in the VHPOSR case; hoisting
them to function scope would have put VPOSR-only locals in a scope
shared with a case that cannot use them. The file is compiled as C17 and
the codebase already uses braced case blocks.

**R-5 — how a field is MEASURED in the acceptance suite**, and it is the
rendering Gate 4 should look at hardest, because it is where the suite's
own first bug lived (§5). A field's length in colour clocks is
`timing.cck` at the wrap that ENDS it minus `timing.cck` at the wrap that
BEGAN it — the anchor is a parameter of the measurement helper, supplied
by the caller. Measuring from the call site instead reports only the
remainder of a field whenever the test has driven the machine partway
into one (which every mid-field-write group does), and loses the colour
clocks a deferred bus-cycle debt pays at the next access. Both effects
were observed: 68,503 instead of 70,824 for a field written into at line
10, and 70,822 instead of 70,824 for a field entered through a VPOSR
bus read.

---

## 5. Test-authoring bugs found and fixed — recorded, never silently corrected

**Four, and two of them were found by mutation testing rather than by a
failing run — which is the more useful half of this section.**

1. **The field measurement was anchored at the call, not at the field's
   own first colour clock** (R-5). Four of the six first-run failures.
   The implementation was right and the test was wrong; the helper now
   takes the anchor as a parameter and says at the code why.
2. **The per-field event counter did not clear INTREQ's standing
   latches before counting.** INTREQ is a latch whose only clears are a
   program's own write and `am_chipset_reset` (F-II1), so the VERTB of
   the wrap the measured field begins on — and the previous field's
   COPER — were still standing, and both counts read 2 where the
   obligation says 1. Two of the six first-run failures. Fixed by
   clearing both bits before the loop, with the reason in the comment.
3. **The suite could not tell step (0) BEFORE the tick from step (0)
   after it.** ADR-0040's D6 mutation list requires the "setter after
   the tick" mutation to be caught, and it SURVIVED: everywhere except
   one instant the two orders are indistinguishable. The missing
   assertion is D3's own sentence — *"a BPLCON0 write landing on the
   LAST colour clock of a field is seen by that field's wrap"* — so
   group 7 gained case (c): the beam is driven to (vpos 311, hpos 226),
   LACE is written there, and the next single colour clock is both the
   publication and the wrap. The mutation now fails two checks.
4. **The reset assertion ran on an already-clean clock.** Deleting
   `timing->lof = 0u;` from `am_timing_reset` failed nothing, because
   `lof` was 0 anyway at the point the assertion ran — the same class of
   defect R0429 recorded for a Denise reset line, found here by the same
   method. Group 1 gained a second reset check on a clock driven into a
   long field on an odd line, so all three flops are 1 at once; each of
   the three deletions now fails a check.

**No implementation defect was found by the suite.** That is a claim
that deserves suspicion rather than credit, which is what §6 is for.

---

## 6. Mutation testing

Each mutation was applied to a working tree, the affected suites rebuilt
and run, the failing counts recorded, and the source restored and
verified byte-identical afterwards (`md5sum` before and after: equal for
all three touched sources). The runner covers eighteen suites — the new
one plus every frozen suite that could plausibly observe a timing
change.

| # | mutation | suites failing (checks) |
|---|---|---|
| M1 | `lof = lace ? !lof : 0` → `lof = lace` (no alternation) | interlace 17 |
| M2 | `frame_line_count` = base, without `lof` (no 313) | interlace 21 |
| M3 | the line flop not toggled at the line wrap, parity restored | interlace 4 |
| M4 | the line flop toggled BEFORE the length comparison | interlace 8, timing_master_clock 10, denise_playfield 4, agnus_skeleton 1, ports 5 |
| M5 | step (0) placed AFTER `am_timing_tick` (a one-field-late LACE) | **initially 0** — see §5 item 3 — then interlace 2 |
| M6 | VPOSR reads the I-6 literal 0 again | interlace 4 |
| M7a | the publish-on-change comparison dropped: publish only 0 → 1, so LACE can never be cleared | interlace 3 |
| M7b | the comparison made against a bus-held shadow instead of the clock's own `lace` | interlace 10 |
| M8 | **a TEST mutation**: a per-field NTSC long-field CCK figure (59,832) as the oracle in place of the four-field total | interlace 1 — caught as a WRONG ORACLE on the very first field it describes, not "half the time" |
| M9a/b/c | a missing reset line for `lof` / `long_line` / `lace` | **initially 0 for `lof`** — see §5 item 4 — then interlace 1 / 1 / 2 |
| M10 | the setter stores its raw `int` argument instead of normalising to 0/1 | interlace 1 |

M4 is the one worth reading rather than counting: toggling the line flop
one step early breaks **every NTSC line length in the model**, so it is
caught by four frozen suites that know nothing about interlace — which
is the strongest evidence available that the LACE = 0 machine is
genuinely unchanged when the code is right.

---

## 7. THE SWEEP, AND WHAT IT FOUND

D6's full term list, run at the implementation commit across `src/`,
`include/`, `tests/`, `docs/adr/`, both state files and `CLAUDE.md`:

```
LC_ALL=C grep -rn -a -E "interlac|LOF|LACE|\b313\b|\b263\b|long_line|vpos & 1|odd vpos|long line|short line|long field|short field|parity|I-6|\b312\b|\b262\b|BPLCON0|\$9204|\$1234|70824|70,824|59605|59,605" \
  --include=*.c --include=*.h --include=*.sh --include=*.md \
  src include tests docs/adr CUSTOM_CHIPSET_MILESTONE_STATE.md CORRECTNESS_CAMPAIGN_STATE.md CLAUDE.md
```

**1,039 hits.** Plus two targeted passes D6 asks for by name: every
literal written to BPLCON0 (a bit-2 check on each), and every use of
`frame` as a temporal proxy. Every hit is dispositioned below, by family
where a family is honest and site by site where it is not.

### Families

| family | count (approx.) | disposition |
|---|---|---|
| the release's own files (`test_interlace_timing.c` 191, `docs/adr/0040` 190, and the sites edited by this release) | ~430 | **CHANGED / current by construction** |
| **`LACE` matching inside `PLACE`, `DISPLACEMENT`, `REPLACES`, `PLACEHOLDER`** — chiefly `am_cpu.c`/`am_cpu.h`/`test_cpu_*` | ~60 | **FALSE POSITIVE, named as a family**: the sweep term is case-sensitive and `LACE` is a substring of five common words in this repository's prose. Nothing in it can be falsified by an interlace change |
| **`parity` in the SLOT/BUS/E-CLOCK/address sense** (`hpos` parity, ESYNC phase, `AM_SLOT_CPU_ELIGIBLE`) | ~100 of the 134 `parity` hits | **FALSE POSITIVE, named as a family**: slot parity is a property of `hpos` and is untouched — line lengths were already odd, and this release does not change which slots exist |
| `312`/`262`/`70,824`/`59,605` as "a whole PAL/NTSC frame" in frozen suites and their comments | ~40 | **VERIFIED TRUE, unchanged**: each such site is in a suite that writes BPLCON0 bit 2 nowhere, so its fields are the short ones and every figure holds exactly. Checked individually for the twelve suites that assert a per-frame CCK total |
| `LOF`/`I-6` inside ADRs 0025/0026/0028/0037/0039 and the two state files | ~60 | **ANNOTATED (the ADRs in the Amends list) or LEFT (see below)** |
| CPU-side numeric coincidences (`262 CMP.w` in `am_cpu.h`'s corpus counts, `313`/`263` as page or vector numbers) | ~10 | **FALSE POSITIVE** |

### Individual dispositions (everything the families do not cover)

| site | disposition |
|---|---|
| `include/aminds/am_chipset.h` beam-read doc block, "VPOSR = … with LOF constant 0 (interpretation I-6)" | **STALE → CHANGED** (deviation D-2). It is the header of the function this release edits, and it stated the retired literal as current |
| `src/machine/am_chipset.c`, BPLCON0 write case: "the rest (COLOR, GAUD, LPEN, LACE, ERSY …) are still consumed by nothing" | **STALE → CHANGED** (D-2): LACE is consumed as of this release. The store is unchanged and the comment now says both things |
| `include/aminds/am_chipset.h` audio block, "(the C-12/I-6 stored-not-consumed shape)" | **CHANGED, minimally** (D-2): the label is a historical name for a SHAPE, and one clause now says LACE left that family at R0431 so no reader infers otherwise |
| `src/machine/am_chipset.c` POT stage, "count 255 lands 262 boundaries after the write — one frame" | **CHANGED, minimally** (D-2): scoped to "one SHORT field", three lines from the sentence D6 does name |
| `include/aminds/am_chipset.h:2028`, "255 is the NTSC full scale (262-7) and must stay reachable" | **VERIFIED TRUE, left**: a justification for a bound, and 255 is reachable in every field |
| `tests/machine/test_denise_playfield.c`, "the model's own profile makes the ODD lines the long ones (am_timing's current_line_length)" | **STALE CAUSE → CHANGED** (D-2): D6 wrote the "mechanism vs outcome" rule for `test_timing_master_clock.c`; the same claim lived here. The assertion is untouched and still green |
| `tests/machine/test_copper.c`, the Copper MOVE of `$1234` to BPLCON0 (bit 2 SET) | **VERIFIED HARMLESS, left as written**, exactly as D6 predicts: the machine is recomposed for that group and the assertion runs sixteen colour clocks later inside one line, so no field wrap occurs |
| `tests/machine/test_ports.c`'s two "263" sites | **CHANGED** — the claim corrections D6 names ("under LACE = 0"), plus the 262 − 7 = 255 message scoped to the short field |
| every other BPLCON0 literal in the tree (`$1200`, `$6A00`, `$B000`, `$9204`) | **BIT-2 CHECKED**: only `$9204` (node02CD's hires listing, carried by `test_denise_playfield.c`, `test_denise_sprites.c` and the new suite) has bit 2 set, and all three sites are dispositioned by D6 |
| `frame` as a temporal proxy — every `timing.frame` use outside the new suite | **VERIFIED**: all are in suites that never set LACE, where a field IS a frame, and the two that run under LACE = 1 (`test_denise_playfield.c`'s `frame + 2`, `test_denise_sprites.c`'s `frame + 1`) already say "field" in their messages and are correct as parities. `src/hal/rpi4/main.c:411` prints `frame=` in the boot status — a label, not a claim; changing HAL output would exceed D6's bounds, and `am_timing.h`'s own `frame` doc line now states C-IL5 |
| `CUSTOM_CHIPSET_MILESTONE_STATE.md:1438`, R0427's Gate 2 narrative ("the hires listing's oracle derived (LOF = 0 branch …)") | **CLOSED HISTORY, left alone** — D6 says so by name (*attempt 2: O-12*) |
| the state files' I-6 row, H-1 rows, R0427 LOF-arm row | **GATE 5's**, per deviation D-3 |
| `docs/adr/0028-sprite-dma.md:424`, "(C-12, the LACE/I-6 stored-not-consumed …)" | **LEFT, recorded here**: ADR-0028 is not in ADR-0040's Amends list, and annotating it would exceed D6's named ADR targets — the R0429 precedent for `docs/adr/0022` |
| `CLAUDE.md` | **ZERO HITS** for every term |
| `tests/check_denise_structure.sh` (4 hits, HOMOD/DBLPF macro checks) | **UNAFFECTED**: adding a fifth macro breaks no check; the script is green |

---

## 8. Performance, NOTED and changed nowhere (ADR-0040 obligation 11's own boundary)

Francesco's instruction and D6's last sentence: the touched files are
read for the unconditionally-ticked-engine pattern, any instance is
noted here, and **nothing is changed**.

* **`den_tick` (R0427) has no entry gate.** It runs its four-hires-period
  loop, the window recomputation and the colour lookup on EVERY colour
  clock, whatever BPLCON0 holds — a machine with no bitplanes enabled
  still emits 908 periods per line. This is the model's largest per-CCK
  cost and it is deliberate (ADR-0037's own record).
* **`aud_tick` loops over four channels every colour clock**, calling
  `aud_arc` unconditionally for each; only the slot service is gated on
  `hpos`.
* **`ser_tick` calls `ser_tx` and `ser_rx` unconditionally**; their gates
  are inside.
* **The four gated engines are gated**: `dsk_tick` (armed + DMACON),
  `bpl_tick` (window/gate), `cop_tick` (DMACON, after the unconditional
  field restart), `spr_tick` (DMACON, after the unconditional CC-21
  restart), `blt_tick` (`blt_busy`).
* **This release's own addition is step (0)**: one inline scalar read
  and one integer compare per colour clock, with the setter called only
  on a change — in practice twice per program that uses interlace, not
  3,546,895 times per second of Amiga time (C-R2's whole point). No
  measurement is claimed here; obligation 11's measurement is Gate 4's
  hand-off and its execution is Francesco's.

---

## 9. What `verify` actually says

```
cmake --build build && cmake --build build --target verify
VERIFY_EXIT = 0
28,205 [PASS]      0 [FAIL]
159 suite/step invocations
```

* **Baseline measured, not assumed.** `main` at `356154a` was built and
  its own `verify` run recorded BEFORE any edit: **28,096 [PASS], 0
  [FAIL], 158 invocations.** The delta is **+109 checks and +1
  invocation**, and it accounts for itself exactly: `test_interlace_timing`
  contributes **109 checks, all PASS**, ten groups; **no other suite's
  check count moved by one**, measured by re-parsing both logs per
  invocation. Every frozen assertion is green, including the two
  `test_denise_playfield.c` oracles this release rewrote to be
  field-aware.
* **The RPi4 freestanding syntax check ran inside `verify`** —
  `tools/check_rpi4_driver_syntax.sh`, which compiles `src/hal/rpi4/main.c`
  with `-fsyntax-only -ffreestanding` precisely so the ADR-0016 C10
  assertions are evaluated by a target nobody has to remember to run
  (the 2026-09-02 erratum, "a check nobody runs is a comment"). **That
  is the target which evaluates `_Static_assert(sizeof(am_machine_t) ==
  1319000u)` inside `verify`, and it was evaluated: [PASS].** No image
  is produced by it and none is implied.
* **The real cross build was ALSO run, and it also evaluates the
  assertion**: `cmake --build build-rpi4` with the
  `aarch64-none-elf` toolchain compiles `src/hal/rpi4/main.c` and links
  `aminds_rpi4_boot.elf` / `kernel8.img` — **exit 0, the assertion
  holds against the cross compiler's own `sizeof`** (the only warning is
  the pre-existing `LOAD segment with RWX permissions` linker note,
  unrelated to this release). **Building an image is not Bare-Metal
  Target Validation and is not offered as any**: nothing was flashed,
  booted, captured or measured. It is stated here only because the state
  file's own erratum asks which target evaluates the assertion, and the
  honest answer is now two of them.
* **`tests/check_bus_discipline.sh`: all six checks PASS**, including
  the two that bind `am_chipset.c`/`am_cia.c` — the new edge is a
  `const`-taking getter *called from* `am_bus.c`, which trips none of
  them.
* **`tests/check_no_dynamic_allocation.sh`: PASS** — no malloc/calloc/
  realloc/free in `src/machine/` or `src/hal/`. Three `uint8_t` are not
  an allocation.
* **`tests/check_denise_structure.sh` and `tests/check_blitter_structure.sh`:
  unchanged and green.**
* **Reproduced from a CLEAN build directory**: a fresh
  `cmake -S . -B <new dir>` + build + `verify` gives the same
  28,205 / 0 / 159 with zero compiler warnings, so nothing in the figure
  depends on the incremental tree.
* The only pre-R0431 files touched are the ten `git show --name-only`
  lists for the implementation commit plus the six frozen suites and
  `CMakeLists.txt` — every one named in D6's bounds, except the two
  recorded as deviations D-1 and D-2.

---

## 10. What Gate 4 should look at

1. **Obligation 11 (C-R1), which is Gate 4's whole own item**: build the
   image, record the host-side wall clock of the frozen guest for
   context, and HAND OFF the R0375 capture and diff commands to
   Francesco. His figure, or a recorded outstanding hand-off, is what
   the freeze rests on. **Nothing about it was attempted here.**
2. **R-5, the field measurement**, and whether anchoring at the field's
   own first colour clock is accepted as the way this suite states a
   field length. It is the rendering the suite's own first bug came
   from, and every CCK figure in groups 2, 3 and 7 depends on it.
3. **§5 items 3 and 4** — the two assertions that exist only because a
   mutation survived. They are the two places where the suite was
   weaker than the ADR it implements, and both are exactly the kind of
   gap a second reader should re-derive rather than trust.
4. **Deviation D-3**: that the state-file rows are Gate 5's, not Gate
   3's, and that Gate 5 therefore still owes I-6 → CLOSED, both H-1
   rows, the R0427 LOF-arm row and C-IL1–C-IL5.
5. **Deviation D-2's five sites**, and whether D6 should gain a dated
   annotation naming them — the same question R0429's Gate 3 left for
   its own Gate 4 about a stale sweep figure.
6. **The conventions this release exercises but cannot settle** —
   C-IL1 (mid-field sampling), C-IL2 (which field comes first), C-IL3
   (a long field completing after LACE is cleared), C-IL4 (H-1's
   phase) — each is asserted with its trigger named in the assertion
   message, so the Gate 5 register rows can be written from the test
   output.
7. **Obligation 6's CIA-B clause is CONDITIONAL on hypothesis H-9** and
   says so in its own assertion message. It is asserted against the
   model's HSYNC-derived wiring, and the wiring is the hypothesis.
8. **Bare-Metal Target Validation was not performed and must not be
   inferred from anything above.** §S-8 of the specification records
   what it will eventually have to show; the step is Francesco's alone.
