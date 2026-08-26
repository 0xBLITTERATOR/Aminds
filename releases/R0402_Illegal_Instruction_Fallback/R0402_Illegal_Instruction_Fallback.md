# R0402 — The Illegal Instruction Fallback

**Status:** FROZEN — **Date:** 2026-08-26.
**New ADR: ADR-0021**, Gate 2 **PASS WITH CONDITIONS**, all thirteen
applied. Awaiting Francesco's ratification.

**Identifier substitution.** Specified as R0401; R0401 was consumed the
same day by prompt 02. Manifest §10.1: never reused.

**What was read.** R0279 **in full** — §2 is where the present
behaviour was decided. R0387's `specs/` **in full**, S-1 and S-4 being
load-bearing. ADR-0009, ADR-0018 (Decisions 1, 5, 6, 8, 10) and
ADR-0014 (Decision 2) at their Decisions and Consequences. `CLAUDE.md`
and the active state file as orientation; Manifest §6.4, §7.2, §7.3,
§20.2, §24.2, §24.3, §28.3, §31.8, §33.3 at the named sections.
`am_cpu.c` **not** read end to end.

## 1. What changed

An opcode with no dispatch row raises **Illegal Instruction, vector 4**,
as an MC68000 does — instead of returning
`AM_ERROR_OPCODE_NOT_IMPLEMENTED` and refusing to advance. **11,512 of
65,536 opcodes** took that path; re-measured, matching the prompt's
figure and its per-line distribution exactly.

`am_cpu_execute_instruction` is now **total over the opcode space**: 0
of 65,536 return a non-`AM_OK` status. That is a new property of a core
primitive, and it is what made the rest of this release inevitable.

## 2. Verifying first, as instructed

The one actively harmful failure mode is a **legal** encoding among the
11,512 — trapping it would convert a decode gap into a plausible
exception and hide it.

The prompt proposed a spot check of 23. This release did better twice
over:

- **41,766** — every distinct opcode the reference corpus exercises,
  each tested against the dispatcher. **Zero uncovered.**
- **11,512 of 11,512 classified** by named structural rules at Gate 2,
  by a reviewer that was not the session proposing the change. **Zero
  legal MC68000 encodings among them.** The classifier was itself
  corrected twice by the corpus — on `0x083C` and `0x4E74` — which is
  the discipline working.

And the corpus check is now correctly described as **corroboration, not
proof**: 12,258 covered opcodes it never exercises, and silence about a
disjoint 11,512 establishes nothing. The first draft of ADR-0021 called
it decisive; Gate 2 corrected that.

## 3. Gate 2 found the thing that mattered

**PASS WITH CONDITIONS**, thirteen conditions, one BLOCKING. All
applied. The review is saved verbatim in `docs/`.

**The blocking finding was mine, and recent.** ADR-0021's first draft
said *"A developer wanting the old answer reads the dispatch index
directly, which is what `amcheck` does."* **False.** `amcheck` asks the
*dispatcher* — its own comment says so, because **R0401 wrote it that
way the day before** — and the index cannot be read anyway, since
ADR-0018 Decision 10 forbids exposing it.

Left uncorrected, `amcheck` would have printed
`65536 of 65536 decoded, 0 not decoded`: **a computed, silently wrong
number, in the release immediately after the one whose entire subject
was numbers that go silently stale.**

### Four instruments, not four migration details

The review's central correction: the distinction being removed does not
vanish, it **relocates**. Four programs derived "is this opcode
decoded?" from the deleted status, and they are where the guarantee now
lives:

| instrument | what it lost | what it has now |
|---|---|---|
| `amcheck` | its whole count | checks **behaviour**: a machine composes, a legal instruction executes, an illegal encoding traps to vector 4 |
| `am68k_vectors.c` | its refusal counter, and its exit gate lost a term to tautology | a **decode-gap detector**, decisive by construction — the corpus holds only legal encodings, so any vector-4 entry is a gap |
| `mcl68_run.c` | a one-line located diagnostic; a gap would have become a two-billion-step wander | the same detector, naming the opcode and its address |
| `test_cpu_move_matrix.c` | its parse-faithfulness check became **inexpressible** | re-expressed via the sentinel, less the finite `{0x4AFC}` |

**One mechanism for all four**: seed vector 4 with a sentinel, test
where the PC landed. And the detector was **proved to fire** — a
synthetic case on opcode `0x0008` names the opcode and returns exit
status 1.

Gate 2 was explicit that deferring these flips its verdict to *not
yet*, because the project would be trading a working, loud safety
mechanism for a promise.

### Where the review corrected my reasoning

- **Decision 5's counter is dropped.** It would have added a third
  file-scope mutable object without the §16.3 defence ADR-0018 Decision
  8 set as the standard; Decision 10 forbids the inspection it needed;
  and it **duplicates an assertion standing since R0365** that
  re-derives the same fact independently. It also guarded the wrong
  door — zero malformed rows in 400 releases, against decode gaps that
  have happened repeatedly.
- **Decision 5 contradicted my own Consequences section.** Both could
  not be true; Consequences was right. Rewritten.
- **I was wrong about one of the two sentinel tests.**
  `test_machine_timed_bus.c`'s is not testing an undecoded opcode — its
  subject is **ADR-0015 Decision 6**, which does not expire, and it
  asserts two properties nothing else asserts. Deleting it, which my
  draft proposed, would have deleted Decision 6's only coverage. It is
  restructured onto an injected accessor failure.
- **`Amends:` was incomplete.** ADR-0009 and ADR-0018 are also
  falsified, and are annotated reciprocally.
- **Decision 4's argument was a non-sequitur.** "First-match-wins
  reaches `0x4AFC` first" is not an argument for non-redundancy — the
  fallback is not a row, so it is never in a match race, and the two
  are byte-for-byte indistinguishable. The row is kept on the sound
  reasons: documentation, §6.5, and F-4 making it load-bearing.

## 4. Completion Ledger

| Item | Requested | Status | Evidence / Reason | Reopening trigger + owner |
|---|---|---|---|---|
| B1 | Uncovered opcode raises vector 4 | **DONE** | dispatcher + reference scan; `am_cpu_execute_instruction` total, 0/65,536 non-`AM_OK` | — |
| B1-a | `AM_ERROR_OPCODE_NOT_IMPLEMENTED` disposition | **DONE** | enum kept as a public contract; dispatcher no longer produces it; the distinction **relocates to the instruments** (spec S-3). The counter proposed in draft was **rejected** by Gate 2 and dropped | — |
| B1-b | `test_cpu_dispatch_index.c` restructured under S-4 | **DONE** | coverage counted from `k_opcode_table`'s masks, not from a status; the uncovered-opcode test asserts identical *execution* under both engines. **S-4 amended** — its source changes, the rule does not expire | — |
| B1-c | Timing verified on the fallback path | **DONE** | EXACT 34(4/3) via `am_cpu_raise_exception`; 17 CCK/step against 2 before. Gate 2 measured X-C6 unreachable here and 4·(r+w)=28 ≤ 34 | — |
| B1-d | Oracle coverage stated honestly | **DONE** | spec S-6: **no independent oracle corroborates this.** The corpus gives a regression guarantee only — 0 gaps, 0 new divergences in 317,500 cases | — |
| B1-e | Assertion sites migrated | **DONE** | **75 occurrences in 18 files, not 74** — a finding. Of these, 20 live status assertions plus 16 companion whole-CPU comparisons migrated; the rest are message text describing history, still true | — |
| B1-f | New ADR written and reviewed | **DONE** | ADR-0021; Gate 2 **PASS WITH CONDITIONS**, 13 conditions, all applied; review verbatim in `docs/`. **Ratification pending** | Francesco |

**Seven of seven DONE.**

### Found while working, not in scope

1. **75 sites, not 74.** Stated as a finding, per the prompt.
2. **The migration made several tests sharper, not weaker.** "It returns
   an error" was a negative statement; "it took vector 4 and no register
   moved" is a positive one, and it is what those tests were always for.
3. **Four items registered as G-1…G-4** in the live register — the 16
   **over**-decoded `MOVE An,CCR`/`SR` opcodes, X-C8's label mismatch,
   the worsened restore-hole shape, and the odd-SSP double fault.
   **G-1 runs the opposite way from this release** and is a genuine
   finding of its own.

## 5. Acceptance

| # | criterion | result |
|---|---|---|
| 1 | 11,512 re-measured | **11,512**, per-line distribution matching exactly |
| 2 | every uncovered opcode raises vector 4, from a **derived** sample | yes — the dispatch-index test derives from `k_opcode_table` |
| 3 | PC unadvanced, SR `(old\|S) & ~T` | yes |
| 4 | assertion sites migrated | **75 found**, all live ones migrated |
| 5 | `verify` zero FAIL | **25,522 PASS, 124 suites, 0 FAIL.** Delta from 25,524: **−2**, accounted for below |
| 6 | MCL68 unchanged | **`ALL_DONE`, 1,611,724 instructions, 16 quarantined** — identical |
| 7 | corpus: zero new divergences | **available and checked: 317,500 cases, 0 decode gaps, ALL FIVE 254,887 and EXACT-differs 7,930 — both identical to before** |
| 8 | ADR answers all four design questions | yes, and Gate 2 corrected two of the answers |
| 9 | outcome in the live register | yes — S-4 amended, G-1…G-4 registered |
| 10 | Completion Ledger | yes, §4 |

**The −2 PASS delta:** one test deleted (4 assertions, on R0387's own
written instruction), and two added in the migrations that replaced
whole-CPU comparisons with register-specific ones. Net −2.
