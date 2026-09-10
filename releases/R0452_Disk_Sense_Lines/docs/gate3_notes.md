# R0452 — Gate 3 implementation notes: the disk sense lines (ADR-0055 D3/D5)

Model: `gate-new-mechanism-implementation` subagent on Opus (Opus 5), per
rule 13 as decided at R0449's Gate 1 for this work. No fallback was
observed. Branch `release/r0452-disk-sense-lines`, from `origin/main`
`01249ee5`, worktree `…/scratchpad/wt-r0452`. Three commits:

| commit | content |
|---|---|
| `b638d017` | the acceptance tests FIRST: `tests/machine/test_disk_sense.c`, not yet registered |
| `1156b47c` | the model: the two CIA entries, `am_chipset_disk_sense`, the one `am_memory.c` call, the header annotations |
| `29ab5136` | `verify` registration, `tests/check_disk_sense_structure.sh`, and the single-TU link stubs (finding G3-1) |

Authority: ADR-0055, RATIFIED by Francesco on 2026-09-10 (D2, D3, D5 and
D6 are binding), and this release's document. Where these notes and
either of those disagree, they win. **No release of the R0449 branch
carried Gate 3 code to cherry-pick.** The release document says the model
commits "were started on R0449's branch and are moved here", but
`release/r0449-kickstart-cold-start` (local and origin) has no commits
beyond `origin/main`, and its worktree was clean. The work was therefore
done here from scratch. That is a correction to the release document's
wording, not a change of scope.

---

## 1. What was implemented

### 1.1 `src/machine/am_cia.c` / `include/aminds/am_cia.h`

- **`int am_cia_port_b_pin(const am_cia_t *cia, uint8_t bit)`** returns
  `(prb_read(cia) >> bit) & 1u`. It uses the static `prb_read` and
  nothing else, so the pin a wiring caller sees and the byte a PRB
  register read returns have **one spelling**, PBON included (node0135,
  quoted in the comment). It is total, in the `am_cia_port_a_pin` shape:
  a NULL or uninitialised chip, or a bit above 7, reads 1.
  **Fallible operations: zero.**
- **`am_status_t am_cia_port_a_input_bits(am_cia_t *cia, uint8_t mask,
  uint8_t value)`** sets `port_a_input := (port_a_input & ~mask) |
  (value & mask)`. It returns `AM_ERROR_INVALID_ARGUMENT` for NULL and
  `AM_ERROR_NOT_INITIALIZED` for an uninitialised chip (the field is then
  untouched), `AM_OK` otherwise. **Fallible operations: zero** (no
  callee).
- **Header annotations per D3.** `port_a_input`'s field comment says that
  CIA-A bits 2–5 are derived wiring, a cache as of the last PRA read,
  written only by `am_cia.c`. `am_cia_port_a_pin`'s comment says that
  for CIA-A bits 2–5 the level is as of the last guest PRA read, and that
  outside readers call `am_chipset_disk_sense` first (the ADR-0054 D4
  rule); no `src/` caller passes bits 2–5. The ADR's cited lines
  (`am_cia.h:177-186` and `:214-222`) were the passages annotated.
- The node citations in the new comments (node0117's port map, node0131,
  node0135) were **re-read in the local AHRM copy before being written**
  (§6.4; the fabricated-citation ruling).

### 1.2 `src/machine/am_chipset.c` / `include/aminds/am_chipset.h`

**`am_status_t am_chipset_disk_sense(am_chipset_t *chipset)`** is exactly
D3:

```c
sel0 = am_cia_port_b_pin(&chipset->cia_b, 3u);
return am_cia_port_a_input_bits(&chipset->cia_a, 0x3Cu, sel0 ? 0x3Cu : 0x38u);
```

It returns `AM_ERROR_INVALID_ARGUMENT` for NULL and
`AM_ERROR_NOT_INITIALIZED` for an uninitialised chipset (m-6).

- **Placement.** It sits immediately after `am_chipset_disk_output`, in
  the drive-boundary family. That is about 3,000 lines from R0450's
  `blt_start`/`blt_line_pixel`, which were not touched. The trial merge
  in `gate4_result.md` §6 shows `am_chipset.c` auto-merging with R0450's
  shipped version.
- **Fallible operations: one.** `am_cia_port_a_input_bits` cannot fail on
  an initialised chipset's own CIA-A, and its status is returned as it
  stands. `am_cia_port_b_pin` is total.
- **Comment.** The function's comment carries D2's table with its
  sources. node01AA's CHNG-/WPRO-/RDY- sentences and node01A9's "1k
  pullup" were verified verbatim. The source's double-quoted "disk
  change" is rendered with nested single quotes, as the ADR renders it.
  C-DK1 and C-DK2 are named as conventions.
- **Declaration.** It is declared after `am_chipset_disk_output`, with
  the contract: when it runs, the outside-reader rule, non-const because
  it mutates CIA-A.

### 1.3 `src/machine/am_memory.c`: the one call

In `timed_byte_read`'s CIA branch (clause (3)):

```c
if (cia == &memory->chipset->cia_a && reg == AM_CIA_REG_PRA) {
    (void)am_chipset_disk_sense(memory->chipset);
}
(void)am_cia_read(cia, reg, &value);
```

**The status is discarded, with the house structural argument beside
it:** an attached chipset is always initialised, and a NULL chipset
cannot reach the line because `cia_for_cycle` returns NULL without one.
Were it ever to fail, CIA-A keeps its previous wiring, never an invented
value. Memory → Chipset is the ratified direction (the OVL clause;
`am_chipset_custom_strobe`). `timed_byte_read` takes a `const
am_memory_t *`. The member `chipset` is a pointer to non-const, so the
call needs no cast.

### 1.4 House conventions (CPU_MILESTONE_STATE.md's checklist), stated for this release

| item | this release |
|---|---|
| MASK/MATCH derivation | **N/A.** No opcode is decoded or added; the dispatch tables are untouched. |
| CCR formula | **N/A.** No flag is written. |
| fallible-operation count | `am_cia_port_b_pin` 0 · `am_cia_port_a_input_bits` 0 · `am_chipset_disk_sense` 1 (returned) · the `am_memory.c` call site 1 (discarded, reason stated in place) |
| A7 aliasing | **N/A.** No CPU register is touched. |
| PC advancement | **N/A.** No instruction changes. **Bus timing is unchanged:** the refresh runs inside the already-granted CIA read and adds no bus cycle and no CCK. Every guest oracle's step and CCK count is identical (`gate4_result.md` §2). |
| state | No new field. `sizeof(am_machine_t)` is 1,320,176 before and after, and `port_a_input` stays at offset 48 of `am_cia_t`. |
| test/check counts | `test_disk_sense`: **103 checks in 11 cases**, all PASS. `check_disk_sense_structure.sh`: **4 clauses**, all PASS. `verify`: 28,694 → **28,801** `[PASS]` lines (+107 = 103 + 4), 0 `[FAIL]`, and no PASS line of the base is missing. |

### 1.5 Bare-Metal Target Validation this release will need

**None of its own.** The release document says "Host-only: no target
session (the target sees it inside R0449's)". R0449's single target
session runs the Kickstart image, which reaches the derivation on the
Pi. Nothing here was run on hardware, and nothing claims it was.

---

## 2. The acceptance tests, `tests/machine/test_disk_sense.c`

The file was written before any implementation. Built against the
untouched library, it fails on exactly the three missing entries
(`implicit declaration of am_cia_port_b_pin / am_cia_port_a_input_bits /
am_chipset_disk_sense`).

Every guest-visible probe goes through the machine's timed CIA path, the
way D5 asks: `am_memory_read8` of `$BFE001`, and `am_memory_write8` of
`$BFD100` and `$BFD300` on a composed, reset machine. Case numbering is
D5's.

| D5 case | what the checks assert |
|---|---|
| 1 | reset → `1111`; SEL0* reads its pull-up; PRA `$FF`; field still `$FF` |
| 2 | PB3 output and low → `1110` (PRA `$FB`, and a **word** read at `$BFE000` gives `$00FB`, the CC-1 composition); PB3 high → `1111` |
| 3 | PRB bit 3 low with DDRB input → `1111`; DDRB output, no PRB write → `1110` on the next read; back to input → `1111`. It also pins D3's *when*: the field is still `$FF` after the DDRB write and before the read (a cache, not re-derived at the write, so E1 is rejected), and reads of CIA-A DDRA and of CIA-B PRA do not refresh it |
| 4 | SEL1*/SEL2*/SEL3* each low alone, and all three together → `1111`; the control with SEL0* also low → `1110` |
| 5 | MTR* low or high, DF0 selected or not → identical answers |
| 6 | DDRA `$03`, PRA `$02`: a DF0 read leaves bits 0, 1, 6, 7 of the field and the overlay unchanged. **Repeated with PA6/PA7 wired low by the test** (the fire buttons), so a mask that merely wrote 1s there would fail |
| 7 | from reset: select DF0, read, write DDRA `$00` → the overlay is still asserted, field bit 0 is 1, PA0's pin is 1 |
| 8 | a DDRA output bit 2 reads the latch: 1 with DF0 selected, 0 with nothing selected, while the derived input underneath is `$38` / `$3C` |
| 9 | DF0 selected and read, then a real RESET instruction executed by `am_machine_step` → both CIAs reset, the next read → `1111`, overlay re-asserted |
| 10 | CIA-B CRA PBON with timer A latch 2: across 60 E periods `am_cia_port_b_pin(cia_b, 6)` equals `ta.pb_toggle` at every sample (≥ 4 toggles, both levels seen), and DF0's `1110` holds at every read. Deselected, `1111` holds while the timer toggles SEL3*. In pulse mode the pin follows `pb_pulse` |
| 11 | `am_cia_port_a_input_bits` mask `$3C` over all 256 fields × 256 values never changes bits 0, 1, 6, 7; the general formula over all 256 masks × 256 values; NULL and uninitialised rejected with the field untouched. `am_cia_port_b_pin` equals the PRB register read's bit for every latch × DDRB × PBON/OUTMODE (CRA and CRB) combination, and gives 1 for NULL, uninitialised, and bit > 7. `am_chipset_disk_sense`: the three statuses (CIA-A untouched on rejection), and `$38`/`$3C` exactly on a bare chipset over a `$00` field |

---

## 3. The structural check, `tests/check_disk_sense_structure.sh`

It is registered in `verify` immediately after `check_denise_structure.sh`
(the blitter and Denise checks are adjacent there). Comments are
stripped with `cc -x c -fpreprocessed -dD -E`, the
`check_blitter_structure.sh` way. The check fails loudly if any file in
scope strips to nothing. Declarations and definitions are excluded
before counting: a column-0 line of `return-type NAME(` is a prototype
or a definition head, not a site. Function attribution uses the
blitter check's rule (the last column-0 line with a `(`).

| clause | what is checked | shipped result |
|---|---|---|
| (1) | `port_a_input` assigned (every C assignment operator; `++`/`--` either side; `=` at end of line) only in `src/machine/am_cia.c`; plus a **vacuity guard**: at least one such assignment must be seen | 2 assignments, in `am_cia_init` and `am_cia_port_a_input_bits` |
| (2) | `am_cia_port_a_input_bits` referenced only from `am_chipset_disk_sense`, and every call's second argument is the literal `0x3Cu` | 1 call |
| (3) | `am_chipset_disk_sense` referenced from exactly one site, in `src/machine/am_memory.c`'s `timed_byte_read` | 1 |
| (4) | every `am_cia_port_a_pin` call passes a literal bit (decimal or hex, optional `u`), and no bit 2–5 unless the CIA argument ends in `cia_b` | 2 calls, both bit `0u` on `cia_a` (the OVL wire) |

**Decisions recorded, as the brief requires:**

- **Scope is `src/` AND `include/`.** The brief allows `include/` "only
  if you record why". The reason: `include/aminds/` holds eleven `static
  inline` functions, and each is code compiled into every `src/`
  translation unit that includes its header. A writer of `port_a_input`,
  or a call to one of the three entries, placed in a header inline is
  exactly the site D5 forbids, and a `src/`-only scan would not see it.
  Mutations M4 and M14 demonstrate it. The field and the three
  declarations live in `include/` too; declarations are excluded by
  construction. `tests/` stays out of scope (D5; `test_cia_core.c:152`).
- **Clauses (2) and (3) count every reference, not only calls.** This is
  stricter than the brief's "called from": taking a function's address
  elsewhere is a second caller in waiting (M10).
- **Clause (3) also pins the function, `timed_byte_read`,** not just the
  file. D3 names the site as "`am_memory.c`'s CIA read dispatch …
  immediately before `am_cia_read`". This refines the brief's "one site
  in `am_memory.c`" and is consistent with it.
- **Argument parsing is fail-closed.** A call the check cannot read on
  one line with plain, unparenthesised arguments is a FAILURE. So
  `(uint8_t)0x3Cu` fails clause (2) although it has the same value (M8):
  the literal is pinned as a spelling on purpose.
- **Named blind spots,** written in the script's header: a write through
  a pointer to the field, a `memcpy`/`memset` over a whole `am_cia_t`,
  and a macro defined outside the scanned trees. V1 shows the first
  class is invisible to the pattern, and that the vacuity guard is what
  fails when *every* writer hides behind it.

### 3.1 Mutation verification

Harness: `…/scratchpad/r0452_work/mutate.py` (scratch, not committed).
For each mutation it takes a fresh copy of `src/`, `include/` and the two
new test files, applies the edit (the anchor must match exactly once),
runs the check there, and also compiles the library plus
`test_disk_sense` with `-Wall -Wextra -Werror` and runs it. The "suite"
column shows which mutations the behavioural tests cannot see; closing
that gap is the reason the structural clause exists.

| id | clause | mutation | check (clauses 1-4) | suite |
|---|---|---|---|---|
| — | — | unmutated tree | exit 0, PPPP | PASS |
| M1 | (1) | `am_chipset_disk_sense` also writes the field directly (same value) | exit 1, **F**PPP | PASS |
| M2 | (1) | `port_a_input &= 0xFBu` in `am_memory.c` after the refresh | exit 1, **F**PPP | FAIL (19) |
| M3 | (1) | `--…port_a_input` (prefix) in `am_machine.c`'s RESET clause | exit 1, **F**PPP | FAIL (2) |
| M4 | (1) | a `static inline` writer in `include/aminds/am_cia.h` | exit 1, **F**PPP | PASS |
| M5 | (1) | assignment split over two lines (`=` at end of line) | exit 1, **F**PPP | PASS |
| M6 | (2) | mask widened to `0xFFu` (values `0xFF`/`0xFB`) | exit 1, P**F**PP | FAIL (4) |
| M7 | (2) | mask through a variable (same value) | exit 1, P**F**PP | PASS |
| M8 | (2) | `(uint8_t)0x3Cu` (same value; fail-closed) | exit 1, P**F**PP | PASS |
| M9 | (2) | a second caller in `am_chipset_reset`, literal `0x3Cu` | exit 1, P**F**PP | PASS |
| M10 | (2) | the function's address taken in `am_memory.c` | exit 1, P**F**PP | PASS |
| M11 | (3) | the call site removed | exit 1, PP**F**P | FAIL (14) |
| M12 | (3) | a second call in `timed_byte_write` after a CIA write | exit 1, PP**F**P | FAIL (2) |
| M13 | (3) | the call moved to `am_machine_step` | exit 1, PP**F**P | FAIL (14) |
| M14 | (3) | a second call from a `static inline` in `am_chipset.h` | exit 1, PP**F**P | PASS |
| M15 | (4) | `am_cia_port_a_pin(cia_a, 2u)` added in the OVL clause | exit 1, PPP**F** | PASS |
| M16 | (4) | the OVL clause's bit made non-literal (`reg`) | exit 1, PPP**F** | FAIL (5) |
| M17 | (4) | bit `5u` through the generic `cia` pointer | exit 1, PPP**F** | PASS |
| M18 | (4) | hex `0x04u` on `cia_a` in `am_machine.c` | exit 1, PPP**F** | PASS |
| M19 | (4) | `(uint8_t)0u` inside a call (fail-closed) | exit 1, PPP**F** | PASS |
| V1 | (1) guard | both `am_cia.c` writers respelled as `memset(&…)` / `*(&…) =` | exit 1, **F**PPP (the vacuity message) | PASS |
| N1 | control | `am_cia_port_a_pin(cia_b, 3u)`: the permitted exception | exit 0, PPPP | PASS |
| N2 | control | a second PROTOTYPE of `am_chipset_disk_sense` in `am_memory.c` | exit 0, PPPP | PASS |
| N3 | control | a COMMENT carrying all four forbidden spellings | exit 0, PPPP | PASS |
| S1 | stripper | `CC=/bin/false` | exit 1, FAIL loudly ("could not strip comments … reported as failed rather than silently skipped") | n/a |

**Every one of the 20 mutations is caught by exactly the clause it
targets and by no other.** The three controls pass, and the
unavailable-stripper case fails closed. **12 of the 20 are invisible to
the behavioural suite.**

---

## 4. Findings, deviations and authoring bugs (recorded, not silently corrected)

- **G3-1: a real finding. Two frozen harnesses broke at link time, and
  the fix adds files outside ADR-0055's "complete surface".**
  - *What broke:* `test_collision_lut` (R0443) and `test_denise_hoists`
    (R0445) compile `am_chipset.c` into themselves
    (`#include "am_chipset.c"`) and link without `aminds_machine`,
    stubbing the sibling symbols `am_chipset.c` referenced when they
    froze. The two new references (`am_cia_port_b_pin`,
    `am_cia_port_a_input_bits`) made the default build fail to link
    both.
  - *What was not done:* a frozen release's files are not edited
    (Manifest §11.2/§11.3: "Historical states must remain
    reproducible").
  - *The repair:* a new live file, `tests/machine/single_tu_link_stubs.c`
    (the `tests/machine/memfault.c` precedent for shared test helpers),
    provides the two symbols. `CMakeLists.txt` adds it to both
    executables' sources, with a comment. The frozen files are
    byte-identical.
  - *Why the stubs trap:* they call `abort()` with a message instead of
    returning benignly. Neither harness can reach
    `am_chipset_disk_sense` (its one caller is `am_memory.c`, which is
    in neither translation unit), and a silent stub would turn that
    premise into an assumption. Both harnesses pass in `verify`, default
    and Release, so the trap is never hit.
  - *For the future:* any later release that adds a cross-module
    reference from `am_chipset.c` extends this file (its header says
    so).
- **G3-2: sweep disposition in `am_chipset.h`.** ADR-0055 amends
  ADR-0031's Context ("No drive, no medium" → the internal drive
  present, no medium). `am_chipset.h`'s drive-boundary comment restated
  that Context in two places: "No drive, no medium and no ADF layer
  exists or is built here", and the "ABSENT-DRIVE POSTURE" paragraph.
  Both were annotated in place, in brackets, with the ADR-0055 D1
  reading: DF0 is present and empty as far as its sense lines go, and
  the D2 posture stands because the *medium* is absent. This is two
  bracketed sentences beyond the brief's list of header annotations. The
  sweep (`grep -iE "no drive|absent.drive|no medium|DSKCHANGE|sense
  line|SEL0"` over `src/` and `include/`) found no other hit;
  `am_bus.h:502` ("NO DRIVER EXISTS YET") is about the expansion IPL
  driver and was left alone.
- **G3-3: `include/` in the structural scope** (§3 above). This is the
  brief's permitted option, taken with the reason recorded.
- **G3-4: a test-authoring bug, found before the first commit.** The
  tests-first compile under `-Wall -Wextra` flagged `-Wsign-compare` at
  case 11's pin sweep (`int` vs `unsigned`). The project builds with
  `-Werror`, so the suite would not have built. It was fixed with an
  `(int)` cast before `b638d017`, so the committed tests-first file
  already contains the fix.
- **G3-5: a harness bug in the mutation instrument.** The first run
  passed a relative output directory, and the suite build then wrote to
  `mut_tree/mut_tree/tds`, so every row showed BUILD-FAIL. This was
  fixed with `os.path.abspath` and re-run. The structural columns were
  identical in both runs; only the suite column changed. The table above
  is the second run.
- **The release document says the model commits were "moved" from R0449's
  branch.** No such commits existed (top of this document).
- **The ADR-0031 and ADR-0022 in-place annotations were already present**
  (written in the ratification commit `6b93e4bb`), and none was needed
  from Gate 3.
