# R0454 — Gate 2: ADR-0056 Amendment A2, attempt 3 (mechanical verification of revision 3)

**Model and effort, as configured (No Magic, §7.2; rule 14).** Opus 5
(`claude-opus-5`), the `gate-architecture-review` subagent at its frontmatter
default (`model: opus`). This is not the Machine Timing design phase (closed
2026-08-24), so no Fable override applies. Settings read, not assumed:
- the repository's `.claude/settings.json`: a `permissions` block only, with no
  model and no `effortLevel` key;
- the user-level `~/.claude/settings.json`: `"model": "claude-fable-5-1[1m]"`,
  with no `effortLevel` key. The frontmatter's `model: opus` governs this
  subagent.

Max effort is not configured, and this review does not claim it. No fallback
was observed.

**Scope.** Revision 3 as committed in `0c3b6e6d` on `main` (checked out, clean):
ADR-0056's status line (`:3`), the D3 annotation (`:221-224`) and Amendment A2
(`:933-1250`). This is the mechanical check that attempt 2 asked for. It does
not re-review the design, which attempt 2 endorsed.

**Evidence read.**
- `git show 0c3b6e6d` and `gate2_review_a2_attempt2.md`.
- ADR-0054 `:443-460`, ADR-0051 `:38-50`, ADR-0027 A1.5 (`:664-700`).
- The RTF-3 row in the live register (`HISTORICAL_BOOT_MILESTONE_STATE.md:249`).
- The BCM2711 extract, §11.1 (`scratchpad/bcm2711.txt:24514-24536`).
- The boot 3/4 raw captures, R0456 boot 1's capture, and R0447's
  `06-`/`07-R0447_target.log`.
- On `c67917b8`: `guest.c` (the status block, `:822-855`; the LED and scale
  prints, `:633`, `:750-820`) and `uart0.c` (FEN set, TX waits on `TXFF`).
  On `c5a39504`: `am_pwm_dma_rpi4.c:467-470`.
- `3a1d9a7a` and `dd91174d`.

Nothing was built or run. The arithmetic below was recomputed.

---

## Verdict (a recommendation for Francesco, not a gate-pass)

**FAIL, on five one-line text defects (NB-1 to NB-5). Every attempt-2 item
is applied. The design is unaffected, and so is every conclusion except
NB-1's ground and NB-3's sentence.**

- **NB-1 is a citation defect.** Revision 3 cites R0447's band as measured on
  R-PO, but R0447 measured it on the scale only.
- **NB-2 to NB-5 are figures that their sources do not carry.** Three of them
  (NB-2, NB-4 and NB-5) were copied from attempt 2's own repair text, so the
  errors are the previous review's, not the revision's. They are blocking
  under this attempt's rule all the same.
- **Attempt 4 can be a mechanical check of these five lines** plus n-1 to n-4.

## 1. Attempt 2's items

| item | status | revision 3 text (locator) |
|---|---|---|
| **B-1** | **APPLIED** | "The project's rule, in the record's own terms. 'A pre-declared numeric condition may not be passed through silently; it may be excepted once, recorded and motivated (the R0443/ADR-0051 precedent)' (ADR-0054 A1, D5's host-floor disposition)" … "Why A2 does not use it … That re-read is the pre-declared rule, with no further exception" (`:1208-1221`). The quotation is verbatim (ADR-0054 `:452-454`, inside D3 Amendment A1's D5 disposition). "the condition detects structural deficits" and "NO further exceptions" are verbatim from the RTF-3 row. ADR-0051 carries "the target confirmation is still owed" (`:48-49`). One gap in context remains: n-3. |
| **C-1** | **APPLIED** (every sub-item) | "P + W ≤ (f₀ − 1) × 4.6175 ms … f₀ is the fresh count at the print's start … ≥ 1,791 pairs" (`:1061-1067`); "the premise, on Kickstart … ≈ 30 ms" (`:1077-1081`); "Not every stage meets the premise" (`:1082-1085`); the margins, 11 ms and 4.6 ms (`:1096-1098`); the TX FIFO credited and the mailbox term labelled "an assumption" (`:1070-1075`); the row restated, with its trigger (`:1230-1239`); D3 annotated (`:221-224`) and added to Amends (`:974-976`). The text these repairs added carries NB-2, NB-3, NB-4, n-1 and n-2. |
| **C-2** | **APPLIED** | "From the premise's boundary state: 6 fresh segments ahead, the current segment within one call of its end, and the ring holding less than S … plus one call's slack gives a late link." "A stall longer than the whole queue at its start (chain plus ring) gives a hold" (`:1165-1176`). |
| **C-3** | **APPLIED** | "ADR-0027 A1 … RATIFIED by Francesco on 2026-09-11 (`dd91174d`)"; "its Gate 3 commit `3a1d9a7a` on `release/r0458-copper-halt`, host `verify` green. If that code is not ready when the images are built, the images wait" (`:1142-1148`). The no-R0458 branch and its Gate 3 item are gone. Both commits exist as cited: `3a1d9a7a` is "R0458 Gate 3 … verify exit 0 … longest step 248 CCK", on that branch. |
| m-1 | APPLIED | "The raw counts differ by about 126 to 1, and the counts per second of window by about 520 to 1" (`:1022-1023`). Recomputed: 126.5; 519.9 over 9 s and 37 s windows. |
| m-2 | APPLIED | the LED lines are named as in-run prints (`:1088-1089`); "precedes the first status print" (`:1006`); "before any status print" (`:1153-1154`). Their figures are NB-5. |
| m-3 | APPLIED | "about 190 characters on the wire, **16.5 ms**" (`:1087`). Its knock-on is NB-3. |
| m-4 | APPLIED | "that the R-PO paced run starts over-full after the capacity run is a hypothesis (G4T-A3)" (`:1025-1026`). |
| m-5 | APPLIED | "They and their field count are reset by the prime and by `am_audio_rpi4_reset_counters`" (`:1125-1126`). |
| m-6 | **PARTIAL** | a new ground is given (`:1129-1133`), but its citation fails: NB-1. |
| m-7 | APPLIED (moot) | the branch is deleted. |
| m-8 | APPLIED | "about 555 characters, 48 ms … an R1 hold, silent on Kickstart … (boot 3: 3 holds with `fifo_empty_seen` = 0)" (`:1056-1060`). Carried: 745 − 190 = 555, which is 48.2 ms, and `03-…log:129-130`. See n-4. |

## 2. The citations and numbers checked

The following carry their claims:
- **The quotations:** ADR-0054 A1, the RTF-3 row and ADR-0051 (above).
- **BCM2711 §11.1:** "Separate 32x8 transmit and 32x12 receive FIFO memory"
  (`bcm2711.txt:24536`). The credit applies because `uart0.c` sets FEN
  (`LCRH` bit 4) and `uart0_putc` waits on `TXFF`. 32 × 10 / 115,200 is
  2.78 ms.
- **The boot 3 figures** 2,264, 2,191 and 2,262 (`03-…log:119,125,131`).
  Their protection is (2,191 − 511) / 55,441.5 = 30.3 ms. They are incomplete:
  NB-2.
- **1,791 pairs:** 1,791 − 511 = 1,280 = 5 × S, which is 23.09 ms.
- **190 characters** is 16.49 ms. The ≤ 1.85 ms is 1,846 µs, the flip's
  `max_drain_gap_us` in R0447 boot 10 (`R0447_Audio_Rate_Match.md:134-137`).
- **The boundary** 5 × S ± 8 (attempt 2, Appendix B). The "clean up to 3×"
  claim is attempt 2's Appendix C.
- **"0.4 field later":** R0456 boot 1 advances 250.36–250.46 fields per 5 s
  (`01-…log`, t = 5 to 75 s).
- **ADR-0027 A1.5** (`:680-690`): "no longer has G3-F1's long model steps
  (ADR-0056 A2.3)", "bounded by ADR-0056 A2.2(1)", and "The images carry this
  amendment if Francesco ratifies it". Revision 3's A2.3 is the rule with its
  condition met. **No contradiction.**
- **ADR-0056 outside A2:** no stale "23.1 ms for any stage", no "t = 15 s"
  suppression, and no no-R0458 branch remains.

## 3. Findings

### BLOCKING

**NB-1 — m-6's new ground cites R0447 for a measurement it does not
contain (§6.4).**
- **Where:** `:1130-1133`: "R0447's band was measured on the scale's and
  R-PO's workloads".
- **What the source says:** R0447's `rs_step` readings are all `[R0447
  LISTEN …]`, the scale: `06-R0447_target.log:13,16` (65,508 and 65,561) and
  `07-R0447_target.log:9,12`. No R0447 R-PO line prints `rs_step`. The
  extension to R-PO is D8.5's own pre-declaration (`:497-499`), not R0447's
  measurement.
- **Repair:** "R0447 measured its band on the scale alone. D8.5 extended it
  to R-PO by pre-declaration, and A2 makes no such declaration for
  Kickstart. Kickstart's first reading under R0458 could found one."

**NB-2 — the "≈ 30 ms" Kickstart protection leaves out boot 3's t = 5 s
snapshot, which sits at the floor.**
- **Where:** `:1077-1081`, `:1096-1097`.
- **What the source says:** `run_end()` snapshots before the line's prints
  (`guest.c:833` at `c67917b8`), so all four snapshots are print-start
  instants. The t = 5 s snapshot reads `final_fill=1791` (`03-…log:113`),
  which is 23.1 ms of protection. A2.1 itself cites the range 1,791–2,264
  (`:997-998`). The same omission is in attempt 2 (§2.2 and C-1).
- **Repair:** "Boot 3's four status-instant snapshots read 1,791, 2,264,
  2,191 and 2,262 pairs, so f₀ ≥ 6 at all four. The first sits at the floor
  (23.1 ms of protection, margin ≈ 4.7 ms), and the other three give
  ≥ 30.3 ms (margin ≈ 11.9 ms)."

**NB-3 — "From 5, P ≈ 18.4 ms would give a late link" no longer follows from
its own numbers.**
- **Where:** `:1084`.
- **What the numbers say:** m-3 changed P from 18.5 to 18.4 ms but kept the
  conclusion. The f₀ = 5 budget is 4 × 4.6175 = 18.47 ms. P + W is
  16.49 + 1.85 + 0.085 = 18.42 ms, 2.5 pairs under 4 × S, which is inside one
  call's slack (±8 pairs). With the TX-FIFO credit that `:1070-1072` grants,
  the stall is shorter still. Attempt 2's late link was at 18.49 ms.
- **Repair:** "From 5, the budget is 18.5 ms, and the status line's
  P + W ≈ 18.4 ms sits on it with no usable margin (inside one call's
  slack)."

**NB-4 — the scale's per-second lines are not "about 2.6 ms".**
- **Where:** `:1234-1235`, copied from attempt 2's C-1.
- **What the source says:** `guest.c:633` prints an 8-space indent. With
  CR LF, the lines are 38–40 characters on the wire (`03-…log:86-95`), which
  is 3.3–3.5 ms. They still fit, and the scale's clean D8 reading was taken
  with them printing (`03-…log:98`).
- **Repair:** "its per-second lines (38–40 characters, about 3.5 ms) fit, as
  its clean reading shows."

**NB-5 — the LED lines' figures do not follow A2's own definition of P.**
- **Where:** `:1088-1089`, copied from attempt 2's m-2.
- **What the source says:** P counts "CR included" (`:1068-1069`). The
  transition lines are 58–59 characters plus CR LF, so 60–61 characters and
  5.2–5.3 ms. The two frame-16 lines print about 15 CCK apart
  (`03-…log:107-108`), which makes one stall of about 10.4 ms. That is
  inside 23.1 ms, but it is the in-run print to budget.
- **Repair:** "the LED transition lines: 60–61 characters, 5.3 ms each. Boot 3 has
  two back to back at frame 16, about 10.4 ms together, within budget."

### MINOR

- **n-1** (`:221`). The D3 annotation says "at a call, not at every
  instant". `min_fresh_segments` is itself read at a call, as the pre-append
  count (`am_pwm_dma_rpi4.c:467-470`), and it reads 5. Repair: "after a call
  that appends, not before every call".
- **n-2** (`:1066-1067`, `:1081`). 1,791 and 511 appear with no derivation
  (§7.2). Repair: add "1,791 = 6 × S + 255, the ring stranded below S; 511 =
  those 255 plus the one segment D8.4 keeps".
- **n-3** (`:1213-1216`). "the trigger was not one": the same row records
  that the re-measure REFUTED the exception's premise and that the
  pre-declared rule then fired. Repair: say "judged not one", and add that
  the rule fired on the re-measure. That strengthens A2's reason.
- **n-4** (`:1056`). The A2 D8 lines gain `rs_step_min5`/`max5`, so the
  post-run block is about 555 characters **or more** (≥ 48 ms). The
  conclusion is unchanged.

## 4. Francesco's decisions

1. **Nothing to ratify on this attempt.** Revision 4 needs five one-line
   corrections. None changes R-a, the budget's form, the composition, or any
   decision in A2.6.
2. **At revision 4,** A2.6(1) is unchanged: ratify A2 with R-a.
3. **Recorded:** attempt 2 was itself the source of NB-2, NB-4 and NB-5.
   Attempt 4's check should read those figures against the captures, not
   against attempt 2.
