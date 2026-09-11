# R0454 — Gate 2: ADR-0056 Amendment A2, attempt 4 (mechanical verification of revision 4)

**Model and effort, as configured (No Magic, §7.2; rule 14).** Opus 5
(`claude-opus-5`), the `gate-architecture-review` subagent at its frontmatter
default (`model: opus`). This is not the Machine Timing design phase (closed
2026-08-24), so no Fable override applies. Settings read, not assumed:
- the repository's `.claude/settings.json` holds a `permissions` block only,
  with no model and no `effortLevel` key;
- the user-level `~/.claude/settings.json` holds
  `"model": "claude-fable-5-1[1m]"` (the session's model) and no
  `effortLevel` key.

Max effort is not configured, and this review does not claim it. No fallback
was observed.

**Scope.** Revision 4 as committed in `6740e322` on `main` (clean, not
switched). Only the three things the invocation names are checked:
1. NB-1 to NB-5 and n-1 to n-4;
2. every figure and citation the repair adds or changes, read against its
   primary evidence;
3. any new wrong claim or contradiction.

The design is not re-reviewed, because attempt 2 endorsed it.

**Evidence read.**
- `git show 6740e322` and `gate2_review_a2_attempt3.md`.
- ADR-0056: `:3`, `:217-222`, D8 (`:480-503`) and A2 (`:934-1267`).
- R0447 `tests/target/06-` and `07-R0447_target.log`.
- `03-R0454a1_boot3_ks_target.log`, with its line lengths measured.
- `guest.c` at `c67917b8` (`:632-638`, `:806-853`).
- `am_pwm_dma_rpi4.c` at `c5a39504` (`:467-470`).
- `HISTORICAL_BOOT_MILESTONE_STATE.md:249`, the RTF-3 row.

Nothing was built or run. All arithmetic was recomputed.

---

## Verdict (a recommendation for Francesco, not a gate-pass)

**PASS WITH CONDITIONS: one condition, C-1.**
- All five NB items and all four n items are applied.
- Every figure and citation the repair adds carries against the captures and
  the code.
- The repair introduces one contradiction: A2.6(1) still asks Francesco to
  ratify "revision 3". This is a one-word correction, and it needs no
  further review.

## 1. Attempt 3's items

| item | status | revision 4 text (locator) |
|---|---|---|
| NB-1 | APPLIED | "R0447 measured its band on the scale alone. / D8.5 extended it to R-PO by pre-declaration. / A2 makes no such declaration for Kickstart. Kickstart's first reading under R0458 could found one, as a later pre-declaration." (`:1144-1147`) |
| NB-2 | APPLIED | "`run_end()` snapshots before the status line prints, so each snapshot is a print-start instant. Boot 3's four whole-queue snapshots read **1,791, 2,264, 2,191 and 2,262 pairs** … **f₀ ≥ 6 at all four.** … The first snapshot sits at the floor: 23.1 ms of protection, a margin of about **4.7 ms**. The other three give ≥ 30.3 ms, a margin of about **11.9 ms**." (`:1083-1094`). The margin paragraph is restated to match (`:1110-1111`). |
| NB-3 | APPLIED | "From 5 the budget is 18.5 ms, and the status line's P + W ≈ 18.4 ms sits on it with no usable margin (inside one call's slack)." (`:1097-1099`) |
| NB-4 | APPLIED | "Its per-second lines (38–40 characters, about 3.5 ms) fit, as its clean reading shows." (`:1251-1252`) |
| NB-5 | APPLIED | "the LED transition lines: 60–61 characters, 5.3 ms each. Boot 3 has two back to back at frame 16, about 10.4 ms together, within budget" (`:1102-1103`) |
| n-1 | APPLIED | "*(Amendment A2, PROPOSED: after a call that appends, not before every call.* …" (`:217-218`) |
| n-2 | APPLIED | "1,791 = 6 × S + 255, with the ring stranded below S. / … where 511 is those 255 plus the one segment D8.4 keeps." (`:1089-1091`) |
| n-3 | APPLIED | "the trigger was judged not to be one. A pre-declared re-measure rule with 'NO further exceptions' followed, and that rule fired when the re-measure refuted the exception's premise." (`:1229-1232`) |
| n-4 | APPLIED | "the D8 block (about 555 characters or more, ≥ 48 ms, since the A2 lines gain `rs_step_min5`/`max5`)" (`:1061-1062`) |

## 2. The repair's figures and citations, against their primary evidence

Every item below carries its claim.

- **R0447's band is the scale's alone.** Every `rs_step` reading in R0447 is
  on a `[R0447 LISTEN …]` line:
  - `06-R0447_target.log:8,13,16` (65,531 on the HAL-synthesised scale C,
    65,508 and 65,561 on the paced A and B);
  - `07-…:9,12` (65,508 and 65,541).

  No R-PO line in either log prints `rs_step` (`06-…:19-20` and later). The
  extension to R-PO is D8.5's own pre-declaration: reading-rule item 5,
  "**On the scale and R-PO +pacing,** they also lie inside R0447's band"
  (`:497-500`).
- **Snapshots at print start.** `guest.c:833` (`c67917b8`) calls `run_end()`
  immediately before the first `uart0_puts` of the status line (`:834`).
  D8 defines `final_fill` as "the whole queue … sampled at the run's end
  before any print" (`:480-481`).
- **The four snapshots.** `final_fill=1791`, `2264`, `2191` and `2262`
  (`03-…log:113,119,125,131`), at t = 5, 10, 15 and 20 s.
- **The arithmetic** (S = 256 pairs; the rate is 55,441.5 pairs/s):

  | claim | computation | result |
  |---|---|---|
  | 1,791 = 6 × S + 255 | 1,536 + 255 | exact |
  | 511 = 255 + S | 255 + 256 | exact |
  | 23.1 ms | (1,791 − 511) / 55,441.5 | 23.09 ms |
  | 30.3 ms | (2,191 − 511) / 55,441.5 | 30.30 ms |
  | P | 190 × 10 / 115,200 + 1.85 | 18.34 ms |
  | P + W | with W = 0.085 ms, the ADR's 85 µs upper figure (`:1108-1109`) | 18.43 ms |
  | margins | 23.09 − 18.43 and 30.30 − 18.43 | **4.7 ms** and **11.9 ms** |
- **From f₀ = 5.** The budget is 4 × 4.6175 = 18.47 ms, which is "18.5 ms".
  P + W = 18.43 ms is 0.045 ms under it, about 2.5 pairs. That is inside one
  call's slack of ±8 pairs, so "sits on it with no usable margin" carries.
- **The LED lines.** In the capture they are 58, 58 and 59 characters
  (`03-…log:107-109`, measured). With CR LF they are 60–61 characters on the
  wire, 5.21–5.30 ms.
  - "5.3 ms each" is the upper figure.
  - The two frame-16 lines are 15 CCK apart (cck 1,179,727 and 1,179,742).
    Together they are 120 characters, **10.42 ms**.
  - "Within budget" carries at any f₀ ≥ 5 (18.5 ms or more). It is also
    borne out by the first window, which is clean: holds 0, late links 0,
    `min_fresh` 3 (`03-…log:111`).
- **The scale's per-second lines.** They are 36–38 characters in the capture
  (`03-…log:86-95`) and 38–40 on the wire, 3.30–3.47 ms, so "about 3.5 ms"
  carries. The format is `guest.c:633-637`: an 8-space indent,
  `[scale] second N cck=…`. The scale's D8 reading with these lines printing
  is clean: holds 0, late links 0, `min_fresh_segments` 5 (`03-…log:98`).
- **The RTF-3 row** (`HISTORICAL_BOOT_MILESTONE_STATE.md:249`):
  - "the condition detects structural deficits";
  - "PRE-DECLARED re-measure rule, NO further exceptions";
  - "RE-MEASURE LANDED 2026-09-06 — RULE FIRES … the exception's premise is
    REFUTED".

  "Judged not to be one" matches the ruling's "not a structural deficit".
- **The block after the run end.**
  - The D8 block at a boot 3 status is the three D8 lines and the delivery
    line. On the wire that is 124, 138–139, 141 and 143 characters, plus 2
    each for CR LF: 554–555 characters, or 556–557 with the blank line
    (`03-…log:117-121`, `:123-127`). 555 characters is 48.2 ms.
  - "About 555" is consistent with A2.1's 745 − 190.
  - The A2 lines add `rs_step_min5=…`/`rs_step_max5=…` (A2.2(3), `:1135`,
    `:1178`), so "≥ 48 ms" carries.
- **n-1's ground.** `am_pwm_dma_rpi4.c:467-470` (`c5a39504`) reads
  "D8 min_fresh_segments: the pre-append count".
- **The history bullet** (`:954-957`): "three of them came from attempt 2's
  own suggested wording". That matches attempt 3 §3 (NB-2, NB-4 and NB-5).

A sweep of ADR-0056 for the superseded figures ("≈ 30 ms", "11 ms",
"4.6 ms" as a margin, "2.6 ms", "59 characters", "5.1 ms", "R-PO's
workloads") finds none left in A2. The two "4.6 ms" hits at `:654` and
`:755` are one segment's duration, and they are correct.

## 3. Findings

### Condition (must be applied before the hand-over; no re-review needed)

**C-1: A2.6(1) names the wrong revision.**
- **Where:** `:1263`, "**Ratify A2 revision 3**, with R-a".
- **The contradiction:** the repair moved the status line (`:3`), the heading
  (`:934`) and the status paragraph (`:936`) to revision 4, but left the
  decision line that names the text Francesco ratifies. Revision 3 is the
  text attempt 3 failed.
- **Repair:** "**Ratify A2 revision 4**, with R-a".

### Observations (no action)

- "5.3 ms each" (`:1102`) is the 61-character line's figure. The
  60-character lines take 5.2 ms. It is a conservative upper figure, and
  the 10.4 ms pair total is exact.
- `:1098` and `:1107` both give 18.4 ms, one for P + W and one for P. That
  is rounding (18.43 and 18.34 ms), not a contradiction.

## 4. Francesco's decisions

1. **When C-1 is applied, A2 revision 4 is ready for ratification.** It is
   A2.6(1) unchanged in substance: ratify A2 with R-a, a declared Kickstart
   run end at t = 60 s, and in-run prints under the budget
   P + W ≤ (f₀ − 1) × 4.6175 ms. R-b is the alternative.
2. **Nothing else is open.** The composition was settled by his
   ratification of ADR-0027 A1 (A2.3).
