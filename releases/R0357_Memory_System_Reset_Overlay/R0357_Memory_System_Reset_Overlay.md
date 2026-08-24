# Release R0357
## Memory System — The Reset Overlay

**Release ID:** R0357 · **Status:** FROZEN (Gate 5, 2026-08-24)
(ADR-0016 Decisions 4/5, last of the three-release split; Accepted
subject to ratification)
**Milestone:** Memory System · **Manifest** 1.3 · **Roadmap** 1.3
**Gate 3 model:** the Opus subagent was retried per the standing
instruction — three invocations, three consecutive 529 Overloaded
terminations, tree verified untouched each time (the third window in a
row). Executed as main-session implementation on claude-fable-5
(effort max) — the recorded fallback, noted per rule 14.

# 1. One concept

At reset the machine has no RAM it can trust and a vector table it
must still fetch: real hardware answers by making the System ROM
respond at $000000 until software dismisses it (AHRM node0171; OVL is
CIAA PRA bit 0, node012E). R0357 models the overlay as Memory decode
state: asserted by reset (power-on IS a reset), re-asserted by the
RESET instruction (F-M2), dismissed by `am_memory_set_overlay(mem, 0)`
— the CIAA write path that will one day flip it belongs to the CIA's
own milestone, and the bypass is disclosed, not hidden.

# 2. Scope boundary, stated once (U10)

The overlay is a property of the DECODE: honoured by the six timed
accessors with or without a bus attached; ignored by the storage
sextet ALWAYS. Reads in $000000–$03FFFF resolve to the one ROM image
(no repetition — H-M6); writes there are ignored (F-M2: "must assume
that memory is not available"); the rest of the map is untouched. An
overlay-redirected cycle is physically a ROM access, so it carries
ROM's UNCONDITIONED class (consistent with D3 — asserted by test).

# 3. Gate trail — executed

Gate 0/1: this document + specs/ (the odd-SSP flag P1-R3 honoured:
every synthetic image that is EXECUTED FROM uses even SSP/PC; the
cpu_reset cascade image deliberately keeps its historical odd TEST_PC,
because reset STORES pc and that test never runs from it — the
bit-faithful transfer is what it proves). Gate 2: ADR-0016's two-pass
review. Gate 3: main session under the recorded fallback (header
note). Gate 4: full `verify` PASS — 118/118, zero warnings;
am_cpu.c's diff is EXACTLY the four-line handle_reset edit the spec
scoped (inspected by hand); protected files zero-diff. Gate 5: frozen
2026-08-24. Target: N/A.

# 4. The composed-suite migration, as executed (U4/C3)

The empirical enumeration found four suites: test_cpu_reset (the
cascade test), test_machine_timed_bus (18 reset sites),
test_machine_boundary_poll (16), test_timing_master_clock (1, inside
its seed helper). The three machine suites each gained one
`machine_reset_dismissing_overlay` wrapper carrying both halves of the
pair — the synthetic vector image and the software dismissal — so
every reset in those files performs the historical sequence and then
the step real software performs. The chip vector seeds were REMOVED,
not left as dead weight.

# 5. Disclosures and one finding

1. **State-equality helpers now compare the overlay** (4 files): it is
   owned decode state, and the helpers' own claim is "everything the
   module owns except the bus pointer" — omitting it would have made
   that claim false. A disclosed scope addition beyond the spec's file
   list, in the same suites the remedy touched (plus
   test_machine_skeleton's helper).
2. **A hidden coupling surfaced**: boundary_poll's determinism phase
   reused machine `a` after a bench-posture phase, and only passed
   because the old chip vector writes incidentally ERASED the bench
   phase's two NOPs before the two-machine comparison. With vectors in
   the ROM image that erasure vanished and the comparison failed —
   honestly. The bench phase now runs on its own machine (`fresh`),
   cause-commented.
3. **The normative reset trace survives the overlay byte-for-byte**:
   the vector fetches became UNCONDITIONED and still land at hpos
   0/2/4/6 with cck 20 at the end — the executed proof ADR-0016's own
   Gate 2 pass 2 ran, now standing in the frozen suite.
4. **U9 probed from the reachable side**: on an initialized memory
   set_overlay cannot fail after the supervisor check, so the ordering
   test asserts the other edge — a user-mode RESET raises Privilege
   Violation and does NOT touch the overlay.
