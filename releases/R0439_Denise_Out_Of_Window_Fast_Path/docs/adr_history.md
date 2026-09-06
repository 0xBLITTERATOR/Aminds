# R0439 — ADR history: the D3' amendment to ADR-0042, proposed, implemented, measured, withdrawn

**2026-09-06.** ADR-0047 D2 (ratified) decided the substance of an
amendment to ADR-0042 — the out-of-window fast path — and delegated its
transcription to R0439. R0439 transcribed it as D3' below (Gate 1),
carried it through three blind Opus Gate 2 reviews (attempt 1 FAIL
3B/10C/10m; attempt 2 FAIL 2B/6C/6m; attempt 3 narrow FAIL 2B/2C/8m — all
on artefact statements, no design fault; all applied; the author's
source verification recorded at the end of attempt 3), implemented it
at Gate 3 (`release/r0439-denise-out-of-window-fast-path`: 51dcf5a the
five goldens from the unmodified engine, 4c1527a the change and check
(16); verify 28,705/0; every mutation caught), passed Gate 4 on the host,
and **withdrew it at Gate 5 on the target measurement**: the whole busy
run ~5% slower (`tests/target/01-R0439_branch_PMU.log`;
`tests/host/validation_report.md` §6). ADR-0042 was restored to its
ratified text and carries the outcome as alternative (J). ADR-0047 D2
is annotated in place. The texts below are the amendment as it stood
when withdrawn (after the Gate 3 F-1 correction), kept so the record is
readable without the branch.

## The header bullet, as it stood

- **Amended by R0439 (ADR-0047 D2, ratified 2026-09-06) — D3' below,
  drafted 2026-09-06, PENDING R0439's Gate 2 (blind Opus, the Denise
  owner's review) and its Gate 3; the D3 sentence "nothing moves above
  the loop" and D2's DIWSTRT/DIWSTOP row are amended in place and dated.
  Gate 0 record: `releases/R0439_Denise_Out_Of_Window_Fast_Path/docs/
  research_gate0.md` — F-OW1–F-OW9, E-1.** Until R0439 freezes, the
  ratified text is D1–D5 as they stand; D3' is a proposal inside them.

## D2's DIWSTRT/DIWSTOP row and D3's opening sentence, as amended

DIWSTRT/DIWSTOP (read per period by both paths — *amended by R0439,
  D3': read once per colour clock into `hstart`/`hstop` by both paths,
  as they always were, and now also GATING the out-of-window fast path
  through the same two locals; no invalidation is needed because the
  predicate is evaluated at exactly the resolution the window compare
  already has*), COLORxx (the

of `bpl_vertical_open` — check 6). *Amended by R0439 (D3'): ONE thing
is now computed above the loop — the out-of-window fast predicate,
from those same three locals and the two quiescence flags, nothing
else; the per-period window test stays exactly where it is, in the
loop's full branch, and the window compare keeps ONE spelling by moving
into a two-caller helper (D3').* Per period q:

## D3', as it stood

### D3' — R0439 (ADR-0047 D2): the out-of-window fast path — D3's guard extended to steps 4, 5 and 5c

*Drafted 2026-09-06; pending R0439's Gate 2 and Gate 3. The decision's
substance is ADR-0047 D2 (ratified); this section is its transcription
into this ADR, with the Gate 0 grounds of R0439 (F-OW1–F-OW9).*

**What is measured (the reason, in one line).** On the busy guest
Denise costs 70 net cycles per colour clock with the vertical window
closed and 74 in the horizontal border — 9.0% of the run on colour
clocks where steps 4, 5 and 5c produce constants — against 194 inside
the window (`research/Platform_Output_Cost/pmu_profile.md`, session 2).

**The predicate**, evaluated once per tick, after `hstart`, `hstop`
and `vertical_open` are computed and before the loop:

```c
/* R0439 (ADR-0042 D3', ADR-0047 D2): no hires period of this colour
 * clock is inside the display window, and both quiescence flags hold. */
fast = chipset->den_pf_quiet != 0u && chipset->den_spr_quiet != 0u
       && !den_in_window(vertical_open, (uint16_t)(2u * timing->hpos), hstart, hstop)
       && !den_in_window(vertical_open, (uint16_t)(2u * timing->hpos + 1u), hstart, hstop);
```

`den_in_window(vertical_open, p, hstart, hstop)` is a new plain
`static` helper (as every local helper in the file is) carrying THE
window compare — `vertical_open && p >= hstart && p < hstop` — spelled
ONCE **in the model code** (the research-only per-class PMU classifier
`am_ep_den_class`, under `#ifdef AM_ENGINE_PROFILE`, carries its own
copy of the horizontal compare — the same recorded test-layer exclusion
structural check (6) already applies, and check (16) counts over the
same `model_code`). It is called from exactly **two statements** inside
`den_tick` — the predicate (two call expressions, one per lores
position) and step 4's per-period test (which becomes a call, same
operands, same result) — i.e. **three call expressions**, and from
nowhere else. This is how D3's "no second spelling" rule survives a
second reader of the same rule: the rule moves, it is not copied
(ADR-0037 D8's discipline; structural check (16) pins it — D5
addendum). **D8's own clause for this case is answered, not skipped:**
"if a horizontal twin is written it lives beside it, and every existing
suite stays byte-identical" (ADR-0037 D8, Gate 3 bounds). The helper is
placed beside `den_tick`, not beside `bpl_vertical_open`, because it is
Denise's COMPOSITE test (vertical and horizontal), not the fetch
engine's; it takes `vertical_open` as an argument precisely so it adds
no `bpl_vertical_open` caller (check (6) stays at two; the V8 = /V7
complement keeps its one spelling); and `bpl_tick` does not share it —
every existing suite stays byte-identical, which is the clause's
substance. **ADR-0047 D2's "no new call, no second spelling"** is read
as its own objection 1 spells it out — no new `bpl_vertical_open`
caller ("check (6) safe") — and that is what holds; the helper's three
call expressions are new calls to a new function, which D2 did not
forbid and check (16) now governs.

**The shape — D3's own, extended.** The loop keeps its four
iterations, the single guarded three-store block and the single
`den_hold = rgb;` site. Per period q:

```c
/* steps 1-3: unchanged - D3's den_pf_quiet guard */
if (fast) {
    /* R0439: steps 4, 5 and 5c produce constants here - F-OW1..F-OW3 */
    in_window = 0;
    code = 0u;
    rgb = chipset->den_color[0];
    merged = rgb;
    present = 0u;
} else {
    /* steps 4, 5b, 5c exactly as today: */
    p = ...; in_window = den_in_window(vertical_open, p, hstart, hstop);
    if (in_window) { rgb = den_pf_quiet ? den_color[0] : den_colour(...); }
    else           { code = 0u; rgb = den_color[0]; }
    merged = den_sprites(chipset, q, p, in_window, rgb, code, pf1, pf2, &present);
    den_collide(chipset, code, present, in_window);
}
/* step 6 and den_hold: unchanged - the ONE guarded store block (check 8),
   den_hold = rgb at its ONE site (check 11) */
```

`den_sprites` and `den_collide` keep their single call sites, in the
same textual order, inside the full branch (checks (10), (12)). Nothing
in the `hpos == 0` publication block changes. The two end-of-tick
re-derivations are untouched and are provable no-ops under the
predicate (both flags are 1 and `den_tick` only ever sets them —
D2, check (15)).

**Why each skipped step's output is the constant written (the proof,
in D4's form; the grounds are R0439's F-OW1–F-OW5):**

- *Step 4.* `in_window` is 0 for every period by the predicate's
  window half; the full path's else branch gives `code = 0, rgb =
  den_color[0]` — F-DN4/F-OW1 (node0067, node004C, node0095/0096).
  `den_colour` is not reached, so HAM, EHB, dual-playfield priority and
  transparency cannot participate; `pf1`, `pf2` stay 0.
- *Step 5b.* Under `den_spr_quiet` `den_sprites` returns as its first
  statement with `present = 0` and `rgb` unchanged (D3 above), reading
  no sprite state. **The sprite half of the predicate is load-bearing on
  its own** (F-OW2): without it the converters would shift and the
  presence byte would be recorded "window or not" (C-DS4) — sprites are
  not *displayed* outside the window (F-DS7: node006F, node00B4,
  node01CD), but their state and presence move there.
- *Step 5c.* `den_collide` returns before its closed form because it is
  confined to in-window periods — C-CX1 (ADR-0039 D3) — and every period
  is out-of-window. **NOT because `code` and `present` are 0**: D1's C-6
  records that the closed form sets CLXDAT `PF1_PF2` on every in-window
  period of the default machine. **The window half of the predicate is
  load-bearing on its own** (F-OW3), and may not be relaxed while the
  quiescence half is kept.
- *Step 6 and the hold.* Written by the same code as today:
  `(COLOR00, 0, 0)` and `den_hold = COLOR00` — which is what the full
  path holds in the border (node008F's hold across the border, C-DN2 as
  refined by C-DS9).
- *One COLOR00 for the four periods — read per period, inside the loop,
  as today (C-DN1's timing, kept structurally; nothing is hoisted).*
  What follows is why per-COLOUR-CLOCK granularity is exact and per-LINE
  is not, i.e. why A3 fails and D2 holds. `den_color[]` has exactly two
  writers — `am_chipset_reset` and `am_chipset_custom_write`, the one
  path a CPU write and a Copper MOVE (`cop_execute` →
  `am_chipset_custom_write_offset`) both take — and ADR-0015 D4's
  per-CCK order runs every in-tick writer before `den_tick` and the
  CPU's granted access after it (F-OW4). No writer lands between two
  periods of one tick; the granularity is per colour clock, exactly
  C-DN1's per-period timing at the resolution a colour clock has. A
  per-*line* sweep would not be equivalent (ADR-0047 A3, with E-1's
  correction) and is not what this decides.
- *`den_pf_quiet` in the predicate is conservative, not necessary*
  (F-OW9): steps 4-5c's constants do not depend on it — steps 1-3 are
  D3's guard's business and keep running when it is 0. It is kept
  because ADR-0047 D2 ratified it so; widening the predicate to
  `den_spr_quiet && out-of-window` is a recorded follow-on (owner: the
  RTF track; trigger: R0439's Gate 4 border figure short of the class),
  equivalence-preserving by the same proof, and NOT a mutation any
  golden can catch — Gate 3 must not list it as one.

**Bound and expectation.** ≤ 9.0% of the busy run (the two classes'
whole cost); projection ~5.5% (the loop kept: four iterations of
constant assignments, three stores, the hold, the bound test — 25-30
cycles per colour clock against 70-74). Not a pass criterion (D5's
obligation 8, unchanged in spirit): the target figure is measured with
the per-class PMU image and recorded.


## The R0439 addendum to D5, as it stood

**R0439 addendum to D5 (D3' — pending Gate 2/3):**

*Files:* `src/machine/am_chipset.c` only for the engine — the
`den_in_window` helper (new, plain `static`, beside `den_tick`), step
4's per-period test becoming a call, the predicate above the loop, the
`fast` branch in the loop, the D3 **playfield-skip banner inside the
loop** amended to name D3' (the function banner — "a scan line is not
an event in Denise" — is not touched); **no new
field** in `am_chipset_t` (the predicate is a local) — `sizeof
(am_machine_t)` unchanged, the `src/hal/rpi4` figure not touched,
stated not assumed; `tests/machine/test_denise_quiescence.c` (new
scenarios below, generator mode unchanged); `tests/machine/frozen/`
(the new scenarios' goldens, commit 1 from the unmodified engine);
`tests/check_denise_structure.sh` — **a SIXTEENTH check**: `p >=
hstart && p < hstop` (the window compare) is spelled exactly once in
the **model code**, inside `den_in_window` (the research-only
`am_ep_den_class` carries its own `p0`/`p1` copy under `#ifdef
AM_ENGINE_PROFILE` — check (6)'s recorded exclusion, which check (16)
reuses); `[^a-zA-Z_]den_in_window(` occurs exactly **four** times in the model
code — the definition, the two call expressions of the predicate's
single statement, and step 4's per-period call — every occurrence but
the definition attributed to `den_tick`; `fast =` is assigned exactly
once in `den_tick`, textually above the loop, and its statement names
`den_pf_quiet`, `den_spr_quiet` and `den_in_window` and no register;
counts are occurrence counts over check (6)'s `model_code` (the spec
§3 carries the idioms); the fifteen existing checks pass
unchanged (check (6)'s research-block exclusion included); this ADR,
ADR-0047's header (cleaned at Gate 5), the release folder, the live
register. **No other file.**

*Scenarios added to D4's list (goldens from the unmodified engine):*
(ix) a **MODE_REGISTER reconstruction of the busy guest's display**,
built on the suite's own `setup_dmawake` stage (which already writes the
guest's DIWSTRT/DIWSTOP/DDF/BPU-1 registers; (ix) differs in BPL1MOD —
the guest's 0 against the stage's −40 — DMA on from the start, the
Copper list, and a full-frame length) — the guest's own DIWSTRT `$2C81`,
DIWSTOP `$2CC1` (HSTART 129 and HSTOP
449, both ODD: one SPLIT colour clock at each edge of every open line —
hpos 64, p0 = 128 out / p1 = 129 in; hpos 224, p0 = 448 in / p1 = 449
out — the edge witness), DDFSTRT `$38`, DDFSTOP `$D0`, BPLCON0 `$1200`,
BPL1MOD 0, its Copper list, DMACON DMAEN|BPLEN|COPEN, no audio (it
changes nothing in the Denise record) — **not** the guest binary, which
the suite has no driver for (its MODE_PROGRAM records once per line);
the binary's own bit-identity is the frozen busy golden; run one PAL
frame after the display opens; (x) the same display at a second window
with **both horizontal edges on colour-clock boundaries** — DIWSTRT
`$3C70` (VSTART 60, HSTART 112, even), DIWSTOP `$1CB0` (VSTOP 284, HSTOP
`$B0` + 256 = 432, even, ON the 454-position line) — so no colour clock
is split by either edge: the control that the predicate fires on exactly
the right clock and not one early or late, and the second DIWSTRT
setting ADR-0047 D2's per-line comparison requires (the split-clock
cases at both edges are (ix)'s); (xi) a Copper
MOVE to COLOR00 landing at a colour clock in the horizontal border and
one in a vertically-closed line — the granularity witness (F-OW4): the
MOVE executes inside `cop_tick`, which precedes `den_tick` within the
colour clock, so the new COLOR00 is read by **the first of that clock's
four periods** in both builds (the spec derives the landing clock); (xii) a
sprite live in the border with the playfield quiet — armed, matched
at an HSTART outside the window, run through its sixteen bits: the fast
path must NOT fire (`den_spr_quiet` = 0), the presence bits appear in
`den_spr` in the border in both builds (C-DS4), no colour changes
(F-DS7); (xiii) **the split-clock witness** — an idle Denise (no
bitplane, no sprite: both quiescence flags 1 for the whole line —
`setup_idle`'s stage) at the guest's window, DIWSTRT `$2C81` / DIWSTOP
`$2CC1`, **CLXCON left at its reset value 0** (`am_chipset_reset`,
C-CX4 — the operand the expectation rests on: the closed form writes
`PF1_PF2` on every in-window period iff `((CLXCON >> 6) & CLXCON & $3F)
== 0`), with CLXDAT **read at every colour clock** — borrowing ONLY
`script_clxidle`'s per-clock `chip_clx` read, not its CLXCON walk — so
the read-clears rule makes the collision write observable per clock,
one line inside the vertical window: in the
unmutated build the per-clock `clxdat` record reads `$0001` on hpos 64
through 224 and `$0000` outside — hpos 64 (p0 = 128 out, p1 = 129 in)
and hpos 224 (p0 = 448 in, p1 = 449 out) are the two clocks the window
edge splits, and on this line the predicate's flags hold, which in a
DMA-fed display they do not (below). Gate 2 attempt 2 measured both
facts with probes against the built model. D4's per-line publication record already carries the Display
Representation of every line; over scenarios (ix) and (x) it IS the
dossier's "per-line memcmp of the Display Representation between gated
and ungated builds over one PAL frame at two DIWSTRT settings".
*Artifact weight, stated so Gate 3 is not surprised:* the per-line
records are run-length encoded and compress to nothing on a LIVE line
(908 distinct entries × three arrays), and one PAL frame per scenario is
~71,000 per-clock records plus 313 line records — (ix) and (x) together
plausibly add several MB to `tests/machine/frozen/` (24 MB today);
within D4's length bound (two PAL frames per scenario), new in kind.

*Obligations added:* (11) the **five** new goldens reproduced byte for
byte (twenty-nine in all; the suite header corrected accordingly), and
D4's twenty-four unchanged; (12) obligation 2's invariants
re-run on (ix)–(xiii) unchanged; (13) the sixteenth check; (14) the
host figure before/after on the busy guest (`busy68k`, `timed68k`
Release), recorded, not a criterion; (15) the target figure: the
per-class PMU image (`build-rpi4-pmu`), `den:vclosed` and `den:border`
before/after, plus the `none` busy ratio — Francesco's session, ONE
boot, and ADR-0047 D5's re-measure step.

*Mutations Gate 3 must catch:* the sprite half dropped from the
predicate (xii: presence bits lost in the border); the window half
dropped — **(xiii)**, every in-window clock: the mutated predicate fires
with both flags 1, `den_collide`'s closed form never runs and the
per-clock `clxdat` reads `$0000` where the golden reads `$0001`
(ADR-0042 D1's C-6). **Colour, code and presence do NOT diverge** under
any window-half mutation — with both flags set the in-window full path
already writes `COLOR00`, `code = 0`, `present = 0`; **CLXDAT is the
only observable the window half protects** (F-OW3); the `2·hpos+1`
position dropped — **(xiii)**, hpos 64 (p0 = 128 out, p1 = 129 in):
`clxdat` `$0000` against the golden's `$0001`; the `2·hpos` position
dropped — **(xiii)**, hpos 224 (p0 = 448 in, p1 = 449 out), the mirror
case. **In (ix) neither position mutation has a witness**, and the
reason is recorded — **corrected at Gate 3 (F-1/F-2), measured on (ix)
as specified**: in (ix) CLXDAT is never read, so it saturates at `$0001`
and a missing set is invisible — CLXDAT being the only observable a
position mutation changes; and (ix)'s flags do not help either way,
because with BPL1MOD 0 the bitplane pointer is never rewound (the busy
guest's own behaviour, F-2), the fetched data is zero from the fifth
open line, and `den_pf_quiet` is 1 on hpos 0-62, on each of hpos 70,
78 … 214 between landings, and on hpos 222-226 — so at hpos 64 the flag
is 0 (no firing) and at hpos 224 it is 1 but the divergence is
unobservable. (Gate 2's probes had measured `setup_dmawake`'s BPL1MOD −40
variant, which (ix) is defined to differ from; on that variant the flag
is 0 from hpos ≈ 62 to the line's end.) The conclusion stands and Gate 3
proved it by running both mutations: (ix) catches neither; under (x)'s aligned window neither has a witness either, which
is what makes (x) the boundary control. A *dropped-conjunct* spelling
of either position mutation is additionally caught by check (16)'s
occurrence count (four → three); an *argument-substitution* spelling
(`2u * timing->hpos` written twice) is not — which is why (xiii) is
owed regardless; `den_hold`
not written on the fast branch (a HAM line after a border — C-DN2); the
predicate evaluated per period from `p` (no golden fails — caught by
check (16)'s "assigned once, above the loop" and by the host figure);
the store block or the hold duplicated in the fast branch (checks (8),
(11)); the two calls `den_sprites`/`den_collide` **moved OUT of the else
branch**, so they run on the fast path too (one call site each — checks
(10) and (12) still pass; no golden fails; the host figure regresses — a
performance-only mutation, caught by obligation 14's before/after); the
two calls **duplicated INTO the fast branch** (two call sites — caught by
checks (10) and (12)).
**Not a mutation:** `den_pf_quiet` dropped from the predicate (F-OW9 —
equivalent by proof; no golden can or should catch it).

