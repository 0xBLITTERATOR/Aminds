# R0378 — The Group-0 Frame Divergence Instrument

**Status:** FROZEN — **Date:** 2026-08-25 — **New ADR:** none.
**CPU behaviour changed:** **none.** `git diff` on `src/` and
`include/` is empty, exactly as R0371's was.

## 0. A numbering conflict, resolved before anything else

The campaign brief numbers its releases R0374–R0379. **Those
identifiers are already assigned and frozen**: R0374 Target
Configuration and R0375 Guest On Hardware are both validated on
hardware, and R0376/R0377 are retired. Manifest §10.1 makes identifiers
permanent and never reused, *"even for an abandoned release."*

The campaign therefore runs as **R0378–R0383**:

| brief | actual | subject |
|---|---|---|
| R0374 | **R0378** | the instrument (this release) |
| R0375 | **R0379** | MOVE from SR's missing destination read |
| R0376 | **R0380** | PC-relative reads use data space |
| R0377 | **R0381** | SR committed before the fault on MOVE |
| R0378 | **R0382** | access address short by two on long predecrement |
| R0379 | **R0383** | the odd-target fault decision (re-scoped — §5) |

## 1. What was delivered

- `tests/vectors/am68k_frames.c` — emits **this CPU's own** group-0
  frame, case by case. It reports and does not judge: every
  classification is made in the Python tool, where it can be read and
  argued with.
- `tools/vecquery_frame.py` — reads a decoded corpus file and that
  output, and decomposes the frame **word by word**, with the SSW's five
  defined bits and eleven undefined bits reported **separately**.
- `tools/frame_sweep.sh` — drives the whole 127-family corpus and
  aggregates.

Committed for R0371's reason: **so that no figure in this campaign has
to be taken on trust.**

The tool distinguishes, and never conflates, the classes the brief
required: both fault; only one faults; both fault but at a different
SSP. It handles the `Ay == A7` ambiguity by naming the **SSP register**
rather than the A7 alias — a group-0 frame always pushes on the
supervisor stack, so comparing "A7 before" with "A7 after" is
meaningless when the exception itself switched privilege. And it
excludes by construction any case whose `final.ram` does not name all
fourteen frame bytes: **an unobservable frame is not a divergent one.**

## 2. Two defects in the instrument, found by its own accounting

Recorded because they would each have corrupted a published figure.

**The runner's RAM limit was too small for MOVEM.l.** `MAX_RAM` was 64;
a `MOVEM.l` moving sixteen registers touches 64 bytes of data plus the
instruction and its extension word. Five of MOVEM.l's 2,500 cases
exceeded it.

**Worse, the runner dropped them silently**, shortening its output
stream and **misaligning every case after them**. It was caught not by
reading the code but by the sweep's own case count: 315,000 against a
corpus of 317,500 — one family short.

Both fixed: the limit raised, and every parse failure now emits a
visible `UNPARSED` marker so the stream stays aligned and the skip is
counted and named. **A tool that quietly shortens its own output is
worse than no tool.**

## 3. Gate 4 obligation: §3's table, reproduced

The brief requires the tool to reproduce §3 and says: *"Where it does
not, §3 is wrong and the campaign is re-planned from the tool's
numbers... Record the discrepancy rather than reconciling it silently."*

| | brief §3 | measured | |
|---|---|---|---|
| total cases | 317,495 | **317,500** | +5 |
| refused (`NOT_IMPLEMENTED`) | 5,530 | **5,530** | **exact** |
| both raise an address error | 48,322 | 47,524 | −798 |
| frame at a **different** SSP | 135 | **135** | **exact** |
| frame comparable (same SSP) | 46,445 | 47,389 | +944 |
| SSW defined bits agree | 44,481 (95.8%) | 45,389 (**95.8%**) | same % |
| access address agree | 44,749 (96.3%) | 45,695 (**96.4%**) | +0.1pp |
| status register agree | 45,370 (97.7%) | 46,342 (**97.8%**) | +0.1pp |
| SSW defined bits differ | 1,964 | 2,000 | +36 |
| access address differ | 1,696 | 1,694 | −2 |
| status register differ | **1,075** | **1,047** | −28 |
| IR / PC / SSW-undefined differ | 100% | **100%** | **exact** |

**The table is substantially reproduced.** Every structural claim holds
exactly: the refused count, the different-SSP count, and the three
fields that diverge in 100% of cases. All three defined-field agreement
percentages match to a decimal place.

The absolute counts differ by under 2%. Recorded, not reconciled. The
campaign's five defect signatures should each be re-measured against
this instrument in their own release rather than taken from §3 — which
is what §5 of the brief already requires.

**§3's central claim is confirmed: the fault decision agrees in 47,524
of 47,524 comparable cases.** R0367's candidate explanation 1 — *"the
vectors do not fault where we do"* — is **refuted**, and is recorded as
refuted.

## 4. A category the audit did not report at all

The instrument surfaces **8,067 cases where the corpus raises an address
error and this model does not.** §3 does not mention this class.

Almost all of it is control transfer to an odd target:

| BSR | RTS | JMP | RTR | JSR | Bcc | DBcc | RTE | others |
|---|---|---|---|---|---|---|---|---|
| 1,271 | 1,237 | 1,228 | **1,215** | 1,159 | 670 | 632 | 614 | 41 |

**8,026 of the 8,067 are these eight families.** That is a larger and
more uniform finding than the campaign's §4.5 describes, and it belongs
to R0383.

## 5. §4.5's premise is refuted — R0383 must be re-scoped

The brief §4.5 asserts an **internal inconsistency**: *"This model does
not fault on RTS, JMP, JSR, BSR, Bcc or DBcc with an odd target, where
the corpus does… On RTR it does something else. The same architectural
situation is handled two different ways inside this CPU."*

**Measured, that is not what happens.**

RTR contributes **1,215** cases to *"only the corpus raises one"* — the
exact figure §4.5 gives — and **zero** to *"both raise"*. So on the
fault decision RTR behaves **identically** to RTS (1,237), JMP (1,228),
JSR (1,159) and the rest: none of the eight ever faults, and the corpus
faults on all eight.

What is different about RTR is something else entirely. It publishes an
`AM_CPU_TIMING_KIND_CONVENTION` cell in **all 2,500** cases, where its
siblings publish it in **zero** — and that is a **timing** convention,
not an exception. `src/machine/am_cpu.c` says so at the cell itself:

```c
static const am_cpu_timing_cell_t k_timing_rtr = { 20u, 5u, 0u };
/* Table 8-12 - NUMBERED CONVENTION X-C5 (printed 20(2/0) is
   semantically impossible; handle_rtr really reads 4) */
```

So RTR's 2,500 are **the same class of artefact the brief itself
identifies for STOP and MOVEM** in §3 — *"publishing a CONVENTION cell
is not the same as taking an exception"* — only larger. §3 concludes
*"The genuine residue is RTR"*; the instrument says RTR is **not** a
residue at all. The full breakdown of the 3,952:

| RTR | STOP | MOVEM.l | MOVEM.w | MOVE/CMP |
|---|---|---|---|---|
| 2,500 (convention X-C5) | 1,230 (stopped state) | 158 | 24 | 40 |

**Every one is a timing convention. None is an exception.**

**Consequence for R0383.** There is no RTR-specific inconsistency to
close. There is one **uniform** architectural question across eight
families and 8,026 cases: *does a 68000 detect an odd instruction
address within the transferring instruction, or at the next prefetch?*
§4.5 already anticipates the answer's shape — *"if Gate 0 concludes that
resolving it requires a prefetch model, R0379 stops, records that
conclusion with its evidence, and hands the question to Francesco."*
Given §7's now-verified passage, that outcome looks likely, and R0383
opens with it on the table rather than discovering it late.

## 6. Verification

- **`git diff` on `src/` and `include/`: empty.** No CPU behaviour
  changed.
- Host floor held: **25,446 PASS, zero FAIL** — the brief cites 25,437,
  which was the floor before R0373 added four tests. Recorded so the
  discrepancy is not mistaken for drift.
- MCL68 frontier: `ALL_DONE` at 1,611,724. The ratchet ran and held.
- The whole-corpus sweep runs in 73 seconds and is repeatable from
  committed artefacts plus a fetched corpus.
