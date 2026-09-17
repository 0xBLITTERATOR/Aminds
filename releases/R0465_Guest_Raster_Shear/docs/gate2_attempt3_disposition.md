# ADR-0026 Amendment A1 — Gate 2 attempt 3, disposition of every finding

**Review:** blind, `gate-architecture-review` on Opus 5 at Max effort, against
commit `db7636ec`, on **revision 3**. Verdict **FAIL**: two blockers, six
conditions, three minors. Reproduced verbatim in `gate2_review_attempt3.md`.

**Every finding was verified by the orchestrating session before being accepted.
All eleven were valid. None was rejected.**

**The rule was confirmed for the third time, by a third blind reviewer, from
scratch.** It transcribed `bpl_ddf_window` and A1.2's sentence independently and
reproduced every headline figure — 552 differing masked windows, 11,040 raw, 0
lores, 0 differing by other than +1 word, 0 with clamped span ≢ 4 mod 8, the three
CC-15 inverted cases reading 0 under both rules — and verified every AHRM figure
directly in the node cache. It also recorded that **revision 3 introduced no new
defect in the rule and none in the ADR's arithmetic**.

---

## The method failed, not only the pass — and that is the finding that matters

Attempt 2's root cause was "repaired in one artifact and not in its twin", and
revision 3 answered it with a **sweep for four literal phrases**. Attempt 3's
verdict on that:

> revision 3 swept for four literal phrases, and **a phrase sweep cannot find a
> finding restated in different words**. Every condition above is a place where
> the *finding* survived because the *phrase* differed — "keeps all four of
> NF-1's supporting arguments" instead of "per-plane loop", "(printed)" in a
> table instead of "all six printed". The next pass should be driven by the
> **finding list** across a fixed artifact set … with each of the seventeen
> adjudicated findings ticked off in each of the five, rather than by a grep of
> corrected strings.

**Revision 4 adopts that.** The five artifacts are the ADR, the Gate 0 record,
the release document, the live register, and the committed checker output; every
adjudicated finding is checked in each. The matrix is in this session's record and
its final state is clean: **fourteen adjudicated phrasings, zero live occurrences
in any of the five.** The residual matches are all legitimate — §6.4 correction
notes that quote a retracted anchor in order to retract it, and changelog rows
that describe a repaired finding.

**The first thing the new method caught was the session's own:** revision 3's
sweep-and-replace had broken a sentence in A1.3.6 —
*"The round-up itself: which is this amendment's own rule reached by another
route"* — which is precisely the defect attempt 3 asked to be hunted, and which no
phrase sweep would ever have found.

---

## Blockers

| id | finding | session's verification | disposition |
|---|---|---|---|
| **B3-1** | the dissent is stated as one class, with the wrong mechanism and the wrong size; and **A1.8(4) — the text Francesco ratifies — was never repaired at all**, still carrying the single-pair version C2-2 rejected | **Confirmed, and the reviewer understated it.** Enumerating every legal hires window with the ADR's own arithmetic: **49** windows where the rounded stop *lands on* `$D8` — F-BP9's clause, **untouched** by the amendment — diverge by **1 word** (`$18/$D8` 49 vs 50, scroll `$38/$D4` 41 vs 42); and **24** windows where the rounding is *suppressed* because it would pass `$D8` — **this amendment's own guard** — diverge by **2 words**, among them **`$3C/$D8`**, Kickstart's own DDFSTRT against the hardware-limit stop | **Repaired in all three places**: A1.3.6 and I-8's Register rows now carry both classes as a table with counts, mechanisms and sizes, and **A1.8(4) states them to Francesco**, with the superseded wording kept beneath as point 5. The second class is declared **new with this amendment** and as the price of the `$D8` guard that keeps Decision 2's `$DB` bound true |
| **B3-2** | the **live register** still asserts three findings both prior Gates adjudicated false — B-1's denial of the node0092 tension, C-2's flat "4 more claimed CCK per line", B-3's one-line blast radius — **in a row revision 3 itself edited** | **Confirmed**, including the aggravation: `git diff 3382906b..db7636ec` shows the row was edited in revision 3, applying C2-3 and C2-5 **in the same paragraph** and leaving these three standing | **All three corrected**: NF-1's four arguments dispositioned individually with the second conceded as a not-removable tension folded into I-8; the cost as **`min(BPU, 4)`**, +2 at BPU 2; the radius listing all five test sites plus the owed hires inverted case |

## Conditions

| id | session's verification | disposition |
|---|---|---|
| **C3-1** | **Confirmed**: `research_gate0.md` still read "both emulators give **50** at hires `$18/$D8`" — no 42, no class | **Applied**: the record now carries both classes as a table, with the second marked new with this amendment |
| **C3-2** | **Confirmed**: the record's table labelled **all six** figures "(printed)", and the committed `ddf_rule_check_result.txt` printed the same two mislabels | **Applied in both**: node0089 prints the register and no count; node008C prints neither register nor number. `ddf_rule_check.c`'s strings were corrected and **its output regenerated from the rebuilt binary**, not hand-edited |
| **C3-3** | **Confirmed**: `research_gate0.md:383` said "CC-15 (inverted window) is unrelated and untouched", directly contradicting A1.5's new row — two live artifacts giving Gate 3 opposite instructions | **Applied**: the record now names the owed **hires** inverted case, describes the existing case as lores (`default_setup` sets `hires = 0`, `:385`), and says CC-15's own Register row is untouched because the convention is unchanged and only its coverage grows |
| **C3-4** | **Confirmed**: the ADR still rested "the AHRM never prints the discriminating pair" on the sweep for `$3C`/`$D0` — the spelling C-4 showed cannot match the AHRM's own `$003C`/`$00D0` | **Applied**: the corrected sweep is now in the ADR too, with its three matching nodes (node0072, node0085, node02D1) and their dispositions. The conclusion is unchanged and now rests on a sweep capable of refuting it |
| **C3-5** | **Confirmed**: the change log claimed m2-4 and m2-5 applied, but `:1976` still read "the same expression on the wrapped-window branch" and `estimate_last_fetch_cycle` appeared nowhere in the ADR. Both had landed in the Gate 0 record only — **the mirror image of attempt 2's root cause** | **Applied**: `:1976` is the `start > stop` branch under WinUAE's own *"weird case handling"*, which replaces `stop` with `hard_ddf_stop` rather than claiming nothing — **where WinUAE and CC-15 disagree** — with its operand `stop`, not `fetch_cycle_at_stop`; and `:1983`'s placement inside `estimate_last_fetch_cycle` (`:1919`, second copy `:2093`), WinUAE's estimator rather than its authoritative `ddf_stopping` path, is stated |
| **C3-6** | **Confirmed**: the record said "16 nodes" and listed 17 — node0081 matches only *data fetch* — and said "32" and listed 34, while three DDF nodes are absent from the data-fetch set | **Applied**: the headline counts are the matcher's and re-verified; the prose now states that the two sets **overlap rather than nest**, and names which nodes sit in one and not the other |

## Minors

| id | disposition |
|---|---|
| **m3-1** | **Applied**: the formula now qualifies **both** registers as masked-clamped. Under a raw-DDFSTOP reading 876 masked windows would differ, so the symmetry is worth two words in the sentence Gate 3 implements |
| **m3-2** | **Applied**: the unclosed em-dash clause in the release document is closed |
| **m3-3** | **Applied**: `ddf_end` is `:288-297` |

## The session's own error this round, recorded

Revision 3's sweep-and-replace **broke a sentence in A1.3.6** while repairing
m2-5, leaving *"The round-up itself: which is this amendment's own rule reached by
another route"*. It was found by the finding-list pass, not by any sweep, and it
is the concrete evidence that the method change was necessary rather than
cosmetic.
