# R0451 — Gate 3 notes (2026-09-11)

**Model:** `gate-new-mechanism-implementation` subagent, Opus 5
(`claude-opus-5`), as Gate 0 decided (rule 13). No fallback observed.
**Authority:** ADR-0024 Amendment A1, RATIFIED 2026-09-11, revision 6;
`gate3_brief.md`. **Base:** `f41d1cd9` (origin/main when Gate 3 started).
**Branch:** local `release/r0451-iack-esync`, pushed as
`release/r0451-iack-esync-gate3` (see J1). Gate 4 is in `gate4_result.md`.

## 1. Order of work (tests first, Manifest §5.1/§5.5)

1. The header contract of `am_memory_iack_cycle` (the specification of the
   one new interface).
2. `tests/machine/test_iack_esync.c` (A1.5 items 1–11) and the live-suite
   revision (A1.2.6), registered in `CMakeLists.txt`.
3. **Red run, before any implementation** (Debug build):
   `test_iack_esync` did not link (`am_memory_iack_cycle` undefined);
   `test_machine_boundary_poll` failed **11 of 135** (exactly the eleven
   checks the Gate 0/2 scratch failed; `:503` and `:556` pass on any tree
   because they compare constants, which is why A1 named them);
   `test_cpu_timing_exposure` failed **1 of 86** (the kind check).
4. `am_memory_iack_cycle`'s body, then the call in `am_cpu.c`: all three
   suites green on the first run (99, 135, 86 checks). The output was read,
   not just the exit code: every derived value matches the rule (e.g.
   phase 1: 20 + 9 + 0 = 29; phase 0: 20 + 5 + 1 = 26).
5. `check_bus_discipline.sh`, then the annotations and stale sites.
6. `verify` green: 171 commands (main: 170).
7. Gate 4's mutation run found one test-authoring gap (M2), fixed in
   `522d50ff` — recorded in §5 and in `gate4_result.md`. `test_iack_esync`
   now has 100 checks.

Commits: `c7145584` (tests + memory entry point; the entry does not yet
call it, so red by design), `6cab8d90` (the CPU), `c09758e8` (the guard),
`4b42d1e7` (annotations and stale sites), `522d50ff` (the M2 fix and the
code-mutation harness), `44a03eff` (Gate 4 evidence, committed by the
session when Francesco suspended it), then these notes and Gate 4's result.

## 2. File by file

**`include/aminds/am_memory.h`**
- New declaration `am_memory_iack_cycle(am_memory_t *, uint8_t level)` and
  its contract, per A1.2.2: address `$FFFFF0 | level << 1` (bit 0 zero by
  representation, A1.2.1), class ESYNC fixed by VPA termination (F-IA7), no
  window resolution, no transfer; NULL → `INVALID_ARGUMENT`, uninitialized
  → `NOT_INITIALIZED`, level outside 1..7 → `INVALID_ARGUMENT` (never
  masked), all before time moves; bench no-op; bus failure returned
  unchanged; ADR-0024 A1 and C-IA1 named; one legitimate caller.
- Stale sites (Amends item 10): `:41` (the six accessors "ARE THE CPU'S
  BUS-CYCLE PATH"), `:331-332` (`am_memory_attach_bus`), `:458` (the
  six-accessor block) — each annotated with the seventh entry.

**`src/machine/am_memory.c`**
- `am_memory_iack_cycle`: validation, then ONE `bus_cycle(memory,
  0x00FFFFF0u | level << 1, 0, AM_BUS_WIDTH_WORD, AM_BUS_ACCESS_ESYNC)`. No
  scratch switch was shipped (`AM_R0451_COUNT`, `am_r0451_iack_place`,
  `g_r0451_iack_level`, the rev4 idle/PCL knobs: none present; verified by
  grep).
- Stale sites: the file header (`:11-37`, a paragraph appended: the seventh
  entry, and the acknowledge as a non-CIA ESYNC member reached outside the
  table) and the banner (`:935-940`: the third host error).

**`src/machine/am_cpu.c`**
- `am_cpu_request_autovector_interrupt`: the acknowledge is performed
  immediately before `am_cpu_raise_exception` (P0); on failure
  `*out_taken = 0`, status returned, no mask update, no publication.
  ADR-0012's invariant (nothing between the composed call's AM_OK check and
  the mask update) is untouched.
- The Interrupt cell `k_timing_interrupt_autovector_x_c7` (`{44, 5, 3}`,
  name kept, J3) is published `AM_CPU_TIMING_KIND_EXACT`.
- Rewritten per A1.2.3/A1.2.7: the X-C7 block (now "THE INTERRUPT CELL",
  X-C7 DISCHARGED, 40 + L, reads (3/3) against (5/3), the remainder the
  handler-prefetch pair), the vectors 24–31 comment (the mapping not
  extended, ADR-0014 D2) and the publication comment.

**`include/aminds/am_cpu.h`** — the `last_instruction_timing` contract
(EXACT, X-C7 discharged), the WHEN TAKEN list (a new step **1a**, J14),
step 6, NOT MODELED (the acknowledge moved to a "CLOSED BY R0451"
paragraph; a DTACK-terminated acknowledge noted as not an A500 case), and
Params.

**`tests/check_bus_discipline.sh`** — check (3)'s pattern learns
`am_memory_iack_cycle[[:space:]]*\(`; new check (7), shaped like check
(4): sweeps `src/machine/*.c` with comments stripped (fails loudly without
a stripper), excludes `am_memory.c` (defining TU) and `am_cpu.c` (the
legitimate call site), reports on its own result.

**`tests/machine/test_iack_esync.c`** (new, 100 checks) — A1.5 items 1–11,
one group each; see §3 for how its values are derived.

**`tests/machine/test_machine_boundary_poll.c`** (R0353's live suite,
still 135 checks) — the 13 assertions, the constants at `:96-115`, the 3
premise re-narrations and the narration hits the sweep file dispositions
(file header, the X-P16 block, `:411`, `:561`). Table in §6.

**`tests/machine/test_cpu_timing_exposure.c`** (R0326's live suite, still
86 checks) — the check at `:782` (now `:802`) asserts EXACT; the test is
renamed `test_the_interrupt_primitive_publishes_the_interrupt_cell_exact`;
its block comment gains a "REVISED AGAIN AT R0451" paragraph; the header's
H-6 mention (`:32`) is annotated (J15).

**`CMakeLists.txt`** — `test_iack_esync` (executable, ctest, `verify`,
DEPENDS); an R0451 note on the R0353 section comment; the R0353 echo label
drops "X-C7" (J11).

**ADRs** (in-place blockquote annotations, each dated 2026-09-11 and naming
"ADR-0024 A1 (R0451, ratified 2026-09-11)"):
- ADR-0024 D1 (ESYNC's membership) and Alternative (C) ("taken by A1").
  D5's Corrections block not re-edited.
- ADR-0013 D3 (event-accurate, re-grounded on C-IA1, HYP-VPA1, CC-11, with
  H-3 and H-7; "H-6 DISCHARGED" is not a claim of cycle accuracy).
- ADR-0015 D3 (the seventh entry), D10 (X-C7 DISCHARGED, 40 + L, H-6
  repaid, the number not reused), Consequences' accuracy line, Future
  Implications ("totals unaffected" no longer true of the entry).
- ADR-0016 D1 after U1 ("CPU space is not a window"; frozen rows
  untouched) and at the end of D2.
- ADR-0014 D2 and Consequences (the mapping not extended; EXACT).
- ADR-0012 `:388-392` (the machinery exists; the cycle is performed).
- ADR-0035 D4 (the refill list: "interrupt X-P16" corrected outright) and
  D5 `:155-160`, `:175-176` ("(4/3)" corrected to the shipped (2/3), then
  A1's (3/3)) — §28.3 set (b), approved.
- Not touched: the NOT AMENDED / UNAFFECTED hits of
  `evidence/verify/rev5_adr_hit_dispositions.txt`.

**Other stale sites (`blast_radius.md` §7)** — `am_machine.c` clause (ii)
comment (`:317-324`); `am_machine.h` clause (ii) and the R0353 interim
paragraph (`:252-253`, `:313-315`; the latter kept as written with a dated
parenthesis); `am_bus.h` ESYNC class doc ("and today nothing else") and the
H-6 trace mention; narration in `test_esync_access.c:47-49`,
`test_cpu_interrupt.c:28`, `test_machine_timed_bus.c:41`.

**Release folder** — `tests/host/mutate_bus_discipline.sh` (A1.5 item
13), `tests/host/mutate_iack_code.py` (Gate 4 code mutants), these notes,
`gate4_result.md`, `evidence/gate4/`.

## 3. How the new tests' expected values are derived

- `dur`: ADR-0024 D2's table written as a literal, `{5, 9, 8, 7, 6}` by
  `cck mod 5` (the `test_esync_access.c` precedent: an expected value
  computed with the implementation's own expression tests nothing).
- Slot wait: H-3's rule on the **anchor's hpos** = boundary hpos + dur on
  the current line (`am_timing_line_length`), never cck parity.
- Entry: `(22 − 2) + dur + slot` for an uncontended chip-vector entry that
  does not cross a line end (a premise asserted in item 1).
- Items 8/9 derive the tap instant (first multiple of 64 after the
  boundary; the anchor 320 = 5 × 64) and item 8 the stop instant `tap + 1`
  from ADR-0015 D4's per-CCK order (clock, then participant).

## 4. Judgement calls

- **J1 — the branch.** `release/r0451-iack-esync` already existed locally
  and on origin at the Gate 0 commit `1c9324fe`, which is patch-identical to
  `fb2f4d26` on main. I reset the local branch to `origin/main`
  (`f41d1cd9`), as the brief asks, losing nothing. I never pushed or
  force-pushed that name; the session pushed my work as
  `release/r0451-iack-esync-gate3` because the remote name is a stale
  Gate 0 branch.
- **J2 — validation order**: NULL, then initialization, then the level —
  the brief's order and `am_memory_load_rom`'s shape (the Gate 0 scratch
  checked the level first). Pinned by test 7 (mutant M9).
- **J3 — names kept.** `k_timing_interrupt_autovector_x_c7` and the suite's
  `X_C7_*` macros keep their names: they name the cell R0353 attached, the
  number X-C7 is not reused, and renaming would churn every line the name
  sweep found. Their comments state the discharge.
- **J4 — `ENTRY_GRANTED_CCK` means the NOMINAL granted time** (6 × 2 = 12),
  as A1.2.6 reads `:503` ("six cycles, 12 CCK, remainder 10"). The REAL bus
  time at `:500` is `a1_entry_real_bus_cck` = 12 + (dur − 2) + slot.
- **J5 — chaining without new checks.** `:740` and `:786` derive from the
  boundary read off the machine before the step (an input); `:765` and
  `:796` chain from those through the test's own steps (three NOPs; the
  handler's MOVE #imm,SR) and assert `before == chain` as a conjunct inside
  the existing CHECK, so R0353's suite keeps its 135 checks. A
  `NOP_STEP_CCK` constant (2, Table 8-12's 4(1/0)) was added for it.
- **J6 — hpos of a chained boundary** = cck mod 227: in the first field
  after a reset cck and hpos both count from 0 and every PAL line is 227
  CCK. Stated as a premise; every chain point lies in line 0.
- **J7 — two spellings of dur, on purpose.** The new suite uses D2's
  literal table; the revised suite uses the brief's formula
  `5 + ((5 − cck % 5) % 5)`, as instructed.
- **J8 — fault injection.** Items 8 and 9 need a participant failure at a
  chosen colour clock. The audio sink's tap (ADR-0046 D2, every cck ≡ 0
  mod 64, after that clock's chipset tick) marks the chipset uninitialized
  from a test callback, so the next colour clock's chipset tick fails.
  Item 6 sets `memory.bus = NULL` for the duration of the calls and
  restores it. Both are bench-only manipulations, disclosed in the file;
  `test_machine_timed_bus.c`'s Part C is the precedent.
- **J9 — item 13 lives outside `verify`**, as a committed harness in the
  release's `tests/host/`: A1.5 item 13 specifies "a mutation run on a
  scratch copy", and putting it in `verify` would add a command that writes
  to TMPDIR on every run. `mutate_iack_code.py` (ten code mutants) goes
  beyond the brief's single required mutation (M1); also outside `verify`.
- **J10 — check (7) has no "licensed caller present" confirmation**
  (checks (5)/(6) have one): the brief says "shaped like check (4)", and
  the tests already fail if the call disappears (M1).
- **J11 — labels.** The R0353 `verify` echo label becomes "…STOP, the
  interrupt entry"; the section heading comment and the test file's banner
  stay R0353's title (the sweep file's disposition).
- **J12 — not edited, deliberately:** `HISTORICAL_BOOT_MILESTONE_STATE.md`'s
  H-6 row (Gate 5's register), `docs/roadmap_v1_4_covering_note.md` and
  `research/Historical_Boot_Readiness/findings.md` (dated historical
  records), frozen release folders, closed state files, and every other
  "§11.2" hit (the housekeeping register row, A1.4).
- **J13 — pre-existing stale text observed, NOT edited** (not A1's
  effect; editing it here would bundle a change A1 did not ratify):
  `include/aminds/am_memory.h:61` still says the CIA pages are
  UNCONDITIONED "until the E clock exists" — false since R0408 — and
  ADR-0016 D2 (`:185`) carries the same sentence (ADR-0024 amended D1 and
  D3, not that line). Proposed for the live register, owner housekeeping.
- **J14 — step "1a"** in `am_cpu.h`'s WHEN TAKEN list rather than a
  renumbering: the text below cites "steps 5-7" and "step 5 above".
- **J15 — `test_cpu_timing_exposure.c:32`** (header, "(H-6)") annotated:
  it is one of the ten narration hits `blast_radius.md` §7 lists for that
  file.
- **J16 — the Kickstart and guest base** was built from a `git archive` of
  `f41d1cd9` (tmpfs space), not a worktree. Main moved to `0dac52cd`
  during Gate 4 with documentation only (R0454's research), so the code at
  the release's actual merge base is `f41d1cd9`'s. (Main has moved again
  since, per the session — R0455, release-folder documents only — and is
  not merged here.)

## 5. Test-authoring defects found and fixed (recorded, not silently corrected)

1. **Before the first build**, two informative messages in
   `test_iack_esync.c` (items 1 and 2) computed the anchor's parity from
   **cck**, the very thing the file's header forbids. Message text only
   (the conditions used hpos), fixed before the first run.
2. **The first run of `mutate_iack_code.py`** did not build
   `test_cpu_timing_exposure` (it is a `MEMFAULT_SUITES` member and needs
   the `--wrap` harness). Harness bug, fixed; no suite affected.
3. **Mutant M2 survived** (the acknowledge's status ignored): test 8's
   injected failure is sticky, so the vector read re-raised it one colour
   clock later with every observable test 8 checked unchanged — the test
   bounded the instant instead of pinning it. Test 8(a) now asserts
   `cck == tap + 1` (`522d50ff`). All ten mutants are killed afterwards.

## 6. The 14 + 3 suite edits and their rule derivations

`test_machine_boundary_poll.c` unless stated. "Base line" is A1.2.6's; all
boundaries lie in line 0, so hpos = cck. dur = 5 + ((5 − cck % 5) % 5);
slot = 1 iff the anchor's hpos is odd; entry = 20 + dur + slot.

| # | base line → now | kind | derivation inside the test | value |
|---|---|---|---|---|
| 1 | `:464` → `:572` | kind | EXACT (A1.2.3) | EXACT |
| 2 | `:471` → `:580` | value | `a1_entry_cck(28, 28)`: dur 7, anchor 35 odd | 20 + 7 + 1 = 28 |
| 3 | `:495` → `:610` | value | `ENTRY_GRANTED_WORD_CYCLES` = ack 1 + vector 2 + pushes 3 | 6 (was 5) |
| 4 | `:500` → `:616` | value | `a1_entry_real_bus_cck(28, 28)` = 12 + (7 − 2) + 1 | 18 (was 10) |
| 5 | `:503` → `:621` | constant | `22 − ENTRY_GRANTED_CCK (12) == ENTRY_REMAINDER_CCK (10)`, nominal 2 CCK per granted cycle | 12 + 10 (was 10 + 12) |
| 6 | `:551` → `:675` | value | `ENTRY_REAL_READS (3) + ENTRY_REAL_WRITES (3)` | 6 (reads 2 → 3) |
| 7 | `:556` → `:681` | constant | `r == ENTRY_REAL_READS + 2u` (the handler-prefetch pair) | 5 = 3 + 2 (was + 3u) |
| 8 | `:689` → `:826` | value | `a1_entry_cck(23, 23)`: dur 7, anchor 30 even; no denial (ESYNC takes no slot) | 27 (was 22 + 1) |
| 9 | `:694` → `:833` | kind | EXACT | EXACT |
| 10 | `:740` → `:891` | value | `chain = 20 + a1_entry_cck(20, 20)`: dur 5, anchor 25 odd | 26 → cck 46 |
| 11 | `:765` → `:920` | value, chained | `chain = 46 + 3 × NOP_STEP_CCK = 52` asserted `== before`; `a1_entry_cck(52, a1_hpos_of(52))`: dur 8, anchor 60 even | 28 (boundary 48 → 52) |
| 12 | `:786` → `:948` | value | `chain = 28 + a1_entry_cck(28, 28)` | 28 → cck 56 |
| 13 | `:796` → `:960` | value, chained | `chain = 56 + MOVE_TO_SR_STEP_CCK (8) = 64` asserted `== before`; `a1_entry_cck(64, a1_hpos_of(64))`: dur 6, anchor 70 even | 26 (boundary 58 → 64) |
| 14 | `test_cpu_timing_exposure.c:782` → `:802` | kind | `timing_is(..., KIND_EXACT, 44, 5, 3)`; test renamed | EXACT |
| P1 | `:444` → `:548` | premise | condition unchanged (boundary hpos even); narration: the anchor, not the boundary, decides the vector read's parity CCK | — |
| P2 | `:677` (+ `:662-676`) → `:812` (+ block above) | premise | condition unchanged (one halted step leaves an odd boundary); narration: the first cycle is the ESYNC acknowledge, which never contends | — |
| P3 | `:702` (+ `:699-701`) → `:847` (+ comment above) | premise | condition unchanged (even boundary after the entry); narration: an uncontended chip-vector entry that does not cross a line ends on an even hpos from either anchor parity | — |

The constants at `:96-115` (now `:111-217`, with the rule helpers
`a1_iack_dur`, `a1_slot_wait`, `a1_entry_cck`, `a1_entry_real_bus_cck`,
`a1_hpos_of`) and the narration hits (header, the X-P16 block, `:411`,
`:561` → `:690`) are revised with them. `:553` (three writes) is unchanged.
