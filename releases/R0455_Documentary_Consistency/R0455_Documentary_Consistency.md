# R0455 — Documentary Consistency (second pass)

**Status:** **FROZEN (Gate 5) 2026-09-11.**
- Part A (D1–D8) was applied in `6e9d8189`.
- Part B (D9, the "§11.2" citations, and R0451's J13 sites) was applied
  after R0451's merge.
- Gate 4 is in `docs/gate4_result.md`: `verify` green, comment-only code
  diff.

Opened on Francesco's instruction: "non trovo nella
directory di progetto le directory con i documenti delle ultime release,
riallinea tutta la documentazione (il riferimento è sempre il manifest più
i vari ADR e la roadmap) e poi prosegui". **New ADR:** none.
**Precedent:** R0400, *Documentary Consistency*: the same kind of
release, with no code and every defect found in the documents a reader
opens first.

## 1. Why this is a release

- **§30.9:** "Documentation inconsistency is considered an engineering
  defect."
- **§36.2:** frozen releases' artifacts "must not be modified … Any
  correction or evolution must occur through a new release". Several of
  the defects below sit in release documents already past Gate 5, so they
  are corrected here, through this release, each with a dated note. Their
  frozen text is not rewritten.
- **§28.3:** a documentation correction meets none of the six
  release-creation criteria. Francesco's instruction is the explicit
  approval that clause asks for.

**The trigger was not a document defect.** Francesco's project directory
(`/home/francesco/projects/Aminds`) was parked on the old branch
`release/r0446-denise-deferred-quiet-run` while every release since R0447
lived on `main` in scratch worktrees, so the directory showed none of
them. It now tracks `main`: switched and fast-forwarded on 2026-09-11,
the stale worktrees of merged releases removed, the scratch timing
variants' diffs kept in the session scratchpad.

## 2. The audit: what was checked, against what

The references are Manifest v1.3, the ADRs (0001–0056) and Roadmap v1.4.
The checks:
- every document a session or reader opens first (`README.md`, `CLAUDE.md`,
  the active state file, the Roadmap's covering note, `docs/decisions/`,
  `docs/guides/`);
- every ADR's status line (0030–0056) against the ledgers;
- every release document's status line from R0430 on, against the
  ledgers;
- every release folder against §30.2's standard structure (`specs/`,
  `tests/host/`, `tests/target/`, `docs/`, `src/`), counted over all 453
  folders.

## 3. The defects found

| # | defect | disposition |
|---|---|---|
| D1 | `README.md` named `CUSTOM_CHIPSET_MILESTONE_STATE.md` (closed 2026-09-10) as the active state file. Its "broad strokes" described the Custom Chipset milestone as current and a display-DMA copy as work in progress (R0440, not shipped). | rewritten to point at the active state file by the same no-hand-maintained-number rule R0400 set; the broad strokes brought to the Historical Boot milestone |
| D2 | `CLAUDE.md` gave the ADR and release paths as `ADR-*` and `RXXXX_ShortName/`; the real paths are `docs/adr/NNNN-*.md` and `releases/RXXXX_ShortName/`. | corrected |
| D3 | `docs/roadmap_v1_4_covering_note.md` still said "Status: a proposal for Francesco's approval. v1.3 remains in force". v1.4 was approved on 2026-09-10 (the Roadmap's own header). | dated status note |
| D4 | `docs/decisions/pending_decisions_2026-08-26.md` presented A2, L1 and L2 as pending. A2 was already decided; L2 was resolved on 2026-09-10; L1 was deferred as L1-d by Francesco on 2026-09-10. | dated outcome note |
| D5 | Five release documents past Gate 5 still carried their opening status. R0450 and R0452 say "OPENED" (SHIPPED 2026-09-10); R0453 says "OPENED" (merged; target confirmation batched into R0449's session). R0448 says "Gates 0–3 complete; Gate 4 in…" (shipped, per the Custom Chipset closing record). R0446's line ends at its Gate 4 re-run (shipped and A72-confirmed, per ADR-0054's status). | a dated status note, carried by R0455, above each frozen line |
| D6 | The open releases' status lines lag their state: R0449 ("Gate 0 COMPLETE"; its Gate 3/4 are on its branch, awaiting the target session) and R0451 (ADR-0024 A1 ratified; Gate 3 done on its branch). | status lines updated (these releases are not frozen) |
| D7 | The active state file's ledger row for R0449 ("Gate 3 … after R0450, R0452 and R0453 merge") and its §1 narrative lag the state. | ledger rows updated; the SUSPENDED block at the head of §1 replaced by a current-position block |
| D8 | §30.2 structure. The releases of the current milestone (R0449–R0455) lack some of `specs/`, `tests/host/`, `tests/target/` and `src/`. Across all 453 folders the layout has three historical variants: `host/` and `target/` at the folder root (R0001–R0419 era), `tests/host`/`tests/target` (later), and missing folders where a release had nothing to put there (git does not track empty directories). | the current milestone's folders completed with README or NOT_APPLICABLE files saying where each artifact lives (the R0353 pattern). Folders of closed milestones are not touched; the historical layout variants are recorded once, as a register row |
| D9 | The "§11.2" shorthand for frozen-artifact immutability (the register row R0451 opened): 16 live files outside `releases/`. | **part B** of this release, after R0451 merges: R0451's branch edits ADR-0012/0013/0014/0015 and `am_cpu.c`, so doing it first would conflict. Each live hit is read and dispositioned. Closed state files and frozen folders are not edited |

## 4. Scope

**IN:** D1–D9.

**OUT:**
- any code, specification or test change. `git diff` on `src/`,
  `include/` and `tests/` is empty, except for D9's comment-only
  citation fixes, which part B states;
- the Manifest and the Roadmap, which are Francesco's (§6.3);
- frozen texts, which are annotated, never rewritten.

## 5. Gates

- **Gate 0:** the audit of §2–§3.
- **Gate 1:** this document.
- **Gate 2:** main session, following R0400's precedent (no architecture).
- **Gate 3:** the edits, as parts A and B.
- **Gate 4:** re-run the audit's checks and the host `verify`, which must
  be unchanged.
- **Gate 5:** freeze after part B.
