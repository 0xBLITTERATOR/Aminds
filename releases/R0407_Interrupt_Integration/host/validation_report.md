# R0407 host validation

Gate 3 (Acceptance Test Definition + Implementation), run on Opus via
`gate-new-mechanism-implementation` per the Gate Model Policy's rule 13
— the escalation ADR-0023's own header records, decided at Gate 0 and
expressly re-confirmed by the Gate 2 re-attempt (whose F-1 demonstrated
the `external_ipl` migration is subtler than it reads: 31 broken
assertions under revision 1's shape, 1 under revision 2's).

**Host-Side Automated Validation only.** Bare-Metal Target Validation
was NOT performed, NOT simulated, and is NOT claimed anywhere in this
release. See §6 for what it will eventually need to cover.

Acceptance tests were written **before** the implementation existed
(Manifest §5.1/§5.5): `tests/machine/test_machine_interrupts.c` was
authored in full against `../specs/interrupt_backbone_implementation.md`
§S-5 and the frozen design's §7 and committed to disk before the first
line of `am_chipset_custom_read`/`_write` was written. It did not
compile until the implementation caught up with it, which is the point.

---

## 1. Build and verify

```
cmake --build build --target verify      ->  exit 0
```

| | before R0407 | after R0407 | delta |
|---|---|---|---|
| `verify` `[PASS]` lines | **25,728** | **25,859** | **+131** |
| `verify` `[FAIL]` lines | 0 | **0** | 0 |
| suites reporting a failure | none | **none** | — |

The "before" figure is **measured, not inherited**: the pristine tree
was run through the same `verify` target before any edit and gave
25,728 / 0, which happens to agree with R0406's own report.

The delta decomposes exactly, with nothing unaccounted for:

| source | checks |
|---|---|
| `test_machine_interrupts` (new) | +131 |
| every other suite | **0** |
| **total** | **+131** |

25,859 − 131 = 25,728. **No pre-existing suite changed its check
count.** A message-level diff of the two full logs shows the only
non-new lines that differ are five reworded `[PASS]` messages in
`test_machine_boundary_poll.c` (§3), each a one-for-one replacement.

**The frozen R0405 chip core is untouched.** `include/aminds/am_cia.h`,
`src/machine/am_cia.c` and `tests/machine/test_cia_core.c` do not
appear in this release's diff (`git status --porcelain` on those three
paths is empty), and the standalone check is unchanged:

```
gcc -std=c17 -Wall -Wextra -Werror -I include \
    src/machine/am_cia.c tests/machine/test_cia_core.c -o /tmp/r0407_core
/tmp/r0407_core   ->  ALL TESTS PASSED, 88 [PASS] / 0 [FAIL], exit 0
```

**88/88**, the corrected figure R0406's report established (R0405's
"89/89" counted the trailing banner). Unchanged by this release.

Release-mode compilation was checked separately for every changed
translation unit and the new suite (`-O2 -Wall -Wextra -Werror
-Wframe-larger-than=4500000`): all ten clean. R0364 exists because a
warning that appeared only in Release went unnoticed while `verify` —
a Debug build — stayed green.

No performance bench this release, per the same reasoning R0406 gave:
the per-CCK delta bench is named for the E-sync release, when the
tick's cost profile is final. What R0407 adds to the per-CCK path is
two comparisons and two stores in the common (quiet) case; the
fourteen-iteration derivation scan runs only on a colour clock where a
line actually changed.

## 2. What changed, one line each

Implementation (S-1 … S-3):

- `include/aminds/am_chipset.h` — S-1. Four register selects, five bit
  names, the two stored-width masks; `intena`/`intreq` and
  `irq_prev_a`/`irq_prev_b` as scalars; `ipl`'s R0353 contract
  **rewritten in place** to the derived-Paula meaning; the two entry
  points declared.
- `src/machine/am_chipset.c` — S-1. F-II5's bit→level table,
  `derive_ipl`, `am_chipset_custom_read`/`_write`, the tick's edge
  sampling, and reset's explicit zeroing of the four new fields.
- `include/aminds/am_memory.h` — S-2 (documentation only). The chipset
  pointer and `am_memory_attach_chipset` now describe the four claimed
  custom addresses; the overlay block's "by resetting both CIAs"
  sentence corrected to the one chipset entry point.
- `src/machine/am_memory.c` — S-2. `custom_reg_for_cycle` (the decode,
  carrying the three-clause resolution invariant), clause (1) in
  `path_word_read`/`path_word_write`, clause (2) in
  `timed_byte_read`/`timed_byte_write`, and R0406's superseded
  "the ONE byte-level resolution" sentence corrected at its site.
- `include/aminds/am_bus.h` — S-3. `external_ipl` beside `prev_ipl`,
  with rkm_0305's provenance, CC-9's rule and both disclosed
  consequences recorded at the field.
- `src/machine/am_bus.c` — S-3. `am_bus_reset` clears it (init's memset
  already does).
- `src/machine/am_machine.c` — S-3. The poll's CC-9 composition at the
  read point; the level-7 edge rule now operating on the composed
  value; the `reset_line` clause's two `am_cia_reset` calls replaced by
  one `am_chipset_reset`; ADR-0023 D7's F-19 debt-check recorded at the
  poll's own exception-priority note.

Tests and build (S-4 … S-6):

- `tests/machine/test_machine_boundary_poll.c` — S-4. The migration
  (§3).
- `tests/machine/test_machine_cia.c`, `test_timing_master_clock.c`,
  `test_machine_timed_bus.c`, `test_machine_skeleton.c` — S-4. Four
  more `machine_state_equal` helpers learn `external_ipl` (five in
  total with the boundary-poll one).
- `tests/machine/test_machine_interrupts.c` — S-5, new, 131 checks.
- `CMakeLists.txt` — S-6. Target, `add_test`, `verify` command, and the
  Debug-only suite list.

**Zero diffs outside the files the specification names.**
`am_memory.h` is the "+ header if a comment needs it" S-2 allows.

## 3. The migration, with site counts

| what | count |
|---|---|
| `m.chipset.ipl = N` → `m.bus.external_ipl = N` | **15** (12 on `m`, 4 on `a`/`b` — 16 assignment lines including the doc comment's example, which is not a site) |
| `machine_state_equal` helpers gaining `external_ipl` | **5** |
| assertions reworded from a field read to accessor + composition | **1** (the reviewer's line ~880) |
| assertions given a real assertion so they do not go vacuous | **1** (NF-9, the reset check) |
| `[PASS]` messages reworded because they had become false | **5** |
| check-count change in that file | **0** |

The 15 drive sites are a **rename, not a rewrite**: every one of them
means "present a level to the poll and observe what it does", and that
is exactly what `bus.external_ipl` now means. Nothing about the level-7
edge suite's semantics moved — level 7 through the connector alone is
still level 7.

The two assertions that could not survive a rename:

1. **The field read (design §6, the reviewer's line 880).** It asserted
   `m.chipset.ipl == 6u` after driving the level. With the drive on the
   bus, Paula presents 0 and the assertion would simply have been
   wrong. Reworded to the accessor plus CC-9's composition —
   `am_chipset_ipl(...) == AM_OK && (level | m.bus.external_ipl) == 6` —
   which is what the poll itself computes.
2. **The reset check (NF-9).** `m.chipset.ipl == 0u` after
   `am_machine_reset` would have stayed *true* and become *vacuous*:
   the field was never non-zero. It now asserts `m.bus.external_ipl ==
   0u` as well — the field the test actually drove — which is ADR-0023
   D4's own decision that `am_bus_reset` clears the connector's drive.
   This is the exact failure mode a migration produces when assertions
   are renamed without being re-read, and the check now says so.

Five messages were reworded because they had become false statements
printed on every run — "the placeholder Paula will one day drive", "no
source drives ipl until the interrupt-integration release", the
file-header paragraph describing `am_chipset_ipl` as test-driven
interface state, the equality helper's field list, and the "NOT covered
here" scope note. Rewording a message changes no count; leaving a test
to print something untrue would have been the R0406 precedent's
`..._reasserts_the_overlay` problem again.

## 4. The project's own documentation conventions, applied honestly

Several of these conventions come from CPU *instruction* releases and
do not have a subject here. They are answered rather than skipped,
because "not applicable" is itself information.

- **MASK/MATCH derivation — N/A, and its analogue shown.** R0407 adds
  no opcode row, so there is no MASK/MATCH pair. The analogous derived
  artefact is the **address decode**, and it is shown explicitly at
  `custom_reg_for_cycle`: the four claimed addresses are matched on
  `masked & 0x00FFFFFE` (the containing word, so an odd byte resolves
  to its register's low lane), with `is_write` as a second key so each
  address responds in its documented direction only. The word
  accessors additionally require `(address & 1u) == 0u` before
  consulting clause (1) — A0 is not masked away silently.
- **CCR formula — N/A; the analogous formula stated, with its origin.**
  No CPU flag is written by this release. The formula this release
  *does* introduce is the level derivation, stated in one place:

  ```
  INTEN clear                      -> ipl = 0
  otherwise, pending = intreq & intena & $3FFF
             ipl = max over set bits of F-II5's bit->level map
  ```

  **Origin: newly derived, and labelled an INFERENCE** (ADR-0023 D3;
  revision 1 wrongly called it a transcription). The *gate* is
  transcribed — rkm_030A's "INTENAR and INTREQR registers values AND'ed
  together" and F-II3's master enable. The word **highest** is inferred
  from rkm_0303 (three lines encode one level) and rkm_0304 (nesting
  only upward, which requires the lower request to stay latched).
- **A reused idiom, named — the point of looking for precedent.**
  F-II2's SET/CLR write protocol is *structurally identical* to the
  8520 ICR's, already implemented at `am_cia.c`'s `AM_CIA_REG_ICR`
  case: bit 7 there, bit 15 here; 1-bits set or cleared, 0-bits
  untouched. The chipset's implementation is the same three lines with
  a different mask. Likewise the decode-here/behave-there split is
  R0406's `am_cia_read`/`am_cia_write` precedent applied unchanged, and
  the byte-lane rule is ADR-0022 D3's own model rather than a new
  convention. What is genuinely new is the word-level resolution
  clause, the edge detector, and the two-driver composition.
- **Fallible-operation counts, per changed path.**
  - `am_chipset_custom_read`: **0** on the real-work path. Three
    argument rejections (NULL chipset, NULL out, uninitialized) plus
    one routing rejection (a write-direction select).
  - `am_chipset_custom_write`: **0** on the real-work path. Two
    argument rejections plus one routing rejection. The SET/CLR
    arithmetic and `derive_ipl` cannot fail.
  - `am_chipset_tick`: **unchanged at 0** on the real-work path. The
    new edge-sampling step calls nothing — it is arithmetic on the
    struct's own fields — so ADR-0022's tick-infallibility rule is
    honoured by construction, not by argument.
  - `am_chipset_reset`: **2** (`am_cia_reset` twice), unchanged; the
    four new zeroings are infallible stores.
  - `am_memory` timed path: **4 new discarded statuses**
    (`am_chipset_custom_read` in `timed_byte_read` and
    `path_word_read`; `am_chipset_custom_write` in `path_word_write`;
    and the direction-matched early return in `timed_byte_write`, which
    calls nothing). Each carries its structural argument in the code;
    the fallback in every case is the window's own `$0000`/`$00`
    placeholder, so no invented datum can reach the program.
  - `am_machine_step`'s `reset_line` clause: **3 → 2**. It called
    `am_cia_reset` twice plus `am_memory_set_overlay`; it now calls
    `am_chipset_reset` once plus `am_memory_set_overlay`. The two
    failure *exits* are unchanged. (The two CIA resets moved behind the
    chipset boundary; they did not disappear.)
- **A7 aliasing — N/A.** This release introduces no addressing mode and
  no register-field decode; nothing in it can name A7.
- **PC advancement — unchanged, and stated.** No instruction's PC
  behaviour is touched. The interrupt *entry* is ADR-0012's, verbatim
  and untouched (F-II6 confirms the autovector range $064–$07C), and
  the acceptance suite re-asserts the pushed frame's PC as the address
  of the instruction that would have executed. The four register
  addresses are ordinary bus targets: a word access advances PC by the
  instruction's own operand size, decided entirely inside the CPU.
- **Check counts — stated.** New suite **131**; migrated suite
  **unchanged**; frozen chip core **88**; whole `verify` **25,859**.

## 5. Deviations and findings (rule 14 — disclosed, not silent)

1. **A test-authoring bug of mine, found by the first run and recorded
   rather than quietly corrected.** Group 8's liveness guard — the
   assertion that the determinism run had actually exercised the
   backbone rather than idling past it — sampled `intreq`,
   `cia_a.icr_data` and `irq_prev_a` **at the end of the loop**. It
   failed. Diagnosis (probe under `scratchpad/`, not committed): the
   run was healthy — two autovector entries taken, `intreq` = `$000C`
   and `ipl` = 2 held for 41 consecutive steps — and the test's own
   `i == 40` cleanup then zeroed every field the end-state check was
   reading, 159 steps before it ran. The guard was right to exist and
   wrong in where it looked. Fixed by observing **during** the loop
   (`backbone_was_live`, plus `entries_seen >= 2`), and the reason is
   written into the test beside the fix. Nothing about the
   implementation changed.
2. **The same run wandered into unseeded chip RAM, and that is now
   prevented.** Free-running, the CPU walked past the seeded handlers
   and spent its last ~100 steps executing `$0000` words. Deterministic
   (both machines stayed state-equal) but meaningless, and it would
   have made a suite about *interrupts* silently depend on how illegal
   opcodes behave. `pc` is now pinned to a known NOP each iteration —
   R0406's own idiom in `test_machine_cia.c`. Disclosed because it is a
   test-design change made during Gate 3, not something the
   specification asked for.
3. **`am_memory.h` was edited, which S-2 permits conditionally.** Three
   comment blocks had become false: the chipset pointer's "routes its
   two CIA windows", `am_memory_attach_chipset`'s decode description,
   and the overlay block's "the machine consumes by resetting both
   CIAs". No declaration or type in that header changed.
4. **Two stale counts corrected in place.** `am_chipset.h` and
   `am_chipset.c` both said "four test files already memcmp
   `am_chipset_t`"; it has been five since R0406 added
   `test_machine_cia.c`, which ADR-0023's own Consequences flags as
   "already stale". Corrected where R0407 relies on that same memcmp to
   cover Paula's two registers.
5. **R0406's shipped invariant sentence was corrected, not left
   standing.** `am_memory_read8`'s comment read "the ONE byte-level
   resolution the whole timed path shares (ADR-0022 D3)". ADR-0023 D2
   supersedes it deliberately and says so; leaving the sentence would
   have left the codebase asserting something its own architecture
   contradicts. The old wording is quoted inside the correction so the
   trail is readable.
6. **The chipset entry points reject wrong-direction selects; the
   specification did not say so explicitly.** S-2 assigns direction
   handling to the memory decode (mismatch → placeholder), and it does.
   The chipset additionally refuses a read of a write-only select and
   vice versa, following `am_cia_read`'s stated contract for an
   out-of-range register select ("the CALLER's routing defect … is
   rejected, never masked"). This is unreachable from the memory decode
   by construction; it is asserted directly in group 9.
7. **CC-7 is stated as an early return even though it is
   observationally free.** A byte write to a claimed custom register
   would already be swallowed by the DEVICE placeholder downstream. The
   clause exists so a numbered convention is a decision a reader can
   find rather than an accident of what happens to be downstream
   (§7.2). Same for the read-only pair, which reaches the same silence
   by direction mismatch — both reasons written at the site.
8. **The three older equality helpers now compare `external_ipl` but
   still not `prev_ipl`.** `test_timing_master_clock.c`,
   `test_machine_timed_bus.c` and `test_machine_skeleton.c` predate
   R0353 and never learned `prev_ipl`. S-4 says "add `external_ipl` to
   each", and that is exactly what was done — the pre-existing
   `prev_ipl` gap is neither widened nor fixed here (§6.5). It is
   harmless today (none of those three suites presents an interrupt
   level, so `prev_ipl` is 0 throughout) and is recorded so it is a
   known gap rather than a discovered one.
9. **No oracle covers any of this**, disclosed per R0402 S-6's
   precedent: the SingleStepTests corpus and MCL68 are CPU-only and
   never touch `$DFF000`. The MC68000-side half — mask gating,
   autovector entry, the pushed frame — *is* oracle-covered from
   R0353/ADR-0012 and does not move in this release.
10. **ADR-0023 was ratified by Francesco in writing during this Gate**
    (commit `036c3d6`, 2026-08-27), with I-4's open edge/level question
    and CC-9's NMI-synthesis consequence explained at hand-over.
    Recorded here because the ADR header this Gate opened against said
    "Accepted subject to ratification"; nothing implemented changed as
    a result, and both interpretations keep their discharge triggers.

## 6. Target Validation — named, not performed

**Bare-Metal Target Validation on physical Raspberry Pi 4 hardware is
performed by Francesco alone.** Nothing below was executed, simulated,
or approximated by this Gate. This section exists so the eventual step
has a written scope instead of being improvised.

What R0407 will eventually need from it, and why each item cannot be
settled on the host:

1. **The per-CCK cost of the new tick step on the real target.** Two
   comparisons and two stores per colour clock, plus a fourteen-
   iteration scan on change. On the host this is unmeasurable noise; on
   an ARM64 bare-metal build it is a per-CCK cost inside the machine's
   hottest loop, and the honest figure is a target figure. The natural
   moment is the E-sync release's own bench, when the tick's cost
   profile is final (this release deliberately runs no bench — §1).
2. **Structure-layout confirmation for `am_chipset_t` and `am_bus_t`.**
   Six new scalar fields join a struct whose cross-instance `memcmp` is
   the project's determinism check. That check's validity depends on
   padding being zero, which `am_chipset_init`'s whole-struct `memset`
   guarantees on any conforming implementation — but the *target*
   toolchain's actual layout and alignment is a target fact.
3. **Determinism of the full chain on the target**, i.e. the target-side
   analogue of group 8: two machines, the same CIA-driven interrupt
   sequence, state-identical afterwards. Host determinism does not
   imply target determinism when a different compiler and a different
   ABI are involved.
4. **No new HAL surface to validate.** R0407 adds no hardware
   interaction, no timer, no interrupt controller usage, and no
   allocation — `check_no_dynamic_allocation.sh` passes unchanged. The
   validation above is therefore about *cost and layout*, not about new
   platform behaviour.

What target validation **cannot** settle, and must not be asked to:
interpretation **I-4** (edge versus level for PORTS/EXTER) and
convention **CC-9** (the composition rule) are about *Paula and the
A500's wiring*, not about the Raspberry Pi. Their discharge triggers
are Paula documentation, hardware evidence, and the A500 schematics —
running the model on target hardware would confirm only that the model
behaves as designed, which is what §1 already shows.

## 7. Authority boundary

This Gate implemented and validated at the host-testing layer only. It
did not perform Bare-Metal Target Validation and does not declare the
release frozen — Gate 5 remains a separate, explicit step, and Gate 4's
acceptance review comes first. Nothing was committed by this Gate.


## Gate 4 — orchestrating session's independent confirmation (2026-08-27)

Re-run independently: `verify` = **25,859 [PASS] / 0 [FAIL]**
(matches Gate 3's own figure; +131 over the 25,728 baseline, exactly
the new suite's count — no pre-existing suite changed). Standalone
CIA core 88/88; the three frozen files show zero diff; the diff's
file list matches the spec's named sites (plus `am_memory.h` under
S-2's comment allowance). Key sites read at Gate 4: the CC-9
composition at the poll read point, the single `am_chipset_reset`
call in the reset_line clause (both sites: power-on and RESET
consumption), and the SET/CLR entry point with I-3's masks applied on
the set path. All rule-14 items reviewed and accepted — the group-8
test-authoring fix is exactly the R0367-family pattern (a
test-authoring bug, not a model question), and the entry points'
belt-and-braces direction rejection follows the am_cia precedent.
