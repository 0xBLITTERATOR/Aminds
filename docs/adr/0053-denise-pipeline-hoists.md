# ADR-0053 — Denise pixel pipeline: two exact per-colour-clock hoists (the batched serialiser/history shift, and the colour-path decode)

- **Status:** **PROPOSED** (Gate 1, 2026-09-09) — awaiting Gate 2 (blind
  Opus) and Francesco's ratification. Amends **ADR-0037** (Denise, part 1)
  in the *implementation* only — D3's steps 1–3 are computed for the colour
  clock's four periods at once, and D4's `den_colour` receives its
  colour-path decode from the caller — and amends **ADR-0042 D3**'s
  placement sentence ("nothing moves above the loop") to "nothing of the
  per-period *tail* moves above the loop". No decision, no convention
  (C-DN1…C-DN10, C-DS9, C-CX*) and no output changes: the Display
  Representation, `den_out`, `den_sr_left`, `den_hist`, CLXDAT and every
  published contract are **bit-identical at every colour clock**.
- **Date:** 2026-09-09.
- **Release:** R0445 (Denise pipeline hoists — housekeeping). Gate 0 record:
  `releases/R0445_Denise_Pipeline_Hoists/docs/research_gate0.md`
  (F-DH1…F-DH6), which points at the research that produced and measured
  both changes: `research/Denise_Cost/findings.md` §4/§5 (S1) and §7/§8
  (S1b), under the charter's determinism + Manifest constraints.
- **What this is, and is not.** A consolidation of two exact
  micro-restructurings found by the Denise-cost research (cycle 1), shipped
  as housekeeping because they are free of fidelity exposure and measurably
  positive. It is **not** the Denise lever: the research's own conclusion is
  that the headroom is structural (S2, deferred per-line Denise), and this
  ADR neither pre-empts nor depends on that.

## Context

RTF-3's operational criterion is busy + output ≥ **1.15×** (Manifest §4.5.1
as corrected 2026-09-08). Measured on the target: busy+output = 1.18× (R0442
Boot 1); the governor's own cost (R0444, ADR-0052 D5) is the pending reading.
Denise is the model's largest compute term — `den:window` ~204 cyc/CCK, ~31%
of the run on the Cortex-A72 (Boot 3, busy_real) — and Francesco opened
Q-DN-COST as **research** on 2026-09-09 to attack it under two hard
constraints, determinism and the Manifest.

Cycle 1 of that research (`research/Denise_Cost/findings.md`) established,
by differential measurement at the shipped `-O3 -flto` level (the only
method that has told the truth in this campaign — instrumented attribution
misled four times), that `den_tick`'s ~27% is diffuse: sprites ~6%, emit
stores ~4.5%, the shift-register loops ~1.7%, the colour decode ~1.3%, the
rest per-period dispatch overhead. Two of those terms were removed **exactly**
on scratch branches, each proven bit-identical on every oracle:

- **S1** — the six-plane serialiser and history shift registers (ADR-0037 D3
  steps 1–3) advanced once per colour clock by four periods' worth instead of
  four times by one (findings §4, §5);
- **S1b** — `den_colour`'s per-period re-decode of `bplcon0`/`bplcon2` (which
  are constant within a colour clock, and were reloaded only because of
  aliasing through the `chipset` pointer) hoisted to once per colour clock in
  `den_tick` (findings §7, §8).

Measured separately ~1.7% and ~1.3% (busy_real); **measured together on the
consolidated release branch: busy_real −4.4%, busy −4.2%** (interleaved ×4
against a fresh main baseline, every R0445 run under every main run;
`MEASURED ON QEMU/M1`, A72 `TO VERIFY`). The combined gain exceeds the sum
because the two hoists leave `den_tick`'s per-period loop with fewer
memory-resident operands, which the optimizer exploits jointly.

Francesco's decision 2026-09-09 ("ok procediamo con S1+S1b"): ship the two as
a housekeeping release, in the form R0443 established — an implementation-
only amendment of ratified Denise ADRs, the goldens as proof.

## Decisions

### D1 — Steps 1–3 of ADR-0037 D3 are computed per colour clock, for its four periods at once (S1)

`den_tick` keeps its per-colour-clock structure and its per-period loop.
**Above** the loop, under the R0433 playfield-quiescence guard
(`den_pf_quiet == 0`), it computes the four periods' tapped, BPU-masked
plane bits `bq[0..3]` in one pass over the two shift registers:

- **Serialiser (step 1, C-DN5).** `nshift` = 4 (HIRES) or 2 (LORES) is the
  number of shifting periods in the colour clock; `k = min(nshift,
  den_sr_left)` the number the serialiser can still spend. The j-th shifting
  period (j = q in HIRES, q/2 in LORES; only even q shift in LORES — case B
  holds the latch) outputs bit (15 − j) of every plane's **pre-shift**
  serialiser while j < k, and 0 while j ≥ k (the dry case). Then all six
  serialisers shift left by k at once, `den_sr_left −= k`, and `den_out`
  takes the last period's latch. This is identical to k successive single
  shifts, **including the run-dry-mid-clock case** (den_sr_left reaching 0
  between two periods of the same colour clock) — the case the design must
  and does reproduce.
- **History and tap (steps 2–3).** Per plane, the four periods' output bits
  are pushed in one 4-bit shift (`den_hist[i] = (den_hist[i] << 4) | push`,
  oldest period highest). Period q's tap was read after its own push with
  3 − q pushes still to come, so it is bit (tap + 3 − q) of the final register
  — bit (3 − q) of the 4-bit field at `tap = 6 + 2·d`. The BPU mask at the tap
  (F-DN2, C-DN3) is applied exactly as before. The field reaches at most bit
  39 (< 64), so `den_hist`'s width is unchanged.

The per-period loop then consumes `bq[q]` exactly where it consumed `b`:
window compare, colour selection, sprite merge, collision, the three buffer
writes and the hold are **unchanged and stay per period**.

**Why the guard may be taken once per colour clock (ADR-0042 D3).**
`den_pf_quiet` is cleared only inside `den_load` (structural check 15), whose
two callers (`bpl_tick`'s plane-1 landing and the BPL1DAT write case) run
outside `den_tick`; `den_tick` itself only sets it, after the loop. The value
one guard reads above the loop is the value four guards read per period.
Under the predicate every value the block would write is the value already
held (den_sr_left 0 spends nothing, den_out = 0, every history 0 → every tap
0), so `bq` stays at its zero initialisation — the same values ADR-0042 D3's
argument proved for the per-period guard.

**Why this is not ADR-0042's rejected alternative (G).** (G) collapsed the
whole per-period loop into a gated clock above it, and was rejected (B-3) for
needing a second spelling of node0071's window rule, a third
`bpl_vertical_open` caller, a fourth `den_spr` assignment, a second `den_hold`
site and a third `clxdat` writer, and for making `den_tick` a second producer
of presence and collision bits. D1 moves **only the shift registers** — none
of those sites is touched, and `tests/check_denise_structure.sh`'s fifteen
checks pass unchanged (verified on the branch). ADR-0042's alternative (J)
(R0439's out-of-window fast path, a per-period *branch* added) is also not
this: D1 removes work from every colour clock without adding a per-period
predicate — which is why it measured positive where (J) regressed.

### D2 — `den_colour`'s colour path is decoded once per colour clock by its caller (S1b)

`den_tick` decodes, beside HIRES and BPU (which ADR-0037 D3 already samples
once per call), `cpath ∈ {0 ordinary, 1 dual playfield, 2 HAM, 3 EHB}` from
the same four conditions in ADR-0037 D4's order of precedence — DBLPF; else
HOMOD ∧ ¬HIRES ∧ BPU ≥ 5; else ¬HOMOD ∧ BPU = 6; else ordinary — and
`pf2_in_front` from BPLCON2's PF2PRI, and passes both to
`den_colour(chipset, b, cpath, pf2_in_front, &code, &pf1, &pf2)`.
`den_colour`'s body keeps its four paths, their order and every convention
verbatim; it tests `cpath` where it re-derived the conditions, and reads
`pf2_in_front` where it re-read BPLCON2. Hold-and-modify still reads
`den_hold` per period — the one genuinely per-period input. The single call
site is unchanged.

Exactness: `bplcon0` and `bplcon2` cannot change between the periods of one
colour clock (register writes land at colour-clock granularity, before
`den_tick` runs in ADR-0037 D6's engine order), so the once-per-clock decode
equals the per-period decode; the per-period reload the change removes was
forced by aliasing through the `chipset` pointer (the loop stores
`den_line/den_code/den_spr/den_hold` through it), not by any fact of Denise.

### D3 — Exactness is proven on every existing oracle AND by a preserved-reference host test

**(i) The existing oracles, all bit-identical** (verified on the consolidated
branch before this ADR was written): `verify` 129 suites green including the
`denise_state_*` per-clock goldens — which record `den_out` and `den_sr_left`
**every colour clock** and are the sharpest check for D1 — the frozen guests
busy (134,784,170 CCK / 26,885,971 steps), busy_real (same) and rulez
(134,782,603 / 26,916,013), the cross-instance `am_chipset_t` memcmp, the
fifteen Denise structural checks, and the Release `-Werror` build.

**(ii) A preserved-reference equivalence test — `test_denise_hoists`**
(new, `releases/R0445_Denise_Pipeline_Hoists/tests/host/test_denise_hoists.c`,
enrolled in `verify` as R0443's `test_collision_lut` is: `#include
"am_chipset.c"` under a self-test define). The goldens prove the shipped
scenarios; this test proves the **domain**, including states the goldens may
not reach (every `den_sr_left` from 0 to 16 in both resolutions — the
run-dry-mid-clock cases — every BPU, every PF1H/PF2H, random serialiser and
history contents, the guard both ways). The oracle is the **preserved
pre-change code**, not a re-typed copy (the C-M2 rule of ADR-0051): the
per-period steps 1–3 block and the pre-change `den_colour` are retained
verbatim as `static` reference functions under `#ifdef
AM_DENISE_HOISTS_SELFTEST`, compiled into no shipped or host build. For D1 the
test drives the batched block and the reference on two identical chipset
states and asserts `bq[0..3]`, `den_sr[6]`, `den_sr_left`, `den_out` and
`den_hist[6]` equal after the clock; for D2 it asserts `den_colour`'s
`(rgb, code, pf1, pf2)` equal to the reference's over all 2^16 `bplcon0` ×
2 PF2PRI × 64 `b` × a set of `den_hold`/colour-table values. To make the D1
block testable it is extracted as a `static` helper `den_shift_cck(...)`
called once from `den_tick` (single call site; inlined at `-O3 -flto`, so
the shipped code is unchanged in shape) — this extraction is part of D1.

### D4 — Acceptance and ship rule (pre-declared)

**Ships iff** (a) every oracle in D3(i) is bit-identical, (b)
`test_denise_hoists` passes over its whole domain, and (c) the host
interleaved `-O3 -flto` timing is **not a regression** on either guest (the
R0442/R0443 form; measured on the consolidated branch: busy_real −4.4%, busy
−4.2%). **Failure branches:** any golden or equivalence difference → NOT
shipped, it is a Gate-3 defect to fix, never a tolerance to add; a host
regression → recorded and not shipped.

**The A72 magnitude is TO VERIFY, and the sign has once disagreed with the
host** (R0439: host-neutral, A72 regression). Two dispositions are possible
and the choice is Francesco's at ratification:

- **(recommended) Ship on the host evidence, as R0443 did**, with the A72
  confirmation batched into the next target session on a PMU image of main
  (`den:window` on busy_real, same PMU set as Boot 3), and a **pre-declared
  revert rule**: if `den:window` reads worse than Boot 3's 204.3 cyc/CCK by
  more than the instrument's own run-to-run spread on that guest, R0445 is
  reverted by a single revert commit (main is exact either way). Reasoning:
  the change cannot regress fidelity; tonight's pacing image (R0444 branch,
  already staged) is unaffected; and R0439's regression came from a per-period
  branch added, which D1/D2 do not add — they remove per-period work.
- Hold the merge until the A72 confirmation (strict ADR-0049 D6 form). Costs
  a target image slot for a ~4% housekeeping win and leaves the branch
  waiting on the scarcest resource.

ADR-0049 D6's own prerequisite — `den_tick`'s in-window cost re-measured on
the representative guest on the target — has been met (Boot 3), so no
exception to D6 is requested or needed.

### D5 — Bounds

`src/machine/am_chipset.c` only, in the model: `den_tick`'s steps 1–3 block
(D1, as the helper `den_shift_cck`), the per-clock `cpath`/`pf2_in_front`
decode and the `den_colour` signature and its three path tests (D2), the two
reference functions under the self-test define (D3), and the **explanatory
comments restored** — the prototype had dropped ADR-0037's in-code account of
the 6 (F-DN7/C-DN10), the 2·d (C-DN9/F-DN3), the dry serialiser (C-DN5) and
the BPU mask (F-DN2/C-DN3); a shipped build must carry them (§7.2 No Magic),
relocated to the batched steps. No header change, `sizeof(am_machine_t)`
unchanged (1,319,336 — asserted), no heap (ADR-0016 C10), no change to the
CPU, the bus, the fetch engine, sprites, collision, the display path or any
Denise convention. New: the host test and its CMake enrolment; the release
folder; ADR-0037 and ADR-0042 annotated in place (dated, implementation-only,
pointing here); the state file. **No new PMU slot, no new golden** (the
existing per-clock goldens are the proof; regenerating them would destroy
their value as an oracle).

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

## Consequences

- Denise's per-colour-clock cost falls by the two hoists; the model runs
  ~4% faster on the host at zero fidelity exposure. Busy+output on the A72
  projects from 1.18× toward ~1.21× (ESTIMATED from the host delta; A72 TO
  VERIFY). RTF-3's reading is unchanged in kind — already ≥ 1.15×; the pacing
  release (R0444) remains the release that closes it.
- ADR-0037 D3/D4 and ADR-0042 D3 are annotated in place; their decisions and
  conventions are untouched. ADR-0042's alternative (G) stays rejected: the
  per-period tail is still per period.
- The shipped kernel is not byte-identical (the model changed); its
  size/sha are recorded at Gate 5. `am_machine_t` is unchanged.
- The Denise-cost research keeps its conclusion: the remaining headroom is
  structural (S2), and S3 rides on S2.

## Future implications

- The A72 confirmation (next target session, PMU image of main) either
  confirms the magnitude or triggers D4's revert rule.
- If S2 (deferred per-line Denise) is later ratified, it replaces
  `den_tick`'s per-clock body wholesale, D1/D2 included; the
  `test_denise_hoists` reference functions then retire with the code they
  guard.
