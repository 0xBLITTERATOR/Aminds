# ADR-0026 Amendment A1 — Gate 2 attempt 4, disposition

**Review:** blind, `gate-architecture-review` on Opus 5 at Max effort, against
commit `e099efc5`, on **revision 4**. Verdict **PASS WITH CONDITIONS — no
blockers**. Five conditions, two minors. Reproduced verbatim in
`gate2_review_attempt4.md`.

**Every finding was verified by the orchestrating session before being applied.
All seven were valid. None was rejected.** They are applied as **revision 5**.

---

## What the reviewer established, and how

It did not inherit the three prior confirmations. It re-derived the rule **a
fourth time from scratch**, transcribing `bpl_ddf_window` and A1.2's sentence
itself, and reproduced every figure: 552 differing masked windows, 11,040 raw,
0 lores, 0 by other than +1 word, 0 with clamped span ≢ 4 mod 8, all seven AHRM
cases, the three CC-15 inverted cases 0 under both rules.

It then did three things no prior attempt had:

- **enumerated both dissent classes itself** and confirmed the counts (49 / 24),
  the mechanisms and the sizes, and that **no third divergence class exists among
  valid windows in either mode**;
- **rebuilt the committed checker** with `cc -O2 -Wall` and diffed: the committed
  `ddf_rule_check_result.txt` is **byte-identical** to what the committed `.c`
  produces, so it was regenerated and not hand-edited, and **no figure changed** —
  only the two labels moved, correctly;
- **re-ran `rule_equivalence_full_range.py`** to a byte-identical output.

It also states, on the streak: *"I am breaking the three-attempt FAIL streak
deliberately and on stated grounds, not from fatigue"*, and gives its reasons for
each remaining finding being condition-grade so the judgement can be checked.

## Conditions

| id | session's verification | disposition |
|---|---|---|
| **C4-1** | **Confirmed by enumeration.** Of the **97** valid `$xx/$D4`/`$xx/$D8` pairs, **49** are class 1, **24** are class 2 and **24 do not diverge at all** — `$1C/$D4` reads model 48, emulator 48. The gloss also contradicted the row directly beneath it, which names `$3C/$D8` as its own example while the gloss claims that window for class 1 | **Applied**: the gloss is now the operative clause — **masked start ≡ 0 mod 8** with stop `$D4` or `$D8` — with the 97/49/24/24 breakdown and the counterexample in place, and the stale singular lead-in corrected |
| **C4-2** | **Confirmed**: A1.8(5) was a change-log entry sitting inside the ratification list, restating the single-pair claim one item after item 4 corrects it | **Applied**: removed from A1.8; the history is in the revision-5 change-log table. A1.8 is now **1–5, no gaps or duplicates**, and both cross-references (A1.8(3) at `:518`, A1.8(4) at `:575`) still resolve — verified |
| **C4-3** | **Confirmed** by reading the raw bytes: the continuation line carries no `>`, so under CommonMark lazy continuation the amendment's own corpus-count sentence renders **inside** the §6.4 retraction note | **Applied**: the sentence is returned to the main text, and gains the overlap-not-nest qualifier the Gate 0 record already carries |
| **C4-4** | **Confirmed, and it makes the revision-4 disposition's "clean matrix" claim untrue as it stood.** Both survived in the register's present-tense findings: the discredited `$3C`/`$D0` sweep offered as the evidence, and the single-pair dissent | **Applied**: the sweep is restated in the manual's own zero-padded spelling with its three matching nodes and the reason the first was structurally incapable; the dissent is stated in its **two classes**. Discharged **before** I-8 dissent A/B are transcribed into that file, as the reviewer required |
| **C4-5** | **Confirmed**: `ddf_end` is `:288-297` (the function ends at `:297`), and the Gate 0 record said `:288-296` while the ADR was correct. One round after the method changed to stop exactly this | **Applied** |

## Minors

| id | disposition |
|---|---|
| **m4-1** | **Applied**: `ddf_units` is `:270-285` (`:286` is blank); the register said `:270-286` while the ADR and the Gate 0 record were already right |
| **m4-2** | **Applied**: the third divergence — on the **inverted** window, where WinUAE's `start > stop` branch substitutes `hard_ddf_stop` while CC-15 claims nothing — is now named in the two-class table, unquantified and with its reason stated: CC-15 is a convention this amendment does not touch, and the emulator reading is hypothesis-grade |

## The reviewer's recommendation, adopted

> **No.** I recommend against a fifth [blind attempt]. The rule has now been
> independently confirmed four times by four blind reviewers; the architecture has
> been confirmed four times; A1.8 — the text Francesco actually ratifies — is
> correct and complete for the first time. … A fifth blind pass would re-derive
> 552 and 11,040 a fifth time to check four sentences and two line numbers.

Its prescribed sequence is followed exactly: the session applied C4-1 through
C4-5 and m4-1/m4-2, verified each at its destination, and **carries the amendment
to Francesco for ratification**. C4-1, C4-2 and C4-3 sat inside the text he
ratifies and are discharged before he reads it; C4-4 is discharged before the
I-8 rows reach the register.

## What the four attempts cost, and what they bought

Four blind Gate 2 attempts over five revisions. **The rule never moved** — it was
confirmed independently four times, each reviewer re-deriving it rather than
inheriting. What failed, three times, was the documentation, and each round taught
a sharper lesson about why:

1. **attempt 1** — claims written furthest from the artifact that must satisfy
   them;
2. **attempt 2** — claims repaired in one artifact and not in its twin;
3. **attempt 3** — a *phrase* sweep cannot find a *finding* restated in different
   words;
4. **attempt 4** — and even a finding-list pass leaves residue where a finding is
   embedded in a narrative sentence rather than a claim (C4-4 in the register's
   findings paragraph).

Recorded because this project records how it got somewhere, not only where it
arrived.
