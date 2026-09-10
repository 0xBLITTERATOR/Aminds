# R0450 — Gate 3 notes (ADR-0036 Amendment A1), 2026-09-10

**Configured model:** the `gate-new-mechanism-implementation` subagent, on
Opus (claude-opus-5), as rule 13 decided once for this release. No
fallback was observed in this step.
**Branch:** `release/r0450-blitter-line-fidelity`, based on `main` at
`1a6a19a1`. It has been pushed and **not merged**. `main` moved to `440be73d`
(R0453) during the Gate. The branch merges into it without conflict
(`git merge-tree`), and the merged tree was verified in scratch
(`gate4_result.md` §6).
**Authority:** ADR-0036 "Amendment A1 (R0450)" (A1.2, A1.6), the brief
`gate3_brief.md`, and the sweep record `gate3_stale_comment_sweep.md`.

## 1. Commits

| commit | what |
|---|---|
| `fc4b13f6` | the two code changes (A1.6, exactly) |
| `ca1e8bb5` | the sweep record's STALE hits: comments, the `am_chipset.h` writer list, two `test_blitter` messages |
| `3359a9e9` | the regenerated write stream (evidence), its instrument and its cross-check |
| `754ae2a2` | `test_blitter_line_kickstart` in `verify` (CMake target, `add_test`, `verify` command and dependency) |
| `330b5d44` | structural clauses (6) and (7) in `check_blitter_structure.sh` |
| `2f130010` | the `verify` echo fix (a test-authoring bug, §7) |
| `e8c2a6c4` | Gate 3/4 evidence: suite outputs on four libraries, the mutation run, the rejection and end-to-end runs, the guest outputs |
| *(this commit)* | these notes and `gate4_result.md` |

## 2. The code: A1.6 and nothing else

```c
/* blt_start - after the pipeline clears, before blt_build_sequence */
if ((chipset->blt_con1 & BLT_LINE) != 0u) {
    chipset->blt_a_hold =
        blt_rot16(chipset, chipset->blt_adat, (uint8_t)((chipset->blt_con0 >> 12) & 0x000Fu));
}

/* blt_line_pixel - the vertical step */
int32_t cm = blt_modulo(chipset->blt_mod[2]);
if (vert_up) { cm = -cm; }
chipset->blt_pt[2] = ... + cm ...;
chipset->blt_pt[3] = ... + cm ...;      /* was + dm, dm from blt_mod[3] */
```

This matches the scratch patch in R0449's `patched_model.diff` except in one
respect. The rotation goes through `blt_rot16`, which A1.2 names as the
rotation's one spelling. The scratch patch wrote the rotation inline.
`blt_rot16` rotates right whenever LINE = 1 (C-9), so the result is the same
bit for bit. `test_blitter`'s output with its unchanged source is byte-identical
against main's library and the amended one (`cmp`), so D11's listing oracles
are unchanged.

**Renderings the text left open, stated here:**
- **R-1 Placement.** The assignment sits after the pipeline scalars are
  cleared and before `blt_build_sequence`. Nothing between reads
  `blt_a_hold`, so the order has no observable.
- **R-2 A BLTSIZE write while BBUSY = 1 (C-BL6).** It restarts through this
  same path, so in LINE mode it also re-derives the start bit. That is what
  A1 says for any BLTSIZE with LINE = 1. No evidence exercises it.
- **R-3 C-BL17 interplay (A1.2).** The assignment rotates `blt_adat`, the
  register an A-channel DMA fetch overwrites. A LINE blit after a USEA
  AREA blit with no fresh load therefore starts from the last fetched word
  rotated by START, as A1.2 says. No program in the evidence exercises it.
  The ROM's AREA blits (#3, #4, #7, #8, #11, #12) have USEA = 0.
- **R-4 One modulo value for both pointers.** `cm` is computed once and
  added to C and D. Structural clause (6) counts `blt_mod[3]` in the function
  at 0.

**The CPU_MILESTONE_STATE conventions, as they apply to a chipset release:**
MASK/MATCH is n/a because no decode row changes and `$066` BLTDMOD is still
written and still used by AREA. CCR is n/a. The fallible-operation count is
0 added: one assignment, and one memory-free `blt_modulo` call removed per
vertical step. A7 aliasing and PC advancement are n/a because the CPU is
untouched. There is no struct change: `sizeof(am_machine_t)` is 1,320,176
(host `sizeof`, and the aarch64 build's `_Static_assert` at `main.c:150`
compiles). Check counts are in §5.

## 3. The stale-comment sweep, discharged

Every Gate 3 STALE disposition in `gate3_stale_comment_sweep.md` is
addressed, and the STANDS hits are untouched:

| hit | done |
|---|---|
| `am_chipset.c:2271` BLTxPT comment | added: Kickstart 1.3 is the odd-accumulator program. It uses a 1× triple, odd for 7 of the 14 visible lines, and dropping bit 0 is decision-neutral (e ≥ 0 ⇔ e − 1 ≥ 0) |
| `:2349/:2357` (STANDS + pointer) | the BLTADAT comment gains C-BL13 "every LOAD, both modes" and C-BL20's supersession in LINE mode; B's load-time rotation stays C-BL5's texture |
| `:5965/5973/5975` `blt_rot16` header | now "one spelling for three callers"; the D4 rationale moves to blt_start's LINE caller (rightward because LINE = 1) |
| `:6314` "TWICE THE SCALE" | rewritten as scale-free for any consistent triple (node0128/0129 2×, the ROM 1×, node0020 + node001F consistent at no scale) |
| `:6337` tie rule (STANDS + note) | adds that the tie places one pixel each of #27 and #33, and that the suite marks them |
| `:6429` | the code change, with a comment stating C-BL21 and its trigger |
| `blt_start` header (A1.6 list) | adds the LINE start bit, the supersession, the ROM's two orders and the AREA non-effect |
| `am_chipset.h` writer list | adds a third writer (c): BLTSIZE with LINE = 1 |
| `test_blitter.c:491-492`, `:2007` | messages re-worded; the checks are unchanged (214 PASS before and after; output differs only in those messages) |
| `HISTORICAL_BOOT_MILESTONE_STATE.md:159/:168` | **not touched.** The record marks them "STALE — Gate 5" (the C-BL4 and C-BL13 rows, plus C-BL20/21 as new rows) |

## 4. The write stream

**Instrument:** `tests/host/ks_hand5_write_stream.c`. It is a copy of
`ks_hand4.c`, extended as the brief asks, with two changes:

- **Every `op` output removed.** ks_hand4's `attrib()` fallback printed the
  instruction word, and its `cpu_blit_reg_write_trace` decoded and printed
  instruction words. That function is gone.
- **A link-time logger added.** The instrument links with
  `-Wl,--wrap=am_chipset_custom_write_offset`. That function's only caller
  outside `am_chipset.c` is `am_memory.c`'s word-level `$DFF000` clause, the
  CPU bus path. So the wrapper sees every CPU register write with the value
  the chipset receives, one record per 16-bit bus cycle (a long write is
  two records, high word first). The library is not modified.

The ROM was read in place at its path and never copied. The instrument
keeps ks_hand4's posture: PA2 held low, not the gated emulation. It was
built with the brief's command plus the `--wrap` flag.

**The stream:** `tests/host/kickstart13_blitter_write_stream.txt`. It
covers 36 programs, from reset through BLTSIZE #36, in 403 records. Each
record is `pc`, register offset and name, and value as written. There is
no `op` field. The 28 LINE programs are marked, and the 14 second-plane
ones carry an explicit "no BLTADAT write" line. The header holds the plane
bases and the bytes per row, read from strap's copper list at COP2LC
(`$5AC2`/`$7A02`, 40).

**Checks, all passing:**
- The stream is **byte-identical** when generated on main's library and on
  the amended one. It records what the ROM writes, and the line engine does
  not influence that.
- **0 writes made while BBUSY = 1**, so running each blit to completion
  before the next program's writes is faithful.
- `stream_crosscheck.py` replays it into a shadow register file. At every
  program's BLTSIZE it matches the R0449 investigation's committed snapshot:
  **0 mismatches over 36 programs.** (The script's first run showed 27
  mismatches. That was a parse bug in the script — it read the program
  number as hex — fixed before the commit.)
- BLTDMOD is never written.
- **Milestone rule 1 audit:** no committed file under `tests/host/`
  contains a run of four 16-bit words, or an 8-hex-digit token, that
  occurs in the ROM image.

## 5. The test — `tests/machine/test_blitter_line_kickstart.c` (65 checks)

The groups follow A1.6's list. These are the design decisions the text did
not fix, each with its reason:

- **D-1: All 36 programs are replayed, and only the 28 LINE ones are
  asserted.** The AREA programs set the state the lines inherit: the ASH in
  force at each BLTADAT load is the previous blit's, which is exactly
  C-BL20's case. Their results are not asserted, because AREA is out of
  scope and `test_blitter` owns it.
- **D-2: Each LINE program is checked as a delta over all 512 KB of chip
  RAM.** The expected image is "before" with the oracle's pixels put through
  the program's own minterm. This is stronger than a final-plane comparison:
  it catches a stray write anywhere, and it separates programs. The numbers
  therefore differ in kind from the Gate 2 reviewer's final-plane figures
  (287/276/306). This suite's own figures are in the table below.
- **D-3: Four tie programs, not two.** #27 and #33 are the visible ones A1.2
  names. Their plane-2 twins #28 and #34 share the geometry and so the tie.
  The suite marks all four. The pixels come out as A1.2 states: #27 k=1 at
  **(122, 95)**, #33 k=5 at **(110, 109)**.
- **D-4: The stream is read at run time** through `AM_SOURCE_DIR`, following
  the `test_denise_quiescence` precedent, so one file is both the evidence
  and the input. The file carries no ROM code.
- **D-5: The probes use node0129's 2× triple** while the ROM uses a 1×
  triple. Both pass through one oracle, which exercises C-BL4's rewritten
  "any consistent triple".
- **D-6: The white-box read is also taken at each of the 28 ROM BLTSIZE
  writes**, beyond the probe A1.6 specifies.
- **D-7: The instrument is committed next to the stream**
  (`releases/R0450…/tests/host/`), not under `research/`, so the evidence
  and its generator live together.

**The suite on four libraries** (`tests/host/gate3_line_kickstart_on_*.out`):

| library | FAIL / 65 | ROM programs failing | bits wrong (sum of deltas) | probes failing |
|---|---|---|---|---|
| **amended** | **0** | **0 / 28** | **0** | none |
| main (neither correction) | 36 | 25 | 658 | all |
| START correction only | 25 | 20 | 602 | exactly the four C-BL21 probes |
| D correction only | 29 | 22 | 957 | exactly C-BL20, the continuation, the per-program white-box read and the three group-4 LINE white-box checks |

Each probe fails on exactly the library that lacks its correction. The
ratified model passes #17, #21 and #22. #17 and #21 are horizontal lines
whose stale ASH equals their START, as A1.2 predicts. #22 is #21's
continuation, and #21's 64 horizontal steps bring the bit back to START.

## 6. Mutation verification (structural clauses and the white-box assertion)

This is `tests/host/gate3_mutation_run.txt`, produced by `gate3_mutate.py`.
Each mutant is one edit to a scratch copy of the amended `am_chipset.c`,
outside the tree.

| mutant | clause (6) | clause (7) | line_kickstart | caught by |
|---|---|---|---|---|
| M1 D steps by BLTDMOD again | **FAIL** | pass | 25 FAIL | (6) + the C-BL21 probes + 20 programs |
| M2 the blt_start assignment removed | pass | **FAIL** | 29 FAIL | (7) + the white-box + C-BL20 + 22 programs |
| M3 a second, behaviour-neutral assignment | pass | **FAIL** | 0 | **(7) only** |
| M4 the assignment unconditional (AREA too) | pass | pass | 1 FAIL | **the white-box AREA assertion only** |
| M5 the count from BSH instead of START | pass | pass | 38 FAIL | the white-box + programs + probes (and `test_blitter`, 32) |
| M6 a harmless read of `blt_mod[3]` | **FAIL** | pass | 0 | **(6) only** |
| M7 a left rotation inline | pass | pass | 38 FAIL | the white-box + programs + probes |
| M8 rotating `blt_a_hold` instead of `blt_adat` | pass | pass | 34 FAIL | the white-box + programs + probes |
| M9 START from bits 11-8 | pass | pass | 37 FAIL | the white-box + programs + probes |

All nine mutants are caught. Three are caught by exactly one instrument,
which is the reason each instrument exists. Both new clauses fail on
main's source, as they should.

## 7. Test-authoring bugs, recorded

1. **`-Werror=logical-not-parentheses`** on `!has_adat != marker` stopped the
   suite's first compile. Rewritten as `(has_adat == 0) != (marker != 0)`.
2. **The `verify` echo line broke `/bin/sh` twice.** The apostrophe in
   "Kickstart 1.3's" left a quote open, and on the next run the parentheses
   did the same. Each time `verify` stopped after `test_blitter`, with exit
   2 and no FAIL line. The other echo lines avoid both characters for this
   reason. Fixed in `2f130010`, and the line is now checked free of
   ``()'`;&|<>``.
3. **`stream_crosscheck.py` parsed program numbers as hex** (§4). Found by
   its first run and fixed before the commit.

## 8. Not done here, by design

- **Gate 5 items:** the state-file rows (C-BL4 and C-BL13 rewritten, C-BL20
  and C-BL21 added), the ledger row, and the merge.
- **Bare-Metal Target Validation is Francesco's alone.** Release acceptance 4
  is his capture of the hand screen on the Pi, together with R0449. It needs
  R0449's ROM loading path and ADR-0055's sense lines on the target. This
  release adds no target-specific code: the cross build changes only
  `kernel8.img`'s size (+48 B default, +96 B profile).
