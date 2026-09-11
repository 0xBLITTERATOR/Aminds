# R0455 — Gate 4 result (2026-09-11)

## Part A (D1–D8, commit `6e9d8189`)

Applied as the release document's §3 table states. The re-run checks:
- `README.md` and `CLAUDE.md` name `HISTORICAL_BOOT_MILESTONE_STATE.md`
  as the active state file.
- The covering note and the 2026-08-26 decisions document carry their
  dated outcome notes.
- The five frozen release documents carry a dated R0455 status note above
  their unchanged text.
- R0449 through R0455 each have `specs/`, `tests/host/`, `tests/target/`,
  `docs/` and `src/` ("complete" in the structure sweep; the folders of
  closed milestones are untouched, and their layout variants are a
  register row).

## Part B (D9 and the J13 sites, after R0451's merge `e06e3b2a`)

**The "§11.2" shorthand.** The sweep is
`git ls-files | grep -v ^releases/ | xargs grep -E '(§|Sec\.? ?|Section )11\.2'`,
with the closed state files excluded.

| hit | disposition |
|---|---|
| `CMakeLists.txt:1099`, `tests/machine/single_tu_link_stubs.c:15`, `src/machine/am_cpu.c:11887` | comment corrected to §36.2 (and §11.3, where the sentence also invokes reproducibility); comments only |
| ADR-0005 `:10`, ADR-0012 `:161`, ADR-0013 `:27`, ADR-0014 `:23`, ADR-0015 `:448`, ADR-0022 `:42`, ADR-0030 `:87` | ratified text annotated in place: "the frozen-artifact rule is Manifest §36.2; §11.2 is the authority order after a freeze" |
| ADR-0024 `:181` | already annotated by D5's Corrections block (c), which R0451 applied under the §28.3 approval |
| ADR-0024 `:192`, `:322`, `:738`, `:914`, `:1025` | correct meta-citations (they name §11.2 as the wrong reference) |
| `research/RealTime_Fidelity_Recovery/attribution.md` `:644`, `:696`, `:824` | **false hits**: "§11.2" there is the RTF dossier's own section numbering, not the Manifest |

The closed state files and the frozen release folders are not edited
(§36.2). The register row is RESOLVED.

**The stale "UNCONDITIONED until the E clock exists"** (R0451 Gate 3,
J13): the `include/aminds/am_memory.h` TIMING CLASS paragraph is
corrected; ADR-0016 D2 is annotated in place. RESOLVED.

## Host `verify`

Re-run on the merged `main` after part B (Debug, the session's build
directory): exit 0, 0 `[FAIL]`, 135 "ALL CHECKS PASSED" lines, 0 compiler
warnings. The same as the run on the R0451 merge before part B.
`git diff` on `src/`, `include/`, `tests/` and `CMakeLists.txt` is
comment-only (checked: no changed line outside comments).
