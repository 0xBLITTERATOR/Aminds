# R0406 — Test Contribution

Acceptance tests were written **before** the implementation (Manifest
§5.1/§5.5), from `../specs/cia_implementation.md` §S-6 and the frozen
design document `../../R0405_CIA_Architecture/docs/cia_architecture.md`
§7.

Host-Side Automated Validation only. **Bare-Metal Target Validation is
NOT performed here and is not claimed** — it is Francesco's alone, and
what this release will eventually need from it is recorded in
`../host/validation_report.md`.

## Which suite covers which specification section

| suite | file | covers |
|---|---|---|
| **CIA chip core** | `tests/machine/test_cia_core.c` | The chip as a pure component (S-7's build integration only — the file itself is frozen by R0405 and joins the build **unchanged**): register file, the three timer latch-reload rules, one-shot auto-start, START auto-clear, LOAD as a strobe, toggle/pulse outputs, TOD latch/stop/start and alarm, ICR set/clear and read-clears, unused bits, and node0153's reset state. **88 checks.** |
| **the pair, wired** | `tests/machine/test_machine_cia.c` (new) | S-1, S-2, S-3, S-6 — everything the chip core deliberately does not know. **112 checks**, in nine groups (below). |
| **memory map** | `tests/machine/test_memory_map.c` (reworked region only) | S-5, the ONE named casualty: `test_reset_instruction_reasserts_the_overlay` becomes `test_reset_instruction_no_longer_touches_a_bench_overlay`. 12 checks → 17. |
| **structural guard** | `tests/check_bus_discipline.sh` | S-4, first half: the participant grep now covers **every** participant translation unit (`am_chipset.c` **and** `am_cia.c`). 2 `[PASS]` lines → 3. |
| **wiring guards** | `test_machine_timed_bus.c`, `test_machine_boundary_poll.c`, `test_timing_master_clock.c`, `test_machine_skeleton.c` | S-4, second half: each `machine_wiring_is_sound` helper learns `m->memory.chipset == &m->chipset`. No check-count change — the helpers are called by assertions that already exist. |

## `test_machine_cia.c`, group by group (S-6)

1. `test_attached_window_probes` — S-6.1 and the **two-behaviour
   coverage obligation's attached half**: CIA-A PRA at `$BFE001` reads
   `$FF` (node0153's pull-ups); CIA-B at `$BFD000` likewise;
   wrong-parity bytes read `$00` and wrong-parity writes reach no
   register; a don't-care mirror (`$BFE3FF` for `$BFE301`) reaches the
   same register; the A11-A8 select really selects; word reads compose
   lane + `$00` in **both** lane orders — convention CC-1, obtained by
   per-byte composition rather than word-level routing.
2. `test_ovl_is_derived_from_cia_a` — S-6.2: power-on agreement between
   the overlay and CIA-A's pin; Kickstart's `DDRA := $03` /
   `PRA bit 0 := 0` sequence dropping the overlay (ROM vanishing from
   the `$000000` read path, asserted on a sentinel byte, not on a
   flag); `PRA bit 0 := 1` restoring it; non-PRA/DDRA writes and
   **CIA-B's** own PRA/DDRA driving nothing.
3. `test_reset_instruction_routes_through_the_cias` — S-6.3: a RESET
   executed through `am_machine_step` resets **both** CIAs to
   node0153's state and re-asserts the overlay *derived* from CIA-A;
   `cpu.reset_line` readable after the step and cleared by the next
   execution; and the **coherence property** — an identical `PRA := $00`
   write after RESET does not flip the overlay, which is precisely the
   attempt-1 failure scenario made unreachable.
4. `test_reset_pulse_writer_discipline` — U9 from the other side: a
   user-mode RESET raises Privilege Violation and latches **no** pulse.
5. `test_e_period_is_cck_over_five` — S-6.4a: 1,000 CCK is exactly 200
   E periods and timer A moved exactly 200; CIA-B's timer, unstarted,
   moved zero; and **convention CC-3** made observable — the decrement
   lands on `cck % 5 == 0` and on no other colour clock.
6. `test_tod_sources_are_the_beam` — S-6.4b/c: CIA-B's TOD advances
   once per line wrap (three PAL lines, wraps counted and cross-checked
   at 227 CCK apart); CIA-A's does not move within a frame and advances
   exactly once across one; CIA-B advances 312 times in the same frame.
7. `test_two_machines_stay_state_identical` — S-6.5: two machines, one
   identical program of CIA traffic and 500 steps, `machine_state_equal`
   — plus a **negative control** (a one-byte divergence inside CIA-A is
   detected), so the inherited determinism coverage is asserted rather
   than assumed.
8. `test_bench_memory_keeps_the_placeholder` — S-6.6 and the
   **unattached half** of the coverage obligation, plus
   `am_memory_attach_chipset`'s argument validation, and finally the
   same address changing behaviour the moment a chipset is attached.
9. `test_chipset_owns_two_initialized_instances` — S-1: both instances
   constructed and reset by the chipset, `initialized` surviving reset,
   and `am_chipset_tick`'s argument contract now that it reads the
   clock.

## What these suites deliberately do not cover

ADR-0022 D7's scope boundary: INTENA/INTREQ, IPL derivation, `/IRQ`
consumption, **E-synchronized access timing** (the CIA pages stay
UNCONDITIONED — a live, disclosed §24.3 fidelity debt from this release
forward), SDR shifting, and every external pin driver. ICR's SP and
FLAG sources ship structurally present and unreachable.

**No oracle covers any of this.** The SingleStepTests corpus and MCL68
are CPU-only and never touch the CIA windows; disclosed per R0402 S-6's
precedent, the acceptance evidence is purpose-built assertions against
the quoted AHRM Appendix F nodes.
