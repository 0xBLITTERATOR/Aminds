# R0454 — Gate 2: ADR-0056 Amendment A1, attempt 3 (mechanical verification of V-1)

**Model and effort, as configured (No Magic, §7.2; rule 14).** Opus 5
(`claude-opus-5`), the `gate-architecture-review` subagent at its
frontmatter default (`model: opus`). This is not the Machine Timing design
phase (closed 2026-08-24), so no Fable override applies. Settings read:
- the repository's `.claude/settings.json`: a `permissions` block only, with
  no model and no `effortLevel` key;
- the user-level `~/.claude/settings.json`: `"model": "claude-fable-5-1[1m]"`
  and no `effortLevel` key. The frontmatter takes precedence for this
  subagent.

Max effort is not enforced by configuration and is not claimed. No fallback
was observed.

**Scope.** Only the three checks the brief names:
1. V-1;
2. v-1 to v-5;
3. whether the fix commit adds a claim or locator its source does not
   carry, or contradicts another passage of ADR-0056.

The fix commit is `79c88cd6`, HEAD of `main`.

**What was read.**
- `git show 79c88cd6 -- docs/adr/0056-audio-dma-delivery.md`.
- ADR-0056 `:380-430` and `:696-915` as they stand on `main`.
- Attempt 2 in full.
- `git ls-tree -r` of `releases/R0454_Audio_DMA_Delivery/` on `main` and on
  `2ff51412`. (`release/r0454-audio-dma-delivery` resolves to `2ff51412`.)
- On `2ff51412`, read through `git show`: `gate3_notes.md` F2 (`:215-320`)
  and `src/hal/rpi4/am_pwm_dma_rpi4.c:313-495`.
- The section headings of the attempt-1 review.

Nothing was built or re-run. None was needed.

---

## Verdict (a recommendation for Francesco, not a gate-pass)

**PASS WITH CONDITIONS: one condition (c-1).**

- **V-1 is repaired.** Every Evidence locator is on the tree the text names.
- **v-1, v-2, v-4 and v-5 are applied correctly.**
- **v-3 is applied only in part.** The new comparison is right, but it
  leaves the sentence above it contradicting it (c-1). This is the only
  contradiction the edit creates. It concerns a rejected alternative, and
  the decision is untouched.
- **No new claim or locator fails its source**, so nothing is blocking.
- **Re-attempt:** none needed. Once c-1 is applied, one reading of
  `:902-903` confirms it.

---

## 1. V-1: the Evidence list (`docs/adr/0056-audio-dma-delivery.md:715-721`)

| locator | where the text puts it | `2ff51412` | `main` | carried? |
|---|---|---|---|---|
| `releases/R0454_Audio_DMA_Delivery/docs/gate3_notes.md` F2 (`:718`) | branch only | present; F2 at `:215` | absent | yes |
| `releases/R0454_Audio_DMA_Delivery/tests/host/test_pwm_dma_chain.c` (`:719`) | branch only | present | absent (only `tests/host/README.md`) | yes |
| `releases/R0454_Audio_DMA_Delivery/docs/gate2_review_a1_attempt1.md`, Appendices A and B (`:720-721`) | `main` | absent | present; "Appendix A — the review's scratch variant (reproduction)" `:637`, "Appendix B — the deterministic cases" `:667` | yes |

**V-1: DISCHARGED.**

## 2. v-1 to v-5

| # | status | evidence |
|---|---|---|
| v-1 | APPLIED | `:719` now gives the full repository path, which exists on `2ff51412`. |
| v-2 | APPLIED | `:808` reads "up to one segment plus one call interval later". This matches the exact bound at `:803-805`: with an entry of at most one segment after the link, 3L + 2G from the entry, against the ratified rule's nominal 3L + G from the link. |
| v-3 | **APPLIED IN PART (c-1)** | `:906-912` is correct; see §2.1. The merit sentence at `:902-903` was not revised. |
| v-4 | APPLIED | `:821-823`, `:887-888` and `:891-892` state one store per append. F2's diff (`gate3_notes.md:300-303` on `2ff51412`) puts `ch->seen[th] = 0;` unconditionally after `ch->linked[th] = 1;` in `append_segment`. The shipped code (`am_pwm_dma_rpi4.c:364`) has that line on the single path through the function, and `append_segment` is called once per loop iteration (`:489`). So the store runs exactly once per append. |
| v-5 | APPLIED | `:400-403` names the third lap's new purposes. They match A1.2 `:773-782` item for item: CB-fetch latency, bus contention, timer-read reordering. |

### 2.1 v-3's reasoning, checked

Notation: link at t = 0; entry into the re-linked hold at E (at most S,
one segment, per `:740-742`); L is one lap; G bounds the call interval.
- **(b)** trips at the first call after S + 3L. That is at most
  S + 3L + G, whatever E is.
- **A1.2** records the sighting at the first call after max(0, E), so at
  most max(0, E) + G. It trips at the first call after sighting + 3L, so
  at most max(0, E) + 3L + 2G.

What `:906-912` claims, against those bounds:
- **"Both rules wait up to one call interval after their threshold."**
  Correct. Each trips only at a call: `am_pwm_dma_rpi4.c:434`, and the
  `else if` in F2's diff.
- **In the hold at the link, or entering soon after (E ≈ 0).** The
  thresholds are about 3L + t_seen against S + 3L, so A1.2 is sooner by
  S − t_seen, which is at most S. "Up to one segment sooner" is correct,
  at the resolution of one call interval.
- **Entry about one segment after the link (E ≈ S).** A1.2's threshold
  lies in [S + 3L, S + 3L + G], against (b)'s S + 3L. The two are
  comparable, and (b) is sooner by at most A1.2's sighting delay, G.
  Correct.

## 3. New claims, and contradictions

### CONDITION

**c-1: (b)'s merit contradicts the new comparison**
(`docs/adr/0056-audio-dma-delivery.md:902-903` against `:906-907`).
- `:902-903` still says (b)'s "worst-case detection time is fixed,
  independent of the call interval".
- Four lines below, `:906-907` (new) says "both rules wait up to one call
  interval after their threshold". That makes (b)'s worst case
  ≈ 5.5 ms + G, which depends on the call interval. Attempt 2's v-3 said
  the same ("its worst case is ≈ 5.5 ms + G").
- **Repair:** in `:902-903` replace "its worst-case detection time is
  fixed, independent of the call interval" with "its worst case is fixed
  from the link (≈ 5.5 ms plus one call interval), independent of when the
  engine enters the hold".

### MINOR (recommended; not conditions)

- **w-1** (`:910-911`). The parenthetical "(a late link near the start of
  `C_tail`)" names only path 1. Path 2 also enters about one segment after
  the link, and `:749-750` says path 2 is "**not** a late link by D8's
  definition".
  **Repair:** "(path 1 with a link near the start of `C_tail`, or path 2)".
- **w-2** (`:891-892`). "The watchdog branch never runs" is false read
  literally: rule 2's segment branch runs at every steady-state call
  (`am_pwm_dma_rpi4.c:408-424`). `:823` has it right ("the new watchdog
  branch").
  **Repair:** "the new watchdog branch never runs".
- **w-3** (`:821-822`, `:887-888`). "The only other differences are one
  timer read on a first sighting and one store per append" leaves out the
  two stores on a first sighting (`seen[hi] = 1`, `t_seen[hi]`, F2's diff).
  Those are in the branch that never runs in steady state, so the
  carry-over argument is unaffected.
  **Repair:** "one timer read and two stores on a first sighting, and one
  store per append".

### Otherwise

The fix commit adds no other claim or locator.
- The late-entry cost (`:808`) and the rule-1 annotation (`:400-403`) agree
  with A1.2 `:773-782` and `:801-805`.
- The v-4 wording agrees with Gate 3 addendum item 1 ("one reset", `:850`).

## 4. Francesco's decision

None beyond what attempt 1 §7 already describes. Once c-1 is applied, A1
is ready for ratification. w-1 to w-3 can go in the same edit.
