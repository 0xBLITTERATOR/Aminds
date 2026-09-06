# R0439 — Gate 2 Architecture Review (blind, attempt 2)

- **Model:** Opus 5 (`claude-opus-5`), invoked through the
  `gate-architecture-review` subagent, whose frontmatter carries
  `model: opus`. This is the rule-13 escalation the release document
  decided at Gate 0 ("Opus for Gates 2 and 3, as R0433"), recorded here
  under rule 14. **The Machine Timing design-phase override does NOT
  apply** — that milestone and its phase closed 2026-08-24 (`CLAUDE.md`,
  the retained section); this Gate runs on the frontmatter default. No
  `model: fable` invocation was attempted for this Gate and no fallback
  was observed, so nothing further is owed under rule 14's
  no-silent-escalation clause.
- **Date:** 2026-09-06.
- **Kind:** blind — attempt 2, after attempt 1 FAILed (3 blocking, 9
  conditions, 10 minor; no design fault). The Denise owner's review of
  an amendment to a ratified ADR (ADR-0042 D3'), per ADR-0042's own
  "Design owner" clause and the Concurrent Release Protocol's "Gate
  ordering for new-architecture ADRs".
- **Under review:** `docs/adr/0042-denise-quiescence-gate.md` (the five
  amended parts only — verified by `git diff 847beb7`: the header
  bullet, D2's DIWSTRT/DIWSTOP row, D3's sentence, D3', the R0439
  addendum to D5; **no other ratified text changed**);
  `releases/R0439_Denise_Out_Of_Window_Fast_Path/specs/denise_out_of_window_fast_path.md`;
  `.../docs/research_gate0.md`; `.../R0439_Denise_Out_Of_Window_Fast_Path.md`;
  `CUSTOM_CHIPSET_MILESTONE_STATE.md` (the §1 R0439 block, the ledger
  R0439 row, the new F-OW9 row after the E1 row).
- **Method:** the 22 attempt-1 findings audited one by one against the
  amended text, strictly (a finding is RESOLVED only if the requested
  fix is present **and correct**); then a fresh review at the same
  standard. Both AHRM sweeps were **re-executed** over the 746-node
  cache; the two decoded figures' dispositions were re-read; every
  quotation was re-checked against the cached node; every code claim
  against `src/machine/am_chipset.c` at the line; and — because two
  attempt-1 fixes rest on claims about what the model *does* at named
  colour clocks — **two probe programs were built against
  `build/libaminds_machine.a` and run**, so the two decisive statements
  below are measured, not argued.

---

## VERDICT

**FAIL** — 2 blocking, 6 conditions, 6 minor. Of attempt 1's findings
(23 of them, not the 22 its verdict line counted — see the note below):
**16 RESOLVED, 7 PARTIALLY, 0 NOT**.

Neither blocker is a design fault, and nothing here touches ADR-0047 D2
or the shape D3' transcribes: **the equivalence was re-traced against
the code under the predicate as now written and holds exactly**, the
scenario-(x) repair (B-3a) is correct and I verified its decode, and
every remaining Gate-1 statement about *what is computed* is right. The
two blockers are, again, false statements in the Gate 0 and Gate 1
artifacts — and one of them is a defect **attempt 1 itself introduced**:

- **B-1 (new).** The re-attribution of both position-drop mutations to
  scenario (ix), which attempt 1 prescribed, does not work. It reasoned
  from the window geometry alone and never checked the predicate's own
  flags. Measured: on **every** open line of (ix) `den_pf_quiet` is
  **0** at hpos 64 and at hpos 224, so neither the correct nor the
  mutated predicate can fire there and neither mutation has a witness.
  The mutation table would again record "caught by (ix)" for a mutation
  (ix) cannot catch. The repair is exact and I verified the replacement
  witness by measurement.
- **B-2 (new).** The register-name sweep added at C-8 states which
  nodes it re-found, and the enumeration is false against the sweep's
  own output: it says "Nineteen", lists **twenty-three** names, seven
  of which the sweep does not return, and omits three it does.

Both are repairable in the D5 addendum, the spec §2.1 and one line of
the Gate 0 record. **No redesign, no change to what is computed, no
return to Gate 0's scope decision and nothing back to ADR-0047.**

A third review **is** needed, but it should be narrow: the D5
addendum's mutation table and scenario list, spec §2.1, the A-i
paragraph and the six condition edits. Nothing else in this release
needs to be re-read blind.

Presented as a recommendation for Francesco's approval; this review
does not pass the Gate.

---

## TASK 1 — Resolution audit of attempt 1's findings

*A counting note first, since this audit is meant to be checkable:
attempt 1's verdict line says "3 blocking, 9 conditions, 10 minor" =
22, but its body lists **C-1 through C-10** — ten conditions. The real
set is **23** findings, and all 23 are audited below.*

| # | attempt-1 finding | status | evidence |
|---|---|---|---|
| **B-1** | A-v asserts a corpus silence the corpus contradicts | **RESOLVED** | `research_gate0.md:210-224` now states what the sources DO say and quotes node015B verbatim — I re-read the cached node: "For each of the pixel positions on the screen, the color of the highest priority object is displayed. Collisions are detected when two or more objects attempt to overlap in the same pixel position. This will set a bit in the collision data register" ✓ exact; node015A's "keep a moving object within specified on-screen boundaries" ✓ exact (`node015A`: "The second kind of collision is typically used to keep a moving object within specified on-screen boundaries."). Both nodes added to A-ii (`:148-149`) with the C-CX1 inheritance. The B-iv statement is present: "This release **reopens nothing** (B-iv)" (`:222`), and B-iv itself still says "C-CX1 stays as R0429 resolved it" (`:251`). |
| **B-2** | check (16)'s stated count wrong by one; line vs occurrence counting | **RESOLVED** | Spec `:204-209`: "`[^a-zA-Z_]den_in_window\(` occurs exactly **four** times in `model_code` — the definition, the two call expressions of the predicate's single statement, and step 4's per-period call"; ADR `:544-547` says the same four. Occurrence counting is now explicit (spec `:195-199`, "**occurrence counts** (`grep -oE … \| wc -l`), not line counts … taken over **`model_code`**"), and the awk alternation is addressed (`:207-208`, "with `den_in_window` added to the `sed` alternation, so the definition line resolves to its own name"). I verified the mechanism end to end: `cc -fpreprocessed -dD -E` does strip comments (0 hits for a known comment string), the `^#ifdef AM_ENGINE_PROFILE`/`^#endif` awk exclusion does remove `am_ep_den_class` from `model_code`, and today `p >= hstart && p < hstop` occurs exactly once in the stripped file (`am_chipset.c:7718`) with the classifier's copy spelled `p0`/`p1` (`:8026`). One residual, m-4/m-5 below. |
| **B-3** | scenario (x)'s HSTOP off the line; two mutations on the wrong artefact | **PARTIALLY** | **(a) RESOLVED.** DIWSTOP `$1CB0` decodes as the ADR and spec claim: V half `$1C` = 28 with bit 7 clear so V8 = /V7 = 1 → **VSTOP 284**; HSTOP = `$B0` + 256 = **432**, even, and 432 < 454 so the right border exists (22 lores positions ≈ 11 colour clocks, as the spec says). DIWSTRT `$3C70` → VSTART 60, HSTART 112, even. Neither edge splits a colour clock (hpos 56: p0 = 112, p1 = 113 both in; hpos 216: p0 = 432, p1 = 433 both out) ✓. The purpose is restated honestly and the first draft's error is recorded in place (spec `:156-158`). **(b) NOT RESOLVED — and now wrong in a new way.** See **B-1 (new)**: the arithmetic on `p = 2*hpos + (q >= 2)` (`am_chipset.c:7717`) and on the busy guest's `$2C81`/`$2CC1` (`tests/execution/busy.c:175-176`) is correct — hpos 64 is p0 = 128 out / p1 = 129 in, hpos 224 is p0 = 448 in / p1 = 449 out — but at both clocks `den_pf_quiet` is 0 in scenario (ix), so the predicate cannot fire and neither mutation diverges. |
| **C-1** | "spelled ONCE in the file" untrue; check (16) must use check (6)'s exclusion | **RESOLVED** | D3' `:277-285` now reads "spelled ONCE **in the model code**" and names `am_ep_den_class` and check (6)'s recorded test-layer exclusion; spec §1.1's comment `:15-22` says the same; the counts are over `model_code` (spec `:195-199`). (The D5 addendum's own copy still says "in the file" — folded into C-2 below, not counted twice.) |
| **C-2** | check (16) under-specified against the script's idioms | **RESOLVED** | Spec §3 answers all four gaps with the script's own idioms — `grep -A3` for the multi-line assignment (checks (4)/(8) use `-A2`/`-A4`, `:252`, `:347`), the one-line helper body stated, the `sed` alternation for attribution, and `sed -n '/^static void den_tick/,/^}/p'` + `grep -n` for the position test (check (12)'s range, `:418-425`) — and it states why the check exists ("silent, plausible and wrong"), as the header requires. Residuals at m-4/m-5. |
| **C-3** | (xi): list order wrong; hpos `$E0` misidentified as a border clock | **PARTIALLY** | Order **RESOLVED**: spec `:159-166` puts the line-`$20` pair first, inserts the line-`$60` pair between `$50` and `$70`, keeps the wait-forever pair last, and states the reason (COP1LC reload each vertical blank) — matching `tests/execution/busy.c:117-132`. Border clock **RESOLVED**: HSTOP 449 = 224.5 CCK, so hpos `$E2` = 226 is a border clock and `$E0` = 224 is the split clock ✓; and `cop_condition_met` (`am_chipset.c`) masks hpos with `0x00FE`, so a WAIT written `$E2` is satisfied at hpos 226 exactly ✓. The **landing-clock sentence is wrong** → C-4 below. |
| **C-4** | (xii) rests the flag on F-DN17; DMACON unstated; units ambiguous | **PARTIALLY** | Ground **RESOLVED and verified**: `den_load` has exactly two call sites, `am_chipset.c:1466` (the BPL1DAT write case) and `:3766` (bpl_tick's plane-1 landing), and `bpl_tick`'s gate requires `DMAEN|BPLEN` **and** `bpu != 0u && bpu != 7u` — so BPLEN off *and* BPU 0 each shut it, exactly as the spec now says (`:176-181`), and F-DN17 is correctly demoted to a display statement. Units **RESOLVED**: "thirty-two consecutive `den_spr` entries … the buffer is per hires period" ✓ (`den_spr` is indexed by `den_units`, one entry per period). DMACON is now stated — but the value chosen contradicts the same bullet's manual arming → C-3 below. |
| **C-5** | the `den_sprites`/`den_collide` mutation contradicted its own outcome | **RESOLVED** | D5 addendum `:610-615`: "the two calls `den_sprites`/`den_collide` **moved OUT of the else branch** … (one call site each — checks (10) and (12) still pass; no golden fails; the host figure regresses …)" plus the separate row "the two calls **duplicated INTO the fast branch** (two call sites — caught by checks (10) and (12))". Both are true of the script (checks (10) and (12) assert count 1 and attribution `den_tick`, `check_denise_structure.sh:380-395`, `:415-425`) and of the callees (`den_sprites`'s quiet return at `am_chipset.c:6986-6989`; `den_collide`'s `!in_window` return at `:7336-7338`). |
| **C-6** | (ix) defined two ways; audio in one and not the other | **RESOLVED** | ADR `:568-577` and spec `:137-148` now both define (ix) as a **MODE_REGISTER reconstruction**, both name the same registers, and both say "no audio". The harness constraint the condition rested on is real and correctly stated (`test_denise_quiescence.c:604-613`: MODE_PROGRAM records once per scan line). |
| **C-7** | ADR-0037 D8's "lives beside it" clause unaddressed | **RESOLVED** | D3' `:290-302` quotes the clause and justifies the placement (composite test; `vertical_open` passed as an argument so check (6) stays at two; `bpl_tick` does not share it; every existing suite byte-identical). Spec §1.1's comment `:27-33` carries the same. |
| **C-8** | the A-i sweep never swept the registers by name | **PARTIALLY** | The sweep is shown with its command (`:92-95`) and I re-ran it: it returns **37 nodes** ✓ exactly as claimed. All 37 are now dispositioned in A-ii ✓ (I checked each name against the table). The record's **18** new dispositions are right and attempt 1's list of 17 was one short: **node00C8 IS among the 37** and the record disposition it correctly. But the sentence that enumerates the already-dispositioned remainder is false → **B-2 (new)**. |
| **C-9** | Gates 0/1 on Fable is a rule-13 deviation, unlabelled | **RESOLVED** | `research_gate0.md:12-19` and the release document `:15-19` both now say "a rule-13 deviation … recorded under rule 14", with Gate 5's model to be stated when it runs. |
| **C-10** | F-OW9's follow-on has no row in the live register | **RESOLVED** | `CUSTOM_CHIPSET_MILESTONE_STATE.md:680`, immediately after the E1 row, with owner ("the RTF track") and a concrete trigger ("R0439's Gate 4 target `den:border` figure short of the class (5.23% of the busy run) → widen the predicate to `den_spr_quiet && out-of-window`"), cross-referencing F-OW9 and D3'. |
| **m-1** | the dead store `in_window = 0` unexplained | **RESOLVED** | Spec `:84-87`: "in_window is kept as step 4's documented constant, though no kept step reads it (step 6 reads merged/code/present, the hold rgb)" — and that is true of the code (`in_window` and `p` are read nowhere after `:7757`). |
| **m-2** | `static inline` where the file uses plain `static` | **PARTIALLY** | D3' `:277-278` ("a new plain `static` helper (as every local helper in the file is)") and spec `:34,36` ✓ — but the **D5 addendum still says `static inline`** (`:534`). The ADR now contradicts itself on the one fact the release's own structural check will count → C-2 below. |
| **m-3** | the "or once per tick" parenthetical invited a hoist | **RESOLVED** | D3' now reads "*One COLOR00 for the four periods — read per period, inside the loop, as today (C-DN1's timing, kept structurally; nothing is hoisted).*"; F-OW1 `:262-266` says the same and marks F-OW4 as an argument, "not a licence to hoist the read, and this release does not hoist it". |
| **m-4** | golden weight unstated | **RESOLVED** | D5 addendum's "*Artifact weight, stated so Gate 3 is not surprised:*" paragraph; the arithmetic checks (227 × 312 = 70,824 ≈ "~71,000"; 4 × 227 = 908 ✓) and D4's own bound is quoted correctly ("length bound: two PAL frames per scenario", ADR-0042 D4). |
| **m-5** | 5.24 % vs 5.23 % | **PARTIALLY** | The two documents are now attributed ("5.23% as `pmu_profile.md` prints it"; "3.75 + 5.24, ADR-0047's rounding") ✓ — but the bridge between them is a number no document carries and cannot be a rounding of the printed one → C-6 below. |
| **m-6** | three inexact quotations | **RESOLVED** | Checked verbatim against the cache: node00B2 "an object must be within the boundaries of the playfield display window" and "outside the display window, then part or all of the sprite may not appear on the screen" ✓; node00B3 "less than 44 (i.e., above the top of the display window) the top edge of the sprite may not appear on screen" ✓; node0070 "MOVE.W #$2C81,DIWSTRT(a0)" ✓ (the `(a0)` restored). |
| **m-7** | stale bookkeeping (state file, suite header) | **PARTIALLY** | `CUSTOM_CHIPSET_MILESTONE_STATE.md:25` now reads "Gates 0-1 complete, Gate 2 in progress (attempt 1 FAIL applied)" ✓ and the ledger row `:905` carries the same ✓; the suite-header note is in the spec (`:126-128`, "still says 'Twenty-three deterministic scenarios' against the twenty-four on disk, is corrected to twenty-eight in commit 1") ✓ — and I confirmed `k_scenarios[]` holds 24 entries against a header that says 23 (`test_denise_quiescence.c:21`, `:1440-1491`). But `:41-42` of the state file still ends "Resume there: `docs/research_gate0.md` **is being written**" → m-3 below. |
| **m-8** | Figure 3-24's NOTE undispositioned | **RESOLVED** | A-iv-quater `:190` now carries the NOTE ("Fetching an extra word for scrolling will disable some sprites") and dispositions it as a DMA-slot statement, not an emission rule. |
| **m-9** | the diff will re-indent | **RESOLVED** | Spec `:100-105` states it and tells Gate 4's bounds audit how to read the hunk. |
| **m-10** | D2's "no new call" left to the reader | **RESOLVED** | D3' `:299-302` quotes the phrase and interprets it against D2's own objection 1 ("check (6) safe"), and the interpretation is true of the code: the helper takes `vertical_open` as a parameter, so `bpl_vertical_open(chipset` callers stay at 2 (`check_denise_structure.sh:307-308`). |

**Totals over the 23 rows: 16 RESOLVED, 7 PARTIALLY (B-3, C-3, C-4,
C-8, m-2, m-5, m-7 — of which B-3 and C-8 carry the two new blockers),
0 NOT.**

---

## TASK 2 — New findings

### Blocking

#### B-1 — Neither position-drop mutation has a witness in scenario (ix): at hpos 64 and hpos 224 of every open line `den_pf_quiet` is 0 (measured)

**Evidence.** ADR `:604-609`:

> "the `2·hpos+1` position dropped — **(ix)**, hpos 64 of every open
> line (p0 = 128 out, p1 = 129 in: the mutated predicate fires on a
> clock whose periods 2 and 3 are inside the window — colour, code and
> CLXDAT diverge); the `2·hpos` position dropped — **(ix)**, hpos 224
> (p0 = 448 in, p1 = 449 out, the mirror case)"

The window arithmetic is right; the **flags** are not. Both mutations
keep `den_pf_quiet != 0u && den_spr_quiet != 0u` as conjuncts, so a
mutated predicate can only fire where the flags already hold. Scenario
(ix) is a DMA-fed one-bitplane display: `bpl_tick`'s plane-1 landing
calls `den_load` (`am_chipset.c:3766`), which clears `den_pf_quiet`
unconditionally (`:6741`), and the flag returns to 1 only when
`den_sr_left`, `den_out` and all six histories are 0 (`:7857-7863`).
The DDF span `$38`–`$D0` and the window `[129, 449)` are the same span,
so the serializers are loaded and draining across exactly the two
clocks the mutation table names.

I did not argue this — I **measured** it. A probe built against
`build/libaminds_machine.a`, reproducing setup_dmawake's registers
(the suite's own DMA-fed reconstruction of the busy display: DIWSTRT
`$2C81`, DIWSTOP `$2CC1`, DDF `$38`/`$D0`, BPU 1, BPL1MOD 0,
DMAEN|BPLEN) and walking line 102:

```
  hpos= 60 pf=1 spr=1 sr_left=0  out=0000
  hpos= 63 pf=0 spr=1 sr_left=14 out=0001      <- first landing at ~hpos 62
  hpos= 64 pf=0 spr=1 sr_left=12 out=0001      <- mutation A's clock
  hpos=224 pf=0 spr=1 sr_left=0  hist=3030f000 <- mutation B's clock
```

`den_pf_quiet` is 1 only for hpos 10–61 of an open line. **At hpos 64
and at hpos 224 the predicate is false in both the correct and the
mutated build, so nothing diverges and no golden fails.** Gate 3 would
record "caught by (ix)" for a mutation (ix) cannot catch — the exact
defect attempt 1's B-3(c) named, reintroduced by attempt 1's own
prescription.

**Two further statements in the same table are false for a related
reason.** Whenever the fast path fires, both flags hold; and with
`den_pf_quiet` set the *in-window* full path already produces
`rgb = den_color[0]` and `code = 0` (`am_chipset.c:7737-7739`) and
`den_sprites` returns `rgb` with `present = 0` (`:6986-6989`).
Therefore **colour, planar code and presence CANNOT diverge on any
clock where a window-half mutation makes the fast path fire; CLXDAT is
the only observable the window half protects** (which is precisely
F-OW3's point). So:

- "the window half dropped (any in-window scenario: **colour, code and
  CLXDAT** diverge)" (`:602-604`) — only CLXDAT diverges; and
- both position-drop rows' "colour, code and CLXDAT diverge" is wrong
  for the same reason.

**Fix (exact), verified by a second probe.** The witness these
mutations need is a clock that (a) straddles the window edge, (b) has
both flags 1, and (c) exposes CLXDAT per clock. That is an **idle**
Denise at the guest's odd/odd window with a per-clock CLXDAT read —
`setup_idle`'s stage plus DIWSTRT `$2C81` / DIWSTOP `$2CC1` plus
`script_clxidle`'s own `chip_clx(m)` idiom
(`test_denise_quiescence.c:1082-1097`). I ran it: on such a line
`den_pf_quiet` = `den_spr_quiet` = 1 throughout, and the per-clock
record reads

```
  hpos  64 -> clxdat 0001   (periods 2,3 in window: p1 = 129)
  hpos 224 -> clxdat 0001   (periods 0,1 in window: p0 = 448)
  hpos 225 -> clxdat 0000
```

so mutation A diverges at hpos 64 and mutation B at hpos 224, exactly
as the table wants. Add it as **scenario (xiii)** to the D5 addendum
and spec §2.1:

> (xiii) **the split-clock witness** — an idle Denise (no bitplane, no
> sprite: both quiescence flags 1 for the whole line) at the guest's
> window, DIWSTRT `$2C81` / DIWSTOP `$2CC1`, with CLXDAT **read at
> every colour clock** (script_clxidle's idiom, so the read-clears rule
> makes the collision write observable per clock). One line inside the
> vertical window. In the unmutated build the per-clock `clxdat` record
> reads `0001` on hpos 64 through 224 and `0000` outside; hpos 64 and
> hpos 224 are the two clocks the window edge splits.

and re-attribute the three mutation rows:

> the window half dropped — **(xiii)**, every in-window clock: the
> mutated predicate fires with both flags 1, `den_collide`'s closed
> form never runs and the per-clock `clxdat` reads `0000` where the
> golden reads `0001` (ADR-0042 D1's C-6). **Colour, code and presence
> do NOT diverge** — under both flags the in-window full path already
> writes `COLOR00`, `code = 0`, `present = 0`; CLXDAT is the only
> observable the window half protects (F-OW3). The `2·hpos+1` position
> dropped — **(xiii)**, hpos 64 (p0 = 128 out, p1 = 129 in): `clxdat`
> `0000` against the golden's `0001`. The `2·hpos` position dropped —
> **(xiii)**, hpos 224 (p0 = 448 in, p1 = 449 out), the mirror case.
> **In (ix) neither has a witness**, and the reason is worth recording:
> on every open line of a DMA-fed display `den_pf_quiet` is 0 at both
> those clocks (the serializers are loaded from hpos ≈ 62 and drain
> past hpos 224), so the predicate is false there in both builds.
> Under (x)'s aligned window neither mutation has a witness either,
> which is what makes (x) the boundary control.

Also add, in the same edit, that a *dropped conjunct* spelling of
either mutation is additionally caught by check (16)'s occurrence count
(four → three), while an *argument-substitution* spelling
(`2u * timing->hpos` written twice) is not — which is why (xiii) is
owed regardless.

The scenario count and obligations move with it: five new goldens, the
suite header corrected to **twenty-nine**, obligation (11) "the five
new goldens", spec §2 step 2 "all twenty-nine goldens". (xiii) is one
line, so it adds ~227 per-clock records — nothing to the artifact
weight paragraph.

#### B-2 — The register-name sweep's own enumeration is false against the sweep

**Evidence.** `research_gate0.md:96-100`:

> "over the flattened 746 nodes returns **37 nodes**. Nineteen were
> already dispositioned by the phrase sweep (node002C, 002E, 0054,
> 0060, 0061, 006F, 0070, 0071, 0077, 0083, 0084, 0085, 0092, 00A8,
> 00AD, 00B1, 00B2, 00B4, 025F, 02CC, 02CD, 02D1, 02D2 — …)"

The sentence says nineteen and lists **twenty-three**. I re-ran the
record's own command over the cache; it returns 37 nodes, and the
correct nineteen already-dispositioned ones are

```
node002E node0060 node0070 node0071 node0077 node0083 node0084 node0092
node00A8 node00AD node00B1 node0169 node01AC node0253 node025F node02CC
node02CD node02D1 node02D2
```

**Seven of the listed names are not returned by the sweep at all** —
node002C, node0054, node0061, node006F, node0085, node00B2, node00B4
each contain none of DIWSTRT/DIWSTOP/CLXCON/CLXDAT/SPRxPOS/SPRxCTL
(checked individually) — and **three that are returned are missing**:
node0169, node01AC, node0253. The enumeration was evidently written
from memory of the phrase sweep rather than from this sweep's output,
which is the one thing a "sweep, shown" exists to prevent, and it is
the standing rule about blast-radius sweeps in this repository.

The substance is sound — the count 37 is right, all 37 are
dispositioned, and the record's **18** new dispositions are correct
where attempt 1's list of 17 was one short (node00C8 is in the 37) — so
this is one line of bookkeeping. It is graded blocking for the reason
attempt 1 graded its own B-1 so: a Gate 0 record that states an
untrue fact about the corpus it swept is blocking wherever found,
regardless of weight, and this project has just ratified that rule.

**Fix (exact).** Replace the parenthetical with the nineteen names
above, taken from the command's output, and keep the "eighteen new
ones" sentence unchanged (it is correct).

### Conditions (precise, applicable without redesign)

#### C-1 — The phrase sweep's `.{50}` context window silently drops six matching nodes, none of them dispositioned

The A-i command (`:75-81`) wraps the alternation in `.{50}(…).{50}`.
That is a *context printer*, not a matcher: a node whose only match
lies within 50 characters of the flattened text's start or end does not
match at all. Re-run without the wrapper, the same alternation returns
**61** nodes, not 55. The six the record never saw are **node0021**
(Appendix A, BPL1MOD/BPL2MOD — "different from the display window
size"), **node0082** (memory allocation for a picture larger than the
display window), **node01E7** (Glossary, *display window*: "The portion
of the bitmap selected for display. Also, the actual size of the
on-screen display."), **node024B**, **node0257**, **node0262** (three
index pages). I read all six: none carries an emission or window-gating
rule, and none changes a finding — but under the protocol's own words a
node in cache with no disposition recorded is not a consulted source.

**Fix.** Either re-run the sweep with the alternation alone and add the
six dispositions ("consulted, irrelevant — a modulo register summary, a
memory-allocation formula, the glossary's definition of the display
window (consistent with F-DN8's reading), and three page indexes"), or
keep the context form and state its limitation explicitly plus the six
dispositions. The Gate 0 protocol's tool-discipline clause (A-iv-bis)
should gain the same note: a context-window sweep is not a completeness
sweep.

#### C-2 — The D5 addendum is the one place attempt 1's C-1 and m-2 were not applied; the ADR now contradicts itself on the helper's linkage

`:534` still calls the helper "(new, **`static inline`**, beside
`den_tick`)" where D3' `:277-278` and spec `:34,36` say plain `static`;
and `:542-544` still says the compare is "spelled exactly once **in the
file**" where D3', the spec and the check itself now say *model code*.
Under §11.1 the ADR outranks the spec, so Gate 3 is instructed twice,
differently, about the one declaration the release's new structural
check will read.

**Fix.** In `:534` write "(new, plain `static`, beside `den_tick`)";
in `:542-544` write "is spelled exactly once in the **model code**,
inside `den_in_window` (the research-only `am_ep_den_class` carries its
own `p0`/`p1` copy under `#ifdef AM_ENGINE_PROFILE` — check (6)'s
recorded exclusion, which check (16) reuses)".

#### C-3 — Scenario (xii)'s DMACON enables sprite DMA, which will undo the manual arming the same bullet specifies

Spec `:176-177`: "DMACON DMAEN|COPEN|**SPREN**, BPLEN off and BPU 0",
with sprite 0 then "armed by SPRxDATA with SPRxPOS HSTART = lores 40".
With SPREN set and `spr_pt[0]` left at 0, `spr_tick` fetches a control
pair from chip RAM each line and writes SPRxPOS/SPRxCTL from it — and a
CTL write disarms the channel (F-DS1). The suite's own manual-mode
scenarios avoid exactly this: `setup_spridle`
(`test_denise_quiescence.c`) writes **no DMACON at all** and arms by
register, per node00C7's manual mode.

**Fix.** Write "DMACON DMAEN|COPEN (sprite DMA **off**: the sprite is
armed manually, node00C7's mode, as `setup_spridle` does — with SPREN
on and SPR0PT unset the DMA-fetched control pair would rewrite
SPRxPOS/SPRxCTL and disarm the channel)". If SPREN is wanted instead,
the scenario owes a real sprite data structure at SPR0PT and must say
so.

#### C-4 — (xi)'s landing-clock sentence contradicts the code and F-OW4

Spec `:166-174`: "after the WAIT is satisfied at hpos 226 the Copper
fetches the MOVE's two words on its next eligible even slots … so the
MOVE lands **at the end of the colour clock** that fetched its second
word … the publication record shows the colour change **at the next
period** in both builds."

Two errors, and the second is the one the scenario exists to prove.
(a) A satisfied WAIT consumes one eligible slot for the wake before any
fetch: `cop_tick` sets `COP_WAITING → COP_WAKEUP`, then at the first
`AM_SLOT_CPU_ELIGIBLE` slot not claimed by bitplane DMA it claims the
slot, sets `COP_FETCH1` and returns — so it is **three** eligible slots
(wake, FETCH1, FETCH2), not two. (b) `cop_execute` runs at the end of
`cop_tick` for the FETCH2 clock, and `am_chipset_tick` calls `cop_tick`
**before** `den_tick` in the same colour clock (the ADR-0015 D4 order
F-OW4 itself relies on). The new COLOR00 is therefore read by **all
four periods of that same colour clock**, beginning with its first —
not "at the next period".

**Fix.** "…the wake consumes one eligible slot and the two words are
fetched on the next two, so from a WAIT satisfied at (line `$60`,
hpos 226) the MOVE executes inside `cop_tick` of an early clock of the
following line. Because `cop_tick` precedes `den_tick` within the
colour clock (ADR-0015 D4, F-OW4), the new COLOR00 is read by **the
first of that clock's four periods** — which is exactly the
per-colour-clock granularity this scenario witnesses; the golden
records the clock."

#### C-5 — The ADR licenses a comment edit the spec forbids

D5 addendum `:534-536` lists among the files "…the `fast` branch in the
loop, **the D3 banner comment amended**"; spec `:109-111` says "The D3
banner comment of `den_tick` ('a scan line is not an event in Denise')
is not touched", and lists only step 4's comment as gaining a sentence.
There are two candidate comments (the function banner at
`am_chipset.c:7480-7515` and the D3 playfield-skip banner inside the
loop at `:7581`), and Gate 4's bounds audit needs to know which hunk is
in bounds.

**Fix.** In the ADR, name it: "the D3 **playfield-skip** banner inside
the loop amended to name D3' (the function banner — 'a scan line is not
an event in Denise' — is not touched)", and add the same sentence to
spec §1.4.

#### C-6 — F-OW6 reconciles 5.23 % and 5.24 % with a third number no document carries

`research_gate0.md:330-333`: "`den:border` 23.86% at 73.6 (**5.23%** as
`pmu_profile.md` prints it — **5.236% unrounded**, which ADR-0047's
table rounds to 5.24%; the same number)".

Both printed values are cited correctly (`pmu_profile.md:352` prints
5.23%; ADR-0047 `:101` prints 5.24%). The bridge is not: 5.236 would
itself print as 5.24 in `pmu_profile.md`'s own two-decimal table, so it
cannot be the value that table rounded to 5.23. The two documents
differ because they divide **different inputs** — `pmu_profile.md` uses
23.86 % × 73.6 cycles, ADR-0047's table uses its own rounded 23.9 % ×
74 cycles — not because they round one number two ways. An unsourced
number invented to make two documents agree is the No Magic Principle's
own case (§7.2), in the record whose job is to keep §6.4.

I graded this a condition rather than a blocker because both citations
are accurate and correctly attributed, and what is unsupported is a
derivation the record adds rather than a claim attributed to a document
that does not carry it. If Francesco reads his ADR-0047 ratification
note R2 at its widest, it is a blocker; the fix is the same either way.

**Fix.** "…`den:border` 23.86% of CCK at 73.6 net cycles = **5.23%** of
the busy run as `pmu_profile.md:352` computes it; ADR-0047's ratified
table `:101` prints **5.24%**, computed from its own rounded inputs
(23.9% × 74). The bound below uses the ratified 5.24%."

### Minor

- **m-1 — 33.67 % vs 33.66 %.** F-OW6 `:333` writes "`den:window`
  58.19% at 194.0 (33.67%)"; `pmu_profile.md:350` prints **33.66%**.
  Same class as C-6, one digit, no consequence. Print the file's number
  or say whose it is.
- **m-2 — the release document still counts twenty-four goldens.**
  Scope `:56-58` and Expected behaviour `:96` say "the twenty-four
  Denise-state goldens … reproduce", and the ledger row
  (`CUSTOM_CHIPSET_MILESTONE_STATE.md:905`) says the same; the ADR and
  spec now add four (five, after B-1). Not false — the twenty-four do
  reproduce — but the release document never names the new scenarios or
  the count Gate 3 will check. Add "plus the four new scenarios' goldens
  (twenty-eight in all)" and update it when B-1's (xiii) lands.
- **m-3 — one stale sentence in the state file.**
  `CUSTOM_CHIPSET_MILESTONE_STATE.md:41-42` still ends "Resume there:
  `docs/research_gate0.md` **is being written** under the Gate 0
  protocol's two families", four lines below a header that says Gates 0
  and 1 are complete. Replace with "Resume at Gate 2 attempt 2's
  findings: `releases/R0439_…/docs/gate2_review_attempt2.md`."
- **m-4 — `grep -A3` covers the predicate as spelled, but only just.**
  The statement in spec §1.2 spans **five** lines (`:64-68`); `-A3`
  reads four. Every token the check looks for (`den_pf_quiet`,
  `den_spr_quiet`, both `den_in_window`) is inside those four and the
  fifth carries only `hstart, hstop);`, so the check works — but a
  reflow would weaken it silently. Say `-A4`, and say why (the
  statement is five lines as §1.2 spells it).
- **m-5 — two small under-specifications in check (16).** (a) The
  mechanism for "that occurrence is inside `den_in_window`'s body" is
  not named, where every other bullet names its idiom; use the same
  `sed -n '/^static int den_in_window/,/^}/p'` range. (b) With
  `den_in_window` added to the `sed` alternation the definition line
  resolves to its own name, so the attribution set is
  `"den_in_window den_tick "`, not `"den_tick "` — spell the expected
  string, or Gate 3 will write check (10)'s comparison and get a FAIL
  on correct code.
- **m-6 — (ix) is very nearly an existing scenario, and saying so would
  cut Gate 3's work.** `setup_dmawake`
  (`tests/machine/test_denise_quiescence.c:905-926`) already stages the
  guest's DIWSTRT/DIWSTOP/DDF/BPL1MOD/BPU-1 display register for
  register, and `script_dmawake` turns DMAEN|BPLEN on; (ix) is that
  stage with DMA on from the start, plus the Copper list and a
  full-frame length. Naming it as the base is free precision and keeps
  the two scenarios' registers from drifting apart.

---

## What I verified and found correct

**The amendment's boundaries.** `git diff 847beb7 -- docs/adr/0042-…`
shows exactly the five hunks the task names — header bullet, D2's
DIWSTRT/DIWSTOP row, D3's "nothing moves above the loop" sentence, the
new D3' section, the R0439 addendum to D5 — and **nothing else**. D1,
D4, the alternatives (A)–(I), Consequences and Future implications are
byte-identical to the ratified text; the three in-place amendments are
marked and dated as this ADR's convention requires; and the header
still states that "until R0439 freezes, the ratified text is D1–D5 as
they stand; D3' is a proposal inside them" — the right posture under
§11.1.

**The equivalence, re-traced against the code under the predicate as
now written. No divergence.** For each of the four periods under
`fast`: `p = 2*hpos + (q >= 2)` (`am_chipset.c:7717`) takes exactly the
two values the predicate tests, so `in_window` is 0 for all four; the
else branch would give `code = 0`, `rgb = den_color[0]` (`:7726-7727`)
— the fast branch's constants, read per period from the same array;
`den_sprites` returns at its first statement with `*out_present = 0`
and `rgb` unchanged (`:6986-6989`); `den_collide` returns at
`if (!in_window) return;` (`:7336-7338`), before any `clxdat` write;
step 6 stores `merged`, `code`, `present` under the unchanged
`den_units` guard and `den_hold = rgb` at its one site — identical code
on both paths; `b`, `pf1`, `pf2` keep their loop-top zeros and nothing
on the fast path reads them; `p` and `in_window` are read nowhere after
step 5c. The `hpos == 0` publication block runs before `hstart`,
`hstop` and `vertical_open` exist (`:7528-7534` vs `:7561-7563`) and
touches nothing the predicate reads or the fast branch writes. Both
end-of-tick re-derivations are guarded on their flag being **0**
(`:7857`, the sprite one at `hpos == 0`), and the predicate requires
both to be 1: provable no-ops, and `den_tick` stays a setter (check
(15) safe). Nothing can invalidate `fast` mid-tick: `den_pf_quiet` is
cleared only in `den_load` and `den_spr_quiet` only in the SPRx write
case, neither reachable from `den_tick`.

**D2's register row, re-checked.** `hstart`/`hstop` are read once per
colour clock from DIWSTRT/DIWSTOP (`:7561-7562`) and it is the
*compare* that is per period; the amended row says exactly that, and
the "not invalidated" conclusion holds because the predicate is
recomputed from the live registers every tick.

**The structural surface.** Check (6) counts `bpl_vertical_open(chipset`
over `model_code` (`check_denise_structure.sh:303-308`) and the helper
takes `vertical_open` as a parameter, so the caller count stays at 2
and the V8 = /V7 complement keeps its single file-wide spelling; (8),
(10), (11), (12), (14), (15) are untouched by the decided shape, for
the reasons D3' gives, each checked against the script. Nothing in the
file counts `p >= hstart` today, so check (16) is genuinely new
surface; the comment stripper does strip comments (verified by
compiling the file with the script's own
`cc -fpreprocessed -dD -E`), and the `#ifdef AM_ENGINE_PROFILE`
exclusion does remove `am_ep_den_class`'s copy from `model_code`
(verified by running check (6)'s awk over the stripped file).

**Gate 0's remaining families.** The phrase sweep as written returns
exactly the 55 nodes claimed and every one is dispositioned; the
register sweep returns exactly the 37 claimed and every one is
dispositioned (B-2 is the enumeration of *which*, not the coverage);
A-iii's 746-node datum reproduces; A-iv-quater's three figure
dispositions stand, including Figure 3-24's newly added NOTE; B-i's
convergences are of discriminating passages; B-ii's single
source-versus-ADR disagreement is the ADR-0047 A3 erratum, resolved for
the sources and annotated in place; B-iv leaves C-CX1 and C-DS1 alone.
Every AHRM quotation I checked is carried verbatim by the node it names
(node0067, node006F, node0070, node0071, node00B2, node00B3, node00B4,
node002C, node0068, node015A, node015B), and the code citations in
F-OW4 are exact (`:881`, `:1541`, `:3957`). The busy guest's registers
are as the scenarios claim (`tests/execution/busy.c:117-132`,
`:175-186`).

**F-OW9, re-traced and still right.** Step 4's else branch does not
consult `den_pf_quiet`; `den_colour` is reachable only under
`in_window`; `den_sprites`' and `den_collide`'s early returns are
independent of it; steps 1–3 sit outside the proposed branch. Keeping
the flag narrows the predicate — strictly fewer firings, never more —
so implementing it as ratified is what §11.1 requires, and recording
that dropping it is **not** a catchable mutation protects Gate 3 from a
false row. (B-1 is the same discipline applied to two rows the table
does assert.)

**Priority order (§7.3).** Historical Fidelity first: the change is an
equivalence proven before it is measured, and this attempt's own
blocker is a *proof* defect, not a performance one. Architectural
Correctness second: every single-site guard, producer and layer
boundary survives; the one structural novelty is pinned by a new check.
Maintainability third: one spelling of the window rule, a helper rather
than a copy, no new field. Reproducibility fourth: goldens generated
from the unmodified engine in commit 1, reproduced byte for byte in
commit 2. Performance fifth and explicitly last: the bound is measured,
the projection is labelled, and Gate 4's figure is recorded rather than
made a criterion.

**No new ADR — the conclusion is unchanged from attempt 1, and it still
holds after this attempt's findings.** The architectural decision is
ADR-0047 D2, ratified, whose "Amends" clause defers only its
transcription to R0439. R0439 introduces no new CPU or chipset state
(the predicate is a function-local `int`; `am_chipset_t` unchanged and
`sizeof(am_machine_t)` asserted unchanged through
`src/hal/rpi4/main.c:134` inside `verify`), no new component
relationship (no new caller, no cross-engine call, no new producer of
presence or collision bits), no new convention (C-DN1, C-DN2, C-DS4,
C-DS7, C-DS9, C-CX1 all preserved and none reopened) and no new
boundary crossing (the change is inside `den_tick`'s per-period loop,
engine layer, HAL and Platform Output untouched — ADR-0047 D3 owns that
side). The correct instrument remains the in-place amendment D3', and
**the count of new ADRs for this release is zero**, to be recorded as
such in the milestone state file at Gate 5 alongside the one new
structural check and the (now five) new goldens.

**What would send this backward, and what would not.** Nothing here
returns to Gate 0's scope decision or to ADR-0047. B-1 is a D5-addendum
and spec §2.1 repair plus one added scenario; B-2 and C-1 are Gate 0
record repairs; C-2 to C-5 are D5-addendum and spec repairs; C-6 and
the minors are one-line corrections. The release's scope, exclusions,
model policy and gate plan stand as written.

---

*Recommendation for Francesco: FAIL, with the two blocking repairs and
six conditions above applied, then a narrow third review of the D5
addendum's scenario list and mutation table, spec §2.1 and the A-i
paragraph. This review does not pass the Gate; approval is his.*
