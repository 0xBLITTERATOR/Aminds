# R0451 Gate 2 — Architecture Review, attempt 3 (blind): ADR-0024 Amendment A1, revision 3

**Reviewer:** `gate-architecture-review` subagent, invoked by the R0451
session, 2026-09-11. **Blind:** no expected verdict was given. I read
attempts 1 and 2 because the brief asks me to disposition their findings.
Every finding below comes from my own check against the sources, the code
and the evidence. Where I rely on something an earlier attempt also said, I
re-derived it.

**Model and effort (rule 14, §7.2), stated first.**
- **Model:** this Gate ran on the subagent's frontmatter default, **Opus**.
  The serving model identifies as `claude-opus-5`. No `model:` override was
  passed and none applies: the Machine Timing design-phase override closed on
  2026-08-24 (`CLAUDE.md`), and Historical Boot has no pin. No Fable→Opus
  substitution happened.
- **Effort:** neither settings file has an `effortLevel` key. I read both.
  The repository's `.claude/settings.json` holds `permissions` only. The
  user-level file holds `permissions`, `model` (`claude-fable-5-1[1m]`, the
  main session's) and `agentPushNotifEnabled`. So I do not assert an effort.
- **Escalation basis:** Gate 0 §5 (rule 13). Per this Gate's charter, I do
  not re-litigate it.

**Object reviewed.** `docs/adr/0024-e-synchronized-access.md` at `eaaccafd`:
- the status line;
- the D5 Corrections block (:176-191);
- Amendment A1 (:287-894), with its Amends list.

I diffed the ADR against its ratification commit `41f6e1e6`. Apart from the
status line and the Corrections block, the ratified body is byte-identical.

**Work tree.** Only the worktree at `eaaccafd`. Scratch trees and builds were
made under the session scratchpad and removed afterwards. The Kickstart ROM
was read in place and never copied. Nothing tracked was modified; this file
is the only addition.

---

## 1. Verdict

**FAIL, bounded.** This is a recommendation to Francesco; final approval is
his.

**The engineering stands, and I endorse it independently** (§2 has the
evidence):
- the mechanism: one granted ESYNC word cycle, D2–D4 unchanged, charging
  `20 + dur + slot wait`, which is the manual's 40 + L under CC-11;
- the new entry point's contract and its guard;
- EXACT for the Interrupt cell, and X-C7's discharge;
- HYP-VPA1's impact shape;
- the trace representation;
- "no new ADR".

I rebuilt base and EXACT scratch on `eaaccafd`. The code is identical to
`246fe66c` and `633cf84e`, which `git diff` confirms. I ran all 170 `verify`
commands and all three Kickstart runs. Every figure A1 states reproduces:
- the Kickstart trajectories are byte-identical to the committed outputs;
- the failing sets of the two suites are identical to the committed logs.

**Why the verdict is still FAIL.** Two findings are **BLOCKING** under
Francesco's 2026-09-06 ruling. Each is a citation that does not carry its
claim. Neither moves a decision, and each is a one-line repair.
- **B-1:** the Gate 0 record points at F-IA8 for the AHRM sweep's silence on
  VPA timing. That finding is F-IA6. It is a surviving instance of attempt
  2's B-2 class, outside the regenerated tables.
- **B-2:** A1.2.6 names `db3a3378` as R0326's freeze commit. The freeze
  commit is `a9887986`.

There are also **five conditions** and **six minors**:
- **C-1:** the premise sweep claims to cover "the six test functions that
  take a bus-attached entry". Seven do. The seventh holds the two dur-9
  entries A1.5 item 1 cites. No casualty is missed; I ran it.
- **C-2:** C-IA1's first reason, which is the reason A1.6 item 4 gives
  Francesco, rests on the wrong §3.7 sentence. It also states "unbiased in
  the mean" without saying over what.
- **C-3:** the blast radius does not sweep the "six accessors" premise that
  A1 makes stale. That premise includes a public header contract and three
  `--wrap` harnesses.
- **C-4:** a §28.3 minor correction (ADR-0035's "(4/3)") rides in without
  being named for approval.
- **C-5:** two Gate 0 dispositions carry a false "why". One of them hides
  p. 3-3, the MC68000's own statement of the acknowledge address.

No re-design is needed, and no re-measurement is needed. Attempt 4 can be a
verification pass over the repairs.

---

## 2. What I verified, and how

### 2.1 Primary sources, re-extracted

**The User's Manual.** `MC68000UM.pdf`, sha256 `89b690b1…efda18e1`, which is
the Gate 0 hash. I verified the hash before use. I extracted the text layer
with the committed `pdftext.py` / `split_pages.py` (189 pages). Checked
verbatim against the page each quotation cites:

| passage | page | result |
|---|---|---|
| composition rule: "both memory read and write cycles consist of four clock periods. A longer memory cycle causes … wait states that must be added to the total" | p117 = 8-1 | verbatim |
| §8.12 header, "include the times for all stacking, the vector fetch, and the fetch of the first instruction…" | p126 = 8-10 | verbatim |
| "Interrupt 44 (5/3)*", footnote "assumed to take four clock periods" | p127 = 8-11 | verbatim |
| Table 9-19 "Interrupt* 46 (5/4)" + footnote; Table 7-15 "Interrupt 72 (9/6)*" | p140, p116 | verbatim; 46−36 = 10 and 72−60 = 12 re-computed |
| "drives all other address lines high"; "both data strobes are asserted"; "asserts VPA instead of DTACK"; "generated internally" | p056 = 5-10 | verbatim |
| "Only the interrupt acknowledge cycle, in which A16–A19 are high…" | p055 = 5-9 | verbatim |
| Figure 3-1 "ADDRESS BUS A23–A1"; p. 3-4 "A23–A4 and A0 are driven to logic high. In 16-Bit mode, A0 is always driven high." | p029, p032 | verbatim. The p. 3-4 paragraph is headed "Address Bus (A23–A0)", so A1.2.1's scoping is correct. **But see C-5:** p. 3-3's §3.1 "ADDRESS BUS (A23–A1)" says it directly for the MC68000: "address lines A23–A4 are driven to logic high". |
| §3.7: "an internal ring counter that may come up in any state. (At power-on, it is impossible to guarantee phase relationship of E to CLK.) The E signal is a free-running clock that runs regardless of the state of the MPU bus." | p036 = 3-8 | verbatim (C-2) |

**The scanned Appendix B.** I extracted image objects 689 (p. B-4) and 693
(p. B-5) and decoded them with R0408's committed `g4dec.py`. All 2,690 and
2,707 rows close at 2144 px. I then read both pages as images:
- **p. B-4:** A1.2.5's sentence is verbatim ("When external circuitry asserts
  VPA as soon as possible … recognized on the falling edge of S4 … The only
  wait states inserted are those required to synchronize with the E clock").
  B.2's "completes a normal M6800 read cycle as shown in Figure B-6" is
  present too.
- **p. B-5:** the VMA caution is present. Figure B-6 shows the autovector
  cycle with both UDS and LDS asserted.

**Figure 5-11.** I rendered p. 5-10 with the committed `pdfdraw.py`. The line
art has AS negated for about 3.3 clocks between the last cycle and the IACK.
That is about two clocks more than a back-to-back gap. The short bracket is
about 1.8 clocks wide. The text layer's bracket order is "STACK PCL (SSP)",
then "IACK CYCLE", then "STACK AND VECTOR FETCH". A1.2.4's description of
both layers is correct.

**The PRM.** sha256 `06e4864b…`, decrypted with the committed
`pdfdecrypt.py` (646 pages). The pattern `Table 8-14|execution times?|44
?\(5/3\)` returns **0 pages**. The only Section-8 tables are 8-1 and 8-2. So
D5 Correction (a) holds.

**AHRM node014B.** "The system hardware selects the CIAs when the upper three
address bits are 101." Present.

**The research sweeps.** I re-ran the committed `sweeps.sh` on my own
extraction plus the 746-node AHRM cache. The output is **byte-identical** to
`evidence/sweeps_out.txt`. `dispositions.py` regenerates §6 identically. I
also checked every finding label mechanically against the finding that cites
the page, and all are correct. Two "irrelevant" dispositions are wrong in
their stated reason (C-5).

### 2.2 Every citation A1 relies on, opened

| cited | carried? |
|---|---|
| ADR-0013 D3 `:253-263`; ADR-0015 D3 `:208-209`, D10 `:360-388`, Consequences `:447-450`, FI `:472-475` | yes |
| ADR-0016 U1 `:155-163`, D2 `:165-167`, frozen rows `:122-141`, D3/C7 (`:200-202`) | yes |
| ADR-0014 D1 EXACT (`:140-141`), D2 `:155-157`, D5 "totals unaffected" (`:203`), Consequences `:286-288` | yes |
| ADR-0012 `:388-392` | yes |
| ADR-0035 D4 `:155-160` (text at 156-161), D5 `:168`, `:175-176`, Consequences on `check_bus_discipline.sh` (`:269-273`), "declared, expected churn" (`:277-278`) | yes |
| ADR-0022 `:342`, `:385`, `:472`; ADR-0023 `:299` | yes, as forward statements (Amends item 11's disposition stands) |
| ADR-0054 → ADR-0038 D4 (annotation at ADR-0038 `:219`); ADR-0055 → ADR-0031 and ADR-0022 (ADR-0055's own "Owner release: R0452", annotations at ADR-0031 `:69/:135/:315`, ADR-0022 `:200`) | yes |
| `am_cpu.c:1419-1424`, `am_bus.c:587-590`, `am_bus.c:876-883`, `am_memory.c:11-37`, `am_machine.c:317-319` | yes |
| test lines :444 :464 :471 :495 :500 :503 :551 :553 :556 :662-677 :689 :694 :699-702 :740 :765 :786 :796, constants :96-115; `test_cpu_timing_exposure.c` :756/:782 | yes |
| R0353 `tests/README.md` "135 checks"; freeze `36fb127a` | yes |
| **R0326 freeze "`db3a3378`"** (`:654`) | **no**: see B-2 |
| Manifest §11.2, §24.2, §28.3, §36.2 (every quoted phrase) | yes |
| R0325 research record, row S2 (the §4.3.1 disclosure for the UM) | yes, verbatim |
| H-6's trigger (`CUSTOM_CHIPSET_MILESTONE_STATE.md:579`); Historical Boot opened 2026-09-10 | yes |
| the eight R0353-file commits and their releases; four change CHECK lines (b737ca83 8, 819a02bc 8, 120a1743 4, 4e4bda22 2) | yes |
| R0326's file: 13 later commits; `36fb127a` rewrote the test at :756; `7e5c6fa2` is R0425's | yes |
| `633cf84e` contains R0450 (`b4b198df`) and R0452 (`4aa494d7`); `b2ba6bfd` contains neither | yes |
| the §11.2 register counts: 58 files at `2c9b8cb3`, 60 at `633cf84e` | yes (61 at `eaaccafd`: attempt 2's review) |

### 2.3 Builds and runs (Debug, `eaaccafd`, EXACT scratch = `scratch_iack_rev2.diff`)

- **`verify`, command by command** (the committed `gen_runner.py`):
  - base: 170/170;
  - scratch: 168/170, failing exactly `test_machine_boundary_poll` (11
    checks) and `test_cpu_timing_exposure` (1).
  - The failing-check set is identical to the committed
    `rev2_test_machine_boundary_poll_scratch_exact.log`.
- **Per-entry mapping** (a stderr print per acknowledge on a scratch copy):

  | function | boundary cck (phase) → dur, anchor |
  |---|---|
  | `test_a_taken…` | 28 (3) → 7, 35; probe 28 (3) → 7, 35 |
  | `test_the_entry_s_real…` | 28 (3) → 7, 35 |
  | `test_stop_exits…` | 23 (3) → 7, 30 |
  | `test_level_7…` | 20 (0) → 5, 25; 52 (2) → 8, 60 |
  | `test_levels_one_to_six…` | 28 (3) → 7, 35; 64 (4) → 6, 70 |
  | `test_the_pushed_sr…` | 28 (3) → 7, 35 |
  | **`test_reset_zeroes_the_new_state_and_the_bench_posture_survives`** | **26 (1) → 9, 35, twice** (machines `a` and `b`) |

  Every re-derived value in A1.2.6 agrees: :444's odd anchor at 35 gives 28;
  :765 moves 48 → 52 and :796 moves 58 → 64; :702's even exit holds. The
  last row is C-1.
- **Kickstart 1.3** (`ks_iack_rev2.c`; base, P0, and P1 built with
  `-DPLACE1`; 1000 PAL frames; the ROM read in place, sha256 `ee05862d…`):
  - every output line except wall time is **identical** to
    `rev2_main_633cf84e_{base,p0,p1}.out`;
  - hand at 394/394/395, first switch-off at 321/326/321;
  - `8cb947e0d0f569ed` at frames 400, 700 and 1000 in all three runs.

  I also found that the Gate 0 "+ lf" outputs are line-identical to the rev2
  outputs (M-1).
- **The guard.** Today's `check_bus_discipline.sh`, with a call to
  `am_memory_iack_cycle` appended to `am_cia.c`, returns 0, which confirms
  the blind spot. With A1.2.2's pattern and a comment-stripped confinement
  loop over `src/machine/*.c` (skipping `am_cpu.c` and `am_memory.c`):
  - the `am_cia.c` mutation is caught by both checks;
  - a mutation in `am_bus.c` is caught by the confinement check;
  - the unmutated scratch passes.

### 2.4 The mechanism, re-derived from the code

1. The acknowledge enters `am_bus_cpu_cycle` with class ESYNC. The class
   guard admits it (`am_bus.c:424-431`).
2. `settle_debt` runs, the eligibility loop is skipped, and
   `cpu_word_cycles++` happens before the wait.
3. The full `dur` is paid through `settle_debt`, leaving no debt. The trace
   is written after the wait (`:566-636`).
4. The chip vector read pays one H-3 CCK if the anchor's `hpos` is odd.
5. The five 2-CCK cycles follow, then the boundary remainder
   `22 − 2·6 = 10` (`:876-883`).

Total: `20 + dur + w`.

- **Failure path:** `am_machine.c:301-314` settles and charges no remainder.
  The primitive returns before `am_cpu_raise_exception`, so there is no mask
  update and no publication. ADR-0012's invariant is untouched.
- **After the entry:** the handler's first opcode is consumed untimed and no
  tail fetch-ahead follows the entry (`am_cpu.c:55883`, `:55989`). So
  A1.2.7's "uncontended totals are unaffected" holds.

---

## 3. What is genuinely new

1. **A timed CPU bus cycle that is not a memory access.** It is a CPU-space
   (FC = 111) word cycle, issued outside ADR-0016's window table with no
   storage transfer, through a new memory-module entry point. Every earlier
   timed cycle took its class from `resolve_timed_cycle`.
2. **ESYNC reached by termination, not by address.** This is a controlled
   extension of ADR-0016 D1 U1 and D2, and of ADR-0024 D1.
3. **A phase-sensitive cycle inside exception entry.** The entry's internal
   order now moves its total, which retires ADR-0015's "totals unaffected"
   for this path.
4. **A ratified convention discharged.** X-C7 becomes EXACT.
5. **An implicit premise numbered** (HYP-VPA1).

**Not new:** CPU state, machine state, the HAL surface, the cost function,
the parity, the anchor and the accounting.

---

## 4. Priority order (§7.3) and the boundaries in force

**§7.3, in order:**
- **Historical Fidelity: gain.** It removes a one-sided shortfall of 3..7.5
  CCK on every autovectored entry. C-IA1 is itself a fidelity trade, stated
  as such and put to Francesco. C-2 below corrects the reason offered for
  it.
- **Architectural Correctness: sound.** The CPU decides that it
  acknowledges, and at which level. The board decode (Memory) supplies the
  VPA termination. The bus learns nothing of interrupts. (M-5 has a
  layering note on where the address encoding lives.)
- **Maintainability: good.** One function, one call site, no state. P0 needs
  no flag.
- **Reproducibility: unchanged.** The cost is a function of `cck`.
- **Performance:** no measurable effect. The cost is per entry, never per
  CCK, so the Roadmap's per-component cadence is not engaged.
- **Development Convenience:** not invoked.

**§4.3.1:** HYP-VPA1 is a numbered hypothesis on a *parameter* of D2 (the
start + 5 minimum), not a structural dependency. The architecture is
unchanged whatever VPA's real timing is, so the last sentence of §4.3.1 is
respected.

**Boundaries:**

| boundary | touched? | how |
|---|---|---|
| §14.2 Layer Responsibility | yes, respected | acknowledge decision in the CPU; VPA class in the board decode; bus interrupt-agnostic (M-5) |
| §14.3 No Leakage | respected | the CPU learns nothing of E; the bus nothing of interrupts |
| §14.4 HAL | untouched | `src/machine` only |
| §15.6 State Ownership | respected | no new state; the CPU module remains the only writer of `cpu->*` |
| §16.2 Component Isolation | respected | no new edge (CPU → Memory → Bus exists) |
| §16.3 No Hidden Coupling | three couplings | (a) the trace pair's uniqueness depends on ADR-0016's class column: stated (A1.2.8, A1.7); (b) the participant guard: fixed (A1.2.2, verified); (c) **the six-accessor interposition harnesses: not stated (C-3)** |
| ADR-0015 D13(i), D6 | respected | zero sextet calls in `am_cpu.c`; failure contract unchanged |

---

## 5. Is a new ADR required (§7.5)?

**No.** I agree on independent grounds:
- D5 named this exact resolution.
- Cost, parity, anchor and accounting are ADR-0024's, reused unchanged.
- The one new interface exists only to reach D2.
- ADR-0024 itself set the §24.2-amendment precedent for ADR-0015 and
  ADR-0016.

A1 carries every part §7.5 asks for: problem (A1.1), alternatives (A1.3),
chosen solution (A1.2), consequences (A1.4) and future implications (A1.7).

---

## 6. Findings

### BLOCKING (a citation that does not carry its claim; the 2026-09-06 ruling, whatever the weight)

**B-1. The Gate 0 record cites F-IA8 for a claim F-IA6 carries.**

`research_gate0.md:150` (F-IA2) reads: "No authorized source says when the
A500 asserts VPA — for a CIA access or for the IACK (**§F-IA8's AHRM sweep:
nothing**)".
- F-IA8 (`:363-372`) is the VMA/CIA-decode finding. It quotes node014B and
  reports no sweep.
- The AHRM sweep's silence on A500 VPA timing is **F-IA6** (`:320-337`),
  over §6.3's AHRM-S1…S8. A1.2.5 cites it correctly as F-IA6.
- The wrong label has been there since `fb2f4d26`, where the numbering was
  already the current one. It sits outside the §6 tables that attempt 2's
  B-2 repair regenerated.
- A mechanical scan of every other F-IA pointer in the record, in
  `blast_radius.md` and in A1 finds no other miss.

*Repair:* annotate in place, dated: "§F-IA6 (the AHRM sweeps of §6.3)".

**B-2. A1.2.6 names the wrong commit as R0326's freeze.**

`docs/adr/0024-e-synchronized-access.md:654`: "their freeze commits,
`36fb127a` and `db3a3378`".
- `db3a3378` is R0326's implementation commit ("feat(cpu): R0326 CPU
  instruction timing exposure…", 09:07:22).
- R0326's freeze commit is **`a9887986`** ("docs(release): freeze R0326…",
  09:07:38, 16 s later). It is the last commit on R0326's folder.
- `36fb127a` is correct for R0353 ("R0353 FROZEN…").
- `:686`'s "13 later commits since `db3a3378`" stays true, because
  `a9887986` touches no test file.

*Repair:* cite `a9887986` as R0326's freeze commit. If the point is the
file's frozen state, add that `db3a3378` is the source state that freeze
covers.

### CONDITIONS (apply before ratification)

**C-1. The premise sweep's scope is wrong: seven test functions take a
bus-attached entry, not six.**

A1.2.6 (`:594-597`) says the sweep covers "every CHECK in the six test
functions that take a bus-attached entry (… 72 CHECKs)". The sweep file lists
six functions.
- `test_reset_zeroes_the_new_state_and_the_bench_posture_survives`
  (`test_machine_boundary_poll.c:880-1008`) also takes a bus-attached
  entry, in each of two machines. `external_ipl = 4` is set at step 5 after a
  STOP (`:986-998`).
- The committed evidence already says so. `iack_exposure_per_suite.txt`
  records **11** entries for the suite, and the six functions account for 9
  (§2.3).
- Those two entries are the **phase-1, dur-9 pair** that A1.5 item 1 says
  "is taken twice by the suite but never asserted today".
- **No casualty is missed.** The function's 19 CHECKs pass on the scratch.
  The four in its determinism phase (`:999`, `:1000`, `:1004`, `:1006`) are
  equality and lower-bound checks. Its narration ("a taken entry") is
  neutral.

The claim still has to be true: it is the completeness claim behind "at its
true scope", which is what Francesco approves. Family A corollary (b)
applies.

*Repair:*
- Add the function to `rev3_suite_entry_sweep.txt` with dispositions (72 →
  91 CHECKs).
- Correct "six" and "72" in A1.2.6.
- Say in A1.5 item 1 where the phase-1 entries are.

**C-2. C-IA1's first reason rests on the wrong §3.7 sentence, and "unbiased
in the mean" does not say over what.**

A1.2.4 reason 1 (`:538-543`): "E 'is a free-running clock that runs
regardless of the state of the MPU bus' (UM §3.7, p. 3-8), so its phase at
an entry is not tied to the program … zero in the mean. It biases no total
in the mean." A1.6 item 4 (`:863-865`) hands Francesco the same ground.

- **The sentence quoted establishes that E is not gated by bus activity.**
  It does not establish the inference drawn from it. E is CLK/10, so within
  one run the phase relation between E and a deterministic program is
  fixed. The ground for "not systematic" is the preceding sentence of the
  same paragraph: "generated by an internal ring counter that may come up in
  any state. (At power-on, it is impossible to guarantee phase relationship
  of E to CLK.)" CC-11 uses that sentence (ADR-0024 D3; `am_bus.h:212-213`).
  Attempt 2's C-1 pointed loosely at "§3.7's free-running E", and revision 3
  quoted that sentence literally.
- **"Zero in the mean" holds over the power-on ensemble, not within a run.**
  For E-locked code, such as an idle loop whose period is a multiple of 10
  clocks, every entry taken from it sees the same phase. P0's collapsed
  offset then shifts every such entry's E wait by the same amount, up to ±4
  CCK. The acknowledge's phase relative to the same run's CIA accesses is
  also deterministic, and P0 shifts it.
- **The measured evidence supports the conclusion for Kickstart, and A1
  does not use it.** The acknowledge-length histogram is non-uniform: 174 /
  200 / 283 / 179 / 230, χ² ≈ 38 on 4 degrees of freedom. Even so, the
  uncontended entry mean is **27.63 CCK at P0 against 27.64 at P1**. I
  computed P1's figure from `rev2_main_633cf84e_p1.out`: 19,842 / 718.

*Repair:*
- Cite the ring-counter sentence.
- Restate reason 1 as unbiased over the power-on phase, with the within-run
  caveat and the Kickstart P0/P1 means as the measured bound for that
  workload.
- Carry the same wording into A1.6 item 4.

The decision may well stand; Francesco should decide it on the precise
reason.

**C-3. The blast radius does not sweep the "six accessors" premise A1 makes
stale, including a public header contract and three interposition
harnesses.**

A1 Amends item 3 retires "the six existing accessors … the CPU's bus-cycle
path" in ADR-0015 D3. Item 10 adds only `am_memory.c:11` and
`am_machine.c:319`. `blast_radius.md` §7's pattern contains no "accessor"
spelling. Its `am_memory.h` row (`:314`) names only the new contract.

My sweep, `six (existing |public |timed |memory )?accessors|…` outside
`releases/`, returns these live sites:
- **`include/aminds/am_memory.h:41` and `:458`:** "THE SIX ACCESSORS BELOW
  ARE THE CPU'S BUS-CYCLE PATH". This is the public contract echo of
  ADR-0015 D3, and it goes stale. Also `:37`, `:87`, `:265`, `:331`.
- **`am_memory.c:935`:** "The six timed accessors - the CPU's bus-cycle
  path".
- **Three `-Wl,--wrap` harnesses** that assume the six wrapped symbols are
  the CPU's whole bus interface:
  - `tests/machine/memfault.h:13` (64 MEMFAULT_SUITES, including
    `test_cpu_interrupt` and `test_machine_timed_bus`);
  - `tests/vectors/vecmem.c:13-16` (`test_mcl68_suite`, `am68k_vectors`);
  - `test_cpu_timing_access_count`, which **counts** CPU bus cycles by
    wrapping the same six (`CMakeLists.txt:2240-2242`,
    `test_cpu_timing_access_count.c:117`, `:187-229`).
- **Comments:** `CMakeLists.txt:2237`, `:2615`, `:2645`;
  `test_memory_map.c:11`; `test_machine_timed_bus.c:775`.
- **ADR-0015** `:164`, `:205`, `:440` and **ADR-0016** `:206`, `:262`. Most
  of these stay true, but each needs a disposition.

After A1, an interrupt entry performs one CPU bus cycle these harnesses
cannot see or fault. **Nothing moves today**, and I verified that:
- `test_mcl68_suite`, `test_cpu_timing_access_count` and every memfault
  suite pass on the scratch;
- the bench-posture acknowledge is a no-op;
- no vector or access-count test takes an entry;
- `am68k_vectors`, which is outside `verify`, has no interrupt path.

But it is a §16.3 coupling. The first counting or flat-memory test that takes
an interrupt would count (2/3) and pass silently. That is exactly the
passing-but-false class of :503 and :556.

*Repair:*
- Sweep every spelling and disposition every hit (the blast-radius-sweep
  rule).
- Add `am_memory.h:41/:458` and `am_memory.c:935` to Gate 3's stale-site
  list.
- State the harness coupling in A1.4 or A1.7, with an owner and a trigger.
  For example: "an interposition harness that must see every CPU bus cycle
  also wraps `am_memory_iack_cycle`; trigger: the first harness-linked test
  that takes an interrupt entry".

**C-4. §28.3: ADR-0035's "(4/3)" correction is carried without being named
for approval.**

Amends item 9 (`:365-366`) and A1.2.7 (`:703-704`) annotate ADR-0035 D4/D5's
"reaches (4/3)". The annotation's text is "the shipped entry performs 2 reads
+ 3 writes today".
- That "(4/3)" has been false since R0425, independent of A1.
  `blast_radius.md:327-335` recorded it as "outside this release's scope".
- The half that records A1's own effect (the IACK half discharged; the entry
  now performs 3/3) is the §24.2 redefinition.
- The half that corrects the pre-existing "(4/3)" is a minor correction of
  ratified text that changes no behaviour. It is the same class as D5's
  (a)–(c), which A1.6 item 5 puts to Francesco under §28.3.

*Repair, either:*
- add it to A1.6 item 5; or
- state in Amends item 9 why it is inseparable from the redefinition: X-P16's
  new count cannot be stated coherently without it.

**C-5. Two Gate 0 dispositions carry a false "why". One of them hides the
MC68000's own statement of the acknowledge address.**

The protocol's A-ii makes the disposition list part of the evidentiary chain.
"Consulted and irrelevant" needs a true one-line reason, and an on-topic hit
left effectively unread "is a finding the record must resolve before
Gate 2". The two rows are in UM-S4 (`interrupt acknowledge|IACK|acknowledge
cycle`):
- **p031 = 3-3** (`research_gate0.md:561`): "irrelevant — MC68008
  signal-group figures".
  - The UM-S4 hit on this page is §3.1 "ADDRESS BUS (A23–A1)": "During
    interrupt acknowledge cycles, address lines A1, A2, and A3 provide the
    level number of the interrupt being acknowledged, and address lines
    A23–A4 are driven to logic high."
  - That is the MC68000's own statement, with no A0. It is the most direct
    source for A1.2.1's "the recorded address ends in 0", which today
    reaches the right answer indirectly (Figure 3-1 plus the scoping of
    p. 3-4).
  - The MC68008-figures reason is true only of the page's VPA hit (UM-S1).
    `dispositions.py` assigns one disposition per page across all sweeps.
- **p034 = 3-6** (`:563`): "'acknowledge' = bus grant acknowledge". The hit
  is §3.5's "must remain asserted until the processor signals interrupt
  acknowledge (FC2–FC0 and A19–A16 high)". It is marginally relevant and
  consistent with F-IA1.

*Repair:*
- Give dispositions per hit, not per page, where a page hits two sweeps for
  different reasons.
- Re-disposition p031 in UM-S4 as USED (F-IA1), and p034 correctly.
- Cite p. 3-3 in A1.2.1 and F-IA1.
- Annotate in place, dated.

### MINOR (author's discretion)

- **M-1.** A1.4 (`:774-775`) and `blast_radius.md` §5's head note
  (`:226-228`) both say the Gate 0 figures are "the same in every respect
  except the no-patch uncontended mean". That is incomplete.
  - The Gate 0 "+ lf" outputs are line-identical to rev 2's (I diffed them).
    But the Gate 0 acknowledge histogram (5:251 … 9:223, mean 6.92) was also
    a no-patch figure, and it differs from A1.4's (5:174 … 9:230, mean
    7.09).
  - The wall figures differ as well: 5-run means there, single runs here.
  - `blast_radius.md`'s "Verdict in five lines", item 4 (`:24-29`), still
    mixes no-patch means with the lf hand frame, and is not annotated.
- **M-2.** A1.4's "share of machine time is under 0.01 %" (`:773`) is true
  per entry. Non-starved entries add 4,286 CCK over 70.8 M.
  - But the raw total entry time rises by 74,716 CCK (0.105 %), because of
    two extra starved entries. `blast_radius.md` §5 calls those trajectory
    coincidences.
  - State the basis.
- **M-3.** A1.2.6 (`:639-641`): "`cck` parity equals `hpos` parity only on
  line 0". PAL lines are all 227 CCK (`am_timing.h:18-19`). So the parities
  agree on every even line and differ on every odd one. Say "not in
  general".
- **M-4.** Amends item 2 (`:328-335`) re-grounds the entry duration's event
  accuracy on C-IA1, HYP-VPA1 and CC-11.
  - The entry total also carries H-3's parity CCK (A1.2.3), and it starts at
    H-7's poll boundary.
  - Either add H-3 (and H-7), or say that they remain from ADR-0015's
    `:447-450` list. Otherwise the annotation reads as exhaustive.
- **M-5.** Reading (i) of §36.2 says the `tests/machine/` files are "live
  regression suites". The project's own records call them **frozen suites
  with disclosed revisions**:
  - R0353's release document `:13-14`;
  - R0353's `tests/README.md` "Revised frozen suite (disclosed, one cause)";
  - `MACHINE_TIMING_MILESTONE_STATE.md:942` and `:1365` (R0327's correction
    of R0326's file).

  It is the same practice under another name. Cite them and reconcile the
  vocabulary, so the reading Francesco approves matches the record's
  language.
- **M-6.** Layering. `am_memory_iack_cycle(memory, level)` puts the CPU's
  pin encoding (UM p. 5-10: A3–A1 = level, the rest high) inside Memory.
  - That is defensible: it is the one CPU-space entry, and Memory is the
    board decode.
  - But A1.3 does not record the alternative in which the CPU passes the
    address it drives (e.g. `am_memory_cpu_space_cycle(memory, address)`)
    and Memory supplies only the VPA class.
  - One line with the reason it was not chosen, or a move of the encoding to
    `am_cpu.c`.

---

## 7. Disposition of attempt 2's findings

| # | disposition | evidence |
|---|---|---|
| **B-1** (shifted self-citations) | **applied** | Amends item 1 now cites by name ("its H-6 disposition", "Alternative (C)"); no self-line-numbers remain in A1 |
| **B-2** (disposition labels, F-IA10) | **applied in the tables; one pointer of the same class survives outside them** | `dispositions.py` regenerates §6 byte-identically; every label checks mechanically; §1's two labels corrected (`:33-34`); `research_gate0.md:150`'s "§F-IA8" is not (**B-1** here) |
| **B-3** (F-IA3's "three bus widths, one internal count") | **applied** | `:202-211`; 46−36 = 10 and 72−60 = 12 re-computed; A1.1 uses Table 9-19 for its footnote only |
| **C-1** (C-IA1's hidden §7.3 inversion) | **applied; one ground mis-sourced** | (i) A1.2.4 "Fidelity ranks on the one point the figure settles"; (ii) three reasons given; (iii) bracket label weighed, kind and length recorded unresolved; (iv) A1.6 item 4. Reason 1 quotes the free-running sentence instead of the ring-counter sentence, and states "unbiased" without its scope (**C-2**) |
| **C-2** (Kickstart base) | **applied** | re-measured on `633cf84e`, dated, the base named; A1.5 item 14 with its Gate-1 consequence; reproduced byte-for-byte (§2.3). One comparative sentence is incomplete (**M-1**) |
| **C-3** (premise checks) | **applied; sweep scope incomplete** | :444, :677/:662-676, :702/:699-701 named and correct; :553 dispositioned; the sweep omits the seventh entry-taking function (**C-1**) |
| **C-4** (§28.3) | **applied** | A1.6 item 5; register row's same-edit clause struck (`HISTORICAL_BOOT_MILESTONE_STATE.md:226`); A1.4 leaves the other hits to housekeeping. One more item of the class is not named (**C-4**) |
| **C-5** (§36.2 reading) | **applied; one wrong identifier** | (a) ADRs covered, precedents verified; (b) R0326's file covered, 13 commits verified; (c) "edited", four CHECK-changing commits verified. R0326's freeze commit misnamed (**B-2**); vocabulary nuance (**M-5**) |
| **C-6** (M-8 "applied") | **applied** | "declined" in A1 status (`:297-301`), the release document and the state-file row |
| **M-1** | applied | `research_gate0.md:354-357`; `blast_radius.md:73` |
| **M-2** | applied | A1.2.2's confinement check scope; verified by mutation |
| **M-3** | applied | "an anchor at an odd `hpos`" (A1.2.3, A1.5 item 2); in-test rule from `hpos`; wording nit (**M-3**) |
| **M-4** | applied | "P0 stays until…" |
| **M-5** | applied | A1.2.7 impact; A1.7 scheduled trigger |
| **M-6** | applied | `blast_radius.md:134-141`, §8 annotations; name-sweep outputs committed and identical to my re-run |
| **M-7** | applied | Amends item 11; ADR-0022/0023 lines verified |
| **M-8** | applied | A1.1's §8.12-header bridge |
| **M-9** | applied | A1.5 items 4, 8 (no record), 9 |
| **M-10** | applied | Amends header; "the Gate 3 brief"; A1.5 item 12 splits value/kind/premise |
| **M-11** | applied | `research_gate0.md:39-47`; A1.1; R0325 S2 verbatim |
| **M-12** | applied | `:108` |
| **M-13** | applied | register row dated (58 at `2c9b8cb3`, 60 at `633cf84e`), re-counted |

**Attempt 1's dispositions still hold.**
- **B-1:** holds. The §36.2 and §24.2 quotations are exact.
- **C-1a:** the 14, re-counted.
- **C-1b:** the reading holds.
- **C-2:** the HYP-VPA1 shape, re-derived: the increase is
  ⌈(d − a)/5⌉ periods, a ∈ 0..4, which spans ⌊d/5⌋..⌈d/5⌉.
- **C-3:** holds, subject to C-2 here.
- **C-4:** EXACT.
- **C-5:** the guard, mutation reproduced.
- **C-6:** Amends, every line re-opened; C-3 here extends the site list.
- **C-7 and C-8:** hold.
- **M-1:** p. B-4 verbatim on my own decode.
- **M-2 to M-7 and M-9:** hold.
- **M-8:** declined, and recorded as declined.

---

## 8. Scope and specification: what goes back

- **Gate 0 record (repairs only):**
  - B-1 (one annotation);
  - C-5 (two dispositions, per hit);
  - C-1's sweep file (one function added);
  - C-3's sweep (a new pattern, dispositioned);
  - M-1's annotations in `blast_radius.md`.
- **Gate 1 (the amendment), text only:**
  - B-2;
  - C-1, C-2, C-3 and C-4;
  - the minors.

  None changes the design, the entry point, the accounting, the kind or the
  casualty set. C-2 may change the wording of what Francesco decides in
  A1.6 item 4, but not what is decided.
- **Release scope: unchanged.** Host-only Gates 3–5. Gate 3 stays on Opus,
  as Gate 0 decided; I endorse that.
- **No re-measurement is needed.** My runs on `eaaccafd` reproduce every
  figure.

---

## 9. What remains Francesco's at ratification

1. **The amendment itself:** the acknowledge as one CPU-space ESYNC word
   cycle through `am_memory_iack_cycle`, with H-6 and X-C7 discharged.
2. **The live-suite revision at its true scope:**
   - 14 assertions with new values or kind (13 in R0353's file, 1 in
     R0326's);
   - 3 premise checks re-narrated;
   - under A1.2.6's reading of §36.2, once B-2 and C-1 are repaired.

   R0353's and R0326's frozen records are untouched.
3. **X-C7's kind: EXACT.** I recommend it independently. It is the only kind
   consistent with ADR-0014 D1 once the footnote's condition is modelled.
4. **C-IA1 (P0).** This is a departure from Figure 5-11, both of whose layers
   show a non-zero step before the acknowledge. It is chosen on H-2's
   uniformity, which §7.3 ranks below Fidelity.
   - Once C-2 is applied, the reason reads: unbiased over the power-on E
     phase (§3.7's ring counter); a fixed per-program shift within a run;
     measured small for Kickstart 1.3 (27.63 against 27.64 CCK uncontended,
     P0 against P1).
   - The alternative is a figure-consistent placement.
5. **§28.3:** whether R0451 may carry the D5 corrections (a)–(c) and, per
   C-4, ADR-0035's "(4/3)" correction, or whether they go to the
   housekeeping release.

---

## 10. Gate 2 recommendation

**FAIL, bounded. Recommended to Francesco, not decided.**

**Before re-attempt 4:**
- Repair B-1 and B-2 (one line each).
- Apply C-1…C-5 (text and evidence; no code; no re-measurement).
- Apply the minors at the author's discretion.

**Endorsed now:**
- the mechanism and its 40 + L arithmetic;
- the D5 corrections;
- the entry point's contract and guard;
- the trace representation;
- EXACT and X-C7's discharge;
- HYP-VPA1 as restated;
- the casualty set;
- "no new ADR";
- Gate 3 on Opus;
- host-only Gates 3–5.
