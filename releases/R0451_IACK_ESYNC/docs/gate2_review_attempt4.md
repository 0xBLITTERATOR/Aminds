# R0451 Gate 2 — Architecture Review, attempt 4 (blind): ADR-0024 Amendment A1, revision 4

**Reviewer:** `gate-architecture-review` subagent, invoked by the R0451
session, 2026-09-11. **Blind:** no expected verdict was given. I read
attempts 1–3 because the brief asks me to disposition their findings.
Every finding below comes from my own check against the sources, the code
and the evidence, re-derived rather than inherited.

**Model and effort (rule 14, §7.2), stated first.**
- **Model:** this Gate ran on the subagent's frontmatter default, **Opus**.
  The serving model identifies as `claude-opus-5`. No `model:` override was
  passed and none applies: the Machine Timing design-phase override closed on
  2026-08-24 (`CLAUDE.md`), and Historical Boot has no pin. I observed no
  Fable→Opus substitution.
- **Effort:** I read both settings files. Neither has an `effortLevel` key.
  The repository's `.claude/settings.json` holds `permissions` only. The
  user-level file holds `permissions`, `model` (`claude-fable-5-1[1m]`, the
  main session's) and `agentPushNotifEnabled`. So I state no effort level.
- **Escalation basis:** Gate 0 §5 (rule 13). Per this Gate's charter, I do
  not re-litigate it.

**Object reviewed.** `docs/adr/0024-e-synchronized-access.md` at `9a9afc00`:
- the status line;
- the D5 Corrections block (:176-191);
- Amendment A1 (:287-978), with its Amends list.

Against the ratification commit `41f6e1e6`, the only removed line is the
status line. The ratified body is untouched. I also read the whole rev 3 → rev 4
diff (`eaaccafd..9a9afc00`), and `git diff 246fe66c 9a9afc00 -- src include
tests CMakeLists.txt` is empty: the code under the evidence is the code on
`main`.

**Work tree.** I worked only in the worktree at `9a9afc00`. Scratch trees,
builds and the two fetched manuals lived under the session scratchpad
(`a4/`) and were removed afterwards. The Kickstart ROM was read in place and
never copied, and no ROM bytes or instruction words went into any file. The
only thing I added is this file, which is not committed.

---

## 1. Verdict

**PASS WITH CONDITIONS.** This is a recommendation to Francesco; final
approval is his.

**There is no blocking finding.** I opened every citation in the object.
Each one carries its claim, including every rev 4 repair. One commit
identifier is inconsistent (C-3 below). I explain in §6 why it does not meet
the blocking rule.

**The engineering stands, and I endorse it independently:**
- one granted ESYNC word cycle, D2–D4 unchanged, charging `20 + dur + slot
  wait` (the manual's 40 + L under CC-11);
- the new entry point's contract and its guard;
- EXACT for the Interrupt cell, and X-C7's discharge;
- HYP-VPA1's impact shape;
- the trace representation;
- "no new ADR".

Every figure A1 states reproduces on `9a9afc00` (§2).

**Three conditions, applied before ratification:**
- **C-1 (substantive; may move decision 4).** C-IA1's first reason ("zero
  mean", "does not accumulate") holds only for **uncontended** entries. I
  took a paired measurement: every one of Kickstart's 1,066 entries,
  re-stepped from its own pre-entry state under each alternative placement.
  It shows that for the **345 contended entries (32 %)** the placement
  effect is one-sided:
  - with the text layer's reading of Figure 5-11 (a stack write before the
    acknowledge), P0 is **7.3 CCK shorter per contended entry** on average;
  - with the line art's reading (an idle interval), P0 is 1–2 CCK longer.

  The committed outputs already contain this by arithmetic. A1 hands
  Francesco only the uncontended half.
- **C-2.** Amends item 11 says every sweep hit has a disposition. Ten ADR
  hits of the §7 sweep have none. One of them, ADR-0035 D4 :139, is false in
  the same way as the "(4/3)" A1 corrects.
- **C-3.** For R0353 the "freeze commit" named is `36fb127a`, the
  source-state commit. The Release Document's freeze, and the
  `tests/README.md` that A1 lists as frozen, are in its child `a025806e`. The
  same sentence uses the other convention for R0326.

**Six minors** (§6).

None of the conditions changes the mechanism, the entry point, the
accounting, the kind or the casualty set. C-1 changes the grounds Francesco
decides C-IA1 on. It may change his choice, and if it does, §8 says what
follows.

---

## 2. What I verified, and how

### 2.1 Primary sources, re-extracted

- **User's Manual** `MC68000UM.pdf`, fetched from `cache.nxp.com`, sha256
  `89b690b1…efda18e1` (the Gate 0 hash). I extracted the text layer with the
  committed `pdftext.py` / `split_pages.py` (189 pages) and checked every A1
  and F-IA quotation mechanically against its cited page, whitespace- and
  dash-normalised. All are **verbatim**, including rev 4's new ones:
  - p. 3-3, §3.1 "ADDRESS BUS (A23–A1)": "…address lines A23–A4 are driven
    to logic high";
  - p. 3-6, §3.5: "must remain asserted until the processor signals
    interrupt acknowledge (FC2–FC0 and A19–A16 high)";
  - p. 3-8, §3.7's ring-counter sentence.

  The old ones re-checked are pp. 3-4, 5-9, 5-10, 6-3, 6-11, 7-11, 8-1,
  8-11 and 9-13. p. 3-4's paragraph is headed "Address Bus (A23–A0)", so
  A1.2.1's scoping is right. §8.12's header sentence starts on p. 8-10 and
  ends on p. 8-11 (M-4).
- **Appendix B.** I decoded image objects 689 (p. B-4) and 693 (p. B-5)
  with R0408's committed `g4dec.py` (2,690 and 2,707 rows at 2144 px) and
  read both pages as images:
  - A1.2.5's VPA-ASAP sentence is verbatim;
  - "completes a normal M6800 read cycle as shown in Figure B-6" is present;
  - the VMA caution is present;
  - Figure B-6 shows UDS and LDS asserted.
- **Figure 5-11.** I rendered it with the committed `pdfdraw.py`. AS is
  negated for about 3.4 clocks between the last cycle and the acknowledge,
  against the text layer's full S0–S7 cycle under "STACK PCL (SSP)". A1.2.4's
  description of both layers is accurate.
- **PRM** `M68000PRM.pdf`, sha256 `06e4864b…9914661f`, decrypted with the
  committed `pdfdecrypt.py` (646 pages). PRM-S7 returns 0 hits, so D5
  Correction (a) holds.
- **Sweeps.** I re-ran the committed `sweeps.sh` on my own extraction plus
  the 746-node AHRM cache. The output is **byte-identical** to
  `evidence/sweeps_out.txt`. `dispositions.py` then regenerates §6's 230
  table lines **verbatim**, including the new per-hit `O` rows.
- **Labels.** A mechanical check found no USED row whose F-IA label lacks
  the cited page. The one partial is p088's "F-IA7 by table name", which is
  disclosed. The rev 4 pointer at `research_gate0.md:155-157` now reads
  F-IA6, the AHRM-sweep finding.

### 2.2 Every citation, opened

| cited | carried? |
|---|---|
| ADR-0013 D3 `:253-263`; ADR-0015 D3 `:208-209`, D10 `:360-388`, Consequences `:447-450`, FI `:472-475` | yes (line-exact) |
| ADR-0016 U1 `:155-163`, D2 `:165-167`, freeze note `:122-141`, D3/C7 `:200-202` | yes |
| ADR-0014 D1 EXACT `:140-141`, D2 `:155-157`, D5 "totals unaffected" `:203`, Consequences `:286-288`; ADR-0012 `:388-392` | yes |
| ADR-0035 D4 `:155-160`, D5 `:168`, `:175-176`, Consequences `:269-273`; ADR-0022 `:342/:385/:472`; ADR-0023 `:299` | yes |
| `am_cpu.c:1419-1424`, `am_bus.c:587-590`, `am_bus.c:876-883`, `am_memory.c:11-37`, `:935`, `am_machine.c:317-319`, `am_memory.h:41`, `:331-332`, `:458` | yes |
| every test line in A1.2.6 and A1.5 item 1 (`:444 … :796`, `:96-115`, `:662-676`, `:699-701`, `:986-998`; `test_cpu_timing_exposure.c:756/:782`) | yes |
| R0353 release document `:13-14`; R0353 `tests/README.md` "135 checks" and "Revised frozen suite (disclosed, one cause)"; `MACHINE_TIMING_MILESTONE_STATE.md:942`, `:1365` (both R0327's corrections to R0326's frozen file) | yes |
| Manifest §24.2, §28.3, §36.2 (every quoted phrase) | yes, verbatim |
| ADR-0054 → ADR-0038 `:219`; ADR-0055 (owner R0452) → ADR-0031 `:69/:135/:315`, ADR-0022 `:200` | yes |
| the register row for the §11.2 shorthand (`HISTORICAL_BOOT_MILESTONE_STATE.md:226`), 58 files at `2c9b8cb3` | yes, re-counted |
| freeze commits (`:684-685`) | R0326 yes; R0353 carried under one of the project's two usages (C-3) |

### 2.3 Git-history claims

- **R0353's file:** eight later commits, exactly the eight named, with the
  releases named. Four change `CHECK(` lines (R0357 8, R0407 8, R0410 4,
  R0425 2). R0406 also rewrote one CHECK's message (M-2).
- **R0326's file:** 13 commits since `db3a3378`. `36fb127a` renamed and
  rewrote the test at :756. `7e5c6fa2` is R0425's.
- `a9887986` is "docs(release): freeze R0326", 16 s after `db3a3378`, and
  the last commit on R0326's folder.
- For R0353, `a025806e` "docs(release): freeze R0353" is the child of
  `36fb127a` and the last commit on R0353's folder (C-3).
- Neither frozen folder has been touched since.

### 2.4 Builds and runs (Debug, `9a9afc00`; EXACT scratch = `scratch_iack_rev2.diff`)

- **`verify`, command by command** (the committed `gen_runner.py`, 170
  commands):
  - base: **170/170**;
  - scratch: **168/170**, failing exactly `test_machine_boundary_poll` (11
    checks) and `test_cpu_timing_exposure` (1).
  - My boundary-poll log is **byte-identical** to
    `rev2_test_machine_boundary_poll_scratch_exact.log`. The scratch summary
    matches `rev2_verify_scratch_exact_246fe66c_summary.txt` except for
    timings.
- **Exposure** (the `AM_R0451_COUNT` build): the five exposed suites'
  counts and histograms equal `iack_exposure_per_suite.txt`.
- **Per-entry mapping** (gdb `dprintf`): all 11 of the suite's entries were
  mapped, in 7 functions. The two phase-1, dur-9 entries are the level-4
  entries at cck 26 in `test_reset_zeroes_…`, one per machine. That is
  A1.5 item 1's corrected location.
- **The premise sweep**, regenerated from the function ranges: the seven
  ranges are exact (definition to closing brace) and hold **91** CHECKs,
  identical line lists. The disposition counts are VALUE 9, KIND 2,
  CONSTANT 2, PREMISE 3, NARRATION 1, UNCHANGED 1.
- **The six-accessor sweep**, re-run at `eaaccafd` with the stated pattern:
  **98** hits, the same list. Dispositions: 70 HARNESS, 9 STALE,
  13 UNAFFECTED, 4 A1's own text, 2 false hits.
  - A broader spelling sweep ("twelve accessors", "the CPU's only/whole
    bus…") adds only ADR-0016 D2, which is Amends item 6.
  - `am68k_vectors` does call `am_memory_init`, so a harness entry would
    fail neither silently nor loudly for want of initialisation.
- **Kickstart 1.3** (`ks_iack_rev2.c`, base/P0/P1, 1000 PAL frames, ROM
  sha256 `ee05862d…`):
  - every line except wall time is **identical** to
    `rev2_main_633cf84e_{base,p0,p1}.out`;
  - the acknowledge histogram is identical (5:174 6:200 7:283 8:179 9:230);
  - the Gate 0 "+ lf" outputs are line-identical to these (M-1 of attempt 3
    holds);
  - arithmetic re-done: 27.63 (19,812/717), 27.64 (19,842/718), 74,716 CCK
    = 0.105 %, and 4,286 CCK for the non-starved entries.
- **The guard.** Today's `check_bus_discipline.sh` passes with an
  `am_memory_iack_cycle` call appended to `am_cia.c`, which confirms the
  blind spot. With A1.2.2's pattern and confinement loop, that mutation
  fails both checks, an `am_bus.c` mutation fails the confinement check, and
  the unmutated scratch passes.

### 2.5 New: the placement effect, paired (the evidence for C-1)

**Method** (scratch only, nothing committed). This is a copy of
`ks_iack_rev2.c` linked against the EXACT scratch plus two scratch knobs:
- an idle of *k* CCK before the acknowledge;
- a "PCL-first" order: the PC low word pushed at SSP−2 before the
  acknowledge, and only the high word later. That is six cycles and the same
  frame contents.

Before every step whose poll predicts a taken entry (1,066 predicted, 0
missed), the machine is byte-copied, its self-pointers are relocated, and
the copy takes the entry under each variant. The difference from the real P0
step is recorded on the same pre-entry state.
- Idle variants have the idle subtracted, because in a real idle placement
  it comes out of the 12 internal clocks.
- The real run's output is **byte-identical** to
  `rev2_main_633cf84e_p0.out` except for wall time, so the copies perturbed
  nothing.

| variant − P0, same entry | uncontended (< 32 CCK), n = 717 | contended (32–999), n = 345 | starved, n = 4 |
|---|---|---|---|
| **P1** (A1's measured alternative) | +0.10 (−4..+2) | **+7.25** (−2..+10) | +8.0 |
| **PCL-first** (the text layer's reading) | −0.04 (−2..+4) | **+7.29** (−4..+12) | +7.5 |
| 1 CCK idle first (the line art's reading) | −0.48 (−1..+5) | −0.96 (−1..+5) | −1.0 |
| 2 CCK idle first | −0.10 (−2..+4) | −1.94 (−2..+4) | −2.0 |

The committed outputs give the same picture without pairing. Contended mean
= (total − uncontended − starved) / n:

| | contended mean |
|---|---|
| base | 31,138 / 332 = **93.8** |
| P0 | 31,701 / 345 = **91.9** |
| P1 | 34,270 / 346 = **99.0** |

At P0, an acknowledge taken under DMA load adds nothing on average (91.9
against the base's 93.8). With a chip-RAM cycle ahead of it, it adds about
5 CCK, which is close to the uncontended +5.6.

The mechanism is **not established here** and is a HYPOTHESIS: at P0 the
E wait overlaps DMA that would otherwise delay the chip cycles that follow;
with a chip cycle first, the two waits serialise. The effect was measured at
CC-11's one E alignment.

---

## 3. What is genuinely new

1. **A timed CPU bus cycle that is not a memory access.** It is a CPU-space
   word cycle issued outside ADR-0016's window table, with no storage
   transfer, through a new memory entry point. Every earlier timed cycle
   took its class from `resolve_timed_cycle`.
2. **ESYNC reached by termination, not by address.** This is a controlled
   extension of ADR-0016 D1 U1 and D2, and of ADR-0024 D1.
3. **A phase-sensitive and contention-sensitive cycle inside exception
   entry.** The entry's internal order now moves its total. C-1 shows this
   is true under DMA load, not only through E phase.
4. **A ratified convention discharged** (X-C7 → EXACT), and an implicit
   premise numbered (HYP-VPA1).

**Not new:** CPU state, machine state, the HAL surface, the cost function,
the parity, the anchor and the accounting.

## 4. Priority order (§7.3) and the boundaries in force

**§7.3, in order:**
- **Historical Fidelity: gain.** It removes a one-sided 3..7.5 CCK
  shortfall on every uncontended autovectored entry. C-IA1 is a fidelity
  trade and is put to Francesco. C-1 corrects the size and sign of that trade
  under load.
- **Architectural Correctness: sound.** The CPU decides that it
  acknowledges, and at which level. Memory, the board decode, supplies the
  VPA termination. The bus learns nothing about interrupts.
- **Maintainability: good.** One function, one call site, no state.
- **Reproducibility: unchanged.** The cost is a function of `cck`.
- **Performance:** no measurable effect. The cost is per entry, so the
  Roadmap's per-component cadence (a chipset, per-CCK cost) is not engaged.
- **Development Convenience:** not invoked.

**§4.3.1:** HYP-VPA1 is a hypothesis on a parameter of D2, not a structural
dependency. The architecture is unchanged whatever VPA's real timing is.

| boundary | touched? | how |
|---|---|---|
| §14.2 Layer Responsibility | yes, respected | acknowledge decision in the CPU; VPA class in the board decode; pin encoding in Memory, with the alternative recorded (A1.3) |
| §14.3 No Leakage | respected | the CPU learns nothing of E; the bus nothing of interrupts |
| §14.4 HAL | untouched | `src/machine` only |
| §15.6 State Ownership | respected | no new state; `cpu->*` still written only by the CPU module |
| §16.2 Component Isolation | respected | no new edge (CPU → Memory → Bus exists) |
| §16.3 No Hidden Coupling | three couplings, all stated | trace-pair uniqueness vs ADR-0016's class column (A1.2.8, A1.7); the participant guard (A1.2.2, verified by mutation); the `--wrap` harnesses (A1.7, owner and trigger) |
| ADR-0015 D13(i), D6 | respected | zero sextet calls in `am_cpu.c`; the failure contract is unchanged (`am_machine.c:301-314`) |

## 5. Is a new ADR required (§7.5)?

**No**, on independent grounds:
- D5 named this exact resolution.
- Cost, parity, anchor and accounting are ADR-0024's, reused unchanged.
- The one new interface exists only to reach D2.
- ADR-0024 itself set the §24.2-amendment precedent for ADR-0015 and
  ADR-0016.

A1 carries every part §7.5 asks for: problem (A1.1), alternatives (A1.3),
chosen solution (A1.2), consequences (A1.4) and future implications (A1.7).

---

## 6. Findings

### BLOCKING

**None.** Every rev 4 repair carries its claim. For C-3, I considered the
blocking class and rejected it, for three reasons:
- `36fb127a`'s own subject is "feat(machine): **R0353 FROZEN**: …";
- the project's frozen records also call an implementation commit a
  "freeze commit": R0352's Gate 2 reviews name `db3a337` "R0326's freeze
  commit" (`releases/R0352_…/docs/gate2_architecture_review.md:163`,
  `…_pass2.md:609`);
- so the citation is neither fabricated, nor nonexistent, nor misattributed.
  It uses one of the project's two usages, inconsistently with the next
  clause.

### CONDITIONS (apply before ratification)

**C-1. C-IA1's first reason, and the decision handed to Francesco, rest on
the uncontended half of the measurement. Under DMA load the placement
effect is one-sided.**

The reason, as it stands:
- A1.2.4 reason 1 (`docs/adr/0024-e-synchronized-access.md:555-571`):
  "Over power-on phases, the offset shifts each entry's E wait by up to ±4
  CCK … with zero mean" and "Measured on … Kickstart 1.3 … the effect does
  not accumulate. The uncontended entry mean is 27.63 CCK at P0 and 27.64 at
  P1".
- A1.6 item 4 (`:925-928`) gives Francesco "measured not to accumulate for
  Kickstart (uncontended mean …)".
- Reason 3 (`:575-579`) calls a figure-consistent placement's error
  "unquantified", a gain "the figure cannot size".

What the measurement shows (§2.5):
- **Uncontended entries (717):** the reason holds. The paired P0
  differences are +0.10 (P1), −0.04 (PCL-first), −0.48 and −0.10 (idle).
- **Contended entries (345, 32 % of Kickstart's):** the effect is not an
  E-phase reassignment, and it does not average out:
  - against the text layer's reading (PCL-first), P0 is **7.29 CCK shorter
    per contended entry** (range −4..+12). P1 gives +7.25;
  - against the line art's reading (an idle interval), P0 is **0.96–1.94
    CCK longer**;
  - so the sign depends on the kind of the pre-acknowledge step, which A1
    itself records as unresolved (A1.2.4, "What remains unresolved").
- **The same direction as H-6.** Under the text layer's reading, P0 leaves
  contended entries short by about the size of the gain this release makes
  on uncontended ones. The contended mean at P0 is 91.9 CCK against the
  base's 93.8.
- **Machine-time share** stays small: 2,514 CCK over 70.8 M, about 0.004 %.
  "Measured small" is true; "does not accumulate" and "zero mean" are true
  only per class.
- **Attempt 3 missed this.** Its C-2 asked for exactly the uncontended
  P0/P1 means. Rev 4 applied that repair faithfully. The gap is in attempt
  3's specification, not in the author's application.

*Repair (text and evidence, no design change):*
- Restate reason 1 per class: uncontended unbiased (paired); contended
  one-sided, with the sign set by the unresolved kind of the pre-acknowledge
  step (+7.3 text layer, −1..−2 line art). Say it was measured at CC-11's one
  alignment, on the one workload.
- Correct reason 3: the text-layer candidate's effect is now quantified.
- Add the contended figures to "Impact" (`:580-586`).
- Carry the same wording into A1.6 item 4, so Francesco decides C-IA1 on
  both classes.
- Commit the paired instrument and its output as evidence. It is ROM-free
  and needs two scratch knobs (§2.5).
- The decision may stand, and it is his. If he chooses a figure-consistent
  placement, see §8.

**C-2. Amends item 11's completeness claim is false; one of the
undispositioned hits is of the "(4/3)" class.**

Item 11 (`:387-391`) is headed "Not amended, recorded so every sweep hit has
a disposition" and lists only ADR-0022 and ADR-0023. `blast_radius.md` §7
(`:330`) dispositions every ADR hit collectively as "annotations per the
amendment".

I ran §7's own pattern over the amended ADRs. The ADRs are unchanged since
`2c9b8cb3`, and the counts match §7's: 0013 (5), 0015 (8), 0035 (8). These
hits have no disposition in A1:
- **ADR-0013** `:356` and `:363`: R0327's scope and H-6's registration.
  Historical, still true.
- **ADR-0015** `:393`, `:436`, `:451-452`: R0353's split, its file list and
  the ledger. Historical, still true. `:464`, "builds the E-clock model …
  and refines X-C7 (H-6)", is a fulfilled forward statement, the same class
  as ADR-0022/0023.
- **ADR-0035** `:20` and `:25`: "X-P16 … discharge only PARTIALLY". Still
  true after A1.
- **ADR-0035** `:134-139`, D4: "The queue is refilled from the new PC (two
  fetch-ahead words at the target) on: … exception entry (… interrupt
  X-P16)". This is **false of the shipped model** for the reason A1.2.7
  states: the entry is not reached through `am_cpu_execute_instruction`, and
  the tail fetch-ahead lives only there (`am_cpu.c:55987-55990`, verified).
  It is the same pre-existing defect as "(4/3)", in the same decision.

The protocol's Family A corollary (b) asks for every hit to be
dispositioned.

*Repair:*
- Disposition these lines one per line (item 11, or a table in
  `blast_radius.md` §7).
- Bring ADR-0035 `:139` under Amends item 9's annotation, with the §28.3
  half named in A1.6 item 5, or state that D4's annotation covers the whole
  decision.

**C-3. R0353's freeze commit is named by the other convention.**

`:684-685` reads: "their freeze commits: `36fb127a` for R0353, and
`a9887986` for R0326 (whose source state is `db3a3378`, the commit it
froze)".
- `36fb127a` changes **zero** files under `releases/`.
- Its child `a025806e`, "docs(release): freeze R0353 … Release Document to
  FROZEN with the full gate trail", is the last commit on R0353's folder. It
  is the exact analogue of `a9887986`.
- R0353's `tests/README.md`, which A1 lists one line earlier (`:683`) as
  part of the untouched frozen record, **does not exist at `36fb127a`**
  (`git show 36fb127a:releases/R0353_…/tests/README.md` fails). It was added
  by `a025806e`.
- The history claim is unaffected: "edited by eight releases after its
  freeze" holds from either commit, because `a025806e` touches no test file.

*Repair:* name both commits for both releases under one convention. For
example: "`a025806e` for R0353 (source state `36fb127a`, titled 'R0353
FROZEN') and `a9887986` for R0326 (source state `db3a3378`)". §36.2's
immutable list includes the "source state associated with the release", so
both commits belong to the frozen record.

### MINOR (author's discretion)

- **M-1.** A1.6 item 5 (`:938-944`) has three problems:
  - The Markdown lazy continuation pulls "§28.3 allows them … If he does not
    approve, they go to the housekeeping release with the other §11.2 hits"
    into the ADR-0035 sub-bullet, so "them" is ambiguous.
  - "With the other §11.2 hits" does not fit the "(4/3)" item.
  - The split case is not stated: the §24.2 half approved and the §28.3 half
    withheld. Say how ADR-0035's annotation then reads. As written it would
    sit beside a ratified "(4/3)" and imply (5/3).
- **M-2.** A1.2.6 (`:720-722`): "the other four edited helpers, seeds or
  comments". R0406 (`446fae23`) also rewrote one CHECK's message, the
  `am_chipset_tick` check's narration. That is the closest precedent for
  A1's three premise re-narrations, and worth citing.
- **M-3.** Amends item 10 (`:383-386`): "9 are stale sites listed here".
  Two of the nine (ADR-0015 `:208-209`) are in item 3, and "the rest" also
  includes 4 hits on A1's own text.
- **M-4.** A1.1 (`:419`): §8.12's header sentence runs from p. 8-10 onto
  p. 8-11 ("…of the handler routine"). The research record already says
  "p. 8-10/8-11". Use the range.
- **M-5.** A1.2.6 (`:669-671`): "they differ on every odd line" holds
  within a 312-line field. A 313-line (long, interlaced) field has an odd
  CCK count and flips the relation for the following field. The rule
  (compute from `hpos`) is right; qualify the parenthetical.
- **M-6.** `am_memory.c:935-940`: the banner's next sentence, "NULL/
  uninitialised are the only host errors on this path", also goes stale if
  the banner is re-scoped to include the acknowledge, which adds the level
  as a third host error. Name it beside `:935` in Amends item 10.

---

## 7. Disposition of attempt 3's findings

| # | disposition | evidence |
|---|---|---|
| **B-1** (F-IA8 for F-IA6's claim) | **applied** | `research_gate0.md:155-157`, dated, in place; F-IA6 carries the AHRM sweeps (§6.3) |
| **B-2** (R0326's freeze commit) | **applied** | `:684-685`: `a9887986`, source state `db3a3378`, both verified. The same convention is not applied to R0353 (**C-3**). Note: R0352's frozen reviews call `db3a337` R0326's freeze commit, so B-2 corrected an inconsistency more than a falsehood. Naming both commits is right either way. |
| **C-1** (seven entry-taking functions) | **applied** | `:622-626` and A1.5 item 1 (`:857-860`); the sweep file regenerated identically (91 CHECKs); dur-9 entries located by gdb |
| **C-2** (C-IA1 reason 1) | **applied as specified; the specification was incomplete** | the ring-counter sentence verbatim; within-run caveat stated; P0/P1 uncontended means reproduced. The contended class contradicts "does not accumulate" (**C-1** here) |
| **C-3** (six-accessor premise) | **applied** | 98-hit sweep reproduced identically; stale sites added (Amends item 10, `blast_radius.md:325`); harness residual with owner and trigger (A1.7) |
| **C-4** (§28.3 for "(4/3)") | **applied** | A1.6 item 5; formatting and fallback wart (**M-1**); D4 `:139` of the same class (**C-2**) |
| **C-5** (per-hit dispositions) | **applied** | `dispositions.py`'s `O` table; §6 regenerates verbatim; p. 3-3 USED and cited in A1.2.1 and F-IA1; p. 3-6 re-dispositioned correctly |
| **M-1** (figure provenance) | applied | A1.4 `:830-834`; `blast_radius.md:24-26`, `:228-234`; line-identity verified |
| **M-2** (the 0.01 % basis) | applied | A1.4 `:825-829`; 4,286 / 74,716 / 0.105 % re-computed |
| **M-3** (`hpos` parity) | applied | `:669-671`; qualification nit (**M-5**) |
| **M-4** (H-3/H-7) | applied | Amends item 2 `:331-336` |
| **M-5** (vocabulary) | applied | `:686-697`; all three citations verified |
| **M-6** (layering alternative) | applied | A1.3 `:794-804` |

**Attempts 1 and 2: their dispositions still hold.** I re-verified:
- the §36.2 and §24.2 quotations;
- the 14-assertion casualty set (11 failing, reproduced, plus :503 and
  :556, read);
- HYP-VPA1's shape: ⌈(d − a)/5⌉ periods, a ∈ 0..4;
- EXACT under ADR-0014 D1;
- the guard, by mutation;
- every Amends line;
- F-IA3's corrected decomposition (46 − 36 = 10; 72 − 60 = 12);
- the p. B-4 sentence on my own decode.

M-8 of attempt 1 stays declined, and is recorded as declined.

## 8. Scope and specification: what goes back

- **Gate 0 record:** C-2's per-line dispositions; C-1's paired instrument
  and output committed as evidence.
- **Gate 1 (A1), text only:** C-1, C-2 and C-3, plus the minors at the
  author's discretion.
- **Release scope: unchanged.** Host-only Gates 3–5. Gate 3 stays on Opus,
  as Gate 0 decided; I endorse that.
- **If Francesco chooses a placement other than P0** under C-1's figures:
  - A1.2.4, A1.3's placement items, A1.4's Kickstart figures and A1.5 items
    1–2 change;
  - the scratch needs the order change (the PCL-first knob in §2.5 is a
    sketch of it);
  - a bounded Gate 2 re-check of that section is due before Gate 3.

  The entry point, the class, the accounting, EXACT, the trace
  representation and the casualty *set* are placement-independent (Gate 0
  §3 measured the set at two placements). The casualty *values* are
  re-derived from the rule either way.

## 9. What remains Francesco's at ratification

1. **The amendment itself:** the acknowledge as one CPU-space ESYNC word
   cycle through `am_memory_iack_cycle`, with H-6 and X-C7 discharged.
2. **The live-suite revision at its true scope**, under A1.2.6's reading of
   §36.2:
   - 14 assertions with new values or kind (13 in R0353's file, 1 in
     R0326's);
   - 3 premise checks re-narrated;
   - R0353's and R0326's frozen records untouched (with C-3's commit pair).
3. **X-C7's kind: EXACT.** I recommend it independently. It is the only kind
   consistent with ADR-0014 D1 once the footnote's condition is modelled.
4. **C-IA1, the acknowledge at the entry's start (P0).** It departs from
   Figure 5-11, both of whose layers show a non-zero step first, on H-2's
   uniformity, which §7.3 ranks below Fidelity.

   Once C-1 is applied, the measured facts are:
   - uncontended entries: unbiased;
   - contended entries (a third of Kickstart's): P0 is 7.3 CCK short per
     entry if the step before the acknowledge is a stack write (the text
     layer), and 1–2 CCK long if it is an idle interval (the line art);
   - the machine-time share is negligible either way;
   - the kind of the step is unresolved, and one bus trace settles it.

   The alternative is a figure-consistent placement, which re-decides
   ADR-0015's order piecemeal (PCL first) or adds internal time before the
   first cycle (breaking H-2).
5. **§28.3:** whether R0451 may carry the D5 corrections (a)–(c) and
   ADR-0035's "(4/3)" correction (with C-2's D4 `:139`), or whether they go
   to the housekeeping release.

## 10. Gate 2 recommendation

**PASS WITH CONDITIONS. Recommended to Francesco, not decided.**

**Before ratification:**
- apply C-1, C-2 and C-3 (text and committed evidence; no code; no
  re-measurement beyond committing C-1's paired run);
- apply the minors at the author's discretion.

**Endorsed now:**
- the mechanism and its 40 + L arithmetic;
- the D5 corrections;
- the entry point's contract and guard;
- the trace representation;
- EXACT and X-C7's discharge;
- HYP-VPA1;
- the casualty set;
- "no new ADR";
- Gate 3 on Opus;
- host-only Gates 3–5.

---

## 11. Verification of revision 5

**What this is.** A bounded check of how revision 5 (`40eafed2`) applied
this review's findings. It is not a new full review. It covers:
- the rev 4 → rev 5 diff of the ADR;
- the new evidence files;
- the release document and state-file rows.

The same reviewer and model (`claude-opus-5`, frontmatter default, no
override, no effort key in either settings file) ran it the same day.

`git diff 9a9afc00 40eafed2 -- src include tests CMakeLists.txt` is empty,
and ADR-0024 is the only ADR changed. Scratch work was done under the session
scratchpad (`a5/`) and removed. The ROM was read in place.

### 11.1 Verdict for revision 5

**Every attempt-4 condition (C-1, C-2, C-3) and minor (M-1…M-6) is applied,
and applied correctly.** Revision 5 introduces no citation that fails to
carry its claim.

**One new text condition remains, V-1.** It concerns revision 5's new
argument for P0, which cannot have been reviewed before now. There are also
four new minors.

**Recommendation:** READY FOR RATIFICATION once V-1 is applied. V-1 is two
sentences of text, with no measurement and no design change. A further Gate
2 pass is not needed: the author can apply it against §11.3, and Francesco
can check it there.

### 11.2 C-1: the paired measurement and the new argument

**The measurement, reproduced by a second implementation.** I rebuilt the
EXACT scratch plus `evidence/scratch_iack_rev4_pair.diff` on `40eafed2`'s
sources and linked the committed `evidence/kickstart/ks_iack_pair.c`. It
forks one child per variant, where my attempt-4 instrument used a byte copy
with pointer relocation. I ran it for 1000 frames:
- the output is **byte-identical** to the committed
  `rev4_pair_main_9a9afc00.out` except for wall time;
- the parent's trajectory is line-identical to
  `rev2_main_633cf84e_p0.out`;
- 1,066 entries were predicted, all 1,066 taken, and no child failed.

The two independent instruments agree on every printed figure and range.

**Correction to my §2.5.** I printed two uncontended means as ±0.10 that
are ±0.09 (68/717 = 0.0948). Revision 5's table has them right.

**The new arithmetic** (A1.2.4 "Why P0", ground 1, `:597-609`; A1.3
`:839-841`; A1.6 item 4 `:995-997`).

The errors are signed differences between placements on the same entries.
Exact contended sums over n = 345 (my attempt-4 run, which agrees with the
committed output to every printed digit):

| variant − P0 | sum | mean |
|---|---|---|
| P1 | +2,500 | +7.246 |
| PCL-first | +2,514 | +7.287 |
| 1 CCK idle first | −331 | −0.959 |
| 2 CCK idle first | −670 | −1.942 |

Taking PCL-first as the truth under the text layer, and idle-first
(k = 1 or 2) as the truth under the line art, each placement's worst case is:

| placement | worst case | ADR says |
|---|---|---|
| P0 | 7.29 short (text layer) | 7.3 ✓ |
| PCL-first | 8.246–9.229 long (line art) | **8.3**–9.2 |
| idle first | 8.246–9.229 short (text layer) | **8.3**–9.2 |
| P1 | 8.206–9.188 long (line art) | 8.2–9.2 ✓ |

- The two "8.3" figures come from adding rounded means (7.29 + 0.96 = 8.25),
  a double-rounding artefact. The exact value is 8.25, which rounds to 8.2.
  A1.6 item 4 already says "8.2–9.2" for all of them.
- The ordering and the conclusion are unchanged: P0 has the smallest worst
  case among the four measured placements, by 0.92 CCK.

**Is the argument sound? Yes, as a stated decision rule.**
- It assumes neither layer of Figure 5-11, which B-ii forbids it to rank.
- It keeps the step's kind recorded as unresolved, with an owner and a
  trigger ("P0 stays until…", "What P0 leaves").
- It does not count sources or votes (B-iii).
- A convention chosen under an unresolved source, by a named rule and with
  its residual disclosed, is §24.3's shape, and §6.4 and §7.2 are respected.

**Is it honestly bounded? Mostly.** A1.2.4 states:
- the narrow margin ("7.3 against 8.2");
- the one workload;
- CC-11's one alignment;
- the mechanism as a HYPOTHESIS;
- the negligible machine-time share.

A1.6 item 4 carries the result and "the margin is narrow". It does not
repeat the one-alignment and hypothesis bounds (minor N-2).

One bound is missing, and it matters for how much weight ground 1 carries.
That is V-1 below.

### 11.3 Remaining condition

**V-1. "Smallest worst case" is a minimax criterion. Under the symmetric
expectation B-ii implies, the placements tie.**

B-ii gives no ground to rank the two readings, so weight them equally. The
mean error of each placement is then:

| placement | mean error, CCK |
|---|---|
| P0 | ½ · 7.287 + ½ · ½ (0.959 + 1.942) = **4.37** |
| PCL-first | ½ · 0 + ½ · ½ (8.246 + 9.229) = **4.37** |
| P1 | **4.37** |
| 1 CCK idle first | **4.37** |
| 2 CCK idle first | 4.86 |

The tie is exact, not a coincidence of these numbers. For any placement
lying between the two readings, the error under one reading plus the error
under the other equals the gap between the readings. With equal weights the
expected error is half that gap, whatever the placement.

So Fidelity is **indifferent** among P0, PCL-first, 1-CCK idle-first and P1
in expectation, and prefers P0 only under a worst-case (minimax) rule, by
0.9 CCK.
- Ground 1 is not wrong.
- But it is a choice of criterion, and presenting it as "Fidelity … P0 has
  the smallest worst case", first in §7.3 order, invites Francesco to read a
  Fidelity win.
- In fact, under the symmetric expectation, the effective tie-break is
  ground 2 (H-2, rank 2).

*Repair (text only).* In A1.2.4 ground 1 and A1.6 item 4, add:
- that the criterion is minimax;
- that under equal weighting of the two readings P0, PCL-first, 1-CCK
  idle-first and P1 tie at 4.37 CCK per contended entry;
- so the choice rests on minimax together with H-2.

### 11.4 C-2, C-3, M-1…M-6

| finding | status | evidence |
|---|---|---|
| **C-2** | **applied** | `rev5_adr_hit_dispositions.txt`: I re-ran §7's pattern at `9a9afc00` over ADR-0012/13/14/15/16/22/23/35 and got **29 hits, the identical list**. The other ADRs A1 cites (0031, 0038, 0054, 0055) have 0 hits. Every disposition reads correctly against its line. Amends item 9 (`:371-380`) now carries D4 `:134-139` with the reason A1.2.7 gives, split into the §28.3 and §24.2 halves. Item 11 (`:403-414`) groups the rest correctly. Nit: the `:20` row quotes `:25`'s words; line 20 is the family list, and the disposition is still right. |
| **C-3** | **applied** | `:742-745`: `a025806e` for R0353 (source state `36fb127a`) and `a9887986` for R0326 (source state `db3a3378`), all four verified with git. The §36.2 phrase is verbatim. |
| **M-1** | applied | A1.6 item 5 is restructured into two sets, with both split cases stated. The (b)-withheld wording puts no figure beside the ratified "(4/3)". |
| **M-2** | applied | `:781-785`: R0406 `446fae23` rewrote the `am_chipset_tick` check's message with its condition unchanged (verified: no `CHECK(` line in that diff). The counts 4 + 1 + 3 = 8 are right. |
| **M-3** | applied | item 10: 7 sites listed + ADR-0015 D3's 2 = 9; 70; 4; the rest. All re-counted. |
| **M-4** | applied | "pp. 8-10–8-11" (`:442`) |
| **M-5** | applied | `:727-729`; 313 × 227 = 71,051 CCK, odd ✓ |
| **M-6** | applied | item 10 names `am_memory.c:935-940` with the "only host errors" sentence (lines verified) |

**New citations in revision 5, each opened:**
- the pair evidence files: they exist and reproduce;
- the table values: they match the output;
- "≈ 0.004 %": 2,514 / 70.8 M = 0.0035 %;
- the attempt-4 summary in the Review block;
- R0406's commit;
- the freeze pairs.

All carry their claims.

### 11.5 New minors (author's discretion)

- **N-1.** Two figures read "8.3–9.2" and should read "8.2–9.2" (or
  8.25–9.23): A1.2.4 `:603-604` and A1.3 `:840`. The exact value is 8.246.
- **N-2.** Two things in A1.6 item 4 (`:984-1004`):
  - it does not repeat A1.2.4's bounds (CC-11's one alignment; the mechanism
    a hypothesis). Add half a line, so the item is self-contained at
    hand-over;
  - "uncontended entries (two thirds): no placement matters in the mean"
    (also `:584`) is loose for the 1-CCK idle, whose uncontended mean is
    −0.48 CCK. Say "within half a CCK".
- **N-3.** A1.3 `:839`: "Each is exact under its own reading" means zero by
  construction of the comparison, and for idle-first only when the idle
  length is right (a 1-against-2 CCK mismatch costs 0.98). "Matches its own
  reading" is more accurate.
- **N-4.** The release document's status line and the
  `HISTORICAL_BOOT_MILESTONE_STATE.md` R0451 row already say "READY FOR
  RATIFICATION". Once V-1 is applied that is true; until then, add "after
  attempt 4 §11's V-1".

### 11.6 What remains Francesco's

The five decisions of A1.6 are unchanged.

For **decision 4 (C-IA1)**, the measured facts are now complete:
- uncontended entries are unaffected by the placement;
- contended entries (a third of Kickstart's) move by −7.3 CCK or +1–2 CCK
  depending on the unresolved kind of the step before the acknowledge;
- P0 is recommended on a minimax rule, by 0.9 CCK, and on H-2;
- in expectation, Fidelity does not separate P0 from the figure-consistent
  placements (V-1);
- one bus trace of an entry under DMA load settles it.
