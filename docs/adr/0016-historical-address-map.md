# ADR-0016: The Historical Address Map — Region Decode, the Reset Overlay, and Storage Ownership

**Status:** Accepted — **RATIFIED by Francesco in writing, 2026-08-24,
"così come scritta"** ("Ratifica Francesco — Memory System +
Configurazione Macchina", §1), explicitly INCLUDING the U16
implication below. History of the acceptance: adopted under his live
continuation instruction of 2026-08-24 («Continua con tutte le release
per la milestone "Memory System"»), given after both Gate 2 verdicts
existed, subject to ratification (the ADR-0015 pattern) — that
ratification has now arrived. Gate 2: two independent Opus
passes, both PASS WITH CONDITIONS (pass 1: 12; pass 2, run blind with
executed evidence: 14); the merged union of **16 conditions**
(pass 2's Appendix A.5) is applied in this text. Reviews verbatim in
`releases/R0354_Memory_System_Address_Map/docs/`.
**Ratification dependency, disclosed (U16):** this ADR amends
`am_bus_cpu_cycle`'s signature (ADR-0015 Decision 1) and the meaning of
`am_memory_reset` within ADR-0015 Decision 9's reset order, while
ADR-0015 is itself Accepted subject to Francesco's ratification
(`MACHINE_TIMING_MILESTONE_STATE.md`, consolidated item 1). Approving
this ADR therefore ratifies that part of ADR-0015 by implication —
recorded here so one approval is not silently doing two jobs. Final
authority remains Francesco's (Manifest §6.3, Preface).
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
  Chosen — with the stack budget stated as a design constraint, not a
  Gate check (C10/U14): `sizeof(am_memory_t)` becomes ≈786 KB and
  `sizeof(am_machine_t)` slightly more. **On the bare-metal target this
  forbids stack allocation outright**: `src/hal/rpi4/link.ld` reserves
  a hard 16 KiB stack with `.bss` immediately below and no guard page,
  so a stack-local machine would be ~48× the whole stack and would
  silently corrupt `.bss` — target-side instantiation is
  `static`/`.bss` only, and `boot.S`'s bss-clear loop zeroes the added
  768 KiB at boot. On the host, thousands of test functions declare
  stack-local instances (worst case ≈3.0 MiB in one frame against the
  default 8 MiB `ulimit -s` — margin falls from ~8,000× to ~2.6×); the
  map release records the required minimum host stack in its
  test-running notes and asserts it, so a smaller CI limit fails
  loudly instead of segfaulting.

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
   `chip[512*1024]` and `rom[256*1024]`, decoded through the
   **normative window table** below (U11/C5). The interim
   `AM_MEMORY_INTERIM_SIZE` store is retired; `NULL`/uninitialised
   remain the only host errors on the timed path.

   | Window (incl.) | Region class | Timing class | Source row |
   |---|---|---|---|
   | $000000–$07FFFF | CHIP (storage) | ARBITRATED | F-M1 rows 1–2 (reference config: 512 KB) |
   | $080000–$0FFFFF | UNMAPPED | UNCONDITIONED | F-M1 "Extended chip RAM" — deliberately left undecoded in the A500 reference config |
   | $100000–$1FFFFF | UNMAPPED | UNCONDITIONED | F-M1 "Reserved. Do not use." |
   | $200000–$9FFFFF | DEVICE_PLACEHOLDER (autoconfig, unclaimed) | UNCONDITIONED | F-M1 "Primary 8 MB Auto-config space" |
   | $A00000–$BEFFFF | UNMAPPED | UNCONDITIONED | F-M1 "Reserved. Do not use." |
   | $BF0000–$BFCFFF | UNMAPPED | UNCONDITIONED | **no row at all in node00D3** — follows H-M1 by default rather than by decision (C5 note c) |
   | $BFD000–$BFDFFF | DEVICE_PLACEHOLDER (CIA-B, unclaimed) | UNCONDITIONED (H-M4) | F-M1 "8520-B (even-byte addresses)"; the $100 register-select stride (BFD000, BFD100, … BFDF00 — node012E); the full-page bound is a CONVENTION where it exceeds the printed `BFD000–BFDF00` row (C5 note b) |
   | $BFE000–$BFEFFF | DEVICE_PLACEHOLDER (CIA-A, unclaimed) | UNCONDITIONED (H-M4) | F-M1 "8520-A (odd-byte addresses)"; stride BFE001, BFE101, … BFEF01; same bound convention |
   | $BFF000–$BFFFFF | UNMAPPED | UNCONDITIONED | gap after the CIA rows — H-M1 |
   | $C00000–$D7FFFF | UNMAPPED in the reference config (SLOW storage, ARBITRATED, when configured) | — | F-M1 "Internal expansion (slow) memory (on some systems)" |
   | $D80000–$DBFFFF | UNMAPPED | UNCONDITIONED | F-M1 "Reserved. Do not use." |
   | $DC0000–$DCFFFF | DEVICE_PLACEHOLDER (RTC, absent) | UNCONDITIONED | F-M1 "Real time clock (not accessible on all systems)" |
   | $DD0000–$DEFFFF | UNMAPPED | UNCONDITIONED | inside node00D3's outer reserved row |
   | $DF0000–$DFEFFF | UNMAPPED | UNCONDITIONED | inside node00D3's outer reserved row |
   | $DFF000–$DFFFFF | DEVICE_PLACEHOLDER (custom registers, unclaimed) | ARBITRATED (H-M7 — an inference, not F-M4; see C8) | F-M1 "Chip registers" |
   | $E00000–$E7FFFF | UNMAPPED | UNCONDITIONED | F-M1 "Reserved. Do not use." |
   | $E80000–$E8FFFF | DEVICE_PLACEHOLDER (autoconfig, unclaimed) | UNCONDITIONED | F-M1 "Auto-config space" |
   | $E90000–$EFFFFF | DEVICE_PLACEHOLDER (secondary autoconfig, unclaimed) | UNCONDITIONED | F-M1 |
   | $F00000–$FBFFFF | UNMAPPED | UNCONDITIONED | F-M1 "Reserved. Do not use." |
   | $FC0000–$FFFFFF | ROM (storage, read-only) | UNCONDITIONED (H-4's convention) | F-M1 "256K System ROM" |

   > **DiagROM map question — RESOLVED by Francesco, in writing,
   > 2026-09-02: the map is FROZEN as ratified above.** R0417's serial
   > work raised it: the DiagROM binary (an external oracle adopted at
   > R0417) maps as **512 KB @ $F80000**, the extended-ROM layout of
   > later machines, and therefore refuses on this map. This map is
   > NOT widened to accommodate it. The $FC0000/256 KB window is the
   > historically faithful A500 Kickstart-1.3 ROM (F-M1, node00D3's
   > "256K System ROM"), and it is the ratified reference machine's
   > ROM (the machine-configuration ratification of 2026-08-24:
   > Kickstart 1.3, 512 KB chip, no 1 MB Fat Agnus). Widening the
   > window to $F80000/512 KB would be a divergence from that A500
   > target for a diagnostic tool's convenience — §7.3 puts Historical
   > Fidelity above Development Convenience. **Consequence, accepted:
   > the DiagROM binary is not executed on the production map; the
   > external-oracle HARNESS uses a synthetic ROM at the ratified
   > $FC0000, which R0417 proved end-to-end (25/25 characters). If a
   > future milestone opens an extended-ROM machine (A3000-class, out
   > of Roadmap §12's OCS scope today), the DiagROM layout is
   > reconsidered there, not here.** Owner of any reopening:
   > Francesco.

   Note (a): node00D3 prints an **outer** row `C0 0000 – DF EFFF
   Reserved. Do not use.` inside which the slow/RTC/register sub-rows
   nest — and the source's own anomaly that its `DF F000 – DF FFFF`
   chip-register row falls OUTSIDE that outer range's end. The table
   above decodes the sub-rows and treats the remainder of the outer row
   as UNMAPPED.

   **Masking and reach (C6, per-cycle — U1):** the mask to 24 bits is a
   property of the physical address bus (A23–A1, F-M5), not of CPU
   arithmetic: the CPU continues to compute and push 32-bit addresses —
   `am_cpu_raise_address_error`'s Group-0 frame is unchanged, which is
   precisely what masking-in-Memory buys (P1-R2) — and ADR-0011's
   alignment wrappers keep testing the CPU's own value. **Resolution
   and masking happen per 16-bit bus cycle, never per accessor call**:
   each cycle resolves its own masked address against the table, and
   the resolved window's extent is the array bound that replaces the
   retired `in_range` tests — a longword access at $FFFFFE transfers at
   $FFFFFE and then wraps to $000000, exactly as a 24-bit bus does;
   `in_range32`'s wrap guard is retired with the range check and not
   replaced. The masked address is what reaches `am_bus_cpu_cycle`, so
   §23.2's future trace hook sees the address the hardware put on its
   pins.

   > **Annotation, 2026-09-11 — ADR-0024 A1 (R0451, ratified 2026-09-11): a one-line controlled
   > extension (§24.2) — CPU space is not a window.** The one CPU-space
   > cycle the A500 issues, the autovectored interrupt acknowledge
   > (address $FFFFF0 | level << 1, FC = 111), is performed OUTSIDE this
   > table, by `am_memory_iack_cycle`. Its class (ESYNC) is fixed by the
   > cycle's termination (VPA), not by its address, which would otherwise
   > resolve to the System ROM row above as a 2-CCK UNCONDITIONED read.
   > The table's rows, frozen by Francesco on 2026-09-02, are
   > **untouched**.

2. **One shared resolver** feeds all twelve accessors (timed six +
   storage sextet): window, offset, storage kind, timing class, per
   16-bit cycle (U1). Region classes on the TIMED path: `CHIP`
   (storage, arbitrated), `ROM` (storage, read-only — writes ignored,
   H-M5, disclosed), `DEVICE_PLACEHOLDER` (reads $0000, writes ignored,
   H-M3, each window named so its future owner claims it), `UNMAPPED`
   (H-M1: reads $0000, writes ignored). The custom-register window is
   arbitrated **by inference H-M7, not by F-M4** (node0005 addresses
   only chip/slow/ROM/fast — C8); CIA windows time as unconditioned
   until the E clock exists (H-M4) *[R0455, 2026-09-11: that clock exists
   since R0408 — ADR-0024 moved both CIA rows to ESYNC (Amends 1 there);
   this sentence records the R0355 state]*; ROM is **unconditioned** (H-4's
   convention, settled here: no slot-eligibility test, 2 CCK per word
   cycle, no parity wait).
   **The storage sextet is a host API, not a bus (U6/C7):** it resolves
   through the same resolver, but on a non-storage window it does NOT
   silently succeed — it returns a distinct status, because its three
   users are DMA participants, test seeding and observation (§15.7),
   and a silently discarded seed is a test that proves nothing. The
   timed path keeps hardware's silence; the untimed path does not, and
   the asymmetry is deliberate. **This amends ADR-0015 Decision 3's
   "byte-identical to the bench behaviour" description of the sextet —
   a §24.2 controlled redefinition, disclosed here and corrected in
   `am_memory.h`'s doc block in the same release (U8).**

   > **Annotation, 2026-09-11 — ADR-0024 A1 (R0451, ratified 2026-09-11).** The resolver still feeds
   > the twelve accessors and nothing else: the seventh timed entry,
   > `am_memory_iack_cycle`, resolves nothing, because CPU space is not a
   > window (the one-line extension annotated under Decision 1 above).

3. **`am_bus_cpu_cycle` gains the class parameter**:
   `am_bus_cpu_cycle(bus, address, is_write, width, am_bus_access_class_t cls)`
   with `cls ∈ {ARBITRATED, UNCONDITIONED}`. `ARBITRATED` behaves
   exactly as R0352 built it; `UNCONDITIONED` settles debt, skips the
   eligibility loop, grants immediately (still a 2-CCK cycle). One
   charging engine, one new branch, the trace hook unaffected.
   **`UNCONDITIONED` increments `cpu_word_cycles` exactly as
   `ARBITRATED` does (U5/C4).** The count is of **granted word bus
   cycles**, not of arbitrated ones: the boundary charge is
   `published_n/2 − 2·cpu_word_cycles`, so a class that did not count
   would charge its own 2 CCK AND the full remainder, doubling the
   cost of every ROM-resident instruction. What the class changes is
   only whether the eligibility loop runs; the debt, the transfer and
   the accounting are identical. `cls` is validated exactly as `width`
   is — any value outside the enumeration is rejected, never defaulted
   or clamped — and the bus argument-validation test asserts it (C7).
4. **The reset overlay is Memory state**: `int overlay;` plus
   `am_status_t am_memory_set_overlay(am_memory_t *, int active)`.
   **Scope, stated once and precisely (U10): the overlay is a property
   of the DECODE, honoured by the six timed accessors with or without
   a bus attached, and ignored by the storage sextet always.** While
   asserted, reads in $000000–$03FFFF resolve to `rom[]` (one image, no
   repetition — H-M6) and writes there are ignored (F-M2: "must assume
   that memory is not available"). **Init leaves it OFF; reset asserts
   it — power-on is a reset**; `am_machine_reset` therefore performs
   the historical sequence with no extra step, and with a loaded ROM
   the CPU's vector fetches at $0/$4 return the ROM's own ID/JMP
   word-pair and entry point (F-M2) through R0352's timed path.
   **Bench exemption, stated rather than left true by accident (C9):**
   every existing bench suite is unchanged EXCEPT one path — a bench
   suite that executes the RESET instruction turns the overlay on for
   the remaining life of that `am_memory_t`. No suite observes memory
   after RESET today (`test_cpu_reset_stop.c` checks only CPU state),
   so nothing breaks.
5. **The RESET instruction re-asserts the overlay** (F-M2's third
   quote): `handle_reset` calls `am_memory_set_overlay(memory, 1)` —
   the status checked, the call placed before its `pc += 2u` (a
   four-line edit, not one — U9 corrects the cost). **Alternative E,
   recorded per §7.5 (U9):** routing this through a reset-line
   abstraction was considered and rejected — historically RESET
   asserts the RESET line, the peripherals reset, and CIAA's PRA
   returning to its reset state is what restores the overlay; with no
   CIA there is nothing to route through, and building the abstraction
   now would be the speculative complexity ADR-0004/0005 declined
   twice. `handle_reset` → `am_memory_set_overlay` is therefore a
   **disclosed shortcut across a component that does not exist yet**;
   the Custom Chipset milestone, which claims the CIA windows and the
   overlay's clearing policy (Decision 9), **re-routes this call
   through CIAA and must not assume this code already does**.
   `tests/check_bus_discipline.sh` does not detect this call (it
   forbids only storage-sextet calls from `am_cpu.c`) — stated so the
   gap is visible.
6. **ROM contents load explicitly**: `am_memory_load_rom(memory, data,
   size)` — untimed, host-level, full-window or shorter (rest zero);
   `size` greater than the ROM window is **rejected, never truncated**
   (C7); no image ships with the model; tests use synthetic images;
   Kickstart is Francesco's asset at Historical Boot.
7. **The map's population is configuration** (§15.2): the window table
   is const data selected by the machine's provisional reference
   configuration — **512 KB chip, no slow RAM, 256 KB ROM, RTC absent,
   autoconfig empty — reserved to Francesco** and overturnable in one
   line (the PAL precedent). Slow RAM, when configured, is a second
   arbitrated storage window at $C00000 (F-M1/F-M4); its absence today
   means its space follows H-M1.
8. **Disclosed blast radius, measured (C2/U2).** Retiring the range
   check removes the only bench-reachable way to make a CPU memory
   access fail mid-instruction. **421 test functions across 54 files**
   are coupled to it, and enlarging the store alone breaks **1,123
   assertions in 41 of 117 suites** (measured at this Gate; masking,
   unmapped-reads-zero and the overlay add to that figure). These are
   not arguments-validation tests: they validate accessor atomicity
   (ADR-0015 Decision 2) — that a failed access leaves `am_cpu_t`
   byte-for-byte unchanged — a real machine property that must not
   lose its validation (§24.2). **The property is preserved, not
   deleted**, by re-expressing the injection through the project's
   existing test-local `-Wl,--wrap` harness on the six accessors —
   which nothing in the machine model knows exists (§15.7), and which
   reaches the bench suites a bus-based injection cannot (U3). The map
   release's Gate 0 enumerates every affected function; each edit must
   preserve what its test was proving, and a test that becomes vacuous
   is a defect, not a migration.
   **The composed-suite remedy, corrected (C3/U4):** composed suites
   seed BEFORE they reset, and `am_memory_reset` asserts the overlay
   INSIDE `am_machine_reset` — so clearing beforehand is undone and
   clearing afterwards alone is too late for the seeded program at
   $100, which sits under the overlay. The remedy is a **pair**:
   (i) a synthetic ROM carrying F-M2's ID/JMP/entry layout, so the
   reset fetches find real vectors; and (ii)
   `am_memory_set_overlay(&m.memory, 0)` after `am_machine_reset` and
   before the first step — literally Kickstart's own first act (F-M3),
   untimed, costing no CCK, incapable of disturbing the reset trace.
   The reset test's `pc`/`ssp` assertions are rewritten against the
   ROM image's own first two longwords.
9. **Ownership boundaries restated** (§15.6): Memory owns decode,
   storage, overlay state; the Bus owns time; device behaviour in the
   named windows belongs to the milestones that implement those
   devices — this ADR gives them addresses, not behaviour; the CIA
   window's future owner also owns the overlay's *clearing policy*
   (OVL = CIAA PRA bit 0, F-M3), for which Decision 4's setter is the
   seam.

## Consequences

- **The implementation is three Releases** (C1/U15 — the union's
  default, adopted under the continuation instruction; Roadmap §10,
  one architectural concept each; the same weighing ADR-0015
  Decision 11 performed for R0352/R0353): **R0355 the map** (region
  decode + resolver + chip/ROM storage + 24-bit masking + conventions
  H-M1/H-M3/H-M5 + `am_memory_load_rom` + retirement of the interim
  store + the disclosed test-tree migration of C2), **R0356 the bus
  access class** (`am_bus_access_class_t` + the UNCONDITIONED branch +
  H-4's convention + H-M4's CIA-window posture), **R0357 the reset
  overlay** (`overlay` state + setter + `am_memory_reset`'s assertion
  + `handle_reset`'s hook + the composed-suite migration of C3). The
  order is dependency-forced — the class is meaningless without
  regions, and the overlay needs both the ROM window and the class
  before its reset trace is historically charged. Each carries its own
  Gate 0. (Until R0356, R0355's map times every window as ARBITRATED —
  the R0352 engine unchanged — an interim posture disclosed in R0355's
  own documents.)
- New/changed: `am_memory.h/.c` (map, resolver, overlay, load API,
  storage growth), `am_bus.h/.c` (class parameter + unconditioned
  branch), `am_cpu.c` (`handle_reset`'s overlay assert — a four-line
  edit, Decision 5), `am_machine.h` docs. Zero diff expected on
  `am_timing.*`, `am_chipset.*`, `am_status.h`, HAL.
- **Two observable consequences of H-4's convention (C12):** during
  early startup, before OVL is cleared, the CPU pays no parity wait at
  all — every access in $000000–$03FFFF is ROM-classed; and **ROM
  cycles never re-phase the machine** — a 2-CCK cycle preserves `hpos`
  parity, so a machine that enters ROM-resident code mis-phased stays
  mis-phased and pays H-3's denial on every chip-RAM access it makes
  from there. Arbitrated cycles re-phase; unconditioned ones do not.
- **Verified at this Gate (both passes, by hand-trace and by
  execution): ADR-0015 Decision 9's NORMATIVE reset trace survives the
  class change unchanged** — reset begins at `hpos == 0` and consists
  of four back-to-back 2-CCK cycles, which preserve parity, so the
  arbitrated and unconditioned traces coincide exactly: grants at
  `hpos` 0/2/4/6, `cck == 8` after settling, a 12-CCK remainder,
  `cck == 20`.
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
  exercises F-M2's startup sequence literally. (Flag for R0357's own
  Gate 0, P1-R3: a historically-reset CPU loads its SSP from the ROM's
  ID/JMP word-pair — an **odd** value for real Kickstarts; the model's
  A7 handling under an odd SSP is that Gate's own check, not assumed.)
- **Expansion/autoconfig**: a later milestone claims $E80000/$200000
  spaces.
- **H-M2 mirrors**: if Francesco admits schematics as a source, the
  resolver's table absorbs aliases without interface change.
