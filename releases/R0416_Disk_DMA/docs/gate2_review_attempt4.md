Execution complete. Every rev-4 repair checked against primary sources, the headers, the guard script, and the corpus. No repository file was modified (`git status --porcelain` empty at entry and exit).

---

# R0416 — Disk DMA — Gate 2 Architecture Review (attempt 4, SCOPED)

**Model:** Opus 5, via this subagent's frontmatter default. Read, not assumed: `/home/francesco/projects/Aminds/.claude/settings.json` carries a `permissions` block and **no model pin**; `/home/francesco/.claude/settings.json` carries `"model": "claude-fable-5[1m]"`, `"effortLevel": "xhigh"` — subagent frontmatter takes precedence over the session model. The Machine Timing design-phase override is CLOSED (2026-08-24); R0416 is a Custom Chipset release, so rule-13 escalation governs. **No fallback observed.**

**Verdict: PASS WITH CONDITIONS.** Findings numbered from where attempt 3 stopped: **B-14, M-23…M-25, m-21…m-22.**

Attempt 3's §5 verified-landed list is not re-litigated. The substance of rev 4 landed, and this time the substance is the whole architectural question: the fourteen-signature cascade is enumerated correctly in both authority documents, the caller-vs-signature statement is right, the four public headers are named and verified, both design CC-27 copies carry the modelled-divergence wording, the §17.6 row is reclassified, and ADR-0026's in-place note has been brought into line with D9. What remains is four mechanical edits whose correct content is already published elsewhere in the same corpus.

---

## 1. What was executed

| check | result |
|---|---|
| corpus grep, three targets + ADR-0026 + ADR-0031 + release doc, for `seven signatures` / `four bus entries` (line-based, as attempt 3 specified) | **zero hits outside review archives** — and this is the trap, see B-14 |
| the same corpus re-scanned **newline-flattened** (`tr '\n' ' '`) for `(seven\|five\|nine\|four\|three\|fourteen) signature`, `four bus entr`, `all (three\|four) checks`, `no chipset re-entry`, `unsourced`, `35 even` | **one surviving stale count**, in the binding spec — B-14 |
| D9's and S-1's fourteen names, compared against attempt 3's proven set | **exact match, both**, all fourteen, no additions, no omissions |
| the "cost nothing" parenthetical | **retired**; D9 now states callers-unaffected / signatures-change correctly |
| four public headers, verified in the source | `am_bus.h` ×4 (`:548/:568/:590/:633`), `am_chipset.h` (`:1688`), `am_memory.h` ×3 (`:465/:492/:515`), `am_cpu.h` (`:19434`) — **all present, all currently `const`** |
| design's two CC-27 copies (B-12) | **both repaired**; §17.6 row now reads `modelled divergence from a sourced statement` with node0060's legend cited |
| ADR-0026's in-place note (B-13.2) | **repaired** — "no decode" retired, `resolve_cycle` bus/chipset/overlay-blind wording matches D9 verbatim in substance, "four bus entry points" replaced by "the FOURTEEN signatures ADR-0031 D9 enumerates" |
| ADR-0031 Consequences bullet (B-13.1) | **repaired** — "the FOURTEEN-signature cascade D9 enumerates, across four TUs and four public headers" |
| ADR-0015 D2(b) and ADR-0022 Consequences amendment notes | **clean** — honest, separable, carry no stale count |
| **node0060 re-extracted independently** (`LC_ALL=C /bin/grep -a`, tags stripped, prefixed/continuation rows parsed) | **244 of 256 even offsets listed; exactly TWELVE never listed: $1E6 $1E8 $1EA $1EC $1EE $1F0 $1F2 $1F4 $1F6 $1F8 $1FA $1FC.** `NO-OP(NULL) 1FE` at line 365; `RESERVED 1110X` / `RESERVED 1111X` at lines 363-364 — **M-20's ground confirmed in full, third derivation** |
| `$DFF1F6` against `src/`, `include/`, `tests/` | **unclaimed** (only test PC values `0x000001F6`) |
| `check_bus_discipline.sh` structure | **three checks today**, so S-6's "all FOUR" is right; checks (2)/(3) use explicit participant-TU lists — M-19's departure from that idiom is stated and reasoned in S-1 |
| `src/machine/` inventory vs check (4)'s pinned scope | `am_bus.c am_chipset.c am_cia.c am_cpu.c am_machine.c am_memory.c am_timing.c` — **`am_memory.c` carries 3 occurrences of `am_memory_storage_write`** (the definitions). M-25 |
| F-DK1 conflict note (m-18) | **landed** |
| release doc Gate history (M-21) | **attempts 2 and 3 both present, in full** |
| the two witnesses | `test_agnus_skeleton.c:1077` ($DFF008, to move) and `:1073` ($DFF180/COLOR00, named for Denise in the ADR's rows-at-freeze) — **both as described** |
| milestone conformance | `CUSTOM_CHIPSET_MILESTONE_STATE.md:184` "Next action: DISK DMA" — **exact match** |

---

## 2. What is genuinely new in this release

Unchanged from attempt 1's finding and re-affirmed here: the architecturally new surface is **the model's first memory-WRITING DMA channel** (D9). Every prior participant — bitplanes, copper, sprites, audio — reads chip RAM through a `const` storage view; ADR-0026 D4 made that a *type property* and argued re-entrancy safety from it. R0416 retires the type and keeps the property as a guarded discipline. Four subsidiary novelties ride with it: a double-write arming interlock (a register that must be written twice), a named drive boundary, an early-read register class (DSKDATR $008), and the first register carrying both a readable value and a read side effect (DSKBYTR). Gate 0's escalation finding is correct and is not reopened.

---

## 3. The blocking-class finding

### B-14. B-11 is not discharged. The binding spec still states the retracted count — in a sentence a line-based grep structurally cannot see.

`releases/R0416_Disk_DMA/specs/disk_dma_implementation.md`, S-6, lines 98-99:

```
Smallest Correct Change: the de-consting touches the SEVEN
signatures and the one new writer, nothing else.
```

S-1, seventy lines above it in the same binding document, says **FOURTEEN**. One spec, two counts, and the surviving one is the number attempt 3 proved the compiler refutes.

Three consecutive reviews grepped for `seven signatures` and found nothing. So did I, on the first pass. The reason is mechanical and worth stating precisely, because it is the actual lesson of this attempt: **these documents are hard-wrapped at roughly seventy columns, and this phrase straddles a line break** — `SEVEN` ends line 98, `signatures` begins line 99. A line-oriented `grep` cannot match across it. Every multi-word claim in this corpus has a substantial chance of being invisible to the exact search that was meant to prove it gone.

That is the same shape as B-8's lesson — a grep that failed silently and was trusted — and it deserves the same treatment. A-iv-bis taught the corpus tool to survive ISO-8859 content (`LC_ALL=C /bin/grep -a`). This teaches it to survive hard wrapping:

> **A-iv-ter (proposed):** before asserting a phrase is *absent* from a hard-wrapped document, flatten newlines first — `tr '\n' ' ' < f | tr -s ' ' | LC_ALL=C /bin/grep -o -i -E '.{60}PHRASE.{60}'`. A line-based negative result over wrapped prose is not evidence of absence.

This is where attempt 3's process residual was too optimistic: it said the repair set "has been enumerable by grep every single time." It was enumerable by the *right* grep. The one three reviewers ran was the wrong one.

**Repair.** S-6: `SEVEN signatures` → `FOURTEEN signatures`. Nothing else in the sentence changes.

---

## 4. Major findings

### M-23. The spec binds to a revision no document declares. (M-22, landed and overshot.)

- spec: *"Authority (§11.1): **ADR-0031 revision 4** + the design rev 4"*
- ADR-0031: *"**Status: Proposed, revision 3**"*
- design: *"Status: design for ADR-0031 **revision 3**"*, and §2's *"CC-27 as REWRITTEN at ADR **rev 3**"*
- release doc: *"Applied as **rev 4**."*

M-22 asked the spec to stop pointing at rev 2. Rev 4 pointed it at rev 4 — correct in spirit, since the ADR's *content* is now rev-4 content — but neither the ADR nor the design was relabelled. §11.1 makes the spec's authority pointer load-bearing precisely so a reader can tell whether the spec binds the current text; today it names a revision that exists nowhere.

**Repair.** Bump ADR-0031's Status to `Proposed, revision 4`, and the design's header to `design for ADR-0031 revision 4`. The design's §2 in-line "at ADR rev 3" is a *historical* reference (when CC-27 was rewritten) and is correct as it stands — leave it.

### M-24. ADR-0031's Status block does not record attempt 3.

The Status narrates attempt 1's five blockers and attempt 2's B-6…B-10 in full, each with its revision bump. Attempt 3's FAIL — B-11, B-12, B-13, M-18…M-22 — appears only as a parenthetical *inside* B-6's description ("attempt 3's minimal-closure proof; attempt 2's own 'seven' was a miscount"). The release document carries the attempt-3 entry properly (M-21 landed); the ADR, which is what freeze ratifies and what every future release reads, does not.

**Repair.** One Status entry in the shape the ADR already uses twice: attempt 3 FAILED on B-11 (the cascade is fourteen, minimal-closure), B-12 (the design's two CC-27 copies), B-13 (the Consequences bullet and the ADR-0026 note); M-18…M-22 and m-17…m-20 applied as revision 4.

### M-25. Check (4)'s pinned scope, as specified, cannot pass.

S-1 pins it well and for the right reason — the participant list would leave `am_bus.c` unguarded, which is exactly where the fold puts six new non-const storage views. But as written:

> *"it sweeps ALL of `src/machine/` — not the participant list — forbidding `am_memory_storage_write*` everywhere except `am_chipset.c`"*

`src/machine/am_memory.c` is inside `src/machine/` and contains three occurrences of `am_memory_storage_write` — the **definitions** of the sextet's write half. A guard implemented literally to S-1 fails on the file that provides the thing it guards. Gate 3 would then either deviate from a binding spec (a rule-14 deviation, on the guard that three ADRs now cite by name as the reason the discipline holds) or ship a red check.

The script already has both idioms needed: check (3) strips comments (`cc -fpreprocessed -dD -E`) and matches *call shape* (`[[:space:]]*\(`). One clause closes it.

**Repair.** Add to S-1: check (4) sweeps `src/machine/` excluding `am_memory.c` (the defining TU), matching call sites, comments stripped as check (3) does. This is a spec precision, not a design change — it does not send the release back to Gate 1's decisions, only to its spelling.

---

## 5. Minor findings

- **m-21.** ADR-0031 D3's m-17 repair added the completion sentence but did not delete the clause it replaced. The text now reads: *"At COMPLETION (lencnt 0), the program performs the manual's step 5 ($4000) — the model does not do it for them (m-17: this clause belongs to completion, not suspend) (the program then writes $4000 per the manual's step 5 — the model does not do it for them)."* Nothing false; the same sentence twice. Delete the trailing parenthetical.
- **m-22.** D9 and the Status cite behaviour-neutrality as *"133/133 test binaries green"* — attempt 2's evidence, honestly attributed, but measured on attempt 2's **wholesale** de-const, not on the fourteen-signature set the ADR now specifies. The matching evidence exists and is stronger: attempt 3's minimal fold built the whole tree and ran **26,908 [PASS] / 0 [FAIL]**, which S-6 already carries as the baseline. Cite the evidence for the patch actually specified (§7.2).

---

## 6. Boundaries, priority order, and the ADR question

**Boundaries touched, stated explicitly.** §14.2 Layer Responsibility — the drive seam stays inside Paula's model, the ADF layer's trigger intact ✓. §14.3 No Leakage and §14.4 HAL — untouched; nothing in this release reaches the bare-metal boundary ✓. §15.6 State Ownership — nine scalars owned by `am_chipset_t`, threaded-never-stored preserved ✓. §16.2 Component Isolation — **this is the boundary the release deliberately opens**: the participant/memory read-only boundary. Decided (D9), argued correctly (M-13's `resolve_cycle` blindness), now correctly measured (fourteen, verified), and guarded — subject to M-25's one clause. §16.3 No Hidden Coupling — DSKBYTR's read effect declared on the R0411 precedent; the nested-write visibility (`bus_cycle` before `path_word_read`) declared rather than discovered ✓. §16.4 — ordering stated both ways, `aud_tick`/`dsk_tick` free because disjoint ✓.

**Priority order (§7.3).** *Historical Fidelity* — well served, and stronger than at attempt 3: the witness ground is no longer silence but the manual's own `RESERVED 1110X/1111X` rows, which I re-derived independently and confirm. CC-27 is now argued *against* what node0060 actually says. *Architectural Correctness* — the design is sound and its record is now, for the first time, accurate on the point that matters most (the cascade). *Maintainability* — B-14, M-23, M-24 are one finding in three costumes, and its root cause is now identified as a tooling defect rather than a discipline defect, which is a materially better position than attempt 3 was in. *Reproducibility* — protected; the twelve determinism memcmps cover the new state automatically, and the fold is behaviour-neutral on the minimal set. *Performance*, *Development Convenience* — not implicated.

**On the ADR question (§7.5).** A new ADR is unquestionably required and ADR-0031 is the right vehicle: this release retires a type-level property that a ratified ADR (0026 D4) decided explicitly, and two further ADRs (0015 D2(b), 0022's Consequences) restated. No release may retire another's decision without its own record. The amendment surface is complete, in place, honest, and — verified this attempt — free of retracted claims. **No additional ADR is needed**: the four remaining items are corrections to how ADR-0031 states what it already decided, not new decisions.

**Nothing sends this release backward.** Gate 0's record stands (B-8's repair was verified at attempt 3 and its cause is in the guide). Gate 1's decisions stand. M-25 touches the spec's spelling, not its scope.

**On Gate 3's model.** Rule-13 escalation to Opus remains correctly claimed and sufficient: the cascade is mechanical once enumerated, and it is now enumerated. Nothing here calls for Fable. Recording this explicitly, as the Gate Model Policy requires the deciding Gate 2 to do.

---

## 7. Verdict

**PASS WITH CONDITIONS** — a recommendation for Francesco's approval, not a gate-pass. Final approval authority is his (Manifest, *Human and AI Collaboration*; Roadmap §3).

The conditions, all mechanical, all one-line, none requiring a fifth architecture review to settle:

1. **C1 (B-14)** — S-6: `SEVEN signatures` → `FOURTEEN signatures`.
2. **C2 (M-23)** — ADR-0031 Status → `revision 4`; design header → `design for ADR-0031 revision 4`.
3. **C3 (M-24)** — one attempt-3 entry in ADR-0031's Status, in the shape it already uses for attempts 1 and 2.
4. **C4 (M-25)** — S-1: check (4) excludes `am_memory.c`, matches call sites, strips comments.

m-21 and m-22 with the same revision or at freeze.

**Why this is not a fourth FAIL, stated plainly so Francesco can overrule it knowingly.** C1 is blocker-class by content — a false number in a binding document — and attempt 3 blockered exactly that. I am nonetheless recommending conditions rather than FAIL for one reason: every prior FAIL rested on something that had to be *discovered* — a count nobody had computed, a premise that was false, a retracted claim inserted into a ratified ADR. Nothing here needs discovering. The true value is already published three times in the same corpus; the remedy is deleting one word. A fourth FAIL would cost a full review cycle and buy nothing a named, eye-verifiable condition does not. If Francesco prefers the stricter reading, the required edits are identical and only the label changes.

**What this attempt adds beyond the checklist.** The architecture is sound and is now, for the first time, described accurately by every document that describes it — I re-derived the two numbers that had previously been inherited (the fourteen signatures against the four public headers; the twelve never-listed offsets against node0060) rather than trusting my predecessor, and both hold. And the "every copy" residual finally has a cause rather than a scolding: the verification tool was blind to hard-wrapped phrases. A-iv-ter is the repair, and it belongs in `docs/guides/GATE0_RESEARCH_PROTOCOL.md` beside A-iv-bis.

**Verification command for the conditions**, so the next reader need not invent it:

```
tr '\n' ' ' < FILE | tr -s ' ' | LC_ALL=C /bin/grep -o -i -E '.{60}PHRASE.{60}'
```

---

**Archive this review at:** `releases/R0416_Disk_DMA/docs/gate2_review_attempt4.md`

**Files that carry the findings (absolute):**
- `/home/francesco/projects/Aminds/releases/R0416_Disk_DMA/specs/disk_dma_implementation.md` (B-14 at S-6, lines 98-99; M-25 at S-1)
- `/home/francesco/projects/Aminds/docs/adr/0031-disk-dma.md` (M-23 Status line 3, M-24 Status block, m-21 at D3, m-22 at D9)
- `/home/francesco/projects/Aminds/releases/R0416_Disk_DMA/docs/disk_dma_design.md` (M-23, header line 3)
- `/home/francesco/projects/Aminds/docs/guides/GATE0_RESEARCH_PROTOCOL.md` (A-iv-ter, proposed)
- `/home/francesco/projects/Aminds/tests/check_bus_discipline.sh` (M-25's target at Gate 3; three checks today)
- `/home/francesco/projects/Aminds/src/machine/am_memory.c` (M-25's evidence — three `am_memory_storage_write` definitions inside `src/machine/`)