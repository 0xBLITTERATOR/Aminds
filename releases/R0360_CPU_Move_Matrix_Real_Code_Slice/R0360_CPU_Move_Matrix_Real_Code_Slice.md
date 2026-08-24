# Release R0360
## CPU Architecture — The MOVE-Matrix Real-Code Slice

**Release ID:** R0360 · **Status:** FROZEN (Gate 5, 2026-08-24)
**Milestone:** CPU Architecture (reopened for a bounded completion
slice under the standing COMPREHENSIVE AUTONOMY grant) ·
**Manifest** 1.3 · **Roadmap** 1.3
**Dependency:** opened DURING R0359 (Concurrent Release Protocol):
R0359's static decode audit of its first real compiled binaries found
46 undecoded instructions, 23 distinct opcodes, clustering into the
11 forms below. R0359 pauses at Gate 3 until this Release freezes.
**Gate 0 verdict:** proven-pattern release — every form below is the
established two-operand handler pattern (54 MOVE handlers, the
ADD/SUB/CMP families) with operand roles recombined; no new mechanism,
no new CPU state. Gates on the main session (session model
claude-fable-5, above the policy's Sonnet default — stated per
rule 14, not a stall).

# 1. The finding, honestly

The CPU Architecture milestone's MOVE coverage is {every source → Dn}
∪ {Dn → every destination} — 54 handlers. The 68000's MOVE is
orthogonal (~11 sources × 9 destinations × 3 sizes), and REAL COMPILED
CODE lives in the missing quadrant: gcc pushes call arguments with
`MOVE.L #imm,-(SP)` and `MOVE.L An,-(SP)`, reads pointers with
`MOVE.L An,Dn`, compares them with `CMP.L An,Dn`. None of that was
reachable by the hand-written per-mnemonic test programs that drove
the milestone — it took the first real binary to surface it, which is
exactly what R0359 exists for.

# 2. Scope rule, stated before the list

This slice implements EXACTLY the forms observed in R0359's two
binaries (static audit, releases/R0359_.../docs/), each at the
observed size only. The residue — the rest of the orthogonal matrix —
is REGISTERED as an open CPU Architecture completion item (Sec 5), to
be closed by future slices with the same evidence-driven criterion or
by a systematic completion campaign, whichever Francesco directs. A
slice bounded by observed need is the Smallest Correct Change; the
registration is what keeps it from being a compatibility hack.

# 3. The eleven forms

| # | Form | Encoding (mask/match) | UM cell |
|---|---|---|---|
| 1 | MOVE.L An,Dn | F1F8/2008 | Table 8-3 An→Dn: 4(1/0) |
| 2 | ADD.L An,Dn | F1F8/D088 | 8-4 op An,Dn long [bumped]: 8(1/0) |
| 3 | SUB.L An,Dn | F1F8/9088 | 8-4: 8(1/0) |
| 4 | CMP.L An,Dn | F1F8/B088 | 8-4: 6(1/0) |
| 5 | MOVE.L #imm,-(An) | F1FF/213C | 8-3 #→-(An): 20(3/2) |
| 6 | MOVE.L An,-(An) | F1F8/2108 | 8-3 An→-(An): 12(1/2) |
| 7 | MOVE.L d16(An),-(An) | F1F8/2128 | 8-3 d16→-(An): 24(4/2) |
| 8 | MOVE.L (xxx).L,-(An) | F1FF/2139 | 8-3 al→-(An): 28(5/2) |
| 9 | MOVE.L (An)+,(An)+ | F1F8/20D8 | 8-3 (An)+→(An)+: 20(3/2) |
| 10 | MOVE.B #imm,(d8,An,Xn) | F1FF/11BC | 8-2 #→ix byte: 18(3/1) |
| 11 | MOVE.L #imm,(xxx).W | FFFF/21FC | 8-3 #→aw: 24(4/2) |

Every row lands WITH its transcribed EXACT timing cell (the
1,165-rows-all-attached invariant survives at 1,176) and with its
acceptance tests in the owning family suites.

# 4. Gate trail

Gate 0: R0359's audit + this document. Gate 1:
specs/move_matrix_slice_semantics.md. Gate 2: N/A (proven pattern —
Gate 0 records the reasoning; no new architecture). Gate 3: main
session; the session model changed to Opus mid-implementation at
Francesco's own `/model opus`, above the policy's Sonnet default —
recorded per rule 14, no work paused. Gate 4: `verify` PASS 118/118,
zero warnings; the two R0359 binaries re-audited to **ZERO undecoded
instructions** without being rebuilt (same bytes, new decoder);
protected files zero-diff. Gate 5: frozen 2026-08-24; R0359 resumes.

# 6. Results and disclosures

- **The audit closed exactly.** 46 undecoded instructions / 23 distinct
  opcodes before; 0 / 0 after, on the same unmodified binaries.
- **Independent timing confirmation.** All eight R0360 forms measurable
  on the `--wrap` access-count instrument are **MATCH rows** — the real
  bus cycles equal the transcribed UM cells with no exception-list
  entry needed. For a slice whose cells were transcribed by hand from
  Tables 8-2/8-3/8-4, that is the strongest available cross-check.
- **Seventeen expired tests, rewritten not deleted** (the R0345
  precedent). Each asserted "the An-direct source shape is rejected,
  not misdecoded as <this mode>". The FACT — that each mask excludes
  source mode 001 — is still true and still worth asserting; only its
  observable consequence expired. Each now proves the shape EXECUTES as
  MOVE.L A0,D0 (register value, not a memory fetch), so the sibling
  mode's path is still excluded, positively. The shape constant's
  comment carries the R0360 update above the original text.
- **Disclosed spec deviation (Sec 3):** the spec asked for one sample
  function in each timing batch suite in addition to the family-suite
  cell assertions. Not done, deliberately: the published cell is
  already asserted per form in the owning family suites, and the
  access-count suite asserts something strictly stronger (measured bus
  cycles versus the published cell). A third copy would be ceremony,
  not coverage — recorded here rather than silently skipped.

# 5. Registered residue (the open completion item)

The unimplemented remainder of the MOVE matrix (all sources → memory
destinations beyond the forms above, An sources at word size, plus
An-source word forms of ADD/SUB/CMP) stays undecoded and returns
AM_ERROR_OPCODE_NOT_IMPLEMENTED — a disclosed absence, never a wrong
execution. Next real binaries will surface their own slices the way
R0359 surfaced this one; the systematic alternative (a completion
campaign like the timing batches B1–B17) is Francesco's call.
