# R0451 Gate 2 — Architecture Review, attempt 2 (blind): ADR-0024 Amendment A1, revision 2

**Reviewer:** `gate-architecture-review` subagent, invoked by the R0451
session, 2026-09-11. **Blind:** no expected verdict was given. I read
attempt 1's review at the start, because the brief asks me to disposition
its findings. Every finding below comes from my own check against the
sources, the code and the evidence. Where I rely on something attempt 1
also said, I re-derived it and did not take it on trust.

**Model and effort (rule 14, §7.2), stated before anything else.**
- **Model:** this Gate ran on the subagent's frontmatter default, **Opus**.
  The serving model identifies as `claude-opus-5`.
- **No override applies.** The Machine Timing design-phase override closed
  on 2026-08-24 (`CLAUDE.md`), and the Historical Boot milestone has no pin.
  No Fable→Opus substitution happened, and none was needed.
- **Effort:** neither settings file in force has an `effortLevel` key. I read
  both. The repository's `.claude/settings.json` holds `permissions` only.
  The user-level file holds `permissions`, `model`
  (`claude-fable-5-1[1m]`, the main session's) and a notification flag. So
  the effort actually applied cannot be read from the settings, and I do not
  assert one.
- **Escalation basis:** Gate 0 §5 (rule 13). Per this Gate's charter, I do
  not re-litigate it.

**Object reviewed.** `docs/adr/0024-e-synchronized-access.md` at `633cf84e`:
- the status line;
- the D5 annotation block (:176-191);
- Amendment A1 (:287-749), including its Amends list;
- the ratified body of the ADR, read as context. I diffed it against the
  ratification commit `41f6e1e6`: apart from the status line and the
  annotation block, nothing in it changed.

**Work tree.** Only the worktree at `633cf84e`. Scratch builds were made
under the session scratchpad. Nothing tracked was modified except this file.

---

## 1. Verdict

**FAIL, bounded.** This is a recommendation to Francesco. Final approval is
his.

**The engineering stands, and I endorse it independently:**
- the mechanism (one granted ESYNC word cycle, with D4 unchanged) and its
  arithmetic (20 + dur + slot wait = the manual's 40 + L under CC-11);
- the new entry point's layering and bounds;
- EXACT for the Interrupt cell, and "no new ADR";
- HYP-VPA1's corrected impact shape. I checked the arithmetic, and it
  matches p. B-4's clock-level rule.

I rebuilt the EXACT scratch on `633cf84e`. Its code is identical to
`246fe66c`: `git diff --stat` shows no change under `src/`, `include/`,
`tests/` or `CMakeLists.txt`. I re-ran all 170 `verify` commands. The base
passes 170. The scratch fails exactly `test_machine_boundary_poll` (11
checks) and `test_cpu_timing_exposure` (1 check), as A1.2.6 says.

**Why the verdict is still FAIL.** Three findings are **BLOCKING** under
Francesco's 2026-09-06 ruling: each is a citation that does not carry its
claim. None moves a decision, and each is a mechanical repair.
- **B-1:** two line citations in A1's own Amends list point at the wrong
  lines of the revised file.
- **B-2:** the Gate 0 record's generated disposition tables cite a finding
  that does not exist (F-IA10), and 16 of 17 finding labels point at the
  wrong finding.
- **B-3:** F-IA3 says three tables share "one internal count" and "three bus
  widths". Table 9-19 carries neither.

There are also **six conditions** and **thirteen minors**. Two conditions
reach beyond wording:
- **C-1:** A1.3's statement that "Fidelity cannot rank" the figure-consistent
  placement above P0 contradicts A1.2.4's own finding. The §7.3 inversion it
  hides must be stated and justified, and C-IA1 should be named for
  Francesco's ratification.
- **C-2:** every Kickstart 1.3 figure in A1 was measured on a base that
  predates R0450 and R0452. It must be dated, and re-measured on the
  release's own base.

No re-design is needed. One re-measurement is needed (C-2). Re-attempt 3 can
be a verification pass over the repairs.

---

## 2. What I verified, and how

### 2.1 Primary sources, re-extracted independently

**The manual itself.** `MC68000UM.pdf`, sha256 `89b690b1…efda18e1`,
2,318,145 bytes. This is the Gate 0 hash. I used the copy in the session
scratchpad and verified the hash before use.

**Its text layer.** Extracted with the committed `pdftext.py` /
`split_pages.py`: 189 physical pages. These quotations were checked
verbatim against the page each one cites:
- p. 5-9, CPU space;
- p. 5-10: A3–A1, "drives all other address lines high", VPA instead of
  DTACK, the vector "generated internally", "both data strobes are
  asserted";
- p. 3-1, Figure 3-1: "ADDRESS BUS A23–A1", for the MC68000, MC68HC000 and
  MC68010;
- p. 3-4: "A23–A4 and A0 are driven to logic high";
- p. 8-1, the composition rule;
- p. 8-11, "Interrupt 44 (5/3)*" and the footnote;
- p. 9-13, "Interrupt* 46 (5/4)" and its footnote;
- p. 7-11, "Interrupt 72 (9/6)*".

**The scanned Appendix B.** I decoded image objects 677, 681, 685, 689 and
693 myself, with R0408's committed `g4dec.py`. Every row of all five pages
closes at 2144 px. I read pp. B-3, B-4 and B-5 as images:
- **p. B-4:** the ASAP sentence A1.2.5 quotes is verbatim; it now reads "the
  assertion of VPA is recognized", so M-1 is applied. "completes a normal
  M6800 read cycle as shown in Figure B-6" is present too.
- **p. B-5:** the VMA caution is present.
- **The figure axes,** counted by a glyph-cluster program on my own
  decodes:
  - B-4: `S0 S2 S4` + 6 `w` + `S6` = **10**;
  - B-5: `S0 S2 S4` + 15 `w` + `S6` = **19**;
  - B-6: `S0 S2 S4 S6`, then `S0 S2 S4` + 10 `w` + `S6` = **14**.

  All three match A1.1.

**Figure 5-11 (p. 5-10).** Re-rendered from its vector paths with the
committed `pdfdraw.py`:
- the drawn AS is negated across the whole "STACK PCL (SSP)" bracket;
- the text-layer state axis carries a second full S0–S7 run there.

A1.2.4's description of both layers is correct.

**AHRM node014B** (session node cache): "The system hardware selects the
CIAs when the upper three address bits are 101." Correct.

### 2.2 Every line citation in A1

Each cited range was opened in the revised file.

| cited | carried? |
|---|---|
| ADR-0024 D1 `:73-77` | yes |
| ADR-0024 D5's H-6 disposition `:175-181` | **no** — it now sits at `:168-174`; `:175-181` is a blank line plus the new annotation block (**B-1**) |
| ADR-0024 Alternative (C) `:207-210` | **no** — `:207` is the section heading and `:209-212` is Alternative (A); (C) is at `:217-220` (**B-1**) |
| ADR-0013 D3 `:253-263`; ADR-0015 D3 `:208-209`, D10 `:360-388`, Consequences `:447-450`, FI `:472-475` | yes |
| ADR-0016 U1 `:155-163`, D2 `:165-167`, frozen rows `:122-141`; D3/C7 "rejected, never defaulted or clamped" (`:201-202`) | yes |
| ADR-0014 D1 EXACT definition (`:140-141`), D2 `:155-157`, D5 "totals unaffected" (`:201-203`), Consequences `:286-288` | yes |
| ADR-0012 `:388-392` | yes |
| ADR-0035 D4 `:155-160` (text at 156-161), D5 `:168`, `:175-176`; Consequences, the `check_bus_discipline.sh` precedent (`:269-273`); "declared, expected churn" (`:277-278`) | yes |
| `am_cpu.c:1419-1424`, `am_bus.c:587-590`, `am_bus.c:876-883`, `am_memory.c:11-37`, `am_machine.c:317-319` | yes |
| `test_machine_boundary_poll.c` :464 :471 :495 :500 :503 :551 :556 :689 :694 :740 :765 :786 :796, constants :96-115; `test_cpu_timing_exposure.c` :756 / :782 | yes |
| R0353 `tests/README.md` "135 checks", freeze `36fb127a` | yes |
| Manifest §11.2 (an authority order only), §36.2 (four quotations), §24.2 | yes |
| H-6's trigger (`CUSTOM_CHIPSET_MILESTONE_STATE.md:579`); Historical Boot opened 2026-09-10 | yes |
| Gate 0 blast-radius code sites (`am_cpu.c` :1721, :2036; `am_cpu.h` :19284-19290, :19661-19664, :19705-19732; `am_machine.h`; `am_bus.h:252`; `test_esync_access.c:47-49`) | yes |

The two misses have one cause. Both citations were correct against revision
1 (`2c9b8cb3`). Revision 2 then moved D5's inline bracket to an after-block
(M-9), which shifted the lines, and the Amends list was not re-checked.

### 2.3 Sweeps re-run

**The casualty sweep (A1.2.6).** I extracted every CHECK statement whose
condition names `X_C7_`, `ENTRY_` or `AM_CPU_TIMING_KIND_CONVENTION`,
parsing multi-line statements. It returns **14 hits** in R0353's suite:
- the 13 A1 names;
- **:553** (`w == ENTRY_REAL_WRITES`), which stays true under A1, since
  there are still 3 writes.

So A1's set is right. But the sweep's hit list is not recorded with
dispositions (M-6). Reading the tests found three more checks whose stated
premise A1 falsifies (C-3).

**`git log --follow` on the suite.** It lists exactly the eight commits A1
names. Only four of them change CHECK lines: R0357, R0407, R0410 and R0425.
The other four edit helpers or comments (C-5).

**The "§11.2" shorthand sweep** (`(§|Sec\.? ?|Section )11\.2`, bare list):
- **58 files at `2c9b8cb3`,** matching the register row;
- **60 at `633cf84e`.** The two extra files are this release's attempt-1
  review and the release document's status line. Both cite §11.2 correctly,
  as meta-references.

**The guard mutation.** I appended a call to `am_memory_iack_cycle(` to a
scratch copy of `am_cia.c`:
- today's check (3) reports **PASS**, which confirms attempt 1's C-5;
- the extended pattern A1.2.2 specifies catches it.

### 2.4 The mechanism, re-derived from the code

1. `am_machine_step` zeroes `cpu_word_cycles`.
2. At P0, the acknowledge enters `am_bus_cpu_cycle`:
   - `settle_debt` finds no debt;
   - ESYNC skips the eligibility loop;
   - `cpu_word_cycles++` happens before the wait;
   - the full `dur` is elapsed before return (`am_bus.c:587-613`);
   - it leaves no debt.
3. The vector `read32` follows. For a chip-RAM vector, it pays one H-3
   parity CCK if the anchor's **hpos** is odd.
4. Then three pushes, and the boundary's `22 − 2·6 = 10` remainder.

**Total:** `20 + dur + w`. I recomputed all nine exact-CCK casualties from
this rule, and they agree with the rev2 logs.

**Failure path:** `am_machine.c:301-314` applies unchanged. The grant stays
charged, no remainder is charged, and there is no mask update and no
publication.

**ADR-0012's invariant is untouched.** The P0 call sits before
`am_cpu_raise_exception`, not between its AM_OK and the mask update.

---

## 3. What is genuinely new

1. **A timed bus cycle that is not a memory access.** It is a CPU-space
   (FC = 111) word cycle issued outside ADR-0016's window table, with no
   storage transfer, through a thirteenth memory-module entry point. Every
   earlier timed cycle took its class from `resolve_timed_cycle`.
2. **ESYNC reached by something other than a window.** Its class is fixed by
   the cycle's termination (VPA), not by its address. That is a controlled
   extension of ADR-0016 D1 U1 and D2, and of ADR-0024 D1.
3. **A phase-sensitive cycle inside exception entry.** The entry's internal
   placement now moves the entry's total. ADR-0015's "totals unaffected" is
   retired for this path.
4. **A ratified convention discharged.** X-C7 becomes EXACT, and the
   footnote's condition is now modelled.
5. **An implicit premise numbered.** HYP-VPA1 has covered every CIA access
   since R0408.

**Not new:** CPU state, machine state, the HAL surface, the cost function,
the parity, the anchor and the accounting.

---

## 4. Priority order (§7.3) and the boundaries in force

**§7.3, in order:**
- **Historical Fidelity: gain.** It removes a one-sided shortfall of 3..7.5
  CCK on every autovectored entry. The residuals are numbered: C-IA1, which
  is itself a fidelity trade (C-1); HYP-VPA1; CC-11; and X-P16's remainder.
- **Architectural Correctness: sound.**
  - The CPU decides that it acknowledges, and at which level.
  - The board decode (Memory) supplies the A500's VPA answer.
  - The bus learns nothing about interrupts.
- **Maintainability: good.** One function, one call site, no state. P0 needs
  no flag. The scratch's `g_r0451_iack_level` static exists only for the P1
  probe.
- **Reproducibility: unchanged.** The cost is a function of `cck`.
- **Performance:** no measurable effect. This was measured at `b2ba6bfd`
  (C-2).
- **Development Convenience:** not invoked. A1.3 correctly rejects
  "smallest change" as a ground.

**Boundaries:**

| boundary | touched? | how |
|---|---|---|
| §14.2 Layer Responsibility | yes, respected | the acknowledge decision is in `am_cpu_request_autovector_interrupt` (CPU pins: FC, A3–A1); the VPA class is in the board decode (`am_memory.c`); the bus is interrupt-agnostic |
| §14.3 No Leakage | respected | the CPU learns nothing of E; the bus learns nothing of interrupts |
| §14.4 HAL | untouched | the change is in `src/machine` only; no HAL call |
| §15.6 State Ownership | respected | P0 adds no state; the CPU module remains the only writer of `cpu->*` |
| §16.2 Component Isolation | respected | no new edge: CPU → Memory → Bus already exist |
| §16.3 No Hidden Coupling | two couplings, both now handled | (a) the trace pair's uniqueness depends on ADR-0016's class column; A1.2.8 and A1.7 state it; (b) the participant guard is blind to the new entry point; A1.2.2 specifies the extension, which I verified by mutation (scope detail: M-2) |
| ADR-0015 D13(i) | respected | `am_cpu.c` still makes zero storage-sextet calls |
| ADR-0015 D6 | respected | failure contract unchanged (§2.4) |

---

## 5. Is a new ADR required (§7.5)?

**No.** A1.3's closing bullet justifies this, and I agree on independent
grounds:
- D5 named this exact resolution.
- The cost, parity, anchor and accounting are ADR-0024's, reused unchanged.
- The one new interface exists only to reach D2.
- ADR-0024 already set the §24.2-amendment precedent for ADR-0015 and
  ADR-0016.

The amendment now has every part §7.5 asks for: problem (A1.1), alternatives
(A1.3), chosen solution (A1.2), consequences (A1.4) and future implications
(A1.7).

---

## 6. Findings

### BLOCKING (a citation that does not carry its claim; the 2026-09-06 ruling, whatever the weight)

**B-1. Two line citations in A1's Amends list point at the wrong lines of
the document as revised.**
- `docs/adr/0024-e-synchronized-access.md:307` cites "Its H-6 disposition
  (`:175-181`)". The H-6 disposition is at `:168-174`. Lines `:175-181` are
  a blank line and the first six lines of the Corrections block.
- `:312` cites "**Alternative (C)** (`:207-210`, 'Amend X-C7 now')". Line
  `:207` is `## Alternatives considered`, and `:209-212` is Alternative (A).
  Alternative (C) is `:217-220`.
- Both were correct in revision 1 (`2c9b8cb3`). M-9's restructuring shifted
  the lines by 7 and 10.

*Repair:*
- Change them to `:168-174` and `:217-220`.
- Re-check every self-citation after any structural edit of this ADR. Gate
  5's clean-text step (the ADR-0040 rule) will shift them again, so either
  cite by name ("D5's H-6 disposition", "Alternative (C)") or re-verify then.

**B-2. The Gate 0 record's generated disposition tables cite a nonexistent
finding, and 16 of their 17 finding labels point at findings that do not
use the page.**

*The nonexistent finding.* `research_gate0.md:681` (generated from
`evidence/tools/dispositions.py:85`) dispositions node014B as USED "(F-IA10:
an IACK at $FFFFFx cannot select a CIA …)". There is no F-IA10; the record
ends at F-IA9. The content is F-IA8's.

*The wrong labels.* I checked mechanically which finding actually cites
each page. The correct owner is in brackets:

| row | label given | the finding that carries the page |
|---|---|---|
| p029 | F-IA1, F-IA7 | F-IA1 (F-IA7 mentions the pin but not the page) |
| p036 | F-IA2, F-IA3 | F-IA1, F-IA2 |
| p050 | F-IA3 | F-IA2 |
| p055 | F-IA2, F-IA9 | F-IA1 |
| p056 | F-IA2, F-IA7 | F-IA1, F-IA5 |
| p032 | F-IA2 | F-IA1 |
| p088 | F-IA9 | F-IA1 (and F-IA7, by table name) |
| p089, p097 | F-IA7 | F-IA5 |
| p096 | F-IA7 | F-IA9 |
| p115, p116, p126, p140 | F-IA4 | F-IA3 (p115: none) |

§1's corpus table has the same defect:
- "§F-IA3" for the axis counts belongs to **F-IA2**;
- "§F-IA7" for Figure 5-11's label positions belongs to **F-IA5**.

The pattern looks like an earlier numbering of the findings that
`dispositions.py` was never updated from.

*Repair:*
- Correct the labels in `dispositions.py` and regenerate §6.
- Correct §1's two references.
- Annotate in place, with the date, per this record's own correction style.

The protocol's A-ii makes a disposition's "used (cited)" pointer part of the
record's evidentiary chain. A pointer to the wrong finding, or to a missing
one, is the defect the ruling names.

**B-3. F-IA3 attributes to Table 9-19 a count it does not carry.**

`research_gate0.md:187-188` reads: "Three tables, three bus widths, one internal
count and one assumption". What the tables actually print:
- Table 9-19 (p. 9-13) prints **46 (5/4)**: 9 cycles × 4 = 36, which leaves
  **10** internal clocks, not 12.
- The MC68010's bus is 16 bits, the same as the MC68000's. Figure 3-1 draws
  both with "ADDRESS BUS A23–A1 / DATA BUS D15–D0". So the three tables
  cover **two** bus widths, not three.
- Tables 8-14 (44 − 32 = 12) and 7-15 (72 − 60 = 12) do share the 12.

The decision is unaffected. A1.1's own text uses the 12 only for the
MC68000/MC68008 pair, and cites Table 9-19 only for its footnote. Both uses
are correct.

*Repair:* annotate F-IA3 in place, with the date. The MC68000 and MC68008
share 12 internal clocks. The MC68010, whose frame adds a format word, leaves
10. Table 9-19's contribution is its footnote alone.

### CONDITIONS (apply before ratification)

**C-1. C-IA1: A1.3's "Fidelity cannot rank it above P0" contradicts
A1.2.4's own finding, so the §7.3 inversion is hidden instead of justified.**

A1.2.4 establishes that **both** layers of Figure 5-11 put a step of
non-zero length before the acknowledge. P0 is therefore the one placement
that both layers contradict.

The acknowledge's E phase depends only on its **offset** from the boundary.
Take the pre-acknowledge interval as about 1 CCK (the line art's drawn gap)
or 2 CCK (the text layer's write cycle). Then:
- the text-layer placement (δ′ = 2) has an offset error of 1 or 0;
- a placement after the line art's drawn interval (δ′ = 1) has an error of
  0 or 1;
- P0 (δ′ = 0) has an error of 1 or 2.

Under either reading, P0 is never closer than either figure-consistent
placement.

So Fidelity **does** rank on the one point the figure settles. P0 wins only
on grounds that sit lower in §7.3:
- H-2's uniform front-loading (Architectural Correctness);
- not re-deciding ADR-0015's parked order piecemeal.

Two further gaps:
- The text-layer evidence is weighed only as a state axis. The bracket label
  **"STACK PCL (SSP)"** is itself text that names a stack write in that
  interval. Protocol B-ii needs the resolution of *what* precedes the
  acknowledge to say why one layer outranks the other, or to state plainly
  that it stays unresolved.
- A1.2.4 grounds "entries not locked to E" on "(CC-11)". The actual ground
  is §3.7's free-running E, the premise CC-11's own argument uses.

*Repair:*
- **(i)** Replace the sentence with what is true. On the point both layers
  agree on (a non-zero offset), every figure-consistent placement is at
  least as close as P0, and closer under at least one reading. P0 is chosen
  on H-2 uniformity and the parked-order argument, which rank below Fidelity.
- **(ii)** State why the lower-ranked ground prevails here. The candidate
  reasons are in A1.2.4 already:
  - the per-entry phase error is unbiased in the mean, not systematic;
  - the true interval is unsourced in length and kind;
  - a mixed order would carry an unquantified error of its own.
- **(iii)** Weigh the bracket label under B-ii, or record the question as
  open.
- **(iv)** Name C-IA1 in A1.6 as a decision for Francesco, with that
  explanation. It is a departure from a primary-source figure, made on a
  ground §7.3 ranks second, and it has a measured observable (C-2).

**C-2. Every Kickstart 1.3 figure in A1 was measured on a machine that is no
longer `main`. The base is not stated, and nothing binds a re-run.**

The figures affected:
- A1.4: same hand frame, pixel identity at frames 400/700/1000, 22.08 →
  27.22 CCK, 1,064 entries, the 321 → 326 switch-off;
- A1.2.4: C-IA1's "measured magnitude", 394/395 and 326/321;
- A1.3: the entry count.

All of them come from `blast_radius.md` §5. That was run at `b2ba6bfd` with
R0449's **uncommitted** LINE-mode scratch patch ("lf"). Since then `main`
has merged R0450 (the ratified LINE fix, `b4b198df`) and R0452 (the disk
sense lines, `4aa494d7`, which changes the ROM's boot path). Revision 2
re-measured `verify` on `246fe66c`, but not Kickstart.

A1.4 states "Kickstart 1.3 reaches the hand screen at the same frame" as a
current consequence. Without "lf" the measured base does not reach the hand
at all (`blast_radius.md` §5: "— (no LINE fix)").

*Repair:*
- Date every Kickstart figure in A1, giving the base and "lf".
- Add a Gate 4 acceptance item: re-run `ks_iack.c` (base against the
  release) on the release's actual merge base, for the hand frame, the frame
  hash and the entry histogram.
- State what happens if the result differs. For example, a changed hand
  frame or hash sends the release back to Gate 1.

The ROM stays outside the tree, as the milestone rules require.

**C-3. The casualty inventory still stops at the name sweep. Three checks
keep their conditions, but A1 falsifies the premise each one states.**

A1.2.6 says the set "is every assertion that encodes the entry shape A1
changes". Reading the tests finds three more, none of which uses an
`X_C7_*` or `ENTRY_*` name.

- **:444** (`test_a_taken_interrupt_is_the_whole_step`)
  - It asserts `hpos` even, narrated as "so the entry pays no parity wait and
    the step's total is the documented one exactly".
  - Under A1 both clauses are false. The anchor at 35 is odd, which costs +1
    CCK, and the total is 28.
  - The check was the stated precondition for :471's "EXACTLY 22", which A1
    replaces with a rule on `cck mod 5` and the anchor's `hpos`.
- **:677** and the block comment at **:662-676** (`test_stop_exits_…`)
  - They describe "THE PARITY WAIT A HALTED STEP CREATES … the wake-up
    entry's first bus cycle … pays exactly one denial CCK".
  - Under A1 the wake-up's first cycle is the ESYNC acknowledge. It never
    contends, and the denial disappears (`blast_radius.md` §2 #5 says so).
  - The property the test was written to assert no longer occurs on this
    path.
- **:702** (and its comment at :699-701)
  - It asserts `hpos` even after the exit, narrated as "The denial re-phased
    the bus".
  - It still passes, but for a different reason. Under A1 an uncontended
    chip-vector entry that does not cross a line ends on an even `hpos`: an
    odd anchor adds 1, and 20 is even.

Francesco's approval covers expected values, and these three values do not
change. That is why this is a condition and not a blocker. But "true scope"
was the whole point of attempt 1's C-1.

*Repair:*
- Name the three checks, and the block comments at :662-676 and :699-701, in A1.2.6 as
  premise/narration casualties whose conditions stand.
- Record the sweep with a disposition for every hit, including :553
  (unchanged, still 3 writes).

**C-4. Manifest §28.3: minor corrections ride in this release without the
explicit approval that clause requires.**

§28.3: "Minor corrections that do not change architectural behavior may be
included within an active release only if explicitly approved." Two sets are
affected, and A1.6 lists neither.
- **(a) The D5 Corrections block, items (a)–(c):** a misattributed manual, a
  false "tension" premise and a mis-cited Manifest section. These are
  corrections to ratified text that change no behaviour.
- **(b) Hits pulled in by the new register row's own trigger**
  (`HISTORICAL_BOOT_MILESTONE_STATE.md:226`: "…or earlier, in the same edit,
  whenever a live file carrying a hit is edited for another reason").
  - R0451's Gate 3 edits ADR-0012, 0013, 0014 and 0015 and `am_cpu.c`, and
    each carries a §11.2 hit: ADR-0012:161, ADR-0013:27, ADR-0014:23,
    ADR-0015:431, `am_cpu.c:11833`.
  - So the trigger would fold five more citation corrections into this
    release.
  - A register row cannot pre-grant the approval §28.3 reserves to
    Francesco. This matters given his 2026-09-10 ruling that following
    §28.3 is fundamental.

*Repair:*
- Add an A1.6 item asking explicit approval for (a), and for (b) if (b) is
  intended.
- If (b) is not intended, strike the register row's "same edit" clause, at
  least for R0451, and leave those hits to the housekeeping release.

**C-5. The governing reading of §36.2 (A1.2.6) is incomplete on two
points.**

Francesco is asked to approve the revision "under the reading of §36.2
stated in A1.2.6". That reading must therefore be complete.

- **(a) ADRs.** The reading quotes §36.2's list of immutable artifacts only
  as far as "their Acceptance Tests included". The same list names
  **"ADRs"**, and this amendment annotates seven ratified ADRs in place
  (items 1–9 of the Amends list).
  - The project's practice is dated in-place annotation of ratified ADRs,
    carried by a new release: ADR-0035 on ADR-0015 D13, ADR-0024's own
    Amends, ADR-0054/0038.
  - Reading (i) plainly depends on that practice, and it should say so.
- **(b) R0326's file.** R0326's live file (`test_cpu_timing_exposure.c`) is
  one of the 14 casualties, but the reading argues only for R0353's file.
  - R0326's file has its own history under the same practice: 13 later
    commits since `db3a3378`, including R0353's own rewrite of the very test
    at :756.
  - The reading should cover it by name.
- **(c) "Eight releases have re-derived".** Four of the eight changed CHECK
  lines: R0357, R0407, R0410 and R0425. The other four edited helpers,
  seeds or comments. "Edited" is accurate. "Re-derived" is not.

**C-6. "ALL APPLIED" is not true of M-8.**

The claim appears in three places:
- A1's status (`:293`: "This revision applies all of its findings");
- the release document's status line;
- the state-file row.

But M-8 (commit crops of the scanned passages and figure axes) was not
done: `git ls-files` shows no image or crop under R0451's or R0408's
folders. M-8 was optional, so declining it is fine. Recording it as applied
is not.

*Repair:* either commit the crops, or record "M-8 declined (optional)" in
all three places.

### MINOR (author's discretion)

- **M-1.** Two passages still say `check_bus_discipline.sh` passes
  "unchanged (measured)", with no C-5 qualification:
  - `research_gate0.md:331-334` (F-IA7);
  - `blast_radius.md:73` (the structural-scripts row).
  
  Annotate both, as A1.2.2 now does.
- **M-2.** Specify the confinement check's scope.
  - The sweep should be a directory sweep of `src/machine/*.c`, like checks
    (4)–(6), with comments stripped.
  - `am_memory.c` should be excluded as the defining TU (the M-25 rule).
  - `tests/` must be outside the sweep: acceptance items 5 and 6 call
    `am_memory_iack_cycle` directly, with levels 0 and 8, which the CPU path
    can never pass.
  - "A sibling of check (1)" describes the purpose. Its shape is check (4)'s.
- **M-3.** Slot parity is H-3's `hpos` parity (`cpu_slot_is_eligible`), not
  `cck` parity. The two differ from line to line.
  - "An odd anchor" (A1.2.3, A1.5 item 2) should read "an anchor at an odd
    `hpos`".
  - A1.2.6's in-test rule should compute `dur` from `cck mod 5` and the slot
    wait from `hpos`.
  - The attempt-1 table's "hpos = cck" holds only in the line-0 tests.
- **M-4.** A1.2.4 says P0 "is where the acknowledge falls when the entry's
  internal cycle order is settled as a whole on bus-trace evidence". That
  reads as a prediction of the evidence. Reword it: "and it stays there
  until…".
- **M-5.** X-P16's remainder (A1.2.7, A1.7) should get its §24.3 impact:
  the two handler reads never occupy chip-bus slots, so an entry under DMA
  load is not delayed by them, while uncontended totals are unaffected.
  - Its trigger ("bus-trace evidence of an entry's prefetch") waits for
    evidence the case does not need. §8.12's header (p. 8-10) and ADR-0035
    D4 already establish the pair.
  - A scheduled trigger would be more honest, for example the next
    CPU-entry release or "before Historical Validation opens".
- **M-6.** `blast_radius.md` contradicts A1.2.6's reading in two places and
  has not been annotated:
  - the disposition paragraph (:134-140) still calls R0353's live file "a
    frozen release's suite";
  - §8's answers still say "9 checks … one frozen release's suite".

  Also commit the name sweep's raw output (A-iv-quinquies).
- **M-7.** `blast_radius.md` §7 counts hits in ADR-0022 (3) and ADR-0023 (1),
  but A1's Amends list gives them no disposition.
  - They are historical forward statements that A1 does not contradict, for
    example ADR-0022:472 "closes H-6's residual".
  - Say so in one line, so every sweep hit has a disposition.
- **M-8.** The most direct bridge in A1.1 is §8.12's own header (p. 8-10):
  "include the times for all stacking, the vector fetch, and the fetch of
  the first instruction of the handler routine".
  - That accounts for 3 writes and 4 reads, so the fifth counted read is the
    acknowledge.
  - `am_cpu.c:1435-1438` already argues it this way. Consider citing it
    alongside F-IA3 and Table 9-19.
- **M-9.** Consider three more acceptance items:
  - an acknowledge under a saturated chip bus costs exactly `dur`, and only
    the vector read waits (this pins "ESYNC never contends");
  - a vector-read failure after a successful acknowledge keeps the
    acknowledge's time charged;
  - no trace record is made for an acknowledge that fails during its wait,
    since the record is written after the wait.
- **M-10.** Three wording issues:
  - The Amends header says passages are "annotated in place at Gate 3", but
    D5's annotation is already in place (Gate 1).
  - A1.5's "the release specification binds them" names an artifact R0451
    does not have (no `specs/`). Name it: the Gate 3 brief.
  - Kind checks (:464/:694/:782) and constant checks (:503/:556) are not
    "computed from the rule". A1.5 item 10 should say which of the 14 it
    covers.
- **M-11.** The research record's corpus table should cite the project's
  standing disclosure for the User's Manual under §4.3.1. That list names
  the PRM, not the UM. The disclosure is R0325's research record, S2 row,
  and ADR-0012's. A1 rests entirely on the UM.
- **M-12.** `research_gate0.md:96-97`: "four passages in two different
  chapters (§3, §5, §6, Appendix B)" lists four chapters.
- **M-13.** Date the register row's file count. It is 58 at `2c9b8cb3` and
  60 at `633cf84e`, where the two extra files are this release's own correct
  meta-citations.

---

## 7. Disposition of attempt 1's findings

| # | disposition | evidence |
|---|---|---|
| **B-1** (§11.2 cited for the frozen-artifact rule) | **applied** | A1.2.6 cites §36.2 + §24.2 and quotes them correctly; D5 Corrections (c); `research_gate0.md:48-50`; `blast_radius.md:274-275`; register row `HISTORICAL_BOOT_MILESTONE_STATE.md:226`. The row's own trigger raises C-4 |
| **C-1a** (casualty count) | **applied** | 14 = 13 + 1, names correct; reproduced by my build (11 + 1 failing, plus :503/:556 by reading). Incomplete for premise checks (**C-3**) |
| **C-1b** (governing reading) | **applied, incompletely** | reading (i) stated; eight commits correct. Gaps: ADRs, R0326's file, "re-derived" (**C-5**) |
| **C-2** (HYP-VPA1 shape) | **applied correctly** | A1.2.5's statement matches D2's rule and p. B-4's clock-level rule; the d = 1 and d = 2 phase counts check; F-IA2 annotated (`:147-155`) |
| **C-3** (C-IA1 from Figure 5-11 and H-2) | **(i), (ii), (iv) applied; (iii) applied incorrectly** | restated as H-2; impact with sign; ADR-0015 FI in Amends item 5. The text-layer alternative is weighed, but "Fidelity cannot rank it above P0" contradicts A1.2.4 (**C-1**) |
| **C-4** (X-C7's kind) | **applied (EXACT)** | A1.2.3; three kind casualties named; `verify` re-run; reproduced |
| **C-5** (guard blind spot) | **applied in the ADR; two live docs unannotated** | A1.2.2 extends check (3) and adds a confinement check; my mutation confirms both the gap and the fix. Scope unspecified (**M-2**); F-IA7 and `blast_radius.md:73` still say "unchanged" (**M-1**) |
| **C-6** (Amends list) | **applied, with two stale line citations** | ten items with content; code sites added to `blast_radius.md` §7. Lines wrong for item 1 (**B-1**) |
| **C-7** (Future implications) | **applied** | A1.7 carries all five items |
| **C-8** (acceptance tests) | **applied** | A1.5 items 1–11 cover the whole minimum set; additions suggested (**M-9**) |
| **M-1** (verbatim B-4 quote) | **applied** | verified on my own decode |
| **M-2** (the "memory" bridge) | **applied** | A1.1 "The bridge…"; F-IA3 qualified (`:173-180`); D5 Corrections (b) |
| **M-3** (Figure 3-1; A0 representation) | **applied** | A1.2.1, second bullet |
| **M-4** (level rejection) | **applied** | A1.2.2's contract; `scratch_iack_rev2.diff` rejects level 0 and 8 before time moves |
| **M-5** (three alternatives) | **applied** | A1.3: `kind` value, function-code field, text-layer placement |
| **M-6** (owner name) | **applied** | "the CPU-validation track" |
| **M-7** (intermediate ROM event) | **applied** | A1.4, third bullet. Its base is undated (**C-2**) |
| **M-8** (commit crops, optional) | **not applied, yet recorded as applied** | no image under R0451 or R0408 (**C-6**) |
| **M-9** (after-sentence annotation) | **applied** | D5 Corrections block (`:176-191`); the ratified text is otherwise byte-identical to `41f6e1e6`. The restructure caused **B-1** |

---

## 8. Scope and specification: what goes back

- **Gate 0 (research record): send back.** B-2 and B-3 are repairs to the
  record: regenerate §6, and annotate F-IA3. C-2's re-measurement is a Gate
  0-class measurement on the current base (or it is bound to Gate 4). M-1,
  M-6 and M-12 are annotations.
- **Gate 1 (the amendment): send back.**
  - B-1, C-1, C-3, C-4, C-5 and C-6 are text repairs.
  - None changes the design, the entry point, the accounting or the kind.
  - C-1 may change what Francesco is asked to decide. It adds C-IA1 to
    A1.6.
- **Release scope: unchanged,** provided C-4 is resolved by an explicit
  approval or by striking the register row's same-edit clause. Gates 3–5 can
  stay host-only. Gate 3 stays on Opus, as Gate 0 decided, and I endorse
  that.

---

## 9. What remains Francesco's at ratification

1. **The amendment itself:** the acknowledge as one CPU-space ESYNC word
   cycle through `am_memory_iack_cycle`, and H-6 and X-C7 discharged.
2. **The live-suite revision at its true scope:**
   - 14 assertions with new expected values: 13 in R0353's live file and 1
     in R0326's;
   - 3 premise checks re-narrated with their conditions unchanged (C-3);
   - all under the completed reading of §36.2 (C-5).

   R0353's and R0326's frozen records stay untouched.
3. **X-C7's kind: EXACT.** I recommend it independently. It is the only kind
   that agrees with ADR-0014 D1 once the footnote's condition is modelled.
4. **C-IA1, the acknowledge at the entry's start (P0), once C-1 is applied.**
   - This is a departure from Figure 5-11: both of its layers show a
     non-zero step first.
   - It is chosen on H-2's uniformity, which §7.3 ranks below Fidelity.
   - Its per-entry effect is unbiased in the mean. Its observable effect is
     a Kickstart frame shift of one frame in P0 against P1, to be
     re-measured (C-2).
   - The alternative is the text-layer placement, which re-decides ADR-0015's
     order piecemeal.
5. **§28.3 (C-4):** whether this release may carry the D5 citation
   corrections (and, if intended, the §11.2 corrections in the ADRs and
   `am_cpu.c` it edits), or whether they go to the housekeeping release.

---

## 10. Gate 2 recommendation

**FAIL, bounded. Recommended to Francesco, not decided.**

**Before re-attempt 3:**
- Repair B-1, B-2 and B-3 (mechanical).
- Apply C-1…C-6.
- Run the one Kickstart re-measurement on the release's base, or bind it to
  Gate 4 with a stated consequence (C-2).
- Apply the minors at the author's discretion.

No further `verify` re-measurement is needed while P0 and EXACT stand. My
reproduction on `633cf84e` confirms the rev-2 figures.

**Endorsed now:**
- the mechanism and its 40 + L arithmetic;
- the D5 corrections;
- the new entry point's contract;
- the trace representation;
- EXACT and X-C7's discharge;
- HYP-VPA1 as restated;
- the guard extension;
- "no new ADR";
- Gate 3 on Opus;
- host-only Gates 3–5.
