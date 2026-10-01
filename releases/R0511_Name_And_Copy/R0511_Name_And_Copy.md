# R0511 — the Frozen Reference named by commit and copied into its own tree

**OPENED 2026-10-01**, Frozen Reference milestone, step (3), first act:
*"Name the commit; copy the machine tree and headers whole into the
Reference's own tree with its own build target (Manifest §2.3.2)."* A
structural act already ratified (Manifest v2.0 item 2, 2026-09-29): this
release executes it; it changes no machine behaviour.

## Gate 0

- **The commit to name is `8aa205e5`** — R0506's freeze, 2026-10-01, the
  last commit that touched `src/machine` or `include/aminds`. Everything
  since (R0507–R0510) touched records, tools and golden output only; the
  golden output in `golden/` was produced by `db34afe5`, whose machine
  sources are those bytes (verified by the guard below and by the
  re-export).
- **Preconditions** (§2.3.1): every v1.x release dispositioned (R0502);
  the acceptance set runs — *State of the Art* as Amiberry cycle-exact runs
  it, the comb included, with the board's end page at the music's end
  (R0506/R0507) and its remaining artefacts shown to be the board's
  presentation (R0509 → R0510, platform, not machine); *Capricorn One* in
  step with vAmiga over its run; *Workbench 1.3* boots to quiescence (the
  golden manifest's last hundred fields identical), R-WB1 a board finding
  carried. **Francesco's word that step (2) is closed has not been asked
  for in those terms**; he asked to move to the next release after R0510.
  If he judges otherwise, the Reference is re-named by a correcting
  release, as §2.3.1 provides.
- What is NOT copied: the platform substrate (`src/hal`), by §2.3.2's own
  words (the include audit is the SMP Substrate milestone's first act);
  `src/machine/am_engine_profile.c` is copied as a file but, as in the
  machine library, is not a compiled source of the target.

## Gate 1 — specification

`reference/README.md` is the specification of the tree: the named commit,
the copy's provenance (`git show <commit>:<path>`), the manifest, the
target, the rule that it is never edited outside a Reference-correcting
release. `tests/check_reference_frozen.sh` is its executable form, in
`verify`: every file equals its manifest hash and the named commit's blob;
the file count equals the commit's.

## Gate 3 — implementation

- `reference/src/machine/*` (11 files), `reference/include/aminds/*`
  (17 files), `reference/MANIFEST.sha256` (28 entries).
- `CMakeLists.txt`: `aminds_reference` (static, the machine library's
  sources list under `reference/`, `reference/include` public, the machine
  library's compile options and definitions carried by generator
  expression); `refexport_core` now links `aminds_reference` and nothing
  else — its include path is `reference/include` alone.
- `tests/check_reference_frozen.sh`, in `verify` after the repository check.
- Git tag **`frozen-reference`** (annotated) on `8aa205e5`.

## Gate 4

| | |
|---|---|
| guard | `reference/ equals commit 8aa205e5 (28 files)` |
| exporter on the Reference | 500 fields of *State of the Art* re-exported: F lines identical to `golden/state_of_the_art/manifest.txt` |
| own suite of the exporter | 17/0 |
| host `verify` (Release) | **rc 0, 29,694 `[PASS]`, 0 `[FAIL]`**, the guard in it — `logs/r0511_verify.log`. **Two failures on the way, both mine, recorded:** (1) the first run stopped at the new verify step itself — the echo text carried parentheses that `/bin/sh` rejected unquoted; the freeze block below was written against that run's 13 `[PASS]` before the log was read, which is the error the §32.3 criterion exists to catch; (2) the second run failed `check_denise_structure.sh`, whose repository-wide `git ls-files` scan found `reference/src/machine/am_chipset.c` as a second writer of Denise's inputs — the scan now excludes `reference/`, which is the model's image at its named commit and is guarded by its own check, not a second model. |

## Gate 5 — FROZEN 2026-10-01

§32.1: the guard and the exporter's suite green; §32.2: a copied tree, a target, a guard, a tag — no machine change; §32.3: `verify` green with the guard; §32.4: this document, `reference/README.md`. Known limits: the Reference's target is built from the
same compiler flags as the machine library through generator expressions;
when the scanline machine's flags diverge, the Reference's must be pinned
explicitly in its own block — a Reference-correcting release, since it
touches the Reference's build. The board build (`src/hal/rpi4`) still links
`aminds_machine`; it becomes the scanline machine's build when that machine
exists, and a Reference board build, if wanted for baselines, is a later
release's target.
