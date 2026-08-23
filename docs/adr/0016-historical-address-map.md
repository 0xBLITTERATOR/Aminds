# ADR-0016: The Historical Address Map — Region Decode, the Reset Overlay, and Storage Ownership

**Status:** Proposed (Gate 2 pending — two-pass review per the
project's standing practice; final approval Francesco's, Manifest §6.3)
**Release:** R0354_Memory_System_Address_Map (design); R0355 implements
**Date:** 2026-08-24
**Configured model (§7.2):** session `claude-fable-5[1m]` (Francesco's
CLI choice); no milestone pin — Gate Model Policy ordinary rules;
Gate 2 subagent at its frontmatter default (Opus) outside the closed
Machine Timing override.

## Context

ADR-0005 (R0003) created the interim 1 KB store at $000000 and deferred
the real memory architecture to this milestone. Machine Timing built
the timed access path around that store without touching its extent
(ADR-0015), leaving two registered inputs due here: F-8's region
classes and H-4's ROM-phase question. The research record
(`releases/R0354_Memory_System_Address_Map/docs/research_memory_system_ground_truth.md`)
establishes, from the AHRM alone: the A500 window table (F-M1), the
reset overlay's behaviour and its CIA-side disable bit (F-M2/F-M3), the
region timing classes (F-M4), the 24-bit bus (F-M5), and six new
H-items for what the sources do not settle.

## Alternatives Considered

### A. Decode representation
- **A1. Branch chains inside each accessor.** Rejected: eight copies of
  the map, profile-hostile, invites drift.
- **A2. Dynamically built region list.** Rejected: no dynamic
  allocation (project law), and nothing here is dynamic.
- **A3. One static, ordered, non-overlapping window table (const
  configuration data) resolved by a single shared `resolve(address)`
  used by every accessor of both paths.** Chosen.

### B. Storage placement
- **B1. Pointers to external buffers.** Rejected: allocation/ownership
  ambiguity, breaks byte-wise snapshot determinism.
- **B2. Fixed arrays in `am_memory_t` (chip 512 KB, ROM 256 KB).**
  Chosen; ≈770 KB struct, stack-budget check owed at implementation.

### C. Timing-class conveyance to the bus
- **C1. Bus queries Memory per cycle.** Rejected: Bus→Memory call
  inverts the one-way relationship E3 fixed and re-opens the cycle.
- **C2. Memory passes the class as a parameter of
  `am_bus_cpu_cycle`.** Chosen — the signature ADR-0015 built carries
  `address`/`width` for exactly this moment; one function, call sites
  confined to `am_memory.c`.

### D. Overlay ownership and scope
- **D1. Overlay in the future CIA model.** Rejected: it is a memory-map
  fact (F-M2's own words), needed at machine reset — before any CIA
  exists.
- **D2. Overlay as Memory-owned state with an explicit setter; the
  CPU's timed path honours it; the storage path addresses the physical
  arrays.** Chosen (reasoning in the architecture document §3; the
  CPU-path-only scope is a recorded convention in H-M6's family, not
  asserted as sourced fact).

## Decision

1. **`am_memory_t` becomes the historical map**: fixed storage arrays
   `chip[512*1024]` and `rom[256*1024]`; a const window table per F-M1
   — chip at $000000, CIA-B/CIA-A windows, slow (absent in the
   reference configuration), RTC, custom registers at $DFF000, ROM at
   $FC0000; everything else unmapped. Addresses are **masked to 24
   bits first** (F-M5) — out-of-range host errors for addresses above
   the interim store cease to exist; `NULL`/uninitialised remain the
   only host errors. The interim `AM_MEMORY_INTERIM_SIZE` store is
   retired.
2. **One shared resolver** feeds all twelve accessors (timed six +
   storage sextet): window, offset, storage kind, timing class.
   Region classes: `CHIP` (storage, arbitrated), `ROM` (storage,
   read-only — writes ignored, H-M5, disclosed), `DEVICE_PLACEHOLDER`
   (CIA / custom registers / RTC / autoconfig — reads $0000, writes
   ignored, H-M3, each window named so its future owner claims it),
   `UNMAPPED` (H-M1: reads $0000, writes ignored). Custom-register
   window is **arbitrated** (chip bus, F-M4); CIA windows time as
   unconditioned until the E clock exists (H-M4); ROM is
   **unconditioned** (H-4's convention, settled here: no
   slot-eligibility test, 2 CCK per word cycle, no parity wait).
3. **`am_bus_cpu_cycle` gains the class parameter**:
   `am_bus_cpu_cycle(bus, address, is_write, width, am_bus_access_class_t cls)`
   with `cls ∈ {ARBITRATED, UNCONDITIONED}`. `ARBITRATED` behaves
   exactly as R0352 built it; `UNCONDITIONED` settles debt, skips the
   eligibility loop, grants immediately (still a 2-CCK cycle). One
   charging engine, one new branch, the trace hook unaffected.
4. **The reset overlay is Memory state**: `int overlay;` plus
   `am_status_t am_memory_set_overlay(am_memory_t *, int active)`.
   While asserted, the CPU's timed reads in $000000–$03FFFF return
   `rom[]` (one image, no repetition — H-M6) and timed writes there
   are ignored (F-M2: "must assume that memory is not available");
   the storage path ignores the overlay (D2). **Bench init leaves it
   OFF** (every existing bench suite unchanged); **`am_memory_reset`
   asserts it** (the historical act); `am_machine_reset` therefore
   performs the historical sequence with no extra step, and with a
   loaded ROM the CPU's vector fetches at $0/$4 return the ROM's own
   ID/JMP word-pair and entry point (F-M2) through R0352's timed path.
5. **The RESET instruction re-asserts the overlay** (F-M2's third
   quote): `handle_reset` gains one call to `am_memory_set_overlay` —
   a one-handler CPU edit, disclosed; its other board effects (device
   resets) are noted for the Custom Chipset milestone.
6. **ROM contents load explicitly**: `am_memory_load_rom(memory, data,
   size)` — untimed, host-level, full-window or shorter (rest zero);
   no image ships with the model; tests use synthetic images;
   Kickstart is Francesco's asset at Historical Boot.
7. **The map's population is configuration** (§15.2): the window table
   is const data selected by the machine's provisional reference
   configuration — **512 KB chip, no slow RAM, 256 KB ROM, RTC absent,
   autoconfig empty — reserved to Francesco** and overturnable in one
   line (the PAL precedent). Slow RAM, when configured, is a second
   arbitrated storage window at $C00000 (F-M1/F-M4); its absence today
   means its space follows H-M1.
8. **Disclosed blast radius**: suites asserting the interim store's
   1 KB bound are revised with cause (addresses ≥ $400 become valid
   chip RAM; range host-errors vanish per Decision 1); composed suites
   that reset-then-seed gain either one `am_memory_set_overlay(m, 0)`
   line (standing in for Kickstart's own first act, per F-M3) or a
   synthetic ROM. Enumerated at the implementation release's Gate 0,
   each with a comment naming this ADR.
9. **Ownership boundaries restated** (§15.6): Memory owns decode,
   storage, overlay state; the Bus owns time; device behaviour in the
   named windows belongs to the milestones that implement those
   devices — this ADR gives them addresses, not behaviour; the CIA
   window's future owner also owns the overlay's *clearing policy*
   (OVL = CIAA PRA bit 0, F-M3), for which Decision 4's setter is the
   seam.

## Consequences

- New/changed: `am_memory.h/.c` (map, resolver, overlay, load API,
  storage growth), `am_bus.h/.c` (class parameter + unconditioned
  branch), `am_cpu.c` (`handle_reset`'s one-line overlay assert —
  the first CPU edit since R0353's, equally surgical),
  `am_machine.h` docs. Zero diff expected on `am_timing.*`,
  `am_chipset.*`, `am_status.h`, HAL.
- Historical reset becomes real end-to-end: overlay + loaded ROM +
  R0352's timed path + R0353's poll = the A500's documented early
  startup, through one composed `am_machine_reset`.
- Accuracy: decode and windows are transcription (F-M1); overlay
  behaviour is transcription (F-M2/F-M3); H-4/H-M1…H-M6 are
  conventions, each disclosed where published and carried in the
  milestone register.
- Forecloses nothing: mirrors (H-M2), open-bus values (H-M1), the E
  clock (H-M4), fast RAM and profiles plug in behind the same resolver
  and class parameter.

## Future Implications

- **Custom Chipset milestone**: claims the $DFF000 window (registers)
  and the CIA windows (including OVL — the overlay's clearing driver),
  replaces H-M3/H-M4 conventions with behaviour.
- **Machine profiles (§15.2)**: absorb the window population
  (chip/slow sizes, ROM size, RTC) as data.
- **Historical Boot**: loads a real Kickstart through Decision 6 and
  exercises F-M2's startup sequence literally.
- **Expansion/autoconfig**: a later milestone claims $E80000/$200000
  spaces.
- **H-M2 mirrors**: if Francesco admits schematics as a source, the
  resolver's table absorbs aliases without interface change.
