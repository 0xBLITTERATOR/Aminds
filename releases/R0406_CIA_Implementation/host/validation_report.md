# R0406 host validation

Gate 3 (Acceptance Test Definition + Implementation), run on Opus via
`gate-new-mechanism-implementation` per the Gate Model Policy's rule 13
— the escalation ADR-0022's own header anticipates for this release
(new CPU state `reset_line`; the milestone's first real device model).

**Host-Side Automated Validation only.** Bare-Metal Target Validation
was NOT performed, NOT simulated, and is NOT claimed anywhere in this
release. See §5 for what it will eventually need to cover.

---

## 1. Build and verify

```
cmake --build build --target verify      ->  exit 0
```

| | before R0406 | after R0406 | delta |
|---|---|---|---|
| `verify` `[PASS]` lines | **25,522** | **25,728** | **+206** |
| `verify` `[FAIL]` lines | 0 | **0** | 0 |
| suites reporting a failure | none | **none** | — |

The "before" figure is measured, not inferred: a clean `git worktree`
at `11d5a57` (the R0405 freeze commit) was configured and run through
the same `verify` target, and gave 25,522 / 0. The delta decomposes
exactly, with nothing unaccounted for:

| source | checks |
|---|---|
| `test_cia_core` joining the build (unchanged file) | +88 |
| `test_machine_cia` (new) | +112 |
| `test_memory_map`'s S-5 casualty rework (12 → 17) | +5 |
| `check_bus_discipline.sh`'s third participant `[PASS]` | +1 |
| **total** | **+206** |

Every pre-R0406 suite is unchanged except the one casualty ADR-0022
named in advance (S-8's acceptance criterion).

**The frozen chip core is untouched.** `include/aminds/am_cia.h`,
`src/machine/am_cia.c` and `tests/machine/test_cia_core.c` do not
appear in this release's diff, and the standalone check still passes:

```
gcc -std=c17 -Wall -Wextra -Werror -I include \
    src/machine/am_cia.c tests/machine/test_cia_core.c -o /tmp/r0406_core
/tmp/r0406_core   ->  ALL TESTS PASSED
```

**A counting correction, recorded rather than silently fixed
(rule 14).** R0405's own `host/validation_report.md` recorded the
draft-core standalone suite as "**89/89 PASS**". The suite contains
**88** `CHECK` invocations and prints **88** `[PASS]` lines; 89 is what
`grep -c PASS` returns, because it also counts the trailing
`ALL TESTS PASSED` banner. Nothing about the suite or its result
changed — every check passed then and passes now — but the number was
one too high. R0405's frozen folder is not edited (§11.2); the correct
figure is **88/88**, and it is stated here and in `../tests/README.md`
so the record carries the correction where a reader will meet it.

Release-mode compilation was checked separately for every changed
translation unit and the new suite (`-O2 -Wall -Wextra -Werror
-Wframe-larger-than=4500000`): clean. R0364 exists because a warning
that appeared only in Release went unnoticed while `verify` — a Debug
build — stayed green.

No performance bench this release beyond compilation sanity, per S-8:
the per-CCK delta bench is named for the E-sync release, when the
tick's cost profile is final. The Gate 2 re-attempt's own measured
figure (+3.5-5.5 ns/CCK, ~+0.3 ms against a 20 ms PAL frame) stands as
the reference.

## 2. What changed

Implementation:

- `include/aminds/am_chipset.h`, `src/machine/am_chipset.c` — **S-1**.
  `am_chipset_t` gains `cia_a`/`cia_b` (scalars only; the no-pointer
  constraint is restated at the field); init/reset construct and reset
  both; `am_chipset_tick` consumes the parameter R0352 parked and
  derives the three event streams. `am_chipset.c` gains an
  `am_timing.h` include — the header still does not have one, so
  Alternative E3's dependency edge is unchanged.
- `include/aminds/am_memory.h`, `src/machine/am_memory.c` — **S-2**.
  `am_memory_attach_chipset` on the `attach_bus` pattern; the CIA
  decode (`cia_for_cycle`) and the one byte-level timed resolution
  (`timed_byte_read`/`timed_byte_write`) the whole timed path shares;
  the OVL re-derivation after a CIA-A PRA/DDRA write; the const
  contract restated per design §9.
- `include/aminds/am_cpu.h`, `src/machine/am_cpu.c` — **S-3**.
  `am_cpu_t::reset_line`, documented with ADR-0022 D6's writer
  discipline verbatim; `handle_reset` loses `am_memory_set_overlay` and
  latches the pulse after the privilege check;
  `am_cpu_execute_instruction` clears it at the top;
  `am_cpu_init`/`am_cpu_reset` zero it exactly as they zero `stopped`.
- `src/machine/am_machine.c` — **S-2/S-3**. The attach in
  `am_machine_init`; clause (iii)'s read-only consumption of the pulse
  on its success path.

Tests and guards:

- `tests/check_bus_discipline.sh` — **S-4**, per-participant grep.
- the four `machine_wiring_is_sound` helpers — **S-4**.
- `tests/machine/test_memory_map.c` — **S-5**, casualty only.
- `tests/machine/test_machine_cia.c` — **S-6**, new.
- `CMakeLists.txt` — **S-7**.

The four placeholder assertions ADR-0022 named as *not* moving (lines
116, 121, 326-329, 561 of `test_memory_map.c`) are byte-for-byte
unchanged; the diff of that file touches only the casualty function and
the one line in `main()` that calls it.

## 3. The casualty rework, in full

`test_reset_instruction_reasserts_the_overlay` →
`test_reset_instruction_no_longer_touches_a_bench_overlay`.

R0357 asserted that the RESET instruction re-asserts the ROM overlay,
because ADR-0016 D5 had `handle_reset` call `am_memory_set_overlay`
directly — disclosed at the time as a shortcut across a component that
did not exist yet. ADR-0022 D6 discharges that decision, so the
machine-level behaviour moves to `test_machine_cia.c` (group 3) and
what remains true on a bench memory is the **disclosed divergence**: no
machine, no chipset, no peripherals, so RESET's peripheral half simply
does not exist and the overlay is untouched. The reworked test asserts
that divergence positively rather than deleting the coverage:

- the overlay stays 0 and a bench read at `$0` still sees chip RAM;
- `cpu.reset_line` is 1 instead — the pulse a composed machine consumes
  and a bench memory has nothing to consume with;
- the next execution clears the pulse (a pulse, not a level);
- U9's ordering, re-aimed at the flag that replaced the overlay call: a
  user-mode RESET raises Privilege Violation and latches **no** pulse.

The function was renamed because leaving a test called
`..._reasserts_the_overlay` while it asserts the opposite would have
printed a false statement on every run. The rename touches one line in
`main()` outside the spec's "around line 715" region — disclosed here
rather than avoided.

## 4. Deviations and findings (rule 14 — disclosed, not silent)

1. **S-2's "Word/long: no new code" was not literally achievable, and
   the reason matters.** ADR-0022 D3 and design §2 both predicted that
   convention CC-1 would fall out at *zero* new code because
   "`path_word_read` already composes a word from two independently
   resolved byte reads". It composes from `storage_byte_read`, a
   *storage-only* helper that knows nothing about devices — so with the
   prediction taken literally, a word read in a CIA window would have
   returned `$0000` and S-6.1's own acceptance criterion ("word read
   composes lane+$00") would have failed. The architecture's
   **observable** is what governs (§11.1), so the CIA route was put in
   one shared byte-level resolution (`timed_byte_read`/
   `timed_byte_write`) that `am_memory_read8`/`write8` **and**
   `path_word_read`/`path_word_write`'s timed branch both compose from.
   That is one helper pair and a four-line change inside the two
   `path_word_*` functions — not zero, but still no word-level routing
   and no per-accessor special case. The untimed branch keeps its
   original shape and reaches no device (the storage sextet refuses
   device windows before it could).
   Two consequences, both intended and both asserted: the two bytes of
   a word are now sequenced through named locals, because a CIA read
   can carry a documented side effect (ICR clear, TOD latch) and C
   leaves the evaluation order of two calls in one expression
   unspecified; and a 32-bit access touches the register twice, which
   ADR-0022 D3 already declares faithful.
2. **`am_chipset_tick` gained a NULL check on `timing`.** The design's
   infallibility rule forbids *new failure modes on the tick path*; a
   NULL clock is host-API misuse, not a runtime failure, and the
   function now dereferences the parameter it used to ignore. With a
   live chipset and a live clock it returns `AM_OK` unconditionally.
   Asserted directly in `test_machine_cia.c` group 9.
3. **Three discarded statuses, each with its structural argument
   stated in the code** (`am_chipset_tick`'s two `am_cia_*` calls;
   `timed_byte_read`'s `am_cia_read`; `timed_byte_write`'s
   `am_memory_set_overlay`). None is reachable — the register select is
   masked to four bits before the call, an attached chipset's instances
   are always initialized (one wiring site, and `am_cia_reset`
   re-initializes rather than clearing), and a public accessor has
   already validated the memory. On the tick path there is nowhere for
   a failure to *go*, which is the design's own reasoning; elsewhere
   the fallback is the window's own `$00` placeholder, so no invented
   datum can reach the program.
4. **Clause (iii) placement.** The pulse is consumed immediately after
   a successful `am_cpu_execute_instruction` and **before** the
   charging engine's defensive kind check, not after it: the peripheral
   half of RESET is a real effect of an instruction that really ran and
   must not be made conditional on a timing publication. RESET
   publishes an EXACT cell, so the two placements are observationally
   identical today; the choice is recorded because it will not be if a
   future row ever fails that check.
5. **`am_cpu.h`'s R0301 disclosure block was already stale before this
   release** — it still said "RESET's own real effect is fully out of
   this codebase's own scope", which R0357 had made untrue and did not
   update. Corrected in place with the old paragraph kept beneath its
   update, the way R0326's quarantine trail is kept. A newly disclosed
   residue while there: the pulse's **duration** (real hardware holds
   RESET low ~124 clock periods) is not modelled, which is unobservable
   while nothing measures the line's width.
6. **Three stale comments this release creates and does NOT touch**,
   left for Gate 4 to dispose of rather than fixed outside the spec's
   named sites:
   - `tests/machine/test_machine_timed_bus.c:933` and
     `tests/machine/test_machine_boundary_poll.c:991` — both describe
     `am_chipset_tick` as "a no-op participant hook". The assertions
     (`AM_OK`) still hold and both suites pass; the *message* is now
     false.
   - `tests/machine/test_cpu_dispatch_index.c:202` — its
     `fixture_seed_memory` comment explains that it clears the overlay
     because "opcode $4E70 is RESET, which re-asserts it". RESET no
     longer does; the `am_memory_set_overlay(memory, 0)` call remains
     correct and harmless, and the suite passes, but the stated reason
     is gone.

Nothing was found that required stopping against the Authorized
Technical Ground Truth: every behaviour implemented here is one
ADR-0022 rev 2 already carries with its Appendix F citation or its
numbered convention, and no new hardware question arose that the
architecture had not already answered or explicitly deferred.

## 5. Bare-Metal Target Validation — named, NOT performed

Recorded so the obligation is visible and so nobody mistakes a green
`verify` for the whole story (Manifest §5.1's dual layer). Francesco
alone performs this step, on physical Raspberry Pi 4 hardware.

What this release will eventually need it to cover:

- **`am_chipset_t`'s new size on the target.** Two `am_cia_t` instances
  enlarge `am_machine_t`, which on bare metal must live in static
  storage or `.bss` — never on the 16 KiB stack `link.ld` gives. Host
  tests already keep machine instances in static storage where the
  frame would otherwise grow; the target build needs the same fact
  confirmed against the real link map.
- **The per-CCK cost of a tick that now does real work**, measured on
  ARM64 rather than on the host. The tick's `% 5` and two wrap tests
  run on the hottest loop in the machine; the review's host probe put
  the delta at +3.5-5.5 ns/CCK, and only the target says what that is
  in the 20 ms PAL frame budget it actually has to fit.
- **Determinism across host and target.** Two identical machines
  compare equal on the host (group 7); the same program must produce
  byte-identical CIA state on the target, which is where a padding or
  alignment difference in `am_cia_t` would surface.
- **Nothing about the 8520's documented semantics** — those are host
  concerns, fully covered above, and re-running them on hardware would
  measure the compiler, not the model.


## Gate 4 — orchestrating session's independent confirmation (2026-08-26)

Re-run independently of Gate 3's own figures: `verify` = **25,728
[PASS] / 0 [FAIL]** (matches); standalone core = **88/88** (the "89"
in R0405's report counted the ALL TESTS PASSED banner — corrected
here, frozen R0405 folder untouched); the three frozen core files
show zero diff; the diff's file list matches the spec's named sites
exactly, plus `tests/machine/test_cpu_dispatch_index.c` — Gate 4's
own addition: the three stale comments Gate 3 disclosed (rule-14 item
6) are corrected in this pass (two files already in the diff, one
comment-only addition), and `verify` re-run green after them.
Key sites read in full at Gate 4: `handle_reset`, the clause-(iii)
consumption block, `cia_for_cycle`/`timed_byte_read`/
`timed_byte_write`, the restated const contract, the extended
participant guard. All six rule-14 disclosures reviewed and accepted;
item 1 (the word-path composition) is the correct reading of CC-1
against `path_word_read`'s actual shape, and the ADR's "zero new
code" prediction is recorded as optimistic, not wrong in behaviour.
