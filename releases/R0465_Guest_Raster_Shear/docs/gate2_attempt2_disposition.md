# ADR-0026 Amendment A1 — Gate 2 attempt 2, disposition of every finding

**Review:** blind, `gate-architecture-review` on Opus 5 at Max effort, against
commit `3382906b`, on **revision 2**. Verdict **FAIL**: two blockers, six
conditions, five minors. Reproduced verbatim in `gate2_review_attempt2.md`.

**Every finding was verified by the orchestrating session against the sources and
the code before being accepted. All eight were valid. None was rejected.**

**What the reviewer confirmed for the second time, independently:** it ran the
committed equivalence checker itself and reproduced its output; it verified
`today()` is a faithful transcription of `bpl_ddf_window` line for line and that
`rounding()` really transcribes A1.2's sentence rather than the intended
arithmetic; it re-derived the 552 masked-grid figure; it verified every AHRM node
in the cache and every new WinUAE anchor in the pinned commit; and it swept for a
**sixth** test site and found none — checking `test_sprite_dma.c`,
`test_denise_playfield.c`, `test_denise_quiescence.c`, `test_blitter.c`,
`test_copper.c` and `test_audio_dma.c`, all of whose DDF windows are lores or
have span ≡ 0 mod 8 and are therefore immune.

It also recorded, in the amendment's favour, that **revision 2 introduced no new
defect in the rule and none in the ADR's arithmetic**.

---

## The one cause behind both blockers

Revision 2 applied each repair **where attempt 1 pointed — the ADR — and not
where the same claim also lived**. Attempt 1 had named the destination
explicitly: *"two repairs must reach the Gate 0 record and not only the ADR (C-4,
C-5, and B-1's disclosure)"*. C-4 and C-5 landed there; **B-1's and B-2's did
not**, and both blocked again.

The reviewer's own diagnosis is worth keeping: the failure mode has narrowed from
*"claims written furthest from the artifact that must satisfy them"* to *"claims
repaired in one artifact and not in its twin"*, and the condition pass should be
**driven by a repository sweep of each corrected phrase**, not by the reviewer's
file list.

**Revision 3 does exactly that.** Final sweep, main tree, excluding the Gate 2
review and disposition files (which are history and are never altered): **zero
residues** of `all six printed`, `per-plane loop`, `sweep of \`src/hal/\`` and
`arrived at independently`.

---

## Blockers

| id | finding | session's verification | disposition |
|---|---|---|---|
| **B2-1** (§6.4) | `research_gate0.md:221-226` still carries the three WinUAE anchors — `:9310-9350`, `:9455-9490`, "the summary formula at `:10437`" — into the pinned `975a167c` | **Confirmed by reading the file.** The paragraph was verbatim unrevised. Line 10437 of `975a167c` is empty; the anchors belong to `d9a702b5`, where `:10437` computes `l->bpllen` | **Repaired by re-anchoring the Gate 0 record** with the same §6.4 correction note the ADR carries, plus the placement note (`:1983` sits inside `estimate_last_fetch_cycle`, WinUAE's estimator, not its authoritative `ddf_stopping` stop path) and the `:1976` branch described as the `start > stop` "weird case handling" — where WinUAE falls back to `hard_ddf_stop` rather than claiming nothing, unlike CC-15 |
| **B2-2** (B-iv) | `research_gate0.md:198-206` still carries the B-1 misstatement verbatim, and is self-contradictory: says four arguments survive, lists three | **Confirmed.** The paragraph defended **DDFSTRT's** H3 where NF-1 raised **DDFSTOP's**, and the count was wrong | **Repaired**: the Family B section now carries A1.3.5's full argument — the tension stated, shown not removable, the narrowing named, folded into I-8 — and says which of NF-1's arguments survive (third and fourth) and which is contradicted (first) |

## Conditions

| id | session's verification | disposition |
|---|---|---|
| **C2-1** | **Confirmed by arithmetic.** A1.2 wrote bare `DDFSTRT` in the formula while the prose said "masked-clamped"; the two readings diverge, and hires `$04/$1C` gives **4** clamped against **3** literal | **Applied**: the formula now reads **masked-clamped DDFSTRT** in both occurrences |
| **C2-2** | **Confirmed by computing WinUAE's literal rule**: 50 at `$18/$D8`, **42 at `$38/$D4`**, 40 at `$3C/$D0`, against the model's 49 / 41 / 40 | **Applied**: A1.3.6 and I-8's dissent row now state the **class** — every window whose rounded stop lands on the `$D8` clamp — and note that `$38/$D4` is the case A1.3.5 leans on, which is why the understatement mattered |
| **C2-3** | **Confirmed by sweep**: the phrase survived in A1.4, `research_gate0.md`, the release document and the live register | **Applied in all four**: "all six AHRM figures — four printed, two derived" |
| **C2-4** | **Confirmed.** `test_bitplane_dma.c:1456-1466` uses `default_setup`, which sets `hires = 0` (`:385`); the CC-15 case is lores, where the rounding is a provable no-op | **Applied**: A1.5's blast radius names a **new hires inverted-window case** as owed to Gate 1 and Gate 3. The inverted window is the one hazard this amendment creates, and it will not ship without a guard |
| **C2-5** | **Confirmed on the code.** There is no per-plane loop: `bpl_tick` computes ONE cell and ONE plane per colour clock (`am_chipset.c:4101-4105`); the per-plane loop in that function is the *modulo* loop at `:4204-4223`. The figure `min(BPU,4)` is right | **Applied in three artifacts**: the reason is the cell table `k_bpl_cell_plane_hires[4] = {4,2,3,1}` (`:3872`), each cell claimed iff `plane <= bpu` |
| **C2-6** | **Confirmed.** The measured guests are `tests/execution/busy.c:191-192` and `busy_real.c:182-183`, not `src/hal/`. The conclusion holds — both program `$38/$D0`, span 152 ≡ 0 mod 8, and `busy_real.c:186` sets `BPLCON0 = $1200` with no HIRES bit | **Applied in both artifacts**, naming the guests. Recorded: this was **the same class of defect as C-4, in the round that corrected C-4** |

## Minors

| id | disposition |
|---|---|
| **m2-1** | **Applied**: the blank line detaching I-8's narrowing row from the Register table is removed, so the row transcribes as a row — which was C-7's whole point |
| **m2-2** | **Applied**: "(A1.4)" → "(A1.7)" |
| **m2-3** | **Applied**: "Four places move together" → "**Five**" |
| **m2-4** | **Applied**: `:1976` is now described as the `start > stop` branch (WinUAE's *"weird case handling"*), and the expression is not called "the same" |
| **m2-5** | **Applied**: "arrived at independently" → "reached by another route", everywhere, with `:1983`'s placement inside the estimator stated. The reviewer's point stands: independence of the session's own process is not something a reader can verify, and A1 elsewhere rightly refuses to presume independence between the two emulators |

## The reviewer's note carried into A1.7

Already applied in revision 2 and retained: the `$D8` guard is what keeps
Decision 2's "`$DB` bound" true — without it the window would reach `$E0` and a
ratified property would silently become false.

## The session's own errors this round, recorded

Both blockers and four of the six conditions are defects in artifacts the session
wrote. Two of them — C2-5's false mechanism and C2-6's wrong sweep target — are
the *same shape* as findings the same round was repairing. The lesson recorded
for the next condition pass: **repair by sweeping the repository for the
corrected phrase, never by walking the reviewer's file list.**
