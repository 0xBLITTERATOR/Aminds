# R0401 — Constants That Cannot Go Stale

**Status:** FROZEN — **Date:** 2026-08-26 — **New ADR:** none.

**Identifier substitution.** Specified as R0400; R0400 was consumed the
same day by prompt 01's Documentary Consistency release. This takes
**R0401**, and prompt 03 takes R0402. Manifest §10.1: never reused.

**What was read.** R0398 and R0387's `specs/` S-5 in full — the
governing precedent and the governing principle. `CLAUDE.md` and the
active state file as orientation. Manifest §7.2, §24.3, §30.9, §33.7 at
the named sections. `am_cpu.c` **not** read end to end: located by the
prompt's `grep` anchors and read twenty lines either side of each hit.
Prompt 01 (R0400) was frozen first, as the prerequisite asked.

## 1. The objective, and the number that measures it

Not "correct five stale figures". **Eliminate the class**: a number
describing the system, written as a literal, that the system then
outgrows.

**The number that matters: nine transcribed figures eliminated — six
converted to computed or asserted, three deleted as unnecessary.** A
release that corrected nine numbers and computed none would have fixed
today and left the class open.

| | |
|---|---|
| figures now **computed at run time** | **5** — benchmark: covered, uncovered, double-loop cost; `amcheck`: decoded, not decoded |
| **compile-time assertions** added | **1** — the dispatch table's row-count cap |
| figures **deleted** rather than corrected | **3** — the benchmark's "1,394-row walk", `amcheck`'s release string, the `verify` COMMENT's enumeration |

## 2. Three findings where this prompt was wrong

Recorded because the prompt asked for exactly this.

**(a) C2 has four sites, not three.** The prompt says three, all in
`am_cpu.c`. There is a fourth, in `tests/bench/bench_dispatch_cost.c`.

**(b) One of the three in `am_cpu.c` is historical and must NOT be
updated.** `am_cpu.c` reads *"R0361 engaged BOTH limbs at once (1,176
-> 1,394 rows…)"* — that describes what **R0361** did. Changing it to
1,514 would make the sentence claim something R0361 did not do. The
prompt flagged a different passage as historical and missed this one;
it is preserved, and now says so in place so the next reader does not
"fix" it.

**(c) A third stale figure the prompt does not mention at all:
`20,592`.** It sits beside `44,944` in the same paragraph — the
uncovered count, `65,536 − 44,944`. Now **11,512**. A derived figure
goes stale with the figure it derives from, silently, and this one had.

## 3. What was done

### C1 / C2 — the counts

The serious site was the benchmark, which printed **one true number and
one false number in the same sentence**:

```c
printf("   %zu rows, 44,944 covered opcodes, one write each.\n", rows);
```

`rows` computed; the opcode count a literal. That is worse than
printing neither, because the true number lends the false one its
credibility.

It now counts the index's non-zero entries — which is the covered count
**by definition**, with no second traversal that could disagree with
what the dispatcher does — and prints the uncovered count and the naive
double loop's cost alongside:

```
   1514 rows, 54024 covered opcodes, one write each; 11512 uncovered.
   the naive double loop would cost 99221504 tests for the same result.
```

In `am_cpu.c` the figures were **removed rather than updated**, and the
comment now points at `tests/machine/test_cpu_dispatch_index.c`, which
asserts them exactly and therefore fails the build when a row is added.
One place owns the number; prose refers to it.

The row-count **cap** is different in kind — it is an invariant, not
data — so it became a `_Static_assert`, following R0398's precedent:

```c
_Static_assert(sizeof(k_opcode_table) / sizeof(k_opcode_table[0]) <= 65535u,
               "the dispatch table has outgrown the row+1 encoding: ...");
```

### C3 — `amcheck` chose option (b), and here is why

Option (a) — teach it the current release — **creates a new instance of
the exact defect class this release exists to eliminate**. A program
that names a release must be edited every release, so it is wrong
nearly always. This one printed `R0001_Project_Foundation` for four
hundred releases, and it is the first command a newcomer runs.

It now reports what it can **attest**:

```
Aminds - Virtual Amiga Platform
Build check OK
  a machine composes            : yes
  opcodes the CPU decodes       : 54024 of 65536
  opcodes not decoded           : 11512
```

Every figure derived at run time, by asking the dispatcher one opcode at
a time rather than reading a table it does not own — slower, and
irrelevantly so, because it measures what the machine **decodes**
rather than what a structure suggests it should. It is now a genuine
build check rather than a version string with a stale value.

That it independently reports 54,024 / 11,512 — matching what the
dispatch-index test asserts, by a different method — is a free
cross-check.

`docs/guides/build-and-verify.md` matches verbatim, confirmed by
`diff`. Its **title stays "(R0001)"**: it is that release's guide, and
the title is correct.

### C4 — `verify` now says which oracles it did not run

R0387's S-5 applied to `verify` itself: *an absence that is not counted
is invisible.* A clean checkout saw a large green PASS count with no way
to learn it had exercised two oracles out of three — and that the
missing one found most of the real defects across R0367–R0393.

Printed unconditionally and last, so it is what a reader leaves with. It
does not fail, does not warn alarmingly, and **does not go looking for
the corpus**: the corpus's location is supplied by whoever runs the
sweep, so "not found here" would be a statement about one machine
rather than about the project. The standing fact is what is stated,
with the command to fix it.

No pipeline restructuring was needed, so the prompt's offer to defer C4
to its own release was not taken.

### C5 — the COMMENT enumeration

**1,119 characters** of release identifiers with an elision in the
middle, stopping at R0355 — wrong the moment any release froze.
Replaced by the range and the authority: *"R0001 through the most
recent frozen release; `CORRECTNESS_CAMPAIGN_STATE.md` is
authoritative."*

## 4. Completion Ledger

| Item | Requested | Status | Evidence / Reason | Reopening trigger + owner |
|---|---|---|---|---|
| C1 | `44,944` — computed / corrected, 6 sites | **DONE** | 6 sites found (matches prompt): 1 benchmark → **computed**, 3 `am_cpu.c` → replaced by reference, 2 test comments → replaced by the formula. **0 historical citations of this figure existed** | — |
| C2 | `1,394` — corrected, 3 sites | **DONE** | **4 sites found, not 3.** 2 → reference/computed; **1 preserved as historical** (`am_cpu.c`, R0361's own transition) and now marked as such; 1 benchmark comment → number removed | — |
| C3 | `amcheck` release string | **DONE** | option **(b)** chosen; output pasted above; guide agrees **verbatim** (`diff` clean) | — |
| C4 | `verify` discloses oracle absence | **DONE** | ten-line block, printed unconditionally and last; pasted above | — |
| C5 | `verify` COMMENT enumeration | **DONE** | 1,119-char enumeration → range + authority | — |

**Five of five DONE.**

**Transcribed → computed or asserted: 6.** (5 computed at run time, 1
compile-time assertion.) Three further figures were **deleted** rather
than converted, because they were not needed at all — total transcribed
figures eliminated: **9**.

### Found while working, not in scope

1. **`20,592` — a stale figure the prompt does not list.** Fixed here,
   since it sits inside the same sentence as a C1 site and leaving it
   would have meant knowingly shipping a wrong number. *Recorded rather
   than folded silently into C1.*
2. **`am_cpu.c` still carries "28.7 us"**, a measurement from R0365
   taken when the table held 1,394 rows. **Left alone**: a measurement
   with its conditions named is a historical fact, not a stale figure.
   The sentence now names the conditions explicitly.
3. **The root CMake project cannot cross-compile**: configuring it with
   the bare-metal toolchain fails to link `amcheck`, which needs libc.
   **Pre-existing and by design** — ADR-0008 gives the HAL its own
   build directory, and that is what produces `kernel8.img`. Noted
   because R0401 touched `amcheck`, and a reader may wonder whether it
   caused this. It did not; verified against the state before.

## 5. Acceptance

| # | criterion | result |
|---|---|---|
| 1 | the two greps return only historical citations | **6 remain, all named** in §2/§4 — 2 explicit historical citations, 4 this release's own explanations of what it removed |
| 2 | benchmark prints a computed count | **yes** — output pasted |
| 3 | assertions added where a figure can be asserted | **1**, the row-count cap |
| 4 | `amcheck` and the guide agree verbatim | **yes**, `diff` clean |
| 5 | `verify` discloses the oracle situation | **yes**, pasted |
| 6 | `verify` zero FAIL, PASS unchanged | **25,524 PASS, 124 suites, 0 FAIL — unchanged.** The one assertion added is compile-time, so it changes no count |
| 7 | MCL68 `ALL_DONE` | **yes**, 16 quarantined |
| 8 | Ledger accounts for all five | **yes**, §4 |
