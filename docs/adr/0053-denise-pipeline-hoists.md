# ADR-0053 — Denise pixel pipeline: two exact per-colour-clock hoists (the batched serialiser/history shift, and the colour-path decode)

- **Status:** **RATIFIED by Francesco 2026-09-09 ("Ratifico") — with
  D4's recommended disposition (ship on the host evidence; A72 two-arm
  confirmation batched) and the 7% `den:window` threshold confirmed as
  proposed; Gates 3–4 complete; SHIPPED — merged to main `--no-ff`; **A72
  CONFIRMED 2026-09-09 under D4's two-arm rule: `den:window` 204.209 →
  182.177 net cyc/CCK (−10.8 %, rule ≤ −7 %), `chip:all` −4.7 %, whole
  machine +2.7 % — R0445 IS KEPT** (`releases/R0445_Denise_Pipeline_Hoists/
  tests/target/04-…E-base-arm.log`, `05-…E-r0445-arm.log`).** This is the clean ratified text; the Gate 2
  history (two blind Opus reviews — attempt 1 FAIL on a citation defect,
  attempt 2 PASS WITH CONDITIONS, both re-deriving D1/D2 independently with
  0 differences), the ratification and the Gate 3/4 record are in
  `releases/R0445_Denise_Pipeline_Hoists/docs/adr_history.md` (and
  `docs/gate2_review_attempt1.md`, `docs/gate2_review_attempt2.md`,
  `docs/gate4_result.md`).
  Amends **ADR-0037** (Denise, part 1) in the *implementation* only — D3's
  steps 1–3 are computed for the colour clock's four periods at once, and
  D4's `den_colour` receives its colour-path decode from the caller — and
  amends the ratified *sentences about that implementation* in four places:
  **ADR-0042 D3**'s placement sentence ("nothing moves above the loop") and
  its illustrative per-period code sketch; **ADR-0037 D3's Gate 3 rendering
  R-4** ("BPLCON0/BPLCON2/the palette per period"); **ADR-0037's 2026-09-04
  R0433 annotation** ("both INSIDE the per-period loop … nothing moves above
  the loop"); and **ADR-0047's lineage sentence** ("one guard over steps 1, 2
  and 3, inside the per-period loop"). No decision, no convention
  (C-DN1…C-DN10, C-DS9, C-CX*) and no output changes: the Display
  Representation, `den_out`, `den_sr_left`, `den_sr`, `den_hist`, CLXDAT and
  every published contract are **bit-identical at every colour clock**.
- **Date:** 2026-09-09.
- **Release:** R0445 (Denise pipeline hoists — housekeeping). Gate 0 record:
  `releases/R0445_Denise_Pipeline_Hoists/docs/research_gate0.md`
  (F-DH1…F-DH6), which points at the research that produced and measured
  both changes: `research/Denise_Cost/findings.md` §4/§5 (S1) and §7/§8
  (S1b), under the charter's determinism + Manifest constraints.
- **What this is, and is not.** A consolidation of two exact
  micro-restructurings found by the Denise-cost research (cycle 1), shipped
  as housekeeping because they are free of fidelity exposure and measurably
  positive on the host. It is **not** the Denise lever: the research's own
  conclusion is that the headroom is structural (S2, deferred per-line
  Denise), and this ADR neither pre-empts nor depends on that.

> **Annotation, 2026-11-02 (ADR-0037 Amendment A1, R0551, RATIFIED 2026-11-02; in place, this ADR is not rewritten).** D1's batched serialiser/history shift is re-derived: the history is retired (ADR-0037 D7-A1) and `den_shift_cck` computes the delayed load for the colour clock's four periods at once, the load split at its own period; D3's preserved reference (`den_shift_reference`) is replaced in both trees by the specification's per-period model of R0551 (`specs/scroll_delayed_load.md` R1-R2), and `test_denise_hoists` / `test_denise_serializer_step` compare with it where they live (his Q4 (a)). D2 (the colour-path decode) is untouched.

## Context

RTF-3's operational criterion is busy + output ≥ **1.15×** — Francesco's
§4.5.1 decision, corrected 2026-09-08 (the 1.25× in earlier ADRs is stale;
the Manifest's §4.5.1 itself carries no number — it classifies real-time
pacing as a Historical Fidelity requirement, and the threshold is his).
Measured on the target: busy+output = 1.18× (R0442 Boot 1); the governor's
own cost (R0444, ADR-0052 D5) is the pending reading. Denise is the model's
largest compute term — `den:window` 204.3 cyc/CCK, 30.66% of the run on the
Cortex-A72 (Boot 3, busy_real,
`releases/R0443_Denise_Collision_LUT/tests/target/03-R0443_pmu_busyreal.log`)
— and Francesco opened Q-DN-COST as **research** on 2026-09-09 to attack it
under two hard constraints, determinism and the Manifest.

Cycle 1 of that research (`research/Denise_Cost/findings.md`) established,
by differential measurement at the shipped `-O3 -flto` level (the only
method that has told the truth in this campaign — instrumented attribution
misled four times), that `den_tick`'s ~27% is diffuse: sprites ~6%, emit
stores ~4.5%, the shift-register loops ~1.6–1.7% (§6 measured 1.6%, §8's
reconciled table 1.7%), the colour decode ~1.3%, the rest per-period
dispatch overhead. Two of those terms were removed **exactly** on scratch
branches, each proven bit-identical on every oracle:

- **S1** — the six-plane serialiser and history shift registers (ADR-0037 D3
  steps 1–3) advanced once per colour clock by four periods' worth instead of
  four times by one (findings §4, §5);
- **S1b** — `den_colour`'s per-period re-decode of `bplcon0`/`bplcon2` (which
  are constant within a colour clock, and were reloaded only because of
  aliasing through the `chipset` pointer) hoisted to once per colour clock in
  `den_tick` (findings §7, §8).

Measured separately ~1.7% and ~1.3% (busy_real, §8). **Measured together,
SHIPPED form (Gate 4, commit `57157516`, the helper-split code that merges):
busy_real 5.116 → 4.895 s (−4.3%; 7.43× → 7.76× real Amiga speed on the
host, every R0445 run under every main run); busy 5.025 → 4.889 s (−2.7%
median; 7.56× → 7.77×; 3 of 4 runs under every main run, one outlier)** —
medians of 4 interleaved runs against a fresh main baseline; `MEASURED ON
QEMU/M1`, A72 `TO VERIFY` (`releases/R0445_Denise_Pipeline_Hoists/docs/
gate4_result.md`). The inline PROTOTYPE form (commit `e511b5fc`, before the
helper split) had measured busy_real −4.4%, busy −4.2%: the split cost
nothing measurable on the representative guest; on busy the difference
(−4.2% → −2.7%, or −3.0% without the outlier) is not decidable from four
runs and is recorded, not explained. That the combined gain exceeds the sum
of the parts is an **inference, not a measurement**: the figures were taken
against different baselines in different QEMU sessions (§5's 5.116 s, §8's
5.275 s, this branch's 5.118/5.116 s), so part of the gap may be session
variance; the plausible mechanism (both hoists leave the per-period loop
with fewer memory-resident operands, §7's aliasing analysis) is recorded as
such.

Francesco's decision 2026-09-09 ("ok procediamo con S1+S1b"): ship the two as
a housekeeping release, in the form R0443 established — an implementation-
only amendment of ratified Denise ADRs, the goldens as proof.

## Decisions

### D1 — Steps 1–3 of ADR-0037 D3 are computed per colour clock, for its four periods at once (S1)

`den_tick` keeps its per-colour-clock structure and its per-period loop.
**Above** the loop, under the R0433 playfield-quiescence guard
(`den_pf_quiet == 0`), it computes the four periods' tapped, BPU-masked
plane bits `bq[0..3]` in one pass over the two shift registers. The block is
a `static` helper, **`den_shift_cck(chipset, hires, bpu, pf1h, pf2h, bq)`**,
with exactly one call site in `den_tick` (single spelling; expected to inline
at `-O3 -flto` — Gate 4 measures, D4) — extracted so that D3(ii) can drive it
against the preserved reference:

- **Serialiser (step 1, C-DN5).** `nshift` = 4 (HIRES) or 2 (LORES) is the
  number of shifting periods in the colour clock; `k = min(nshift,
  den_sr_left)` the number the serialiser can still spend. The j-th shifting
  period (j = q in HIRES, q/2 in LORES; only even q shift in LORES — case B
  holds the latch) outputs bit (15 − j) of every plane's **pre-shift**
  serialiser while j < k, and 0 while j ≥ k (the dry case). Then all six
  serialisers shift left by k at once, `den_sr_left −= k`, and `den_out`
  takes the last period's latch. This is identical to k successive single
  shifts, **including the run-dry-mid-clock case** (den_sr_left reaching 0
  between two periods of the same colour clock). The latch variable is
  initialised to 0, not to `den_out`: period 0 is always a shifting period
  (HIRES, or q even), so a latch carried in from the previous colour clock
  is never observed — the initialiser is a definite value, not a claim that
  the latch can hold across a clock boundary.
- **History and tap (steps 2–3).** Per plane, the four periods' output bits
  are pushed in one 4-bit shift (`den_hist[i] = (den_hist[i] << 4) | push`,
  **oldest period highest, so that bit 0 of the history is still the last
  `den_out` bit** — the ratified invariant `am_chipset.h:2545-2549` relies on
  ("the history's bit 0 IS the last den_out bit"), which is also why no header
  change is owed). Period q's tap was read after its own push with 3 − q
  pushes still to come, so it is bit (tap + 3 − q) of the final register — bit
  (3 − q) of the 4-bit field at `tap = 6 + 2·d`. The BPU mask at the tap
  (F-DN2, C-DN3) is applied exactly as before. *[ADR-0037 Amendment A2 (R0556), RATIFIED 2026-11-08: C-DN3's BPU = 7 clause re-decided — in lores six planes pass the mask; in hires none.]* The field reaches at most bit
  39 (< 64), so `den_hist`'s width is unchanged.

The per-period loop then consumes `bq[q]` exactly where it consumed `b`:
window compare, colour selection, sprite merge, collision, the three buffer
writes and the hold are **unchanged and stay per period**.

**Why the reorder is exact — the load-bearing fact, and its guard.**
Pre-change, steps 1–3 were interleaved with the per-period tail; now all four
periods' steps 1–3 run first. This is exact only because **nothing in the
tail writes any input of the batched block**: `den_sr`, `den_sr_left`,
`den_out` and `den_hist` are written outside reset only by `den_load` and
the block itself; `bplcon0/1/2` only by reset and the register-write path —
none reachable from `den_sprites`, `den_collide` or `den_colour`; and
`den_out`'s intermediate per-period values are read by nothing outside the
block. This coupling (§16.3) was enforced by construction and is now
load-bearing; D3(ii)'s test drives the block in isolation and cannot see a
future tail write, so **D5 adds a sixteenth structural check** pinning the
four fields' writers outside reset to `den_load` and `den_shift_cck` — the
pattern checks 8/11/14/15 established ("a constraint nobody checks is a
comment").

**Why the guard may be taken once per colour clock (ADR-0042 D3).**
`den_pf_quiet` is cleared only inside `den_load` (structural check 15), whose
two callers (`bpl_tick`'s plane-1 landing and the BPL1DAT write case) run
outside `den_tick`; `den_tick` itself only sets it, after the loop. The value
one guard reads above the loop is the value four guards read per period.
Under the predicate every value the block would write is the value already
held (den_sr_left 0 spends nothing, den_out = 0, every history 0 → every tap
0), so `bq` stays at its zero initialisation — the same values ADR-0042 D3's
argument proved for the per-period guard. ADR-0042 D2's "not invalidated"
list (BPLCON0/1/2 need not clear the flag) survives unchanged: under
quiescence `den_colour` is not called and `b` is 0 whatever BPLCON0 holds.

**Why this is not ADR-0042's rejected alternative (G).** (G) collapsed the
whole per-period loop into a gated clock above it, and was rejected (B-3) for
needing a second spelling of node0071's window rule, a third
`bpl_vertical_open` caller, a fourth `den_spr` assignment, a second `den_hold`
site and a third `clxdat` writer, and for making `den_tick` a second producer
of presence and collision bits. D1 moves **only the shift registers** — none
of those sites is touched, and `tests/check_denise_structure.sh`'s fifteen
checks pass unchanged (verified on the branch, and by attempt 2 on a
simulated Gate-3 source with both helpers and both reference functions
present). ADR-0042's alternative (J) (R0439's out-of-window fast path, a
per-period *branch* added) is also not this: D1 removes work from every
colour clock without adding a per-period predicate — which is why it
measured positive on the host where (J) was neutral on the host and
regressed on the A72.

### D2 — `den_colour`'s colour path is decoded once per colour clock by its caller (S1b)

`den_tick` decodes, beside HIRES and BPU (which ADR-0037 D3 already samples
once per call), `cpath ∈ {0 ordinary, 1 dual playfield, 2 HAM, 3 EHB}` from
the same four conditions in ADR-0037 D4's order of precedence — DBLPF; else
HOMOD ∧ ¬HIRES ∧ BPU ≥ 5; else ¬HOMOD ∧ BPU = 6 *[ADR-0037 Amendment A2 (R0556): or BPU = 7 with HIRES = 0]*; else ordinary — through a
`static` helper **`den_cpath(uint16_t bplcon0)`** with exactly one call site
in `den_tick` (one spelling of the precedence, the same discipline ADR-0037
D8 imposes on node0071's window rule — and the spelling D3(ii) tests), and
`pf2_in_front` from BPLCON2's PF2PRI (one macro test), and passes both to
`den_colour(chipset, b, cpath, pf2_in_front, &code, &pf1, &pf2)`.
`den_colour`'s body keeps its four paths, their order and every convention
verbatim; it tests `cpath` where it re-derived the conditions, and reads
`pf2_in_front` where it re-read BPLCON2. Every branch of the pre-change
chain returned (the DBLPF block on all three sub-paths, HAM's switch on all
four arms), so no fall-through changes: HOMOD with HIRES, or with BPU < 5,
reached ordinary selection before and reaches `cpath = 0` now. HAM's
`bpu >= 5` admits BPU 7 as it always did (BPU 7 masks every plane, so the
HAM control bits are 0 and the result is `den_color[0]`). Hold-and-modify
still reads `den_hold` per period, and the palette is still read per period
through `chipset` (C-DN1's mid-line COLOR00 timing) — the two genuinely
per-period inputs. The single `den_colour` call site is unchanged. **No
structural check is owed for `den_cpath`'s single call site** (a recorded
judgement, not an omission): ADR-0037 D8's discipline guards against a
second *spelling*, which the helper excludes by construction; a second
*call* of the same helper would be harmless.

Exactness: **ADR-0037 D3's Gate 3 rendering R-4 already states, ratified,
that "no writer runs between two periods of one colour clock"** — register
writes land at colour-clock granularity before `den_tick` in ADR-0037 D6's
engine order — so the once-per-clock decode equals the per-period decode. The
per-period reload the change removes was forced by aliasing through the
`chipset` pointer (the loop stores `den_line/den_code/den_spr/den_hold`
through it), not by any fact of Denise. R-4's own sentence ("BPLCON0/BPLCON2/
the palette per period") becomes "the palette per period" and is annotated
in place (D5).

### D3 — Exactness is proven on every existing oracle AND by a preserved-reference host test

**(i) The existing oracles, all bit-identical** (verified on the consolidated
branch before and after the comment restoration, and again after the
latch-initialiser change): `verify` 129 suites green including the nineteen
`denise_state_*` per-clock goldens — which record `cck clxdat den_hold
den_units den_out den_sr_left spr_out[8] spr_sr_left[8]` **every colour
clock** (`test_denise_quiescence.c`), so `den_out` and `den_sr_left` are
checked directly per clock; **`den_sr[6]` and `den_hist[6]` are NOT recorded
by any golden** — they reach the oracles only indirectly, through the
published `den_line`/`den_code` for in-window periods; the frozen guests busy
(134,784,170 CCK / 26,885,971 steps), busy_real (same) and rulez (134,782,603
/ 26,916,013); the cross-instance `am_chipset_t` memcmp; the fifteen Denise
structural checks; the Release `-Werror` build.

**(ii) A preserved-reference equivalence test — `test_denise_hoists`**
(new, `releases/R0445_Denise_Pipeline_Hoists/tests/host/test_denise_hoists.c`,
enrolled in `verify` as R0443's `test_collision_lut` is: `#include
"am_chipset.c"` under `AM_DENISE_HOISTS_SELFTEST`). It is the **only direct
check on `den_sr` and `den_hist`**, and it proves the **domain**, including
states the goldens may not reach. The oracle is the **preserved pre-change
code** (ADR-0051's C-M2 rule), obtained as follows because the pre-change
steps 1–3 were never a function:

- **D1 reference `den_shift_reference`:** the per-period block is extracted
  **mechanically** from `main:src/machine/am_chipset.c` at the merge base
  (commit `1826cc62`, **lines 7627–7760** — from the `for (q …)` head to the
  brace closing `if (chipset->den_pf_quiet == 0u)`, i.e. the end of step 3;
  7761 is blank and 7762 opens the STEP-4 comment), wrapped as a `static`
  function under the self-test define. **Exactly three edits are permitted,
  each visible in the recorded diff:** (1) the wrapper — signature
  `(am_chipset_t *chipset, int hires, uint8_t bpu, uint8_t pf1h, uint8_t
  pf2h, uint8_t ref_bq[4])` and a local `unsigned q;` (the loop variable is
  `den_tick`'s, not declared in the range; `i` and `b` are declared inside
  it), with the loop closed after step 3; (2) `ref_bq[q] = b;` at the end of
  each iteration; (3) deletion of the eight tail-only locals the range
  declares but the reference never uses (`code, pf1, pf2, present, rgb,
  merged, p, in_window` — they fail the project-wide
  `-Wall -Wextra -Werror` as unused). Gate 3 records, in the test's header,
  the `diff` of the reference body against the `main` text showing nothing
  else changed.
- **D2 reference `den_colour_reference`:** the pre-change `den_colour`
  copied wholesale from the same commit (it was a function), with the same
  diff recorded.

The D1 test drives `den_shift_cck` and `den_shift_reference` on two identical
chipset states for **three consecutive colour clocks per case** (a single
clock would miss `den_out` carried across a clock boundary and `den_sr_left`
crossing zero between clocks rather than within one) and asserts, after
every clock, `bq[0..3]`, `den_sr[6]`, `den_sr_left`, `den_out` and
`den_hist[6]` equal, over: `hires ∈ {0,1}` × `den_pf_quiet ∈ {0,1}` ×
`den_sr_left ∈ [0,16]` × `bpu ∈ [0,7]` × `pf1h ∈ [0,15]` × `pf2h ∈ [0,15]` ×
random `den_sr[6]`/`den_hist[6]`/`den_out` seeds (a fixed PRNG seed, the count
stated in the test). The D2 test asserts `den_cpath(bplcon0)` equal to the
pre-change chain's outcome over **all 65,536 `bplcon0`**, and new-`den_colour`
(fed by `den_cpath`) equal to `den_colour_reference` in `(rgb, code, pf1,
pf2)` over all 65,536 `bplcon0` × 2 PF2PRI × 64 `b` × a `den_hold` set, with
the domain **pinned against aliasing**: `den_color[0..31]` pairwise distinct
(asserted at start), and six `den_hold` values whose three 4-bit components
are pairwise distinct and non-zero (`$123 $456 $789 $ABC $DEF $F21`, asserted
at start) — so a wrong palette index or a wrong HAM modify arm cannot pass.

### D4 — Acceptance and ship rule (pre-declared)

**Ships to main iff** (a) every oracle in D3(i) is bit-identical, (b)
`test_denise_hoists` passes over its whole domain, (c) the sixteenth
structural check passes, and (d) the host interleaved `-O3 -flto` timing **of
the shipped, helper-split form** is **not a regression on either guest** —
busy being the criterion's normative referent and busy_real the
representative one — with Gate 4 recording, for both guests, wall clock
**and the Amiga-speed multiple** (Francesco's standing Gate 4 rule), and
this ADR's Context updated to the shipped form's numbers (the prototype's
−4.4%/−4.2% stay labelled as the prototype's). **Gate 4 result (2026-09-09):
(a)–(c) bit-identical on every oracle; (d) busy_real −4.3% (7.43× → 7.76×),
busy −2.7% (7.56× → 7.77×) — passes; `docs/gate4_result.md`.** **Failure branches:** any
golden or equivalence difference → NOT shipped, a Gate-3 defect to fix,
never a tolerance to add; a host regression → recorded and not shipped; a
shipped-form gain materially below the prototype's is a finding to explain
(the helper split cost it), not a reason to ship the prototype form
untested.

**The A72 magnitude is TO VERIFY, and the sign has once disagreed with the
host** (R0439: host −0.6% busy, A72 regression). Two dispositions are
possible and the choice is Francesco's at ratification:

- **(recommended) Ship on the host evidence, as R0443 did**, with the A72
  confirmation batched into the next target session under this
  **pre-declared rule**:
  - *Arms:* two engine-profile images built with the existing instrument —
    `cmake -S src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=tools/rpi4-baremetal.toolchain.cmake
    -DAMINDS_ENGINE_PROFILE=ON` (→ `AM_ENGINE_PROFILE`, the `den` slot with
    classes `vclosed/border/window` and the `cal` overhead run), the embedded
    guest swapped to **busy_real** on BOTH arms by the identical uncommitted
    regeneration of `src/hal/rpi4/guest_image_busy.h` that
    `research/Single_Session_Target_Plan/plan.md` Image C prescribes
    (reverted after each build), otherwise the default profile configuration
    — built from **the R0445 merge commit and its first parent**, the merge
    made with `--no-ff` so a first parent exists; the two images therefore
    differ by R0445 alone whatever else main then carries (R0444 included).
    One boot each, same session, same board state (`throttled = 0x0`, both);
    sizes/sha of both images recorded before the session. (The instrument
    runs each slot once per boot; a within-boot repeat of the `den` slot
    would need an instrument change and is not required — the bar below is
    set well above any within-session spread this campaign has seen.)
  - *Metric:* `den:window` **net cyc/CCK** (the instrument's `cal`
    subtracted), plus `den:border` and `den:vclosed` recorded for
    completeness.
  - *Threshold and its arithmetic:* the host's −4.4% is a **whole-run**
    figure; `den:window` is a **per-slot** figure that is 30.66% of the run
    (Boot 3), and both hoists live entirely inside `den_tick` (the `den`
    slot). A full transfer of the host delta would therefore appear as
    ≈ 4.4 / 0.3066 ≈ **14% of `den:window`**; half of it ≈ 7%. **R0445 is
    KEPT iff the R0445 arm's `den:window` net cyc/CCK is at least 7% below
    the baseline arm's** (≈ 2% of the run, ≈ 14 cyc/CCK at Boot 3's level).
    **Otherwise — less than 7% better, null, or worse — R0445 is REVERTED.**
    The partition is complete (−7.0% exactly counts as kept). The 7% is
    Francesco's number to confirm at ratification: it is the one constant in
    this ADR that is a judgement (how much of the host win must reach the
    target to justify the subtler code), and it may not be moved after the
    reading.
  - *Why null or small → revert:* the release's sole justification is target
    performance; §7.3 places Maintainability above Performance and the
    batched form is subtler than the per-period one; R0439's Gate 4 already
    refused to ship a hot-path change with no measured benefit.
  - *The revert branch, pre-declared in full:* one `git revert` of the merge
    commit (code, `test_denise_hoists`, its CMake enrolment and the sixteenth
    structural check all go with it — they guard nothing once the code is
    gone; main is exact either way); the **four in-place annotations stay
    and receive a dated closing note** ("R0445 reverted <date>, A72
    `den:window` X vs Y; the implementation is again as this ADR states") so
    the record shows both the change and its withdrawal; **this ADR's status
    becomes RATIFIED — SHIPPED — REVERTED** with the two arms' numbers; the
    state file records the outcome; `research/Denise_Cost/findings.md`
    gains the A72 datum (a host-only win is itself a finding about the
    A72's out-of-order core absorbing the per-period reloads).
  - *Why ship first:* the change cannot regress fidelity; tonight's pacing
    image (R0444 branch, already staged) is unaffected; R0439's regression
    came from a per-period branch added, which D1/D2 do not add — they
    remove per-period work; and the revert path is fully specified above.
- Hold the merge until the A72 confirmation (strict ADR-0049 D6 form). Costs
  a target image slot for a ~4% housekeeping win and leaves the branch
  waiting on the scarcest resource. The same two-arm rule applies, the
  arms then being the branch head and its merge base, read before the
  merge.

ADR-0049 D6's own prerequisite — `den_tick`'s in-window cost re-measured on
the representative guest on the target — has been met (Boot 3), so no
exception to D6 is requested or needed.

### D5 — Bounds

> **Amended in place 2026-09-09 by ADR-0054 (R0446, ratified).** Two
> things follow the deferral. (i) Check 16's writer list becomes
> `den_load_words den_shift_cck` for `den_sr`/`den_sr_left` — a
> REPLACEMENT, not an addition: the load body moved into
> `den_load_words` so that a LOGGED plane-1 landing can replay with the
> words it saw, and the check's own sed whitelist gains the callee. The
> invariant D1 rests on — nothing in the per-period tail writes an input
> of the batched block — is unchanged and still pinned here. (ii)
> `den_shift_cck` is exactly where the QUIET RUN runs: under
> `den_pf_quiet` it is skipped entirely, which is why a run of quiet
> clocks has b = 0 for every one of its 4·cnt periods and can be emitted
> as one. See ADR-0054 D2/D3.

`src/machine/am_chipset.c` only, in the model: `den_tick`'s steps 1–3 block
as the helper `den_shift_cck` (D1), the helper `den_cpath` and the per-clock
`cpath`/`pf2_in_front` decode, the `den_colour` signature and its three path
tests (D2), the two reference functions under the self-test define (D3), and
the **explanatory comments restored** — the prototype had dropped ADR-0037's
in-code account of the 6 (F-DN7/C-DN10), the 2·d (C-DN9/F-DN3), the dry
serialiser (C-DN5) and the BPU mask (F-DN2/C-DN3 *[as re-decided for BPU = 7 by ADR-0037 Amendment A2 (R0556)]*); a shipped build must carry
them (§7.2 No Magic), relocated to the batched steps. No header change,
`sizeof(am_machine_t)` unchanged (1,319,336 — asserted), no heap (ADR-0016
C10), no change to the CPU, the bus, the fetch engine, sprites, collision,
the display path or any Denise convention. New: the host test and its CMake
enrolment; **the sixteenth structural check in
`tests/check_denise_structure.sh`** — `den_sr`, `den_sr_left`, `den_out` and
`den_hist` are assigned outside `am_chipset_reset` in exactly two functions,
`den_load` and `den_shift_cck`, counted over the model's code with the
`AM_DENISE_HOISTS_SELFTEST` block removed textually (the idiom check 6 already
uses for `AM_ENGINE_PROFILE`), the reference function being compiled into no
shipped or host build; the release folder; **five in-place, dated,
implementation-only annotations**: ADR-0037 D3 (the batched form), ADR-0037
D3's rendering R-4 (BPLCON0/BPLCON2 now once per clock; the palette per
period), ADR-0037's R0433 annotation (steps 1–3 no longer inside the loop),
ADR-0042 D3 (the placement sentence AND its "Per period q" code sketch,
which is illustrative and now stale both for steps 1–3 and for the
`den_colour` signature it shows), and ADR-0047's lineage sentence
(`0047:240-243`, "one guard over steps 1, 2 and 3, inside the per-period
loop" — now once per colour clock; its `:341` "the shape ADR-0042 chose for
steps 1–3 is kept for steps 4–5" remains true of the tail); the state file.
**No new PMU slot, no new golden** (the existing per-clock goldens are the
proof; regenerating them would destroy their value as an oracle). Gate 3
needs no model escalation (the Gate 2 judgement, recorded): a mechanical
extraction with the recipe above plus a test whose oracle is specified.

## Alternatives considered and rejected

- **(A) Ship S1 and S1b as two releases.** Rejected: both are exact,
  measured, and touch the same function; two releases would cost two Gate 2s
  and two ratifications for one ~4% housekeeping win, and their combined
  measurement is the honest one (the gains are not independent).
- **(B) Also hoist the sprite phase or batch the emit stores** (the two
  larger single terms, ~6% and ~4.5%). Rejected here: neither has an exact
  batched form as obviously provable as a shift register — the sprite
  converters reload at every comparison (ADR-0038) and the emit is the
  publication boundary (ADR-0037 D5); they belong to the research's next
  cycle (S2's structure), not to a housekeeping release (§6.5).
- **(C) Regenerate the `denise_state_*` goldens from the new code.**
  Rejected: the goldens are the oracle precisely because they were generated
  from the pre-change engine; they stay untouched and must reproduce.
- **(D) A tolerance or "equivalent modulo timing" reading anywhere.**
  Rejected by the charter's constraint 1: identical at every colour clock, no
  tolerances.
- **(E) Wait for S2 and skip these.** Rejected by Francesco's decision; S2 will
  subsume them if and when it ships, at no cost — nothing here constrains it.
- **(F) Test D2 by re-spelling the `cpath` ternary inside the test.**
  Rejected (a Gate 2 finding): both spellings could be right while
  `den_tick`'s is wrong. The helper `den_cpath` is the one spelling, and the
  test drives it.
- **(G) Leave the tail-does-not-write-the-block invariant unchecked.**
  Rejected: it is the fact D1's exactness rests on, the isolated test cannot
  see a violation, and the structural-check file's own rule applies — a
  constraint nobody checks is a comment.

## Consequences

- Denise's per-colour-clock cost falls by the two hoists; the model runs
  ~4% faster on the host (prototype form; the shipped form is re-measured at
  Gate 4) at zero fidelity exposure. On the A72 the effect is a measurement
  to take (D4), not a projection: if the host delta transferred whole,
  busy+output 1.18× × 1.044 ≈ 1.23×; the output share of the run is
  untouched and the transfer is unverified, so the honest statement is
  **"1.18× → somewhere in 1.18–1.23×, ESTIMATED; A72 TO VERIFY"**. RTF-3's
  reading is unchanged in kind — already ≥ 1.15×; the pacing release (R0444)
  remains the release that closes it.
- ADR-0037 D3/D4 (and R-4, and the R0433 annotation), ADR-0042 D3 and
  ADR-0047's lineage sentence are annotated in place; their decisions and
  conventions are untouched. ADR-0042's alternative (G) stays rejected: the
  per-period tail is still per period.
- The shipped kernel is not byte-identical (the model changed); its
  size/sha are recorded at Gate 5. `am_machine_t` is unchanged.
- The Denise-cost research keeps its conclusion: the remaining headroom is
  structural (S2), and S3 rides on S2.

## Future implications

- The A72 confirmation (next target session, the two-arm rule of D4) either
  keeps R0445 or reverts it under the pre-declared branch; either outcome is
  recorded in the state file with the numbers.
- **ADR-0047 D2** (the unshipped, withdrawn out-of-window fast path) assumed
  ADR-0042's per-period shape for steps 1–3 as its substrate; if it is ever
  re-opened it must be re-derived on D1's shape, not on the annotated text.
- If S2 (deferred per-line Denise) is later ratified, it replaces
  `den_tick`'s per-clock body wholesale, D1/D2 included; the
  `test_denise_hoists` reference functions and the sixteenth check then
  retire with the code they guard.
