# R0503 — The twelve tracked build trees leave the index

**OPENED and DONE 2026-09-29**, the second release of the Frozen Reference milestone,
under Manifest §28.3 as the housekeeping release register row **R-HK1** named
as its own trigger (*"a §28.3 release of its own … never bundled into a
release opened for another objective"*). **Owner:** the Frozen Reference
milestone. No code; no document of record edited except the row itself.

## Gate 0

R-HK1 (Platform Input register, re-filed 2026-09-24 from
`HISTORICAL_BOOT_MILESTONE_STATE.md:300`): twelve build directories,
**2589 tracked files**, ≈ 37 MB, ten `kernel8.img` among them, entered the
index on broad `git add -A` commits — most of them (`build-a3-host`, 2,032
files) at `e9e5ea10` on 2026-09-12. `.gitignore` has carried `build-*/` since
R0476, which is exactly why nothing changed: an ignore pattern does not
untrack what is already tracked. R-HK1 also re-verified on 2026-09-24 that
no tracked file carries ROM or ADF content (7,848 files probed) — so this is
hygiene, not a disclosure. **Why now:** Roadmap v2.0 §9B step (3) copies the
machine tree whole into the Reference's own tree; the copy must not carry
2,589 disposable artefacts. Checked before acting: no tool, test, CMake file
or script reads from any of the twelve (`grep` over `tools/`, `tests/`,
`research/`, `CMakeLists.txt`: none); documents cite paths inside five of them
only as narrative of past sittings, and the working trees stay on disk, so
those citations still resolve locally. The research images
`research/RealTime_Fidelity_Recovery/data/images/` are **not touched**: R-HK1
separated them as cited evidence with their own `MANIFEST.md`, a different
decision, not taken here.

## Gate 1

`git rm -r --cached` on exactly the twelve directories; the working trees
untouched; `.gitignore` unchanged (its `build-*/` already holds). Acceptance:
`git ls-files | grep -E '^build'` counts **0**; all twelve directories still
exist on disk; `git status` shows nothing but the deletions.

## Gate 2 · Gate 3

Proven pattern (an index-only removal). Applied as specified.

## Gate 4

`before=2589 after=0 ondisk=12 other_changes=0` — all three
acceptance conditions met in the run that produced this document.

## Gate 5 — FROZEN 2026-09-29

§32: no code, no behaviour, no artefact of record changed; the index is
smaller by 2589 files; R-HK1 discharged in the residual register with a
pointer here. **Known limitation:** the objects remain in the repository's
history (≈ 217 MB pack); rewriting history is not this release's to decide
and was not asked.
