# R0454 — Gate 2 Architecture Review: ADR-0056 Amendment A3, attempt 4 (blind, mechanical verification pass)

**Model and effort, as configured (§7.2; rule 14).** Opus 5
(`claude-opus-5`), the `gate-architecture-review` subagent at its frontmatter
default. This is not the Machine Timing design phase (closed 2026-08-24), so
no Fable override applies. Settings read, not assumed:
- the repository's `.claude/settings.json`: a `permissions` block only, with
  no `model` and no `effortLevel` key;
- the user-level `~/.claude/settings.json`: `"model": "claude-fable-5-1[1m]"`,
  a `permissions` block and `agentPushNotifEnabled`; no `effortLevel` key.

Max effort is not configured, and this review does not claim it. No fallback
was observed.

**Scope and mandate.** "Amendment A3 (R0454, PROPOSED 2026-09-11, revision 4)",
`docs/adr/0056-audio-dma-delivery.md:1284-1964`, and its status line (`:3`).
This is a **mechanical verification pass**, not a fresh review: attempt 3's
C-1–C-6 and m-1–m-7 checked for application to the letter, every NEW or
CHANGED fact re-verified against its source, and the amendment checked for
new internal contradiction. Settled matters are not reopened.

**Commit.** Reviewed at `ee5d7df6`. `HEAD` moved to `a44fe990` during the
review; `git diff ee5d7df6 a44fe990` touches only
`HISTORICAL_BOOT_MILESTONE_STATE.md:359`. The ADR text is identical at both.

**Method.** The revision-3 → revision-4 diff (`3f64ca39..ee5d7df6`) was read
in full, so that "new or changed" is the diff's own content and not a
judgement. Every figure in it was recomputed; every file:line in it was
opened, on `main` and on `release/r0454-audio-dma-delivery` (worktree
`cfc7e36e`) as the text specifies; the deletions the conditions required
were confirmed absent by repository sweep.

---

## Verdict (a recommendation for Francesco, not a gate-pass)

**PASS WITH CONDITIONS — c-1, c-2, c-3, with m-1 to m-5.**

Attempt 3's six conditions and seven minors are applied, **twelve of thirteen
to the letter**. One remedy (C-1's item 6, the host test's sawtooth case) is
not applied at all. Two new defects were found in revision-4 text: one figure
that contradicts ratified A2.5 text, and one stale self-reference inside the
very decision put to Francesco.

Every other new figure, citation and derivation in revision 4 is exact. The
central corrections — the 70,824-CCK field, the 83.05/172.95 sawtooth, the
separation interval, the four-term bound, the ≈ 3.1 ms corroboration — are
right, and the ≈ 3.1 ms corroboration is genuinely stronger than revision 3's
≈ 2.8 ms, as attempt 3 predicted.

**No BLOCKING finding.** No citation misattributes its source (§6.4 clean).

**Fit to go to Francesco?** Not quite: **c-3 must be fixed first** (the
decision he is asked to ratify names revision 3), and c-2 fixed with it (a
figure that contradicts ratified text). c-1 is a Gate 3 test obligation and
could be carried into the Gate 3 addendum instead, if that is recorded. All
three are one- to three-line edits; none touches the decision, and the
decision endorsed at attempt 3 is unchanged in revision 4.

---

## 1. Disposition of attempt 3's C-1 to C-6

| # | Remedy required | Revision 4 | Disposition |
|---|---|---|---|
| **C-1.1** | Replace 71,051/20.032 ms with 70,824/19.968 ms, citing `AM_TIMING_CCK_PER_FRAME_PAL` and ADR-0040's C-IL3, stating the stages run non-interlaced | `:1792-1801` — "the model's PAL field, 70,824 CCK = 19.968 ms (`AM_TIMING_CCK_PER_FRAME_PAL`, `include/aminds/am_timing.h:115`)… (ADR-0040's C-IL3). No A3 stage interlaces…" | **TO THE LETTER** |
| **C-1.2** | Restate the signature: 83.05 every field, 172.95 at a wrap, about one field in three; `q_dl_dmax5` is a maximum | `:1802-1807` — verbatim in substance, including "about one in three" and "so the regression shows through the wrap jumps" | **TO THE LETTER** |
| **C-1.3** | Derive 86 from the separation interval (floor 39/46, ceiling ≈ 134/127); delete "sits at the regression's smallest jump" and the "S ≤ 3,200 CCK" sentence | `:1808-1812`. Deletions confirmed by sweep: no "smallest jump" and no "3,200" anywhere in the ADR | **TO THE LETTER** |
| **C-1.4** | 1,110.6 → 1,107.05; gain/decay → 0.01082/0.0659; both to say they change no conclusion | `:1413-1414` (1,107.05, with what it is); `:1466-1469` (0.01082, 0.0659, "the predictions below move by less than a unit") | **TO THE LETTER** for the gain/decay; for 1,107.05 the "no conclusion changes" is carried implicitly (the stated 1.7 samples is unchanged). Accepted |
| **C-1.5** | The second corroboration: 6,098 CCK, ≈ 95 pairs, ≈ 1.41 ms, lead **≈ 3.1 ms** against ≈ 3.6 ms | `:1447-1451`, every figure as prescribed | **TO THE LETTER** |
| **C-1.6** | Script the host test's sawtooth case at the true phase advance (0.32441), **and add a no-wrap case that must stay below the trigger** | `:1853-1854` is byte-identical to revision 3: "a scripted sawtooth sequence reaching `q_dl_dmax5` ≥ 86; a scripted lead-dip sequence staying ≤ 39" | **NOT APPLIED** → **c-1** |
| **C-2** | Four terms, no S; keep 39/46; say they no longer depend on the longest step; delete the `max_step_cck` obligation | `:1769-1789` (the four terms, with the cancellation argument and its two code locators); `:1836-1844` replaces the `max_step_cck` bullet. Sweep: `max_step_cck` survives in the ADR only at `:81`, outside A3 | **TO THE LETTER** |
| **C-3** | Three pre-declared zones per stage; row 2's "confirming" given a criterion | `:1817-1825` (the three zones, in attempt 3's own words); `:1699-1705` (row 1's triggers restated on the zones); `:1715-1716` (row 2: "zone 1 at the re-read") | **TO THE LETTER** |
| **C-4** | A companion at the minimum, or declare mutant 3 equivalent; consider two more mutants | `:1748-1751` (`lead_at_step_min5_us`); `:1754-1755`; `:1858-1859` (mutant 3 "killable only through the companion lead"); `:1863-1865` (mutants 7 and 8, both suggestions taken) | **APPLIED** (the first branch of the remedy, with a different minimum than the one attempt 3 named first — see **m-2**) |
| **C-5** | Specify signed formatting in `print_d8_line`; extend the static clause to the sign | `:1839-1844` (the two admissible routes, with `put_dec(uint64_t)` named as the reason); `:1866-1868` ("prints the signed ones through the signed path") | **TO THE LETTER** |
| **C-6** | (a) queried mask, (b) its own delivery line, (c) its per-second lines inside A2.2(1)'s budget at f₀ = 5 (18.5 ms) | `:1902-1914`, all three parts, plus "Its D8 counters are reported, not binding" | **APPLIED**, but (c)'s character count and millisecond figure are wrong → **c-2** |

## 2. Disposition of attempt 3's m-1 to m-7

| # | Remedy | Revision 4 | Disposition |
|---|---|---|---|
| **m-1** | A2.1's hypothesis is boot 4's `ring_dropped=280`; 194 is boot B's | `:1363-1366`, in attempt 3's own wording | **TO THE LETTER** |
| **m-2** | Delete "and more", or say R-PO's 6 units *are* the over-full start | `:1678-1682`, the second option, plus "from the prefill the lift would be about zero" | **TO THE LETTER** |
| **m-3** | Write 118, or state the term as \|dev\|/59 pairs | `:1775-1777` — both: "\|step − equilibrium\| / 59 pairs, so at most 2 pairs up to 118 units" | **TO THE LETTER** |
| **m-4** | Count drops from the prime in the window snapshot, or state the counter's limit | `:1756-1762`, the first option, with the code locators and the consequence ("`q_dl`'s reading would be unsound") | **TO THE LETTER** |
| **m-5** | Purity enforced in `check_rpi4_boot_image.sh`; CMake wiring named | `:1869-1875` — the no-`uart0_`/no-mailbox loop, no `MMIO32`, no `mrs`; `src/hal/rpi4/CMakeLists.txt`'s list and a host target in the root `CMakeLists.txt` on `verify`'s dependencies | **TO THE LETTER** |
| **m-6** | "after that sitting's reading is recorded" | `:1885`, verbatim | **TO THE LETTER** |
| **m-7** | Say in A3.1 that a non-lead dip requires a hold, a drop or a counting error | `:1452-1461`, "How strong the account is", with the honest counterweight kept ("For these particular readings the lead account is still a hypothesis") | **TO THE LETTER** |

## 3. Verification of every new or changed fact

All verified at the sources named. `✓` = exact.

| Claim (revision 4) | Checked against | Result |
|---|---|---|
| The model's PAL field is 70,824 CCK | `include/aminds/am_timing.h:115` `AM_TIMING_CCK_PER_FRAME_PAL 70824u`; `:87-110` states the per-frame totals are the short field's and that **no long-field constant is defined**, on purpose | ✓ |
| 70,824 CCK = 19.968 ms | 70,824 / 3,546,895 = 19.9679 ms | ✓ |
| The long field, 71,051 CCK, exists only while LACE stands; `am_timing.c` clears the flop at a wrap that finds LACE clear (ADR-0040 C-IL3) | `src/machine/am_timing.c:195` `timing->lof = (lace ? lof ^ 1 : 0)`, with C-IL3 named in the comment at `:189-193`; `docs/adr/0040-interlace-timing.md:335` carries C-IL3 in those words. 313 × 227 = 71,051 | ✓ |
| No A3 stage interlaces: the scale writes no `BPLCON0`; the busy guest writes `0x1200` (`tests/execution/busy.c:195`); Kickstart reads `$2302`/`$0302` (`05-…:110-121`) | `tests/execution/scale.c` contains no `BPLCON0` and no raw `$dff100` write; `busy.c:195` `REG(BPLCON0) = 0x1200u` — LACE (bit 2) clear in all three values | ✓ |
| `frame=250` at 5 s, `frame=500` at 10 s, `frame=3004` at 60 s are 70,824-CCK fields | `05-R0454a2_bootA_ks_target.log:110,111,121`, exact. 5 / 0.0199679 = 250.4; 60 / 0.0199679 = 3004.8. At 71,051 they would read 249 and 2,995 | ✓ |
| Segment 4.6175 ms; phase advance 0.32441; jumps 83.05 and 172.95; a wrap about one field in three | 256 / 55,441.5 = 4.6175 ms; 19.9679 / 4.6175 = 4.32441; 256 × 0.32441 = 83.05; 256 × 0.67559 = 172.95; wrap density 0.32441 = one in 3.08 | ✓ |
| The separation interval: floor 39 (46), ceiling ≈ 134 (127) | 172.95 − 39 = 133.95; 172.95 − 46 = 126.95. All wrap jumps are equal, so "the smallest wrap jump" is well defined | ✓ |
| The scale's raw dips are 84–91 pairs and straddle 86; R-PO's ≈ 160 | 54/35.5 × 55.44 = 84.3; 58/35.5 × 55.44 = 90.6; 104/35.5 × 55.44 = 162 | ✓ |
| 1,107.05 pairs per field; 100/65,536 × 1,107.05 ≈ 1.7 samples | 1.689. See **m-5**: production is the tap's, 1,106.6/field; the conclusion is identical | ✓ (figure), see m-5 |
| Per-field gain 0.01082, 250-field decay 0.0659; predictions move by less than a unit | (41/64) × 55,441.5 × 0.0199679 / 65,536 = 0.010822; (1 − 0.010822)²⁵⁰ = 0.0659. Predictions ≈ 65,527 (scale) and 65,617 (R-PO, 6 s) unchanged against `rs_step_max5` 65,528/65,529 (`05-…:99`, `06-…:99`) and 65,623 (`06-…:156`) | ✓ |
| R-PO: 134,784,170 CCK = 1,903 fields + 6,098 CCK; ≈ 95 pairs; ≈ 1.41 ms; lead ≈ 3.1 ms against ≈ 3.6 ms | 1,903 × 70,824 = 134,778,072, remainder 6,098; 6,098/64 = 95.3; 6,098/3,546,895/1.22 = 1.409 ms; (2,265.5 − 2,110 + 95.3)/55.44 − 1.41 = 3.11. `final_fill=2110` at `06-…:157`; `134784170` at `06-…:143` | ✓ |
| The deadline is computed from the same `cck` the tap produced to | branch `main.c:648` `uint64_t deadline = gov_deadline(m->timing.cck);`; `gov_deadline` at `:586-595` maps exactly that `cck`; `src/machine/am_bus.c:180` publishes on `(cck % 64) == 0` | ✓ — C-2's cancellation argument is sound as written |
| \|step − equilibrium\| / 59 pairs; 2 pairs up to 118; R-PO's window maximum 112 above 65,511 | 55,441.5 × 0.0199679 / 65,536 = 1/59.2; 118/59.2 = 1.99; 65,623 − 65,511 = 112 | ✓ |
| FIFO ≤ 32 pairs = 64 words; `fifo_full_seen` = 0 on every DMA run | 64 words / 2 per pair = 32; `fifo_full_seen=0` at `05-…:99`, `06-…:99`, `06-…:156` | ✓ |
| Quantisation ≈ 5 pairs, five named floors | Each mechanism exists: the tap (`am_bus.c:180`), `rs_frac` (branch `am_audio_rpi4.c:193-201`, 16.16), `L × 110,883 / 2,000,000` (= 55,441.5/10⁶ exactly), `rem = t / 8u` (branch `am_pwm_dma_rpi4.c:583`), the in-flight pair. 1+1+2+0.5+1 = 5.5 | ✓ |
| Kickstart dips ≈ 520 units → first term 9 → bound 46 | `05-…:123`: `rs_step_min5` 65,043 and `rs_step_min` 64,992, i.e. 469 and 520 below 65,512; 520/59.2 = 8.8; 9+32+5 = 46 | ✓ |
| `ring_dropped` is reset by `am_audio_rpi4_reset_counters`, not by the prime (`am_audio_rpi4.c:585`, `:621-638`) | branch `am_audio_rpi4.c:579` is `am_audio_rpi4_reset_counters`, `:585` `dev->dropped = 0u;`; `:621-638` is `am_audio_rpi4_window_open` (the prime), which resets the `rs_*` window and the chain counters and **not** `dropped` | ✓ |
| `main.c` has only `put_dec(uint64_t)`; a negative lead would print as 20 digits | branch `main.c:180` `static void put_dec(uint64_t v)`; no `put_signed` and no signed printer anywhere in `main.c`; `char tmp[20]` | ✓ |
| The boot-image check's no-`uart0_`, no-mailbox loop; the CMake paths | `tools/check_rpi4_boot_image.sh:177` `for SRCF in am_audio_rpi4.c am_pwm_dma_rpi4.c`; `src/hal/rpi4/CMakeLists.txt:123` (the target source list); root `CMakeLists.txt:1137` (`test_pwm_dma_chain` host target) and `:3233` (`verify`'s `DEPENDS`) | ✓ |
| Kickstart's status fields imply about −10 ms of lead | 520 units / 35.5 units per ms = 14.6 ms below a reference lead of ≈ 3–4 ms | ✓ |
| The music stage: it is the first to run on the DMA path; it takes the queried mask; **no delivery line exists for it today** | On `main`, `main.c:1269` calls `am_audio_rpi4_init(&g_audio)` (one argument, the polled signature) and the stage prints only an R0447-style LISTEN line — **no `path=`/`fallback=` line**. On the branch the signature is `am_audio_rpi4_init(dev, dma_mask)` (`am_audio_rpi4.h:232`), so the integration must pass `g_dma_mask`, exactly as A3 says. R0459 merged at `cac3c98b`, after the A2 images | ✓ |
| The music stage's 30 s run before R-PO's thermal control | `main.c:1268` is outside `#ifdef AMINDS_KICKSTART` (`:1312`); the R-PO thermal control is at `:1448-1452`; the budget is `AM_TIMING_CCK_HZ_PAL * 32u` with the guest ending itself at 30 s | ✓ |
| f₀ = 5 gives 18.5 ms | A2.2(1), ADR `:1109-1111`; A2.5's row `:1260-1262` gives P + W ≤ (f₀ − 1) × 4.6175 ms = 18.47 ms | ✓ |
| The music line is **36 characters, about 3.1 ms** | The format is `guest_play_image`'s, with the tag as a parameter (`guest.c:614-621`); `guest_play_scale` passes `"scale"` (`:656`) and `guest_play_music` passes `"music"` (`:673`) — both five characters, so the music line is byte-for-byte the scale's length. Measured on the capture: `        [scale] second 10 cck=35468950` = **39 characters** with the newline. The line is 37 characters only at seconds 1–2 (7-digit `cck`), 38 at 3–9, 39 at 10–30. 39 × 10 / 115,200 = **3.39 ms** | ✗ → **c-2** |
| `tests/execution/busy.c:20` "one audio channel playing a looped sample"; ≈ 38 s | `busy.c:20` verbatim; `06-…:143` `wall_ms=37995` | ✓ |
| The milestone objective at `HISTORICAL_BOOT_MILESTONE_STATE.md:12` | verbatim | ✓ |
| ADR-0046 `:146` "3,546,895 / 64 = 55,420 pairs/s" | verbatim, inside D5's completion note | ✓ |

**§6.4.** No citation added in revision 4 points at a document that does not
carry the claim. c-2 is a **measurement error on the project's own code**, not
a misattributed citation, and is a condition under §7.2 rather than a blocker.

## 4. Internal consistency

- **Against the rest of ADR-0056.** One contradiction, and it is c-2: A2.5's
  ratified row states the identically-formatted per-second line as "38–40
  characters, about 3.5 ms" (`:1264-1265`), and A3.1 itself counts it as
  "38–40 characters" (`:1430`). Revision 4's `:1911` says 36 and 3.1 ms for
  the same line. Nothing else in revision 4 contradicts D1–D7, A1, A2 or the
  base D9 decisions.
- **Against attempt 3's endorsed decision.** Unchanged. Clause 1, the clamp,
  the report-only window, the wobble disposition and alternative (g)'s
  deferral are untouched by the diff. Decision 2's recommendation
  (report-only) still stands and is still the right one.
- **Against the live register.** `HISTORICAL_BOOT_MILESTONE_STATE.md:359`
  records revision 4, the six conditions by name and "a mechanical
  verification pass is running, then Francesco's ratification" — consistent.
  Rows 1–3 of A3.4 are written at ratification, per the project's convention,
  and row 1's trigger now has a criterion (C-3), which was the standing
  register rule's open point.
- **Status line (`:3`).** Accurate: PROPOSED, revision 4, after attempts 1–3
  (FAIL, FAIL, PASS WITH CONDITIONS), AWAITING FRANCESCO.
- **One stale self-reference**, inside the decision text itself: c-3.

---

## 5. New findings

### BLOCKING

**None.**

### CONDITIONS

**c-1 — Attempt 3's C-1 item 6 is not applied: the host test still has no
sawtooth case at the true phase advance and no no-wrap case.**
- **Evidence.** `:1853-1854` — "a scripted sawtooth sequence reaching
  `q_dl_dmax5` ≥ 86; a scripted lead-dip sequence staying ≤ 39" — is
  byte-identical to revision 3 (`git diff 3f64ca39 ee5d7df6`, the hunk at
  `@@ -1777,8 +1836`, which touches only the `main.c` bullet above it).
- **Why it matters.** Revision 4 now rests the trigger on a *separation
  interval* whose lower half is 83.05 (no wrap) and upper half 172.95 (wrap).
  The one case that tests the threshold's semantics — a regressed-looking
  sawtooth that never wraps inside the window must stay **below** 86 — is the
  case that is missing. Without it, "a sawtooth sequence reaching ≥ 86" is
  satisfied by any large jump and does not exercise 83.05 < 86 < 134.
- **Remedy.** Two words in the same bullet list: "a scripted sawtooth at the
  derived phase advance (0.32441 of a segment per field) whose wrap fields
  drive `q_dl_dmax5` to ≈ 173, and a no-wrap sawtooth of 83-pair steps that
  must stay below 86".
- **Alternative disposition.** If the author prefers to carry this into the
  Gate 3 addendum's own test design rather than the ADR, say so in A3.5 in
  one clause, so that it is a recorded decision and not an omission.

**c-2 — The music stage's in-run print is understated at 36 characters /
3.1 ms, contradicting ratified A2.5 text and A3.1's own count of the same
line.**
- **Evidence.**
  - `:1910-1912`: "One line per Amiga second, 36 characters, about 3.1 ms,
    against 18.5 ms at the scale's own f₀ = 5."
  - The line is printed by `guest_play_image` with the stage tag as a
    parameter (`src/hal/rpi4/guest.c:614-621`); `guest_play_music` passes
    `"music"` (`:673`), `guest_play_scale` passes `"scale"` (`:656`) — same
    length. The capture's own scale line,
    `        [scale] second 10 cck=35468950`
    (`05-R0454a2_bootA_ks_target.log:95`), is **39 characters** with its
    newline; the music line is 37 at seconds 1–2, 38 at 3–9 and 39 at 10–30.
  - ADR `:1264-1265` (A2.5, **ratified**): "Its per-second lines (38–40
    characters, about 3.5 ms) fit". ADR `:1430` (A3.1): "Each is 38–40
    characters".
  - 39 × 10 / 115,200 = 3.39 ms, against A2.2(1)'s own metric (190
    characters → 16.5 ms).
- **Why it matters.** It is a figure about the project's own code, in the
  paragraph whose whole purpose is to discharge A2.5's in-run-print row, and
  it disagrees with the ratified row it is discharging. The conclusion is
  unaffected — 3.4 ms sits 15 ms inside an 18.5 ms budget — which is why this
  is a condition and not a blocker.
- **Remedy.** Write "One line per Amiga second, 38–40 characters, about
  3.5 ms — the scale's own line, printed by the same `guest_play_image`
  path — against 18.5 ms at the scale's own f₀ = 5". While there, state the
  budget in A2.5's own terms (P + W, with W the steady-state producer gap of
  41–86 µs), since that is the row being discharged.

**c-3 — Decision 1 asks Francesco to ratify "A3 revision 3".**
- **Evidence.** `:1935`: "1. **Whether to ratify A3 revision 3.**" The
  heading (`:1284`), the status block (`:1286`) and the ADR status line
  (`:3`) all say revision 4.
- **Why it matters.** It is the single sentence that carries the ratification
  question, and this project's convention is that a ratification is recorded
  against a named revision. A "Ratifico" against this text would name the
  wrong one.
- **Remedy.** "Whether to ratify A3 revision 4."

### MINOR

- **m-1.** `:1297-1299` — "The three blind Gate 2 reviews are … attempt1 …
  attempt2 … attempt3". This review is the fourth. Add
  `…gate2_review_a3_attempt4.md` when the conditions above are applied, and
  say what it was (a mechanical verification pass), so the record of Gate 2
  is complete at ratification.
- **m-2.** `:1858-1859` — mutant 3, "'≤' in place of '<' in a minimum's
  update — killable only through the companion lead". Four statistics carry a
  minimum (`q_dl_min5`, `lead_min5_us`, `rs_step_min`, `rs_step_min5`) and
  only `rs_step_min5` has a companion, so the mutant is killable only when
  applied there. Name it: "in `rs_step_min5`'s update". (C-4 is applied; this
  is a precision, not a re-opening.)
- **m-3.** `:1946` — Decision 2 is put as "whether `q_dl_dmax5` < 86 pairs
  binds", while `:1817-1825` now reads the instrument in three zones. Say
  explicitly what "binding" would mean: zone 3 fails, zone 2 passes but still
  obliges the row-1 investigation. One clause, and it removes the only
  ambiguity left in the two questions Francesco is being asked.
- **m-4.** `:1796-1799` — "No A3 stage interlaces" enumerates the scale, the
  busy guest and Kickstart. Since `:1902-1914` makes the music stage an A3
  stage, complete the enumeration: `tests/execution/valkyries.c` writes no
  `BPLCON0` either (verified), so the claim holds for it too.
- **m-5.** `:1413-1414` — "1,107.05 pairs is one field's production". One
  field's *production* is the tap's, 70,824 / 64 = **1,106.6** pairs;
  1,107.06 is the PWM's *consumption* over the same field. The two differ by
  0.4 pairs and the stated conclusion (≈ 1.7 samples) is identical either
  way. Recorded, not charged: attempt 3's C-1.4 prescribed 1,107.05 itself.
  If touched, "1,106.6 pairs, the tap's own production over one field" is the
  exact statement.

---

## 6. What this sends backward

- **Gate 0 scope:** unchanged.
- **Gate 1:** revision 5 of A3, applying c-1 to c-3 and, if wanted, m-1 to
  m-4. c-3 and m-1 are one line each; c-2 is one sentence; c-1 is one bullet.
- **Gate 3's scope changes by:** + the no-wrap host-test case (c-1), unless
  it is explicitly delegated to the addendum; nothing else. C-2's deletion of
  the `max_step_cck` obligation, C-5's signed print path, C-6's music-stage
  integration, m-5's purity and CMake clauses and C-4's two extra mutants are
  all in the text already and stand as attempt 3 specified them.
- **Before the images:** unchanged — the speed-variance reading first, and a
  layout release before the images if that reading attributes the loss to
  layout.
- **The sitting:** unchanged. Decision 3's shared-sitting saving is offered
  correctly and costs nothing if declined.

## 7. Verdict

**PASS WITH CONDITIONS — c-1, c-2, c-3, with m-1 to m-5 — as a
recommendation for Francesco's decision, not a gate-pass.**

- Attempt 3's C-1–C-6 and m-1–m-7 are applied, twelve of thirteen exactly as
  specified; the thirteenth (C-1's host-test item) is not applied at all.
- Every new figure, constant, derivation and citation in revision 4 was
  re-verified against its source and is exact, with the single exception of
  the music line's character count.
- The amendment introduces no new contradiction with ADR-0056 beyond that
  one, none with attempt 3's endorsed decision, and none with the live
  register.
- **Before it goes to Francesco:** fix c-3 (the revision number in the
  ratification question) and c-2 (the character count); dispose of c-1 either
  in the ADR or explicitly in the Gate 3 addendum. None of the three changes
  the decision, and the decision is sound.
