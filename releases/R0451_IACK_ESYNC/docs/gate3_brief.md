# R0451 — Gate 3 brief (2026-09-11)

**Model:** `gate-new-mechanism-implementation` (Opus), as decided at Gate 0
(rule 13: a new bus-cycle kind on the timed bus path, and a ratified
convention overturned).

**Authority:** ADR-0024 Amendment A1, RATIFIED 2026-09-11, revision 6. It is
binding in full: the Amends list, A1.2.1–A1.2.8, A1.4, A1.5 and A1.6.
Francesco ratified all five A1.6 decisions:
- the amendment;
- the live-suite revision (14 assertions and 3 premise re-narrations);
- X-C7 EXACT;
- C-IA1 = P0;
- the §28.3 minor corrections (a) and (b).

The release document is `../R0451_IACK_ESYNC.md`. The measured evidence is in
`blast_radius.md`, `evidence/` and the sweep files named below.

**Host-only.** Gates 3–5 are host-only: there is no target-visible effect
(`blast_radius.md` §6). The Kickstart ROM is read in place from
`/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`. It is never
copied into any tree, and no ROM bytes or instruction words are written to
any file.

## Branch

Create `release/r0451-iack-esync` from current `origin/main` in a fresh
worktree at an ABSOLUTE path:

```
git worktree add -b release/r0451-iack-esync /tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/wt-r0451 origin/main
```

- Never use `/home/francesco/projects/Aminds`, which is on another branch.
- Commit with explicit paths, ending each message with the trailer
  `Co-Authored-By: Claude Opus 5 <noreply@anthropic.com>`.
- Push the branch. Do not merge.

## The work

1. **`am_memory_iack_cycle(memory, level)`** in `include/aminds/am_memory.h`
   and `src/machine/am_memory.c`, contract per A1.2.2. It issues ONE timed
   word cycle through the same internal path the accessors use (the
   scratch's `bus_cycle`), with:
   - address `0x00FFFFF0 | level << 1`;
   - class `AM_BUS_ACCESS_ESYNC`;
   - no window resolution and no storage transfer.

   Before time moves, it rejects:
   - a NULL memory, with `AM_ERROR_INVALID_ARGUMENT`;
   - an uninitialised memory, with `AM_ERROR_NOT_INITIALIZED`;
   - a level outside 1..7, with `AM_ERROR_INVALID_ARGUMENT` (never masked).

   It is a no-op returning `AM_OK` with no bus attached. A bus failure is
   returned unchanged. The header contract names ADR-0024 A1 and the class
   reason (VPA termination, F-IA7). The scratch
   (`evidence/scratch_iack_rev2.diff`) is a sketch only: ship NONE of its
   scratch switches (`AM_R0451_COUNT`, `am_r0451_iack_place`,
   `g_r0451_iack_level`, the idle and PCL knobs of `scratch_iack_rev4_pair.diff`).
2. **`src/machine/am_cpu.c`.**
   - `am_cpu_request_autovector_interrupt` performs the acknowledge
     immediately before `am_cpu_raise_exception` (P0). On an acknowledge
     failure it sets `*out_taken = 0` and returns the status, with no mask
     update and no publication (ADR-0012's invariant untouched).
   - The Interrupt cell `k_timing_interrupt_autovector_x_c7` (rename it if
     you wish; the values stay `{44, 5, 3}`) is published
     `AM_CPU_TIMING_KIND_EXACT`.
   - The X-C7 comment block (`:1419-1443`), the vectors-24–31 comment
     (`:1721`) and the publication comment are rewritten per A1.2.3 and
     A1.2.7: X-C7 DISCHARGED; the reads are 3/3 against (5/3); the
     remainder is the handler-prefetch pair.
3. **`tests/check_bus_discipline.sh`** (A1.2.2):
   - check (3)'s pattern learns `am_memory_iack_cycle`;
   - a new confinement check, shaped like check (4), sweeps
     `src/machine/*.c` with comments stripped (same stripper, fail loudly)
     and fails on any call outside `am_cpu.c`, excluding `am_memory.c`, the
     defining translation unit.

   Prove both by mutation on a scratch copy (A1.5 item 13).
4. **The live-suite revision** (A1.2.6). The disposition of every CHECK is
   in `evidence/verify/rev3_suite_entry_sweep.txt`.
   - `tests/machine/test_machine_boundary_poll.c`: the 13 assertions (:464,
     :471, :495, :500, :503, :551, :556, :689, :694, :740, :765, :786, :796),
     the constants at :96–115, the 3 premise re-narrations (:444; :677 with
     the block comment :662-676; :702 with :699-701), and the narration hits
     the sweep file dispositions (file header, X-P16 block, :411, :561).
   - `tests/machine/test_cpu_timing_exposure.c`: the X-C7 publication check
     (:782 in the test at :756) asserts EXACT, and its narration and the
     test's name are revised.
   - **Derive expected values from the rule inside the test, never from
     observed output:**
     - `dur = 5 + ((5 - cck % 5) % 5)` at the acknowledge's start;
     - the slot-parity CCK from the anchor's `hpos` parity, as
       `cpu_slot_is_eligible` decides (not from `cck` parity);
     - `20 + dur + slot wait` for the entry;
     - :765 and :796 chained through the earlier entries of their test.
   - The kind checks assert EXACT. Keep each assertion's intent, and name
     ADR-0024 A1 where a value changes.
5. **New purpose-built tests: A1.5 items 1–13, every one.** Put them in a
   new `tests/machine/test_iack_esync.c` (or extend `test_esync_access.c` if
   that reads better), registered in `CMakeLists.txt` and in `verify`.
   Item 14 is Gate 4's.
6. **In-place annotations**, dated 2026-09-11, each naming "ADR-0024 A1
   (R0451, ratified 2026-09-11)". The content is given per item in the
   Amends list:
   - ADR-0024 D1 and Alternative (C);
   - ADR-0013 D3;
   - ADR-0015 D3, D10, Consequences' accuracy line and Future Implications;
   - ADR-0016 D1 U1 and D2 (the one-line extension "CPU space is not a
     window"; the frozen rows untouched);
   - ADR-0014 D2 and Consequences;
   - ADR-0012 `:388-392`;
   - ADR-0035 D4 `:134-139` and D5 `:155-160`, `:175-176`. The §28.3 set
     (b) is APPROVED, so these annotations correct "(4/3)" and the refill
     list outright.

   ADR-0024 D5's Corrections block is already in place; do not re-edit it.
   Do not touch the ADR-0022/0023/0013/0015 hits that
   `evidence/verify/rev5_adr_hit_dispositions.txt` marks NOT AMENDED or
   UNAFFECTED.
7. **Stale code and contract sites:**
   - Amends item 10 (`am_memory.c:11-37`, `:935-940`; `am_machine.c:317-319`;
     `am_memory.h:41`, `:331-332`, `:458`);
   - the rows of `blast_radius.md` §7 (`am_cpu.h` and `am_machine.h`
     contracts; `am_bus.h`'s H-6 mention and ESYNC class doc; the narration
     in `test_esync_access.c:47-49`, `test_cpu_interrupt.c`,
     `test_machine_timed_bus.c`; `CMakeLists.txt`'s R0353 comment and
     label).

   Do NOT edit frozen release folders, closed state files, or the other
   files' "§11.2" hits: those stay for housekeeping (register row).
8. **Notes.** Write `docs/gate3_notes.md`: what was done, file by file;
   every judgement call; and a table mapping each of the 14 + 3 suite edits
   to its rule derivation.

## Gate 4 (`docs/gate4_result.md`)

- Host `verify` green, stating the command count against main's 170.
- The mutation runs of A1.5 item 13. In addition: removing the acknowledge
  call makes the new tests and the revised suite fail.
- **A1.5 item 14.** Build `evidence/kickstart/ks_iack_rev2.c` against main
  (the merge base) and against the branch (Release builds), and run 1000
  PAL frames each.
  - PASS: the hand frame (display enable) equals the base's (394), and the
    frame hash at 400/700/1000 equals the base's (`8cb947e0…`).
  - Any difference in those three hashes or in the hand frame sends the
    release back to Gate 1. Stop and report.
  - Report the entry histogram and the first bitplane-DMA switch-off
    frame. The expected P0 figures are in A1.4: 1,066 entries,
    uncontended mean 27.63, switch-off 326. Record any movement with the
    date and base.
- **Wall time of the three frozen guests** (`rulez68k`, `busy68k`,
  `busyreal68k`; `am68k_timed_check`, Release), base against branch,
  alternating runs. They take zero interrupts, so the expectation is no
  change. Label the figures as measurements.
- `execution68k` if the m68k cross toolchain is present.

Stop after Gate 4 and report. Gate 5 (merge, the ADR's clean text with
history moved to `docs/adr_history.md`, the register) is the session's.
