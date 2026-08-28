<!-- R0416 Gate 2, attempt 3 (scoped) - verdict FAIL. Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-28. B-11: the cascade is FOURTEEN signatures (minimal-closure compilation, 7 build rounds; attempt 2's 'seven' was its own miscount, inherited in good faith - verify 26,908/0 re-confirmed on the minimal fold); B-12 B-8's repair missed the design's two copies; B-13 the Consequences bullet and ADR-0026's amendment note carry retracted claims. M-18..M-22 (check-4 scope pinned needed; the witness ground is stronger than claimed: exactly TWELVE never-listed offsets, the manual's own RESERVED rows), m-17..m-20 (including the SECOND rot-prone witness at \$DFF180, named for Denise). The process residual named: the repair set is where the CLAIM lives, greppable every time. Applied as rev 4. -->

Execution complete. Every rev-3 repair has been checked against primary sources, the compiler, and the running suite. No repository file was modified (`git status --porcelain` empty at entry and exit).

---

# R0416 — Disk DMA — Gate 2 Architecture Review (attempt 3, SCOPED)

**Model:** Opus 5, via this subagent's frontmatter default. Read, not assumed: `/home/francesco/projects/Aminds/.claude/settings.json` carries a `permissions` block and **no model pin**; `/home/francesco/.claude/settings.json` carries `"model": "claude-fable-5[1m]"`, `"effortLevel": "xhigh"` — subagent frontmatter takes precedence over the session model. The Machine Timing design-phase override is CLOSED (2026-08-24); R0416 is a Custom Chipset release, so rule-13 escalation governs. **No fallback observed.**

**Verdict: FAIL.** Findings numbered from where attempt 2 stopped: **B-11…B-13, M-18…M-22, m-17…m-20.**

Attempt 2's §5 verified-sound list is not re-litigated. Most of rev 3 landed, and the parts that landed are right. What fails is, for the third consecutive revision, the same thing: a correction that reached the artifacts it was named against and stopped one copy short — and, this time, a corrected number that is still wrong, because attempt 2 itself miscounted and rev 3 adopted the miscount in good faith.

All experiments ran on a copy at `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/declab3`.

---

## 1. What was executed

| check | result |
|---|---|
| **Cascade experiment, minimal closure:** de-const `am_chipset_tick` alone, then close only what the compiler forces, iteration by iteration (7 build rounds) | **FOURTEEN signatures**, not seven — enumerated below |
| whole tree (library + every test binary) built on the minimal 14-signature set | **0 errors** |
| `verify` on that tree | **26,908 `[PASS]`, 0 `[FAIL]`** — independently re-confirms both S-6's baseline number and the fold's behaviour-neutrality on the *minimal* set |
| the five `am_chipset.c` engine statics (`:1807/2134/2425/2822/3124`) | **stay const, untouched** — S-1's "Every existing engine's code is UNCHANGED" is **true**, and now proven for the minimal patch |
| node0060's ER legend + `&` code + BLTDDAT row vs ADR D6's quotation (`LC_ALL=C /bin/grep -a`) | **verbatim-exact**, all three |
| R0103's CMakeLists sentence vs D9's quotation (`CMakeLists.txt:57-59`) | **verbatim-exact** |
| App B (node0060) offsets re-extracted properly (bare-offset continuation rows and `~`/`*`/unprefixed columns all parsed) | **244 of 256 even offsets ARE listed; exactly TWELVE are never listed: $1E6 $1E8 $1EA $1EC $1EE $1F0 $1F2 $1F4 $1F6 $1F8 $1FA $1FC.** $1FE **is** listed (`NO-OP(NULL) 1FE`) |
| $DFF1F6 against the live decode table (`am_chipset.c`) | **unclaimed** — highest case is `0x017E`; no `1f6` anywhere in `src/`, `include/`, `tests/` |
| ADR-0015 D2(b), ADR-0022 Consequences, ADR-0026 D4 amendment blockquotes | **all three in place, honest, and cleanly separable** — m-9 repaired |
| `docs/guides/GATE0_RESEARCH_PROTOCOL.md` A-iv-bis | **present**, accurate |
| S-1's cited line numbers (`am_memory.h:61-82`, `am_memory.c:735-737`/`:228`, `am_chipset.h:~1661`) | **all four point at exactly the claimed text** |
| M-13's visibility claim vs `am_memory.c:922-944` | **accurate** — `bus_cycle` precedes `path_word_read` |
| milestone conformance | `CUSTOM_CHIPSET_MILESTONE_STATE.md:184` "Next action: DISK DMA" — **exact match** |

**The fourteen signatures the fold actually forces** (23 changed lines, four TUs, four public headers):

`am_chipset_tick`; `am_bus_cpu_cycle`; **`am_bus_settle`**; **`am_bus_elapse`**; **`am_bus_instruction_boundary`**; **`enter_one_cck`** (static, `am_bus.c:38`); **`settle_debt`** (static, `am_bus.c:55`); `bus_cycle` (static, `am_memory.c:719`); `am_memory_read8/16/32`; `am_cpu_reset`; `resolve_conditional_branch`; `resolve_dbcc`.

---

## 2. Blocking findings

### B-11. The signature count is still wrong — now in the *other* direction. The fold forces FOURTEEN, and D9 states as fact something the compiler refutes.

D9 and S-1 both say **"SEVEN signatures"**, enumerate **nine names**, and D9 adds a parenthetical:

> "(`am_bus_settle`/`elapse`/`instruction_boundary` are called with non-const memory already and cost nothing)"

That sentence is false. Closing the cascade minimally, the compiler forces all three:

```
src/machine/am_bus.c:439:29: error: passing argument 2 of 'settle_debt'
    discards 'const' qualifier          →  am_bus_settle must change
src/machine/am_bus.c:456:37: error: passing argument 2 of 'enter_one_cck'
    discards 'const' qualifier          →  am_bus_elapse must change
src/machine/am_bus.c:604:67: error: passing argument 3 of 'am_bus_elapse'
    discards 'const' qualifier          →  am_bus_instruction_boundary must change
```

Attempt 2's "cost nothing" was true of their *call sites* and false of their *signatures*; and its "seven" counted only the cascade *beyond* S-1's declared set, never the total. Rev 3 read it as a total and wrote it into both authority documents. Two further signatures — the `am_bus.c` statics `enter_one_cck` and `settle_debt` — are named nowhere in any artifact; they were inside attempt 2's wholesale patch and so never surfaced as errors it had to count.

This matters beyond arithmetic. S-1 is a **binding** spec that enumerates the set Gate 3 must change; it is short by five functions and contains an explicit instruction not to change three of them. And the API surface is larger than "declared": after the fold, **four public headers** change signatures — `am_bus.h` (×4), `am_chipset.h`, `am_memory.h` (×3), `am_cpu.h` — not the bus alone.

**The good news is stronger than before, and it is Francesco's:** on the *minimal* 14-signature set the whole tree builds and `verify` reports **26,908/0**. Option (A) costs fourteen signatures and still costs no correctness.

**Repair.** Enumerate the fourteen in D9 and S-1; delete the "cost nothing" parenthetical and replace it with what it should have said (their *callers* are unaffected — the call sites already hold non-const memory — but their signatures change); name the two `am_bus.c` statics; state that the change touches four public headers.

### B-12. B-8 reached the record and the ADR and did **not** reach the design. Both false copies attempt 2 named by name survive verbatim.

Attempt 2 listed the three artifacts asserting CC-27's false premise. The record ✓ and ADR D6 ✓ are repaired. The design is not:

- `docs/disk_dma_design.md:26-27` — *"DSKDATR $008 (READ: `dsk_dat` — CC-27, **an unsourced convention**, rowed)"*
- `docs/disk_dma_design.md:94` — *"CC-27 (DSKDATR reads `dsk_dat` — **\"ER\" undefined anywhere**)"* — in the **§17.6 accuracy classification table**, the row that will be lifted into the milestone register at freeze.

The second is the worse one: it is classified as `convention`, when the release has now established it is a **modelled divergence from a sourced statement**. That is a different accuracy class with a different reason, and the table is precisely where the class is recorded.

This is the third revision in a row to fail the R0413 "every copy" standard, on the third different finding. The pattern is not carelessness about any one fact; it is that repairs are applied to the documents a finding *argues from* rather than to the set of documents the claim *appears in*.

**Repair.** Rewrite both design copies to the ADR's own rev-3 wording, and reclassify the §5 row (`modelled divergence from a sourced statement`, node0060's legend cited).

### B-13. The ADR's own blast-radius bullet still carries the rev-2 account — and the amendment note this release inserted into a ratified ADR states something D9 retracted.

1. `0031-disk-dma.md`, **Consequences**: *"plus D9's write path … the non-const threading through `am_chipset_tick` and **the four bus entries** — a declared cross-module API change"*. This is the rev-2 five-signature account, verbatim, in the bullet whose job is to record the blast radius — the exact sentence B-6 was raised against. D9 was corrected; the Consequences bullet was not, so the ADR now contradicts itself in two directions at once (D9 says only `am_bus_cpu_cycle` matters among the four; Consequences says four; the compiler says four *plus* two statics *plus* the memory/CPU cascade the bullet omits entirely).

2. `docs/adr/0026-bitplane-dma.md:264` — the in-place amendment **this release inserted into a ratified ADR** still says the storage write is *"a pure byte store (**no chipset re-entry, no decode**, no derive)"*. M-13 established that it *does* decode (`resolve_cycle`, three times per call) and D9 was rewritten accordingly — *"decodes through `resolve_cycle`, which is bus-blind, chipset-blind and overlay-blind (ADR-0016 U10) — WHICH IS WHY it cannot re-enter"*. ADR-0026's note is the copy other releases will read as the record of what R0416 did to D4, and it asserts the retracted claim. The same note also carries "the four bus entry points".

**Repair.** Correct the Consequences bullet to the enumerated set (B-11), and bring the ADR-0026 amendment note into line with D9's own final wording. Amending another ADR in place is a privilege this project grants on the condition that what gets written is what was decided.

---

## 3. Major findings

### M-18. The binding spec contradicts itself about the guard the ADR advertises as built.
S-1: *"**check_bus_discipline.sh gains check (4)**"*. S-6: *"`check_bus_discipline.sh` **all three checks**"*. One release, one spec, two counts. S-6 is the regression-discipline clause Gate 4 reads.

### M-19. Check (4)'s scope is left for Gate 3 to invent — and as worded it does not guard the surface D9 opens.
`tests/check_bus_discipline.sh`'s idiom is an explicit **participant-TU list** (`am_chipset.c`, `am_cia.c`) for checks (2) and (3). "Permitted in `am_chipset.c` alone" does not say whether check (4) iterates that list (in which case it forbids exactly one thing: `am_cia.c` writing storage) or sweeps `src/machine/` (in which case it also covers `am_bus.c` and `am_machine.c`). That matters, because **`am_bus.c` is precisely where the fold puts new non-const storage views** — six signatures of them. A guard that stops at the participant list leaves the newly-writable path unguarded and the ADR's "GUARDED MECHANICALLY" overstated. B-4 exists to stop Gate 3 choosing this.

### M-20. S-5's sourced ground for the pinned witness carries a wrong number — and ignores the stronger ground the manual actually offers.
The address **$DFF1F6 is correct**: it is in the true never-listed set and is unclaimed by the decode table (verified both ways). But S-5 calls it *"one of the **35** even offsets Appendix B's own address-order table NEVER lists"*. Re-extracted properly, the table lists 244 of 256 even offsets; the never-listed set is exactly **twelve**, $1E6–$1FC. Attempt 2's 35-item list counted as "never listed" rows the table *does* carry — bare continuation rows such as `0AC`, `0AE`, `0BC` and `~068` — and its own parenthetical ("$1E6-$1FC permanently unlisted") is the part that was right. rev 3 inherited the wrong number in good faith; it is still a number in a binding document that does not trace (§7.2).

Two further precisions, both cheap and both strengthening the choice: `$1FE` **is** listed (`NO-OP(NULL)  1FE`), so it is not an exception *within* the unlisted set; and the table's own terminal rows read `RESERVED     1110X` / `RESERVED     1111X`, the manual's bit-pattern coverage of that whole block. The honest ground for the witness is therefore stronger than silence — *the manual declares the block reserved and names no register in it* — which is exactly the kind of statement A-v asks for.

### M-21. The release document's Gate history has no attempt-2 entry.
`R0416_Disk_DMA.md` records attempt 1's FAIL in full and then stops at *"**Gate 2, re-attempt:** after Francesco's B-1 decision + the spec."* Attempt 2's FAIL, its five blockers, Francesco's option (A) already exercised, and rev 3 are absent from the release's own history — while both ADR-0031's Status block and this review's predecessors carry them. The release document is the artifact the freeze reads.

### M-22. The spec binds itself to the wrong revision.
`disk_dma_implementation.md:3`: *"Authority (§11.1): **ADR-0031 rev 2**"*. The ADR is rev 3, the design header already says *"design for ADR-0031 revision 3"*, and §11.1's whole point is that the spec's authority pointer is load-bearing.

---

## 4. Minor findings

- **m-17.** D3's step-5 clause moved during the M-11 edit and now trails the *suspend* sentence as a second consecutive parenthetical: *"…a stated choice no source makes (part of CC-26's row) (the program then writes $4000 per the manual's step 5 — the model does not do it for them)."* Step 5 belongs to **completion**, not to resume — and B-10's two re-arming assertions turn on exactly when it happens.
- **m-18.** M-16 landed in node0030's disposition ✓ but not in **F-DK1**, which still asserts the three-way DMAON citing *"node0193's own AND"* with no conflict note. The record now says two things in two places about the same conflict.
- **m-19.** M-15's precise spelling reached D7 ✓ and S-4 ✓; the design §3 still says *"before the derive block"*. Not wrong, but it is the vague phrasing whose earlier variant was.
- **m-20.** The witness repair fixes one probe and leaves its neighbour in the same `CHECK` block: `test_agnus_skeleton.c:~1073` uses **$DFF180 (COLOR00)** as an "unclaimed address" witness, which will rot silently the moment Denise's colour registers land — the identical defect B-5 named. Not R0416's to repair (R0416 does not claim $180), but this release is establishing the permanent-witness convention, and one clause naming the second occurrence would let the Denise release find it.

---

## 5. Verified landed in rev 3 — recorded so attempt 4 does not re-run it

- **B-7 discharged.** All three in-place amendments exist, quote honestly, preserve the amended text intact, and are cleanly separable: ADR-0015 D2(b) (`:182-191`, with the amended decision text following intact at `:193`), ADR-0022's Consequences (`:410-416`, preserving the read-side-effect half explicitly), ADR-0026 D4 (`:254-266`, **m-9 repaired** — the original's trailing sentence resumes outside the blockquote at `:268`). S-1 schedules all five remaining copies and **every cited line number is accurate**.
- **B-8's source work is right.** The ER legend, the `&` code and the BLTDDAT second member are verbatim-exact in ADR D6 and in the record; node0060's and node0030's dispositions are updated (M-16's first half); F-DK1 carries the CC-27 correction; the modelled-divergence argument (*the source says DMA-only and dummy address; it does not say what a CPU read returns; the model returns the buffer the address names rather than inventing bus noise*) is sound and correctly argued **against** what the source says rather than in a vacuum; A-iv-bis is installed in the guide. **The Gate 0 artifact is now correct** — B-8 no longer sends the release backward past Gate 1.
- **B-9's value is right** — $DFF1F6 is genuinely never-listed and genuinely unclaimed (only its stated arithmetic is wrong, M-20).
- **B-10 landed** — design suite 2 carries **both** assertions: one write re-arms while `dsk_len` bit 15 stands; the full pair is needed after the program's step-5 $4000.
- **M-9 ✓** (all three copies of the contract claim gone: ADR Future implications, Rows-at-freeze, release doc). **M-10 ✓** (rows rebuilt: CC-25, CC-26 with owner *and* trigger, CC-27, SRC-7, the two bugs with the DSKBLK observable, the ADKCON bits, the INDEX deferral, the discipline residual with owner and trigger). **M-11 ✓** in **both** D3 and S-4 (input live, loss disclosed, `dsk_synced` survives, "active/synced" spelling). **M-12 ✓** as a committed mechanism in D9 and S-1 (scope open, M-19). **M-13 ✓** both halves, and the visibility half is *verified accurate against the code*. **M-14 ✓** (design §5 and Alternatives (B) now agree with D5). **M-15 ✓** in the ADR. **M-17 ✓** (Context says FIVE and enumerates five). **m-10 ✓** (D3's fragment now has a verb), **m-11 ✓**, **m-12 ✓** (`AM_CHIPSET_CUSTOM_CLASS_READ_EFFECT` pinned), **m-13 ✓** (`AM_CHIPSET_DMACON_DSKEN`), **m-14 ✓** (CC-26 owner, and it now appears in the ADR), **m-15 ✓**, **m-16 ✓**.
- **The write path's safety, re-confirmed on the minimal patch:** the fold is behaviour-neutral (26,908/0), the engines keep const, and nothing in the release's engineering conclusion is in doubt.

**Boundaries touched, stated explicitly.** §14.2 Layer Responsibility — the drive seam stays inside Paula's model ✓. §14.3 No Leakage / §14.4 HAL — untouched ✓. §15.6 State Ownership — nine fields owned by `am_chipset_t`, threaded-never-stored preserved ✓. §16.2 Component Isolation — the participant/memory read-only boundary is deliberately opened; **decided (D9), argued correctly (M-13), still mis-measured (B-11) and under-guarded (M-19)**. §16.3 No Hidden Coupling — DSKBYTR's read effect declared on the R0411 precedent ✓; the nested-write visibility now **declared and verified** ✓. §16.4 — ordering given both ways and correct ✓.

**Priority order (§7.3).** Historical Fidelity: now well served — B-8's repair closes the one place a source that spoke had been recorded as silent, and M-20's correction would make the witness ground stronger still. Architectural Correctness: the *design* is sound; what fails is its record — B-11 (a false statement about the compiler in the authority document), B-13 (a false statement inserted into a ratified ADR). Maintainability: B-12, M-18, M-21, M-22 are one finding wearing four hats — corrections applied to the arguing document and not to the set. Reproducibility: protected ✓ (26,908/0 re-run).

**On the ADR question (§7.5).** ADR-0031 remains the right vehicle and a new ADR remains unquestionably required; nothing found here changes that. Its amendment surface is now **complete and in place** (ADR-0026 D4, ADR-0015 D2(b), ADR-0022's Consequences) — subject only to B-13's correction of what one of those notes says.

**On Gate 3's model.** Rule-13 escalation to Opus stays correctly claimed, and B-11 does not change it: the cascade is mechanical once enumerated. Nothing here calls for Fable.

---

## 6. Verdict

**FAIL** — a recommendation to Francesco, not a gate-pass. Final approval authority is his (Manifest, *Human and AI Collaboration*; Roadmap §3).

Before Gate 2 is re-attempted:

1. **B-11** — the fourteen signatures enumerated in D9 and S-1; the "cost nothing" parenthetical deleted; `enter_one_cck` and `settle_debt` named; the four public headers stated.
2. **B-12** — the design's two CC-27 copies rewritten, and its §17.6 row reclassified from `convention` to a modelled divergence from a sourced statement.
3. **B-13** — the ADR's Consequences blast-radius bullet corrected, and ADR-0026's in-place amendment note brought into line with D9 ("no decode" retired; the signature description corrected).

M-18…M-22 with the same revision; m-17…m-20 with it or at freeze.

**What this does not say.** It does not reopen Gate 0's escalation finding, it does not question the release's subject, and it does not doubt option (A): the minimal fold builds the whole tree and passes 26,908 checks with none failing, which is now confirmed twice by two reviewers on two different patches. One of the three blockers (B-11) exists because *this review's own predecessor* published a count it had not computed as a total — recorded here plainly, because a review that inherits a number without re-deriving it is the same defect the corpus grep taught this release last time. The other two are the "every copy" discipline, which has now been the decisive finding at three consecutive attempts and is worth naming as a process residual in its own right: the repair set for a finding is the set of documents the *claim* lives in, not the set the *finding* argued from — and on this release that set has been enumerable by grep every single time.

---

**Archive this review at:** `/home/francesco/projects/Aminds/releases/R0416_Disk_DMA/docs/gate2_review_attempt3.md`

**Files that carry the findings (absolute):**
- `/home/francesco/projects/Aminds/docs/adr/0031-disk-dma.md` (B-11, B-13, m-17)
- `/home/francesco/projects/Aminds/releases/R0416_Disk_DMA/specs/disk_dma_implementation.md` (B-11, M-18, M-19, M-20, M-22)
- `/home/francesco/projects/Aminds/releases/R0416_Disk_DMA/docs/disk_dma_design.md` (B-12, m-19)
- `/home/francesco/projects/Aminds/docs/adr/0026-bitplane-dma.md` (B-13)
- `/home/francesco/projects/Aminds/releases/R0416_Disk_DMA/R0416_Disk_DMA.md` (M-21)
- `/home/francesco/projects/Aminds/releases/R0416_Disk_DMA/docs/research_disk_dma_ground_truth.md` (m-18)
- `/home/francesco/projects/Aminds/tests/machine/test_agnus_skeleton.c` (m-20 — the second, unrepaired witness at $DFF180)