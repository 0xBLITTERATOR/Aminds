# ADR-0026 Amendment A1 — Gate 2 attempt 4, the review as returned

Blind review by the `gate-architecture-review` subagent, **Opus 5 at Max
effort** (the agent's frontmatter default; the Machine Timing design-phase Fable
override is closed and the active milestone is Platform Input, so the Gate Model
Policy's ordinary rules apply — **no substitution to record**).

Run against commit **`e099efc5`**, clean tree, **revision 4**. Nothing in the
repository was modified; the reviewer's re-derivations ran in the session
scratchpad.

Reproduced as returned. The session's verification and the repairs are in
`gate2_attempt4_disposition.md`.

---

# VERDICT: PASS WITH CONDITIONS — no blockers. Five conditions, three of them inside the text Francesco ratifies.

I am breaking the three-attempt FAIL streak deliberately and on stated grounds,
not from fatigue. **Revision 4 repairs both of attempt 3's blockers and all six
conditions at their named destinations.** What remains is condition-grade under
the calibration the three prior reviews themselves established — and I say below
exactly why each remaining finding is a condition and not a blocker, so the
judgement can be checked rather than taken.

## The rule, re-derived from scratch a fourth time

I transcribed `bpl_ddf_window` (`src/machine/am_chipset.c:3956-3987`) and A1.2's
adopted sentence independently and swept both. I reproduce every headline figure:
**552** differing windows on the masked grid, **11,040** raw, **0 lores, 0
differing by other than +1 word, 0 with clamped span ≢ 4 mod 8**; all seven AHRM
cases reproduce (20/40/25/49/21/41, and `$3C/$D0` 39 → **40**); the three CC-15
inverted cases read **0 under both rules**. The rule stands.

## B3-1's repair — verified by my own enumeration, and it is exhaustive

I enumerated every legal hires window on the masked-clamped grid, comparing the
model against a literal emulator reading (round the stop up to the 8-CCK grid
anchored at the masked-clamped start; the last block runs a full fetch unit; no
`$D8` guard, no half-block):

| class | my count | mechanism | delta |
|---|---|---|---|
| rounded stop **lands on** `$D8` (⇔ masked start ≡ 0 mod 8, stop ∈ {`$D4`,`$D8`}) | **49** | F-BP9's half-block, untouched | **1 word** |
| rounding **suppressed** by the guard (⇔ stop = `$D8`, masked start ≢ 0 mod 8) | **24** | the amendment's own guard | **2 words** |
| anything else | **0** | — | — |

Counts, mechanisms and sizes all confirm. **There is no third divergence class
among valid windows, in either mode** — lores diverges nowhere. It landed in all
three required places: A1.3.6's table (`docs/adr/0026-bitplane-dma.md:843-846`),
both I-8 Register rows (`:980`, `:981`), **and A1.8(4)** (`:1011-1023`) — the
place attempt 3 found it missing.

## B3-2's repair — the three named items are corrected

At `PLATFORM_INPUT_MILESTONE_STATE.md:55`: NF-1's four arguments are now
dispositioned individually with the second conceded as a not-removable tension
folded into I-8; the cost reads `min(BPU, 4)`, +2 at BPU 2, not a flat 4; the
blast radius lists all five `test_bitplane_dma.c` sites plus the owed hires
inverted case. All three verified in place.

## Architecture — confirmed, not re-litigated

**Genuinely new:** nothing architectural. One arithmetic clause in one static
function. What is new is a *class of interpretation* — setting aside a
primary-source relation on a window class that source never prints.
**Boundaries:** §14.2 untouched (change confined to the machine layer);
§14.3/§14.4 untouched, and correctly — A1.6(F) refuses to treat a *fetch*
quantity as a Platform Output convention, the right side of Francesco's own
convention rule; §15.6 no field added; §16.2 unchanged; §16.3 the one moving
coupling stays single-spelled — I verified `bpl_ddf_window` has exactly two
callers, `am_chipset.c:4097` and `:9562`. §7.3 correctly ordered, Historical
Fidelity deciding. §24.2 correctly invoked; the Manifest text
(`Aminds_Development_Manifest_v1.3.md:2447-2452`) does require exactly this. **No
new ADR** — §7.5 attaches ADRs to *significant architectural decisions*; nothing
architectural moves, and the decision belongs inside the Decision that owns the
DDF→colour-clock mapping. For the count: **64 ADRs, no new one; one amendment to
ADR-0026.** Nothing sends the release backward to Gate 0 or Gate 1, and **Gate 3
needs no further model escalation.**

---

## Blockers

**None.** Stated plainly, as asked: the rule, the arithmetic, the sources, the
architecture, the ratification text A1.8, both I-8 Register rows and the committed
checker output are all correct. Every remaining finding below is localized text
with an exact prescribed fix.

## Conditions

**C4-1 — A1.3.6's class-1 gloss is a false universal, and it contradicts the row
directly beneath it.** `docs/adr/0026-bitplane-dma.md:845` describes the 49
windows as *"every `$xx/$D4` and `$xx/$D8` pair on the grid"*. Enumerated: there
are **97** such pairs, of which only **49** are class 1; **24** are class 2 — the
*other* row — and **24** do not diverge at all. Counterexamples: hires `$1C/$D4`
(model 48, emulator 48, no divergence) and hires **`$3C/$D8`** (class 2, two
words) — which is the very window the next row names as its own example. The
correct gloss is the operative clause already in the row: masked start ≡ 0 mod 8
with stop `$D4` or `$D8`. *Why not blocking:* the defining clause, the count (49),
the mechanism and the size are all correct, and the two destinations that carry
weight — I-8's Register rows and A1.8(4) — carry the correct form. Also fold in
the stale lead-in at `:832`, *"it is a CLASS, not one pair"* (singular), left over
from revision 3.

**C4-2 — A1.8(5) puts a retracted claim into the list of things Francesco is
asked to ratify.** `:1024-1025`: *"**The superseded wording, kept for the
record**: revision 3 said only that both pinned emulators contradict the AHRM at
the `$18/$D8` clamp…"*. A1.8 is the ratification list; item 5 is a change-log
entry, and it restates the single-pair claim B3-1 declared defective one item
after item 4 corrects it. It belongs in the revision-4 change-log table, not in
A1.8. *(Numbering itself is now consistent: 1–6, no gaps or duplicates, and the
cross-references to A1.8(3) at `:518` and A1.8(4) at `:575` both still resolve.)*

**C4-3 — A1.3.1's blockquote swallows the amendment's own corpus-count
sentence.** `:696-698`: the quote's last line ends *"…**The conclusion holds.**
Sixteen nodes mention DDFSTRT/DDFSTOP and"*, and the continuation *"thirty-two
mention data fetch; all are read or title-dispositioned…"* carries no `>`. Under
CommonMark lazy continuation the whole sentence renders **inside** the §6.4
correction note, so the amendment's completeness claim — main text in revision 3 —
now reads as part of a retraction note. This is new in revision 4 and is the m2-1
class of defect the revision was written to catch.

**C4-4 — two adjudicated findings survive in the live register, which makes the
"clean matrix" claim false.** `PLATFORM_INPUT_MILESTONE_STATE.md:55`, both in the
present-tense findings portion of the row:

- *"**The AHRM never prints the pair `$3C/$D0`** (corpus sweep: zero nodes contain
  both)"* — this is **C-4 / C3-4's discredited spelling offered as the evidence**
  for the load-bearing claim. It is the only live occurrence of that phrasing
  anywhere in the five artifacts (the ADR and the Gate 0 record both now carry the
  corrected `\$0*3C`/`\$0*D0` sweep and its three matching nodes). *Disclosure,
  per §6.4:* the 746-node AHRM cache is a session cache and is not on this
  filesystem — I could not re-run the sweep myself, and I say so rather than imply
  I did. The finding rests on the project's own adjudicated record (attempt 1 C-4
  and attempt 3 C3-4 each re-ran it and found three matching nodes) and on the
  internal contradiction: the ADR and the Gate 0 record both state that node0072
  pairs `$38/$D0` with `$3C/$D4`, so node0072 contains both values in the manual's
  own spelling.
- *"**dissent recorded** — read literally both give 50 at `$18/$D8`, where the
  primary governs and the model already gives 49"* — **C2-2 / C3-1's single-pair
  confinement**, the exact phrasing C3-1 blocked on in the Gate 0 record, still
  live here in the release's own findings. The row states the two classes later,
  when narrating attempt 3, but the findings paragraph does not.

*Why this is a condition and not a repeat of B3-2:* attempt 3's B3-2 blocked on
the aggregate of three claims of **blocker lineage** (B-1's denial, B-3's
incomplete radius). These two are of **condition lineage** — C-4 and C2-2 were
conditions at attempt 1 and 2, and C3-1/C3-4 were conditions at attempt 3. But the
session's own adopted standard governs: attempt 3 ruled *"this is not frozen
history the row is entitled to keep"* about the same position in the same row, and
the session repaired those three in place. These two are equally owed, and they
must be discharged before I-8 dissent A/B are transcribed into that file —
otherwise the row and the Register section will contradict each other. **The
disposition's claim of "fourteen adjudicated phrasings, zero live occurrences
across the five artifacts" is not true as it stands.**

**C4-5 — m3-3 reached the ADR and not its twin.**
`releases/R0465_Guest_Raster_Shear/docs/research_gate0.md:386` still gives
`ddf_end` as `:288-296`; ground truth is `tests/machine/test_bitplane_dma.c:288-297`.
The ADR is correct at `:923`. One round after the method was changed specifically
to stop findings landing in one artifact and not the other, this one did it again
— which is why I raise a line number to condition level.

## Minors

- **m4-1** — `PLATFORM_INPUT_MILESTONE_STATE.md:55` gives `ddf_units` as
  `:270-286`; the function ends at `:285` (`:286` is blank). The ADR (`:920`) and
  the Gate 0 record (`:383`) both say `:270-285`.
- **m4-2** — the two-class table says it is *"Enumerated over every legal hires
  window"*, which is true of **valid** windows. There is a third place a literal
  WinUAE reading diverges — the inverted window, where `:1976`'s weird-case branch
  substitutes `hard_ddf_stop` instead of claiming nothing. It is disclosed
  honestly in the `:1976` bullet (`:808-812`) and in the Gate 0 record (`:262`),
  but it is not in the table and not quantified. One clause in the table would
  close the gap.

---

## What revision 4 got right — verified here, not inherited

- **The committed checker is honest and regenerated, not hand-edited.** I rebuilt
  `releases/R0465_Guest_Raster_Shear/docs/analysis/ddf_rule_check.c` with
  `cc -O2 -Wall` and diffed: the committed `ddf_rule_check_result.txt` is
  **byte-identical** to what the committed `.c` produces. **No figure changed** —
  20/40/25/49/21/39→40/41 and 552 are all as before; only the two labels moved,
  and they are now correct (node0089 prints the register, count DERIVED; node008C
  neither register nor count).
- **The equivalence script reproduces exactly**: I ran
  `rule_equivalence_full_range.py` and its output is byte-identical to the
  committed `.txt` — 0 divergences between the three proposed spellings, 11,040
  raw differing windows, 0 lores, 0 not +1, 0 span ≢ 4 mod 8, three CC-15 cases
  0/0.
- **C3-1 … C3-6 all applied at their destinations**: the Gate 0 record carries the
  two-class dissent table (`:289-302`), the relabelled printed/derived table
  (`:333-334`), the owed **hires** inverted case with CC-15's own row untouched
  (`:393-394`), and the overlap-not-nest correction for Family A (`:127`, `:139` —
  the 13 shared + 18 listed + node0081 = 32 arithmetic is coherent). The ADR
  carries the corrected sweep (`:686-698`), `:1976`'s `start > stop` branch and
  `:1983`'s placement inside `estimate_last_fetch_cycle` (`:795-812`).
- **m3-1 and m3-2 applied**: the formula qualifies both registers as
  masked-clamped (`:638`); the release document's em-dash clause is closed
  (`R0465_Guest_Raster_Shear.md:67`).
- **Revision 4 introduced no new defect in the rule and none in the arithmetic.**
  The three new defects it did introduce (C4-1, C4-2, C4-3) are all in prose or
  formatting, and all three are in A1.3.6 and A1.8 — the sections attempt 3 asked
  to be hunted, which is where I found them.

## Is a further blind attempt warranted?

**No.** I recommend against a fifth. The rule has now been independently confirmed
four times by four blind reviewers; the architecture has been confirmed four
times; A1.8 — the text Francesco actually ratifies — is correct and complete for
the first time. Every remaining finding has an exact prescribed repair and none
requires judgement a reviewer must supply. A fifth blind pass would re-derive 552
and 11,040 a fifth time to check four sentences and two line numbers.

My recommendation: **the session applies C4-1 through C4-5 and m4-1/m4-2, verifies
each at its destination, and carries the amendment to Francesco for
ratification.** C4-1, C4-2 and C4-3 sit inside the text he ratifies and should be
discharged before he reads it; C4-4 and C4-5 are live-artifact hygiene and may
travel with the ratification, provided C4-4 is discharged before I-8 dissent A/B
are transcribed into the register.

---

*Presented as a recommendation for Francesco's approval, not as a completed
gate-pass. I may propose and analyze; I may not approve this release past Gate 2.
Final authority over architecture, ADR ratification and release approval rests
with him (Manifest, Human and AI Collaboration; Roadmap §3).*
