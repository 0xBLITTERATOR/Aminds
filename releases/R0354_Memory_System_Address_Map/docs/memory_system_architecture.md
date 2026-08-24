# Memory System — Milestone Architecture Design

**Release:** R0354 (milestone-opening). Inputs: this folder's research
record (F-M1…F-M6, H-4, H-M1…H-M6), Machine Timing's closed registers,
ADR-0005 (interim store), ADR-0015 (the bus seam). Decisions are in
ADR-0016; this document is the reasoning surface.

## 1. What the milestone must achieve (Roadmap, Manifest)

"Address mapping, Chip RAM, ownership rules and memory visibility"
(Roadmap) under: §18.1 (timing/contention are memory behaviour), §15.6
(one owner), §16.3 (explicit relationships), §14.3 (no leakage), §6.4,
§6.5, §7.3. The interim 1 KB store at $000000 (ADR-0005, R0003) is the
placeholder this milestone retires.

## 2. The shape of the problem

Three independent axes meet in Memory:

1. **Decode** — which window an address falls in (F-M1's table over the
   24-bit space, F-M5), including the one *stateful* decode fact the
   sources give us: the reset overlay (F-M2/F-M3).
2. **Storage vs behaviour** — chip RAM and ROM are storage; the CIA /
   custom-register / RTC / autoconfig windows are *devices whose
   behaviour belongs to later milestones*; reserved space has a
   documented convention (H-M1). Memory owns the decode and the
   storage; it must NOT grow device behaviour (§15.6 — those owners
   arrive later and plug into the named windows).
3. **Timing class** — arbitrated (chip bus: chip RAM, slow RAM, custom
   registers) versus unconditioned (ROM, and future fast) — F-M4, with
   H-4 falling due and H-M4 covering the CIA windows until the E clock
   exists. The bus already carries `address`/`width` per cycle
   (ADR-0015); the class becomes the one parameter it still lacks.

## 3. The overlay, and why its scope is exactly the CPU's timed path

F-M2 makes the overlay a fact of the *processor's* early-startup map:
the ROM "responds starting at $00000000", RAM there "is not
available", and software disables it through CIAA-PRA bit 0 (F-M3).
Two boundaries follow:

- **State and decode live in Memory** (it is a memory-map fact); the
  *clearing driver* is the future CIA work; an explicit
  `am_memory_set_overlay` operation is the seam, callable today by
  tests and by `am_machine_reset`/`handle_reset` (F-M2's third quote),
  later by the CIA model.
- **The storage path ignores the overlay.** Seeding, observation and
  future DMA address the physical arrays: Agnus-generated chip
  addresses never traverse the CPU's decode, and a test seeding chip
  RAM under overlay is preparing the world Kickstart's first
  instruction will see. (Board-level corroboration — Gary gating only
  the CPU decode — is schematic lore, so the split is recorded as a
  convention inside H-M6's family, not asserted as sourced fact.)

Posture consequences, stated early because they are the blast radius
(corrected at Gate 2 — C3/C9): **init leaves the overlay OFF; reset
asserts it (power-on is a reset)** — every existing bench suite keeps
its semantics untouched **except one stated path**: a bench suite that
executes the RESET instruction turns the overlay on for that
`am_memory_t`'s remaining life (no suite observes memory after RESET
today, so nothing breaks — the exemption is stated rather than left
true by accident). The composed suites seed BEFORE they reset, and the
overlay is asserted INSIDE `am_machine_reset` — so the migration is a
PAIR: a synthetic ROM with F-M2's ID/JMP/entry layout, plus one
post-reset `am_memory_set_overlay(&m.memory, 0)` line (Kickstart's own
first act, untimed, costing no CCK). The overlay's scope, stated once:
a property of the decode, honoured by the six timed accessors with or
without a bus, ignored by the storage sextet always.

## 4. Storage, sizes, and the ROM's contents

Chip 512 KB and ROM 256 KB as fixed in-struct arrays (no allocation,
§4.4 determinism, snapshot comparisons keep working; `am_memory_t`
grows to ≈770 KB — stack budgets checked at the implementation Gate).
ROM ships EMPTY: contents arrive through an explicit, untimed
`am_memory_load_rom` (platform/tests supply images; Kickstart is
Francesco's asset for Historical Boot; tests use synthetic images with
F-M2's ID/JMP/entry layout when they need a historical reset).

## 5. The map is configuration; the mechanism is architecture

The window table (F-M1) is A500 data feeding a generic region decode —
profile-ready (§15.2). The provisional reference population is the
research record §4 proposal (512K chip / no slow / 256K ROM), reserved
to Francesco. Absent windows (slow RAM today) simply do not decode:
their space follows H-M1.

## 6. Release sequence (proposal; each Gate 0 re-weighs)

| Release | One concept | Scope |
|---|---|---|
| **R0354** | (this) research + ADR-0016 | docs only |
| **R0355** | The historical address map | region decode + resolver + chip/ROM storage + 24-bit masking + conventions H-M1/H-M3/H-M5 + `am_memory_load_rom` + retirement of the interim store + the disclosed test-tree migration (ADR-0016 D8/C2) |
| **R0356** | The bus access class | `am_bus_access_class_t` + the UNCONDITIONED branch + H-4's convention + H-M4's CIA-window posture |
| **R0357** | The reset overlay | `overlay` state + `am_memory_set_overlay` + `am_memory_reset`'s assertion + `handle_reset`'s hook + the composed-suite migration (ADR-0016 D8/C3) |
| R0358+ | profile parameterisation (slow RAM etc.) when machine profiles arrive; device windows are claimed by their own milestones | — |
