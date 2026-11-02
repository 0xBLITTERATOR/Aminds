# The Frozen Reference (Manifest §2.3.1–2.3.2)

**Named commit: `8aa205e5`** — the machine tree (`src/machine`) and its
headers (`include/aminds`) as frozen by R0506 on 2026-10-01, the last
commit that touched either. **This directory is that commit's copy of both,
plus the corrections listed below, in file-name order, and nothing else**
(Manifest §2.3.2's "copy at the named commit" is read as the named commit
plus its corrections — Francesco, R0530, ADR-0023 Amendment A1, 2026-10-06).
The base was taken by R0511 with `git show 8aa205e5:<path>`;
`MANIFEST.sha256` lists every file's hash and every correction's, and
`tests/check_reference_frozen.sh` fails `verify` if a byte here ever
differs from the manifest, if the correction list below differs from
`corrections/`, or if `reference/src` and `reference/include` differ from
the named commit with every patch applied strictly.

It builds as its own target, `aminds_reference` (root `CMakeLists.txt`),
with the same sources and flags as the machine library had at that commit.
The golden-output exporter (`tools/refexport`) links against it, so the
golden output in `golden/` is the Reference's by construction.

## Corrections

One entry per patch in `corrections/`, in the order they apply. The script
requires this list to equal the directory exactly: the same file names, the
same sha256 values, none missing, none extra.

| patch | sha256 | release | tag |
|---|---|---|---|
| `corrections/R0530_level_latch.patch` | `f2baed22fe0abe1aaff01cb4c684766cf135f3b0908634099f10ecdbd9a3f655` | R0530 (ADR-0023 Amendment A1: PORTS/EXTER follow the level of the CIA /IRQ lines; two files, `src/machine/am_chipset.c` and `include/aminds/am_chipset.h`) | `frozen-reference-r0530` |
| `corrections/R0531_last_sector.patch` | `aa855b409326292868143fb2a74fe7fd5fb89d7991c93bc269fa921cde9ab06c` | R0531 (ADR-0061 Amendment A2: a saturated write run covers every position, so the last sector of a 6,815-word write is applied; one file, `src/machine/am_drive.c`, `span_inside_run`'s first clause) | `frozen-reference-r0531` |
| `corrections/R0549_blitter_idle.patch` | `960cbd5d7949f80d2cf7819f7dbcf563167cd3658123cd4fe707e565624d3586` | R0549 (ADR-0036 Amendment A3, decisions of Francesco 2026-11-01: a blitter slot claims the bus only if a word moves in it - an idle template entry or a D entry with nothing pending leaves it to the 68000, at BLTPRI 0 and 1; a LINE pixel's fourth slot always claims, C-BL24; one file, `src/machine/am_chipset.c`, `blt_tick`'s tail and three comment annotations; cut against the named commit plus R0530 and R0531, so its line numbers are exact for the sequential application and it applies to the named commit alone with an offset) | `frozen-reference-r0549` |
| `corrections/R0551_scroll_delayed_load.patch` | `7355f1ff089bed00d6d4d475f15c3a55b6e3e603e2724837dfd58c9c7a78c0a2` | R0551 (ADR-0037 Amendment A1, ratified by Francesco 2026-11-02, "R0551: «R0551 A1: D1 a, D2 a, D3 a; sì": BPLCON1's scroll is a delayed load - a BPL1DAT landing queues a pending word that loads 6 + 2*d periods after it, a delay change moves pending loads and never a pixel already shown, C-DN11/C-DN12; two files, `src/machine/am_chipset.c` (`den_load_words`, `den_shift_cck`, the self-test oracle, the quiescence predicate, the reset) and `include/aminds/am_chipset.h` (`am_den_dl_t`, the new last member `den_dl`; `den_hist` kept unwritten, R-DNHIST-REF); cut against the named commit plus R0530, R0531 and R0549, so its line numbers are exact for the sequential application and it applies to the named commit alone with an offset) | `frozen-reference-r0551` |

The tag `frozen-reference` stays at `8aa205e5`, the Reference as measured
by R0508–R0512 before the correction.

## The procedure

The Reference is **never edited** except through a Reference-correcting
release under v1.3's own cycle-level rules (Manifest §28.5, §31.4), and such
a release works **by base plus patch**, because a corrected tree equals no
commit:

1. Add **one new patch file** under `corrections/`, a unified diff against the
   **named commit** (paths `a/src/machine/…`, `a/include/aminds/…`) — never
   edit an existing patch, and never touch a path outside those two trees.
2. Apply it **strictly** to a clean extract of the named commit and to the
   previous result: `git apply --check`, then `git apply` (exact context, no
   fuzz, the whole patch or nothing; `patch --fuzz=0 -p1` where `git apply` is
   unavailable). A hunk that fails fails the step.
3. Make the files under `src/machine` and `include/aminds` here equal the
   result.
4. Regenerate `MANIFEST.sha256` (every file's hash, plus one line per patch).
5. Add the patch to the correction list above, with its sha256, release and
   tag.
6. **"Regenerates the golden output" means regenerate-and-compare**: re-export
   the acceptance titles with the corrected Reference into a scratch
   directory and compare the `F` lines with `golden/`; the committed files
   change only where the comparison shows a difference, and the release
   names each difference.

Everything else in the repository is free to move; this tree is the
instrument it is measured against (§17.8).
