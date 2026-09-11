# R0454 — Gate 2: ADR-0056 Amendment A1, attempt 2 (mechanical verification of revision 2)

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

**Scope.** This is a mechanical verification pass, as attempt 1 prescribed
(R0440's precedent). It checks whether revision 2 (`6cad626b`) discharges
B-1, C-1–C-6 and m-1–m-7, and whether every claim or locator it adds or
changes is carried by its source. The decision itself is not re-reviewed.
Attempt 1 (`gate2_review_a1_attempt1.md`) was read, by design.

**What was read.**
- `git show 6cad626b`, covering the ADR, the register rows at
  `HISTORICAL_BOOT_MILESTONE_STATE.md:251-252` and `:329`, and the run sheet.
- ADR-0056 in full, as it stands on `main`.
- ADR-0054 D3 Amendment A1 (`:307-340`, `:511-520`) and R0446's A1 review.
- Manifest §11.1 (`:1278-1288`) and §28.3 (`:2660-2681`).
- On `2ff51412`, read through `git show`: `am_pwm_dma_rpi4.c/.h`,
  `am_audio_rpi4.c:292-301`, `gate3_notes.md` F2, and the unit and
  mutation script under `releases/R0454_Audio_DMA_Delivery/tests/host/`.

**Reproduction.** Sources came from `git archive 2ff51412` into a scratch
directory, since deleted. The build was
`cc -std=c17 -Wall -Wextra -Werror -O2` (gcc, Debian arm64).
- **The shipped unit, as shipped:**
  - 1,128 checks, 0 failures;
  - T5: 18 known-conflict trips, all at S = 256;
  - T5c: `stall-rule-1-hold` "128 words (1.15 ms)" after the link.
- **The same unit against F2's diff, applied verbatim:**
  - 1,163 checks, 1 failure;
  - T8(b): "rule 1 tripped 109 words after the link's dsb";
  - T5: 243 runs, 6,232,150 fresh pairs, 0 known-conflict trips;
  - T5c: no trip;
  - T11: 30 of 30;
  - NC1–NC5: all bite.

  I placed the two struct fields after `t_link`; the diff does not say
  where they go.
- **A probe in T8(b):** link to sighting 8 words, sighting to trip 101
  words.

The variant-only figures (2,955 checks, 522 runs with 99 re-inits, 61
words, 611 words) come from attempt 1's own scratch runs. They were not
re-run. They are acceptable because revision 2 attributes them to the
review.

---

## Verdict (a recommendation for Francesco, not a gate-pass)

**FAIL: one BLOCKING locator (V-1), which revision 2 introduced. B-1 and
every condition and minor from attempt 1 are otherwise applied correctly.**

- **The decision is untouched.** Every number in revision 2 that I could
  reproduce, I reproduced.
- **The defect and its repair.** V-1 places the review's Appendices A and B
  "on branch … at `2ff51412` only, not on `main`". The review exists only
  on `main`. Under Francesco's 2026-09-06 ruling, a locator that does not
  carry its claim is blocking regardless of weight. The repair is one
  bullet.
- **Five minors (v-1–v-5)** are recommended in the same edit. They are not
  conditions.
- **Re-attempt:** checking the repaired bullet is enough.

---

## 1. Attempt 1's findings

| # | status | revision 2 text that discharges it |
|---|---|---|
| **B-1** | **APPLIED** | `:701-705` "follows the R0446 precedent: ADR-0054 D3 Amendment A1, raised at that release's Gate 4 under D5's failure branch, for amending a ratified ADR inside its own open release. The steps are a blind Gate 2, Francesco's ratification, then a Gate 3 addendum. Until ratification the code keeps the ratified form (Manifest §11.1)." Carried: ADR-0054 `:307` ("under D5's failure branch"), `:315` ("Gate 4 measured the D3 form"), `:339-340`, `:309-313`, `:516-520` ("After ratification: Gate 3 implements the amendment"); Manifest `:1288`. |
| **C-1** | **APPLIED** (see v-2) | `:796-800` "at the first call more than three laps after the first sighting … at most one call interval after the later of the link and the engine's entry … **three laps plus two call intervals, from the later of the link and the entry.**" Also: 611 words / 5.5 ms (`:803-804`), the sound (`:808-811`), and `max_producer_gap_us` (`:806-807`). |
| **C-2** | **APPLIED** | The bound: "two laps after the first sighting" (`:760-766`). The margin's three new purposes (`:768-777`). P1–P4, each with its site (`:779-789`), matching the code: watchdog `:407-449` before the appends `:472-495`; `linked` rises only at `:364`; free rule `:477`. The corollary (`:791-793`). |
| **C-3** | **APPLIED** | (a) `:827-830` "1,163 checks, **1 failure**. The failure is T8(b)…"; "0 trips anywhere" removed. (b) item 7; (c) item 8; (d) item 9 (M7's anchor is the ratified line: `mutate_pwm_dma_chain.py:17-18`); (e) item 10 (`test_pwm_dma_chain.c:1438-1441`, whose comment gives the known conflict as the reason). |
| **C-4** | **APPLIED** | `:871-876` "cannot tell this conflict from a genuine stall … **voids that boot's DMA reading** … re-taken on an A1 build". What carries over: D8.1–5, 7, 9 and 10, by the corollary (`:878-880`), and D8.6 conditioned on the Gate 5 diff (`:881-885`). "Identifies" is corrected in the ADR and in the register (`:251`). The run sheet (`:59-65`) matches. |
| **C-5** | **APPLIED** | D7 rule 1 annotated (`:398-400`); the rule-2 paragraph annotated (`:409-415`); **Amends** lists both (`:718-726`); addendum items 2–4 name `:319-320` and `:426-429` (verified: both comments give the dsb as the origin), the header comments, and `bind` (`:187-190` initialises `linked`/`t_link`, the siblings). |
| **C-6** | **APPLIED** | `:707-710` "A1 changes a specification and requires new acceptance tests. It stays in R0454 because the mechanism it corrects is R0454's own…". Both criteria appear in §28.3 (`:2677-2678`). |
| m-1 | APPLIED (see v-3) | `:893-898`. |
| m-2 | APPLIED | `:749-750` "The only visible sign would be the recorded reason in the log." |
| m-3 | APPLIED (introduces V-1) | `:712-715` marks `gate3_notes.md` and the unit as branch-only. |
| m-4 | APPLIED | Item 1 reads "two struct fields, one reset, and four lines in the watchdog"; the register reads "the seven-line diff". It matches F2's diff: 7 lines added, 1 removed. |
| m-5 | APPLIED | `:756-757` "in program order"; `:773-777` "No stored source establishes … the safety does not depend on it … F1's fix … same footing." |
| m-6 | APPLIED | Register `:252`, with an owner and a trigger. The code matches: `now` is a parameter (`:374-375`), `r2_since = now` (`:423`), and `CONBLK_AD`/`TXFR_LEN` are read at `:399` and `:412`. |
| m-7 | APPLIED | `:412-415`, correction (2). Alternative (L) (`:632-634`) carries RPTL = 0. |

## 2. Citation and claim check (§6.4): added or changed text

| claim or locator | source | carried? |
|---|---|---|
| The R0446 precedent sentence (`:701-705`) | ADR-0054 `:307-340`, `:516-520`; commits `d2c6e640` (ratified) → `02afc81d` (implemented) | yes |
| §28.3 disposition (`:707-710`) | Manifest `:2672-2681` | yes |
| **"Evidence (on branch … `2ff51412` only, not on `main`): … the review's reproduction (its Appendices A and B)" (`:712-716`)** | `gate2_review_a1_attempt1.md` is on `main` (`6cad626b`) and absent from `2ff51412`'s tree | **NO: V-1** |
| The unit locator `tests/host/test_pwm_dma_chain.c` (`:715`) | `releases/R0454_Audio_DMA_Delivery/tests/host/…` on `2ff51412`; no repo-root `tests/host/` exists | only release-relative (v-1) |
| 1,163 checks / 1 failure; T8(b) 109 = 8 + 101 | reproduced | yes |
| 6,232,150 pairs; T5c no trip; T11 30/30 | reproduced | yes |
| 128 words / 1.15 ms; 18 trips in T5 | reproduced on the shipped unit | yes |
| 2,955 checks; 522 runs, 99 re-inits; 61 vs 96 | attempt 1 §2.4, §2.2 and verdict | yes (attributed) |
| 611 words / 5.5 ms, calls every 8 words | attempt 1 §2.3 table | yes (attributed) |
| 288.6 µs lap | `am_audio_rpi4.c:293` (16 × 487 × 2 / 54 MHz), `:297-299` | yes |
| "D8.3's bar is 27.7 ms" | ADR `:485` (< 27,700) | yes |
| D8 items 1–5, 7, 9, 10 carry; 6 conditioned | ADR `:481-515`; item 8 is a precondition (`:522`) | yes |
| "36.9 ms … (D7)" | ADR `:385-386` | yes |
| "C-AD1", as (b)'s geometry constant | ADR `:532-533`, `:590` | yes |
| P4's "no hook, UART or mailbox call" | ADR `:524-526`; attempt 1 P4 | yes |
| "Mb and Mc show this" | attempt 1 §2.5 | yes (attributed) |
| Addendum items 2–4, 9, 10 | code and unit locations in §1 above | yes |
| Items 6–8 windows and cases | attempt 1 C-3, Appendix B | yes |
| Register `:251`, `:252`, `:329`; run sheet `:59-65` | attempt 1 C-4, m-6 | yes |

## 3. New defects, and ratified text contradicted

**No ratified passage is contradicted without an annotation.** I grepped
ADR-0056 for `rule 1`, `three laps`, `0.87` and `dsb sy`. D7 stage 2
(`:360-364`) is unaffected, as A1.2 argues at `:818-822`.

### BLOCKING

**V-1 — The review's appendices are located on the wrong tree**
(`docs/adr/0056-audio-dma-delivery.md:712-716`).
- The heading "(on branch `release/r0454-audio-dma-delivery` at `2ff51412`
  only, not on `main`)" governs all three bullets.
- The third bullet, "the review's reproduction (its Appendices A and B)",
  lives only on `main`.
- **Repair:** move it out of the branch-only list as its own line:
  "Attempt 1's reproduction, its Appendices A and B
  (`releases/R0454_Audio_DMA_Delivery/docs/gate2_review_a1_attempt1.md`,
  on `main`)."

### MINOR (recommended in the same edit; not conditions)

- **v-1** (`:715`). The locator resolves only relative to the release. That
  is the ADR's own convention (`:25-30`), but its sibling bullet at `:714`
  is repo-root. It is pre-existing from revision 1.
  **Repair:** `releases/R0454_Audio_DMA_Delivery/tests/host/test_pwm_dma_chain.c`.
- **v-2** (`:803`). "Late-entry path: up to one segment later" is off by one
  call interval: the late path adds up to one segment and one call interval
  to the ratified rule's nominal three laps from the link. The exact bound
  at `:799-800` is right.
  **Repair:** "up to one segment plus one call interval later".
- **v-3** (`:893-898`). The text inherits attempt 1's m-1 imprecision and
  sharpens it with "whenever".
  - (b) also needs one call after its threshold, so its worst case is
    ≈ 5.5 ms + G.
  - On a late entry near the start of `C_tail`, A1.2's worst case
    (≈ 4.6 ms + 3L + 2G) is not faster than (b)'s.

  **Repair:** "(b): ≈ 5.5 ms plus one call interval from the link, on every
  path. A1.2: three laps plus two call intervals from the later of link and
  entry. It is faster when calls are frequent, except on a late entry near
  `C_tail`'s start, where the two are within one call interval."
- **v-4** (`:882`). "A1's diff (idle in steady state)" is not quite true:
  the diff's `seen[th] = 0` runs at every append.
  **Repair:** "(one store per append; the new watchdog branch is idle in
  steady state)".
- **v-5** (`:396-400`). The ratified margin rationale ("for the clean's
  latency and call sampling") is superseded by A1.2 `:768-777`, but the
  annotation names only the origin.
  **Repair:** append "The third lap's purpose is restated in A1.2."

## 4. Francesco's decision

None yet. Once V-1 is repaired and a one-line check confirms it, A1
revision 2 is ready for ratification. Attempt 1 §7 still describes it: what
ratification buys, what it costs, and the prepared session run under the
pre-declared rule.
