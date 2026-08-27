# R0407 — Test Contribution

Acceptance tests were written **before** the implementation (Manifest
§5.1/§5.5), from `../specs/interrupt_backbone_implementation.md` §S-5
and the frozen design `../docs/interrupt_backbone_design.md` §7, whose
eight groups are the suite's first eight groups.

Host-Side Automated Validation only. **Bare-Metal Target Validation is
NOT performed here and is not claimed** — it is Francesco's alone, and
what this release will eventually need from it is named in
`../host/validation_report.md` §6.

## Which suite covers which specification section

| suite | file | covers |
|---|---|---|
| **the interrupt backbone** | `tests/machine/test_machine_interrupts.c` (new) | S-1, S-2, S-3 and S-5 — the whole of ADR-0023 made observable. **131 checks**, in nine groups (below). |
| **boundary poll** | `tests/machine/test_machine_boundary_poll.c` (migrated) | S-4, first half: the 15 `m.chipset.ipl = N` drive sites become `m.bus.external_ipl = N`; one field-read assertion reworded to accessor-plus-composition; one reset assertion given a real subject (NF-9). **Check count unchanged.** |
| **state-equality helpers** | `test_machine_boundary_poll.c`, `test_machine_cia.c`, `test_timing_master_clock.c`, `test_machine_timed_bus.c`, `test_machine_skeleton.c` | S-4, second half: all **five** helpers gain `external_ipl`, because the bus is compared field by field and would otherwise cover it nowhere. No check-count change — the helpers are called by assertions that already exist. |
| **CIA chip core** | `tests/machine/test_cia_core.c` | Not touched. Frozen at R0405 and still **88/88** on the standalone check. |
| **build integration** | `CMakeLists.txt` | S-6: target, `add_test`, the `verify` command list, and the Debug-only suite list. |

## `test_machine_interrupts.c`, group by group

1. `test_register_protocol` — **S-5 §1 / ADR-0023 D1, D2.** F-II2's
   SET/CLR protocol in both directions with the 0-bits proved
   untouched; INTENA's bit 15 never stored (CC-8); I-3's width made
   observable twice ($FFFF → $3FFF, and the ADR's own worked case
   $C000 → $0000); the byte-lane rule on both lanes; CC-7's ignored
   byte writes on both lanes; direction mismatches in both directions;
   two unclaimed window addresses still on H-M2's placeholder; a 32-bit
   write landing as two word cycles (INTENA then INTREQ); and the bench
   posture on a chipset-less memory.
2. `test_level_derivation` — **S-5 §2 / D3.** All fourteen INTREQ bits,
   each alone, presenting F-II5's documented level, and all fourteen
   presenting nothing with INTEN cleared (two aggregate checks over the
   whole map, with the test carrying its own copy of the table so it is
   an oracle and not an echo); "highest" with two bits pending, and the
   lower one still latched underneath when the higher clears; enabled-
   not-requested and requested-not-enabled; INTEN as a gate that does
   not clear.
3. `test_soft_interrupt_end_to_end` — **S-5 §3 / D7.** SOFT + INTEN via
   memory writes → level 1 → the autovector at `$064` (the vector
   arithmetic asserted alongside the landing `pc`), the 6-byte Group 1
   frame, and F-II1's latch: the entry clears nothing, so the handler's
   own INTREQ write is what ends the request.
4. `test_the_full_cia_chain` — **S-5 §4 / D5.** CIA-A one-shot
   (node02E1's idiom) → ICR mask → `/IRQ` falling edge → INTREQ.PORTS →
   INTENA gate → level 2 → the autovector at `$068`; then, inside the
   handler, the two independent obligations: the ICR read releases
   `/IRQ` while INTREQ.PORTS **stays set and still presents level 2**,
   and only the INTREQ write drops it — after which it sticks.
5. `test_edge_detection_in_both_orders` — **S-5 §5 / I-4.** Order A:
   clearing INTREQ while the CIA still holds its line **loses the
   interrupt** (node030C's documented hazard), with `irq_prev_a` still
   1 so the loss has a visible mechanism and not just an outcome. Order
   B: ICR first, the line rises, the detector's memory follows it down,
   a second CIA event gives a **fresh falling edge** and the entry
   happens again.
6. `test_reset_instruction_clears_the_backbone` — **S-5 §6 / D6.**
   RESET executed through `am_machine_step` clears INTENA, INTREQ, the
   derived level and both prev-line scalars, puts both CIAs back at
   node0153's state and re-asserts the overlay *derived* from CIA-A —
   and leaves `bus.external_ipl` alone, which is D4's boundary asserted
   from the other side.
7. `test_connector_composition` — **S-5 §7 / D4, CC-9.** Paula 2 with
   connector 5 reading 7 on the wires and taking the NMI at `$07C` —
   **the disclosed consequence asserted, not merely recorded**; then
   the second consequence, with the NMI handler lowering the mask to 0
   so that nothing is explained by the SR: a held composed 7 takes
   nothing further and Paula's latched level 2 is masked *while the
   hold lasts*, and is taken the instant the connector releases.
   Finally `am_machine_reset` clearing the drive.
8. `test_two_machines_stay_state_identical` — **S-5 §8.** 200 identical
   steps through soft interrupts, a real CIA chain and a connector
   drive, with a liveness guard sampled **during** the run (see the
   validation report §5.1 — the first draft sampled it after, and
   failed). Two negative controls: a one-bit divergence inside INTREQ,
   caught by the chipset memcmp; and one in `bus.external_ipl`, which
   is the assertion that proves all five helpers were really updated.
9. `test_new_api_argument_validation` — the error-contract coverage
   every module in this project carries, for the two functions R0407
   adds, including the wrong-direction select rejection.

## The rider this suite obeys

**Ordering and reachability assertions, never exact CCK totals.**
ADR-0023 D7 restates why: R0407's acceptance corpus is the first to
encode CIA access timing (**H-M4**, the CIA pages still UNCONDITIONED)
and the `$DFF000` window's **ARBITRATED** class (**H-M7**, which this
release promotes from an unobservable inference to the live timing
class of four responding registers — the correctness campaign's "one to
watch"). Both are open hypotheses that later releases change. Where
machine time has to pass, the suite elapses generously and asserts only
the consequence; not one assertion in it rests on a colour-clock total.

## What these suites deliberately do not cover

ADR-0023 D7's scope boundary: every INTREQ source that is not SOFT,
PORTS or EXTER (VERTB is Agnus's beam, one release away — alternative
D); E-synchronized CIA access timing and H-6's residual, which stay
with the second successor release; and H-7's Figure 5-11 re-read, which
becomes consequential with this release but is deferred to the
bus-timing release, the first whose model could distinguish the
readings at all.

**No oracle covers any of this.** The SingleStepTests corpus and MCL68
are CPU-only and never touch `$DFF000`; disclosed per R0402 S-6's
precedent, the acceptance evidence is purpose-built assertions against
the quoted AHRM/RKM nodes. The MC68000-side half — mask gating,
autovector entry, the pushed frame — is oracle-covered from
R0353/ADR-0012 and does not move.
