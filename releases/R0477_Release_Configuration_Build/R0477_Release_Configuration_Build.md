# R0477 — The Release configuration builds, and the suite runs in it

**OPENED and IMPLEMENTED 2026-09-21** under Manifest §28.3. Owner: build
integrity. It exists because of a finding that was **not this project's to be
proud of**: every green `verify` in the repository's history was a **Debug**
result, and nobody had checked whether the optimised configuration even
compiled.

## How it was found, and by whom

**Not by me.** R0476's blind Gate 2 review reported it as a minor (`m-4`) while
reviewing something else. I recorded it explicitly as *"reported by the Gate 2
review and NOT independently reproduced here"* rather than claiming it — and
then reproduced it: `cmake -DCMAKE_BUILD_TYPE=Release` **configured rc=0 and
built rc=2**.

## What was wrong

`-Werror=format-truncation`, which GCC only raises at `-O2` because it needs the
optimiser's own value-range analysis to prove the truncation is possible. Three
sites, all in host test code:

| site | what truncation would have done |
|---|---|
| `R0463/tests/host/test_storage_rpi4.c` `path_of` | **addressed the WRONG FILE** — a storage test would then pass or fail against something nobody named |
| `R0466/tests/host/test_storage_runs.c` `path_of` | the same, in the write-speed suite |
| `R0463/tests/host/test_storage_rpi4.c:1220` | copied a captured log line into 200 bytes, then `strcmp`'d it against the **other** load's full line — a truncated copy would fail that comparison **for ever**, a false negative that looks like a storage defect and is not one |

## The fix, and why it is not a pragma

**Every site checks `snprintf`'s return value and exits loudly on truncation.**
Suppressing the warning would have left three silent-corruption paths in place
and merely stopped the compiler mentioning them. The third site is the one that
makes the point: the compiler was right, and the consequence was a test that
could only ever fail.

## The sweep

Fixed one at a time, this would have been three builds. It was **one**: a
throwaway configure collecting every diagnostic at once, then all sites
dispositioned together. The tree now carries **zero** `format-truncation` sites.

## Evidence

| criterion | result |
|---|---|
| Release **configures and builds** | **rc=0, zero errors, zero warnings** on a clean configure |
| Release **`verify` runs** | **rc=0, 29,518 `[PASS]`, 0 `[FAIL]`** |
| Debug `verify` unchanged | **rc=0, 29,518 `[PASS]`, 0 `[FAIL]`** — the **identical count**, so the suite is now demonstrably configuration-independent |
| cross build | rc=0, `kernel8.img` 884,372 bytes (untouched by this release; host test code only) |

**The count matching across configurations is the release's real result.** It is
the first evidence this project has that its green suite is not an artefact of
`-O0`.

## What this does NOT claim

It does not claim the suite was ever *wrong* in Debug — no assertion changed and
no behaviour changed. It claims only that the optimised configuration was never
exercised, and now is.

## Residual

| id | item | owner / trigger |
|---|---|---|
| **R-BC1** | `verify` is not run at Release by any habit or hook, so this can regress silently the moment a new host test is added | build integrity; trigger: a Release build failing again — worth a CI step or a documented pre-freeze check, which is a decision for Francesco rather than a thing to install unasked |

---

## Gate 5 — FROZEN 2026-09-29 *(block written by R0502 on 2026-09-29, the Frozen Reference disposition sweep; the freeze is dated to its evidence)*

§32.1 functional: the Release configuration configures and builds (`rc=0`, zero errors, zero warnings on a clean configure — table above) and the suite runs in it; commit `60afb158`, 2026-09-21. §32.2 technical: a build-configuration repair, no machine behaviour touched. §32.3 validation: host — `verify` in the Release configuration; bare-metal — not applicable to a host build configuration and not claimed. §32.4 documentation: this document and its residual **R-BC1** (`verify` is not run at Release by any habit or hook), carried to the Reference's register with its owner and trigger unchanged. Frozen on this evidence by R0502; the freeze block was owed since 2026-09-21.
