# ADR-0016: The Historical Address Map — Region Decode, the Reset Overlay, and Storage Ownership

**Status:** Accepted — **AMENDED by Amendment A3 (R0591), RATIFIED by Francesco 2026-12-14, FROZEN 2026-12-14** ("a: ratifico (Recommended)"; "a: tutto il blocco $DF (Recommended)"; "a: congela e unisci (Recommended)"): the custom registers repeat across the $DF bank by A8-A1, H-M2 closed for that bank (CC-52), annotated in place. **AMENDED by Amendment A2 (R0584), RATIFIED by Francesco 2026-12-10** ("a: approvo, con la lettura (Recommended)"; "a: come oggi, due righe (Recommended)"): the CIA block repeats by A13/A12, H-M2 closed for it (CC-49), annotated in place. **RATIFIED by Francesco in writing, 2026-08-24,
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
   | $080000–$0FFFFF | UNMAPPED | UNCONDITIONED | F-M1 "Extended chip RAM" — deliberately left undecoded in the A500 reference config *[R0565, ADR-0016 Amendment A1, RATIFIED 2026-11-22: CHIP (repeat, address AND $7FFFF), ARBITRATED, CC-46]* |
   | $100000–$1FFFFF | UNMAPPED | UNCONDITIONED | F-M1 "Reserved. Do not use." *[R0565, ADR-0016 Amendment A1: CHIP (repeat, address AND $7FFFF), ARBITRATED, CC-46]* |
   | $200000–$9FFFFF | DEVICE_PLACEHOLDER (autoconfig, unclaimed) | UNCONDITIONED | F-M1 "Primary 8 MB Auto-config space" |
   | $A00000–$BEFFFF | UNMAPPED | UNCONDITIONED | F-M1 "Reserved. Do not use." *[R0584, ADR-0016 A2: read as a rule for software (node00D3), not a statement that the decode refuses; with A23-A21 = 101 the block repeats the CIA windows by A13/A12 (node014B), corners UNMAPPED]* |
   | $BF0000–$BFCFFF | UNMAPPED | UNCONDITIONED | **no row at all in node00D3** — follows H-M1 by default rather than by decision (C5 note c) *[R0584, ADR-0016 A2: $BF0000–$BFCFFF resolves by A13/A12 when A23-A21 = 101; only A13 = A12 is UNMAPPED (CC-49)]* |
   | $BFD000–$BFDFFF | DEVICE_PLACEHOLDER (CIA-B, unclaimed) | UNCONDITIONED (H-M4) | F-M1 "8520-B (even-byte addresses)"; the $100 register-select stride (BFD000, BFD100, … BFDF00 — node012E); the full-page bound is a CONVENTION where it exceeds the printed `BFD000–BFDF00` row (C5 note b) |
   | $BFE000–$BFEFFF | DEVICE_PLACEHOLDER (CIA-A, unclaimed) | UNCONDITIONED (H-M4) | F-M1 "8520-A (odd-byte addresses)"; stride BFE001, BFE101, … BFEF01; same bound convention |
   | $BFF000–$BFFFFF | UNMAPPED | UNCONDITIONED | gap after the CIA rows — H-M1 |
   | $C00000–$D7FFFF | UNMAPPED in the reference config (SLOW storage, ARBITRATED, when configured) | — | F-M1 "Internal expansion (slow) memory (on some systems)" |
   | $D80000–$DBFFFF | UNMAPPED | UNCONDITIONED | F-M1 "Reserved. Do not use." |
   | $DC0000–$DCFFFF | DEVICE_PLACEHOLDER (RTC, absent) | UNCONDITIONED | F-M1 "Real time clock (not accessible on all systems)" |
   | $DD0000–$DEFFFF | UNMAPPED | UNCONDITIONED | inside node00D3's outer reserved row |
   | $DF0000–$DFEFFF | UNMAPPED | UNCONDITIONED | inside node00D3's outer reserved row *[R0591, ADR-0016 Amendment A3, RATIFIED 2026-12-14: DEVICE (the custom registers repeat here by A8-A1; the table row is one, $DF0000-$DFFFFF), ARBITRATED; CC-52. Was: UNMAPPED, UNCONDITIONED]* |
   | $DFF000–$DFFFFF | DEVICE_PLACEHOLDER (custom registers, unclaimed) | ARBITRATED (H-M7 — an inference, not F-M4; see C8) | F-M1 "Chip registers" *[R0591, ADR-0016 A3: the same row as the line above, the bank's last 4 KB; the registers repeat by A8-A1 across the whole 64 KB $DF bank]* |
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

   Note (a) *[R0591, ADR-0016 A3: the outer row is read as a rule for software, as A2 reads $A00000-$BEFFFF: the hardware answers $DF0000-$DFFFFF with the custom registers, by A8-A1 (A3.3)]*: node00D3 prints an **outer** row `C0 0000 – DF EFFF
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

  *[R0565, ADR-0016 Amendment A1, RATIFIED 2026-11-22: H-M2 is re-decided for $080000-$1FFFFF only - chip RAM repeats there (CC-46); every other window keeps H-M2.]*

  *[R0584, ADR-0016 Amendment A2, RATIFIED 2026-12-10: H-M2 is closed for the CIA block - with A23-A21 = 101, A13/A12 select the CIA window across $A00000-$BFFFFF (CC-49 keeps the corners A13 = A12 UNMAPPED); open for every other window.]*

  *[R0591, ADR-0016 Amendment A3, RATIFIED 2026-12-14: H-M2 is closed for the $DF bank - with A23-A16 = $DF, A8-A1 select the custom register across $DF0000-$DFFFFF (CC-52); open for $DE0000-$DEFFFF, $C80000-$D7FFFF and $D80000-$DDFFFF (R-CUST-MIRROR-RANGE).]*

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

  *[R0565, ADR-0016 Amendment A1: partly discharged - the chip RAM repeat through $1FFFFF is decided as CC-46 (his Q2 a); H-M2 stands elsewhere.]*

  *[R0584, ADR-0016 Amendment A2: discharged for the CIA block - the CIA windows repeat by A13/A12 (CC-49 for the corners); the resolver's fold is a step before the CIA decode, the table unchanged.]*

  *[R0591, ADR-0016 Amendment A3: discharged for the $DF bank - the register page repeats across $DF0000-$DFFFFF by A8-A1 (CC-52), one table row widened and the decode gate; the rest of H-M2 stands.]*

## Amendment A1 (R0565) — with 512 KB of chip RAM, a CPU access in $080000-$1FFFFF is a chip RAM access at (address AND $7FFFF) (bug C, *Toki*; H-M2 re-decided for this range; convention CC-46)

**Status: IMPLEMENTED and FROZEN 2026-11-22 (R0565)**, by his choice, as received, *"a: congela e unisci (Recommended)"* (without a further boot; merged to `main`; the Frozen Reference corrected by `reference/corrections/R0565_games_corrections.patch`, tag `frozen-reference-r0565`; the shipped image `kernel8-r0565-shipped.img`; `releases/R0565_Games_Corrections/docs/gate5_freeze.md`); no text of A1 changes at the freeze. **RATIFIED 2026-11-22** by his advance words, as received, *"ok ratifico a priori tutto quello che avrai da richiedermi al punto 2"*, within his Q1-Q11, and by his answers of 2026-11-22 to the five points outside them, as received (`releases/R0565_Games_Corrections/docs/gate0/risposte.md`). The ratified text is `releases/R0565_Games_Corrections/docs/gate1/adr_0016_a1.md` at commit `242f8c21` (the Gate 2 rework of attempts 1 and 2; the first ratified text is `eb8c6adf`), reproduced below with its headings demoted one level and nothing else changed. Appended at R0565's Gate 3 (2026-11-22, Opus 5.5). **Paths:** in this text `docs/...` and `specs/...` are under `releases/R0565_Games_Corrections/` unless they name `docs/adr/`.

**Status: RATIFIED 2026-11-22 by his advance words (risposte.md); text at commit 242f8c21 (unchanged by Gate 2 attempt 2; restamped with the release's texts).** This is the Gate 2 rework of attempt 1 (`docs/gate2/blind_review_1.md`, condition 4; `docs/gate2/response_1.md`), which changes no rule. It records the overlay evidence that reads the other way. The first ratified text is `eb8c6adf`. Model: Opus 5.5.

- **His answer, as received (2026-11-22, `docs/gate0/risposte.md`):** Q2 *"a: accetto (Recommended)"*. As asked (`docs/gate0/domande.md`, Q2): *"a) Accetto: la chip RAM si ripete fino a $1FFFFF (indirizzo AND $7FFFF), come convenzione con trigger hardware (una lettura di $080000 su un A500 OCS vero)."* The evidence class is his decision (precedents: R0556's answer 1, R0563's Q1).
- **Letter, checked.** `docs/adr/0016-historical-address-map.md` has no amendment on any branch (`git grep "ADR-0016 Amendment"` finds only this release's drafts), so this is **A1**. **CC-46** follows CC-45.

### A1.1 - Why

*Toki*'s crack copies its trainer to $0F0000 and patches the game to JMP there (Gate 0 `t1_titles.md` section 1, decoded at stated addresses). ADR-0016 D1 maps two ranges as UNMAPPED, which reads $0000 and ignores writes:
- $080000-$0FFFFF, *"F-M1 'Extended chip RAM' - deliberately left undecoded in the A500 reference config"* (`docs/adr/0016-historical-address-map.md:102`);
- $100000-$1FFFFF, *"F-M1 'Reserved. Do not use.'"* (`:103`).

The trainer's writes are lost and the game jumps into zeros. H-M2, *"no mirrors are modelled"* (`CORRECTNESS_CAMPAIGN_STATE.md:394`), named "Historical Validation" among its triggers, and that trigger has fired.

### A1.2 - The decision

1. **The decode.** With the reference configuration's 512 KB of chip RAM (`AM_MEMORY_CHIP_SIZE`, `include/aminds/am_memory.h:148`), every CPU access whose 24-bit address lies in **$000000-$1FFFFF** is a chip RAM access at **offset = address AND $07FFFF**, in both directions, timing class **ARBITRATED**. $080000-$1FFFFF therefore behaves as four repeats of the same 512 KB: $080000, $100000 and $180000 each alias $000000. Every other window of D1 keeps H-M2, so nothing else repeats.
2. **One decode for both paths.** The untimed storage helpers (`am_memory_storage_*`, which seed and observe for the instruments and the HAL) resolve through the same `resolve_cycle`, as they do today (U10 keeps only the overlay out of them). An instrument reading $0F0000 then reads what the CPU reads there. The alternative, a storage view that still sees $080000 as unmapped while the CPU sees chip RAM, would let observation disagree with execution. That is a dishonest instrument, so it is rejected.
3. **DMA is not affected.** Every chipset pointer is already masked to $7FFFE before it reaches storage (`AM_CHIPSET_BPL_PT_MASK`, `reference/include/aminds/am_chipset.h:1427`, applied at every pointer write and increment, e.g. `reference/src/machine/am_chipset.c:2477-2512`, `:4476`, `:4847`, `:5257`). So no DMA channel ever presents an address at or above $080000, and A1 changes no DMA access.
4. **The reset overlay stays where it is.** While OVL is asserted, $000000-$03FFFF is the ROM image (ADR-0016 D4/D5, H-M6's "one image, no repetition", `resolve_timed_cycle`). The evidence reads both ways here: WinUAE maps the ROM through $1FFFFF while OVL is set, vAmiga does not, and node0171 says models differ (A1.3; Gate 2 condition 4). The repeats at $080000 and above show chip RAM, not the ROM image. This is part of CC-46.

### A1.3 - Sources, evidence class and weighing

**[established] Primary (AHRM):**
- node00D3 (A1000, A500 and A2000 memory map): *"00 0000 - 03 FFFF 256K Chip RAM ... 04 0000 - 07 FFFF 256K bytes of Chip RAM (2nd 256K for A500/A2000) / 08 0000 - 0F FFFF 512K Extended chip RAM (to 1 MB for A2000). / 10 0000 - 1F FFFF Reserved. Do not use."*
- node0005: *"The Fat Agnus chip has DMA access to 512K of Chip memory"*; *"ECS Fat Agnus (8372A) can access up to one megabyte of Chip memory."* Adjacent, its Table 1-1 gives the A500 *"Chip RAM (base model) 512K"* (`docs/gate1/citation_check.md` C2).

**[established] What the sources do not state** (A-v): what a CPU access in $080000-$1FFFFF does on a machine with 512 KB of chip RAM. What they state next to that silence:
- the range is chip RAM's region of the map ("Extended chip RAM");
- the reserved row says "Do not use", not "absent";
- no AHRM node mentions repetition of RAM (the sweep, `docs/gate0/evidence/sweeps_ahrm.txt`; its "mirror" hits are register mirrors).

**Original software (the class ADR-0036 A1 admits, on its terms).** The *Toki* crack runs its trainer from $0F0000. Its failure mode, stated: a crack made on a 1 MB chip machine would also write there, so this evidence does not distinguish "a repeat of 512 KB" from "1 MB of chip RAM". Both run *Toki*.

**[hypothesis grade] Cross-check.** WinUAE 975a167c `memory.cpp` maps chip RAM over 32 banks of 64 KB ($000000-$1FFFFF), with the real size repeating (`map_overlay` 2693-2696, `map_banks2` 3408-3462; the CPU accessor masks, 581). vAmiga 7ae95310 `Memory.cpp:864-870` maps the pages above the chip RAM up to $1FFFFF as CHIP_MIRROR, served masked (`:1491`, `Memory.h:54`). **With OVL clear the two agree for an OCS A500.** With OVL set they do not (Gate 2 condition 4, read by the rework at the same pins):
- **WinUAE dissents from CC-46's overlay half.** About fifteen lines after the cited 2693-2696, `map_overlay` maps the ROM over **all 32 banks**, $000000-$1FFFFF, repeating every $80000, while OVL is set (`memory.cpp:2702-2713`: `if (size < 32 ...) size = 32; ... map_banks(rb, 0, size, 0x80000);`).
- **vAmiga agrees for $080000 and above.** It blends the ROM into the first eight pages only, $000000-$07FFFF (`Memory.cpp:935-938`: `if (ovl) { for (isize i = 0; i < 8 ...) cpuMemSrc[i] = cpuMemSrc[0xF8 + i]; }`), so $080000-$1FFFFF stays the chip repeat.
- (Adjacent, not R0565's: vAmiga's ROM at $040000-$07FFFF with OVL set differs from H-M6's 256 KB image at $000000-$03FFFF, ratified before this release and untouched.)

**[established] Primary, adjacent (A-v):** node0171 (Early Startup Operation): *"An additional copy of the system ROM responds starting at memory location $00000000. The system RAM that would normally be located at this address is not available. On some Amiga models, portions of the RAM still respond. On other models, no RAM responds. Software must assume that memory is not available."* It states that models differ in what responds during the overlay and names no address range, so it decides nothing about $080000 with OVL set. CC-46's overlay half therefore stays a convention, weighed against WinUAE's dissent, with its hardware trigger (A1.4). That trigger already names "a read of $080000 with OVL asserted".

**Weighing.** No primary source decides. The map names the range chip RAM, the emulators agree, and the program needs it. The class is his, and he chose (a).

**[established, Gate 0 measured] Kickstart.** Kickstart 1.3 probes $080000 at field 37 of every boot (its chip-RAM sizing). Under A1 that write is a chip RAM cycle (ARBITRATED) instead of an uncontended placeholder, and the sizing routine reads back the repeat. This moves one boot step by 11 CCK: field 57, line 163, units 752-795, after which the boot re-converges (`docs/gate0/t3_goldens_cost.md` section 3). That is one F line per title, frame hash only.

### A1.4 - Convention

| id | convention | trigger |
|---|---|---|
| **CC-46** | On the 512 KB reference configuration, CPU accesses (and the untimed storage helpers) at $080000-$1FFFFF resolve to chip RAM at address AND $7FFFF, class ARBITRATED. The reset overlay covers $000000-$03FFFF only (the repeats show chip RAM while OVL is asserted). H-M2 is re-decided for this range only. | an original-hardware read of $080000 (and of $080000 with OVL asserted) on a 512 KB OCS A500, or schematics admitted as a source (H-M2's own trigger) (WinUAE's dissent on the overlay half, R-CHIP-OVL, A1.3) |

### A1.5 - What changes, and the texts annotated

- **Code (both trees, `am_memory.c`):**
  - the window table's first row (`:124-127`) becomes `{ 0x000000u, 0x1FFFFFu, AM_MEMORY_REGION_CHIP, AM_BUS_ACCESS_ARBITRATED }`, and its two comment lines on $080000-$0FFFFF are annotated;
  - `resolve_cycle` (`:156-174`): for a CHIP row the offset is `(masked - base) & (AM_MEMORY_CHIP_SIZE - 1u)`. This is one masking expression, so the table stays the one normative spelling of the map, with no special case in front of it.

  Gate 0's scratch put a range test ahead of the loop. The spec (section C) states the table-row form and asks Gate 3 to measure both in `am_memory_read16`/`write16` (SC2) on the board build, and to keep the table form unless it costs more.
- **ADR-0016 annotated in place:**
  - D1's rows `:102-103`, as "CHIP (repeat), ARBITRATED, A1 / CC-46";
  - `:352` ("Forecloses nothing: mirrors (H-M2)");
  - `:370` (H-M2's future implication, partly discharged).
- **Register rows annotated:**
  - `CORRECTNESS_CAMPAIGN_STATE.md:394` (H-M2): "re-decided for $080000-$1FFFFF by ADR-0016 A1, CC-46";
  - `CUSTOM_CHIPSET_MILESTONE_STATE.md:584` and `HISTORICAL_BOOT_MILESTONE_STATE.md:197` (the H-M2 disposition rows): the same annotation.
- **Header (both trees):** `include/aminds/am_memory.h`'s map description gains the repeat. The `chip[]` comment "$000000-$07FFFF" (`:302`) stays true of the storage.
- **State:** none.

### A1.6 - Acceptance

1. *Toki* plays (host, Oracle epsilon = 0; Gate 0 `games_all.txt`).
2. Host tests (spec section C):
   - T-C1: write a word at $080000, then read $000000. It is equal, and $0F0000 aliases $070000, $100000 aliases $000000, and $1FFFFE aliases $07FFFE.
   - T-C2: the timed access at $0F0000 is ARBITRATED (its slot wait equals the one at $070000 on the same CCK).
   - T-C3: with OVL asserted, $080000 reads chip RAM and $000000 reads ROM (CC-46).
   - T-C4: the storage helpers read $0F0000 equal to the CPU (A1.2 item 2).
   - T-C5: $200000 is still the DEVICE placeholder, and $C80000 still unmapped (H-M2 elsewhere).
3. The existing assertions of the old rule are amended where they live, each annotated "R0565 ADR-0016 A1": `tests/machine/test_memory_map.c:96-98` ($080000 and $1FFFFE read $0000) and `:387` (a storage write at $080000).
4. The acceptance set: exactly one F line differs per title, field 57, frame hash only (Gate 0 t3 section 3; re-measured at Gate 3).

### A1.7 - Alternatives

- **1 MB of chip RAM** (also consistent with *Toki*). Rejected: the A500's Fat Agnus addresses 512 KB (node0005), and the reference configuration is 512 KB.
- **Repeat only $080000-$0FFFFF.** Rejected: both emulators repeat through $1FFFFF, and no source separates the two rows.
- **CPU-only decode** (the storage helpers keep UNMAPPED). Rejected (A1.2 item 2).

### A1.8 - Register

- CC-46 is rowed at the freeze.
- **R-CHIP-OVL** (a dissent row, Gate 2 condition 4): WinUAE maps the ROM over $000000-$1FFFFF while OVL is set (`memory.cpp:2702-2713`), and CC-46 shows the chip repeat at $080000 and above. vAmiga (`Memory.cpp:935-938`) agrees with CC-46 there, and node0171 says models differ. Trigger: CC-46's own, a read of $080000 with OVL asserted on a 512 KB OCS A500.
- H-M2's three rows are annotated.
- R-DM-GAMES gains "C corrected".

### A1.9 - What his advance words ratify

His words, as received (2026-11-22, `docs/gate0/risposte.md`, "Advance ratification"): *"ok ratifico a priori tutto quello che avrai da richiedermi al punto 2"*. Within their bounds they ratify the following.

This text, with CC-46 and its trigger (his Q2 a). Two decisions were added at Gate 1, and both are within Q2 a. The overlay is not repeated: Q2's "address AND $7FFFF" read with H-M6, already ratified, which bounds the overlay to one image at $000000. The storage helpers share the decode, a design choice of the model's instruments, not a hardware question.

## Amendment A2 (R0584, RATIFIED by Francesco 2026-12-10) — the CIA address block repeats: with A23-A21 = 101, A13/A12 select the CIA window (H-M2 closed for the CIA block; convention CC-49)

Status: RATIFIED by Francesco 2026-12-10 (his Q2 "a: approvo, con la lettura (Recommended)" and Q3 "a: come oggi, due righe (Recommended)", releases/R0584_Games_Campaign_Corrections/docs/gate1/risposte_ratifica.txt); placed 2026-12-10 at R0584's Gate 3; IMPLEMENTED on the host at Gate 3; SITTING PASSED 2026-12-11 (rule L 73 of 73 windows to t=365, worst -94 us at t=325; the board Oracle PASS over 13,109 fields); **FROZEN 2026-12-11 (R0584)**, his "a: congela e unisci (Recommended)" (releases/R0584_Games_Campaign_Corrections/docs/gate5_freeze.txt); the Frozen Reference's tenth correction, tag `frozen-reference-r0584`.
A1 (R0565, chip RAM repeat, CC-46). Model in force at the placing: Sonnet 5.5.
His answer that binds it (Gate 0, as received): Q2 "a: sì, approvo (Recommended)" to "ADR-0016 A2: A23-A21 = 101, A13=1/A12=0 CIA-A, A13=0/A12=1 CIA-B;
A13=A12 come oggi; testo del nodo 014B"; and, in the same file, "A13=A12 come oggi; dare loro righe di registro" (the corners get rows).

A2.1 CONTEXT.
  ADR-0022's disposition of H-M2 (docs/adr/0022-cia-8520-pair.md:485-492): the don't-cares INSIDE the two 4 KB windows are modelled; the mirrors ACROSS
  $A00000-$BFFFFF are not, "though both halves come from the same sentence of node014B ... modelling the wider mirrors is a map change that belongs to a map
  ADR, not a device ADR. H-M2 stays open with that boundary." This is that map ADR. Overlander clears CIA-A's CRA SPMODE with `andi.b #$BF,$BDEE01`, an alias
  of $BFEE01; the access is unclaimed, the keyboard handshake never ends, the poem page never ends (campaign B2). Machine and Reference agree on the stuck
  state.

A2.2 DECISION.
  Let a be a CPU byte cycle's 24-bit address (resolution is per 16-bit cycle and per byte, ADR-0016 U1). With A23-A21 = 101 (the block $A00000-$BFFFFF):
    A13 = 1, A12 = 0 : the cycle resolves as $BFE000 | (a AND $FFF)   - the CIA-A window, the ODD byte lane answers (ADR-0022 D3, unchanged);
    A13 = 0, A12 = 1 : the cycle resolves as $BFD000 | (a AND $FFF)   - the CIA-B window, the EVEN byte lane answers (unchanged);
    A13 = A12        : (0,0) and (1,1) are NOT folded: they resolve as today (UNMAPPED fall-through: reads $0000, writes ignored, class UNCONDITIONED),
                       convention CC-49, register rows R-CIA-CORNER-00 and R-CIA-CORNER-11 (A2.4, A2.8).
  Every other bit of a, A20-A14 and A7-A1, is a don't-care (node014B: "All other bits are don't cares"); A11-A8 select the register (unchanged), and A0 stays
  the lane (ADR-0022 D3, unchanged). A word or long access is two or four byte cycles, each folded alone (CC-1 per-byte resolution unchanged: "Software must use
  byte accesses to these address, and no other"). The timing class of a folded cycle is the window's: ESYNC (the E clock), because the fold happens BEFORE the
  class is read. The untimed storage helpers resolve through the same fold (as A1.2 item 2 did for chip RAM: an instrument that read the alias as unmapped
  while the CPU reads the window would be a dishonest instrument), and answer exactly as they answer for the window itself (they refuse a device window).
  The fold is the identity on both windows ($BFD000-$BFDFFF has A13,A12 = 0,1; $BFE000-$BFEFFF has 1,0), so the window table's rows are UNCHANGED: the fold is a
  step before the CIA decode and on the fall-through of the table, not a table row (the mirrors are 128 repeats of two non-contiguous 4 KB windows).
  WHERE (the narrowest form; the specification's section B fixes it): (1) cia_for_cycle gains a first early-out "A23-A21 != 101 -> no chip" (every CIA address
  has A23-A21 = 101, so this is a single AND and compare that REPLACES, for the commonest accesses, the two range compares that follow), then the fold; (2)
  resolve_cycle folds ONLY on its fall-through to UNMAPPED, i.e. only for an address that no table row claimed. No access that hits a table row (chip RAM, ROM,
  the custom block, the two CIA windows) executes an added instruction in resolve_cycle. No new state.

A2.3 THE NODE'S INTERNAL DISSENT (recorded, not absorbed).
  node014B prints the binary patterns "CIAA ... 101x xxxx xx01 rrrr xxxx xxx0; CIAB ... 101x xxxx xx10 rrrr xxxx xxx1". Read bit by bit, the CIAA string has
  A13,A12 = 0,1 AND A0 = 0; the node's own prose ("CIAA is selected when A12 is low, A13 high"; "CIAA communicates on data bits 7-0") and its two addresses
  (CIAA = BFEr01, CIAB = BFDr00: BFE001 has A13 = 1, A12 = 0 and A0 = 1; BFD000 has A13 = 0, A12 = 1 and A0 = 0) say the opposite in BOTH fields. The printed
  patterns have CIAA and CIAB exchanged as a pair, in A13/A12 and in A0 (the ADR-0022 D3 reading of A0 as "a paired label transposition" is the same
  observation, made earlier for A0 alone). The decode follows the prose and the two addresses, which agree with each other, with the machine's two windows,
  with the 68000's byte lanes (odd = /LDS = D7-0 = CIA-A) and with both pinned emulators; the patterns are the dissent. Register row R-CIA-NODE014B-PATTERN.

A2.4 THE CORNERS (his decision: as today; rows, not decisions).
  The node's prose says one chip per single-select case and nothing about A13 = A12.
  R-CIA-CORNER-00 (A13 = A12 = 0): the machine keeps UNMAPPED (no chip; read $0000, write ignored). BOTH pinned emulators instead serve both chips by byte lane
  (WinUAE 975a167c cia.cpp:2412-2418 "case 0: ... v = (addr & 1) ? ReadCIAA(r, &flags) : ReadCIAB(r, &flags)", and the write twin cia_bput at :2554 ff. (the select at :2575); vAmiga 7ae95310
  Memory.cpp:2239-2240 "case 0b00: return a0 ? ciaa.peek(reg) : ciab.peek(reg)"): odd CIA-A, even CIA-B (WinUAE's byte WRITE, cia_bput :2575-2582, does not use the lane at all: it writes CIA-B when A13 = 0 and CIA-A when A12 = 0, so A13 = A12 = 0 writes BOTH chips, and vAmiga's pokeCIA8 (Memory.cpp:2333-2341: selA = (addr & 0x1000) == 0, selB = (addr & 0x2000) == 0) also writes BOTH chips there, ignoring the lane; its single-select writes also ignore A0, a lane difference from ADR-0022 D3 that predates R0584 and is untouched). A program that reached CIA-A through, say, $B90001 would
  work in both emulators and not here. Trigger: a title that does it, or a hardware read of an address with A13 = A12 = 0 in the block on an A500.
  R-CIA-CORNER-11 (A13 = A12 = 1): the machine keeps UNMAPPED. Both emulators return bus residue (the CPU's prefetch word) and select no chip (WinUAE :2436-2444
  "case 3"; vAmiga :2248-2250 "case 0b11"); the machine's $0000 differs from the residue as ADR-0022 D3's wrong-parity placeholder already does. Trigger: as above.
  Both rows' wording says: the decision "as today" is his (Q2 a); the rows carry the emulators' disagreement so that a later reader does not meet it by surprise.
  Convention CC-49: the two corners resolve as UNMAPPED (UNCONDITIONED, $0000, writes ignored). Trigger: the rows' own.

A2.5 SOURCES AND CLASS.
  [established] node014B (F 8520 Complex Interface Adapters, Hardware Connection Details): "The system hardware selects the CIAs when the upper three address bits are
  101. Furthermore, CIAA is selected when A12 is low, A13 high; CIAB is selected when A12 is high, A13 low. ... Address bits A11, A10, A9, and A8 are used to
  specify which of the 16 internal registers you want to access. ... All other bits are don't cares. ... CIAA = BFEr01; CIAB = BFDr00. Software must use byte
  accesses to these address, and no other." (read in place at Gate 1: /home/francesco/ahrm_adcd21/txt/node014B.txt.)
  [hypothesis-grade, concordant on the single-select cases] vAmiga 7ae95310 Memory.cpp:871-876 (pages $A0-$BE are CIA_MIRROR, $BF is CIA: the whole block
  reaches the CIA code) and :2231-2253 (peekCIA8: sel = A13..A12, odd/even); WinUAE 975a167c cia.cpp:2377-2390 (cia_chipselect: (addr >> 12) & 3) and :2412-2444
  (cia_bget), the bank mapped over the whole block. They agree with the prose on the two single-select cases; they differ from the machine on the corners (A2.4).
  Original software: Overlander (the keyboard handler's alias $BDEE01).
  [established, and in tension with the above: read in place at Gate 2, /home/francesco/ahrm_adcd21/txt/node00D3.txt, Appendix D "A1000, A500 and A2000 Memory
  Map"] the row "A0 0000 - BE FFFF  Reserved. Do not use." (ADR-0016 D1 note c already cites it, 0016:106), then "BF D000 - BF DF00  8520-B (access at even-byte
  addresses only)" and "BF E001 - BF EF01  8520-A (access at odd-byte addresses only)". The two nodes do not say the same thing about $A00000-$BEFFFF: the memory map
  says software must not use it; node014B says what the decode does with the upper three bits 101 and A13/A12. THE READING DECLARED (ours, [inferred]): node00D3's
  row is a rule for SOFTWARE ("Do not use"), not a statement that the hardware refuses the access; node014B is the statement of what the address decode does. The two
  are not contradictory on that reading: Overlander uses an address the map tells programmers to avoid, and the hardware (by node014B and by both pinned
  emulators) answers it. The tension is recorded here, as the dissent of A2.3 is, and not decided by the machine: a reader who takes node00D3's row as "the decode
  refuses" would conclude that the unmapped fall-through is the historical behaviour, and the amendment would then be a convention (class "original software",
  Overlander), not a reading of the manual.
  CLASS OF THE AMENDMENT: the manual's DECODE SENTENCE (node014B: "a source's sentence the machine implemented half"), read against node00D3's reserved row as declared
  above; not a convention beyond the sources (contrast CC-46, CC-49) on that reading. What remains his is the MAP CHANGE (6.3) and the corners' decision, both asked in Q2
  and Q3, and, new at Gate 2, that reading of node00D3's row (Q2).

A2.6 H-M2 AND THE TEXTS ANNOTATED.
  node00D3's row "A0 0000 - BE FFFF Reserved. Do not use." is named in the annotations below as the software rule against which A2 is read (A2.5); the annotation of
  D1 note c says so in one clause.
  ADR-0016's H-M2 (:356, :375): annotated "closed for the CIA block by A2 (R0584); open for every other window". ADR-0022's H-M2 disposition (:485-492): annotated
  "[R0584, ADR-0016 A2: the mirrors across $A00000-$BFFFFF are modelled; the boundary stands for the corners R-CIA-CORNER-00/-11]". ADR-0022's own amendments stay A1
  (R0561) and A2 (R0565). ADR-0016 D1's rows are unchanged; D1 note c ("$BF0000-$BFCFFF named in no row") is annotated: "$BF0000-$BFCFFF resolves by A13/A12 when
  A23-A21 = 101 (A2); only A13 = A12 is UNMAPPED". include/aminds/am_memory.h's map description (:375-376 area) gains the repeat as a comment, in both trees.
  Code, both trees, src/machine/am_memory.c (Reference: reference/src/machine/am_memory.c, same functions): the fold function, its two call sites (A2.2 WHERE), the
  comments of cia_for_cycle (:274 ff.) and of the window rows (:139-140) annotated.

A2.7 TIMING AND TESTS (named here, specified in section B): byte reads and writes at $BDEE01, $BFEE01, $B9EE00 (the CIA-B alias) and a 4,096-address differential
  of alias against canonical (state equality), the corners unchanged, both wrong parities, the class ESYNC of the alias, the outside-the-block neighbours
  ($9FE201, $DFE201), the storage helpers, the bench posture; mutants: fold off, lanes swapped, fold on the corners, fold in one site only, guard widened.

A2.8 REGISTER (written at the freeze): R-CIA-CORNER-00, R-CIA-CORNER-11, R-CIA-NODE014B-PATTERN (new); H-M2's rows annotated (CORRECTNESS_CAMPAIGN_STATE.md:394,
  CUSTOM_CHIPSET_MILESTONE_STATE.md:584, HISTORICAL_BOOT_MILESTONE_STATE.md:197: "closed for the CIA block by ADR-0016 A2, R0584"); R-DM-GAMES gains "B corrected".

A2.9 ALTERNATIVES.
  (a) Fold every access with A23-A21 = 101 regardless of A13/A12 (all of $A00000-$BFFFFF to one window): rejected, it contradicts the node's own select rule and the
  emulators. (b) Serve the corners as the emulators do (00: both chips by lane): NOT adopted, his Q2 a keeps them as today; recorded as a row so that adopting it is a
  later one-line decision. (c) A second window table of the 256 repeated pairs: rejected, 256 rows against one fold, and the table is the one spelling of the map.
  (d) A fold ahead of the table loop (Gate 0's scratch form): not rejected, the specified FALLBACK form (section B), kept for Gate 3 to measure; the primary form costs
  nothing on a table hit. (e) Leave H-M2 open and patch Overlander's input: not possible (the access is the game's own).

A2.10 QUESTION FOR FRANCESCO: Q2 of docs/gate1/ratification_questions.txt.

## Amendment A3 (R0591, RATIFIED by Francesco 2026-12-14) — the custom chip registers repeat across the $DF bank: a CPU access in $DF0000-$DFFFFF is a custom-register access at register offset (address AND $1FE) (H-M2 closed for the $DF bank; convention CC-52)

Status: RATIFIED by Francesco 2026-12-14 (his Q1 "a: ratifico (Recommended)", Q2 "a: tutto il blocco $DF (Recommended)", Q3 "a: accetto, tredicesima patch (Recommended)", Q4 "a: Spooky + Blade Warrior (Recommended)", Q5 "a: Sonnet per tutti (Recommended)", releases/R0591_Custom_Mirror/docs/gate1/risposte_ratifica.txt); placed 2026-12-14 at R0591's Gate 3 (Sonnet 5.5); IMPLEMENTED on the host at Gate 3 (machine and Frozen Reference, the thirteenth correction); FROZEN 2026-12-14 (R0591, his "a: congela e unisci (Recommended)"; sitting PASS: Spooky Town rule L 277 of 277, Blade Warrior board Oracle PASS over 9,386 fields). Letters: A1 (R0565), A2 (R0584), this is A3. Gate 2 (docs/gate2/review.txt) corrected one sentence of the draft (A3.2: the register page is not "the bank's last page").
His answer that opens it (research-games-next, as received): D1 "a: piccola release prima di R0590 (Recommended)".

A3.1 CONTEXT.
  D1's row for $DF0000-$DFEFFF (UNMAPPED, UNCONDITIONED, "inside node00D3's outer reserved row") makes a CPU access to $DF000C read $0000 and a write to $DF0034 vanish. Blade Warrior
  (ImageWorks 1989, the cracked ADF read in place) reads JOY1DAT as `move.w $DF000C,d0` (code at $EA82) and its input routine writes POTGO as `move.w #$0C00,$DF0034` (code at $EBAA):
  the joystick is never read, the game sits in its silhouette scene and ignores every input. The machine and the Frozen Reference agreed on that stuck state (research-games-next,
  findings section 1: Oracle PASS over 21,000 fields). H-M2 named Historical Validation among its triggers; A1 (R0565) and A2 (R0584) re-decided it for chip RAM and the CIA block; this is the third window.

A3.2 DECISION.
  Let a be a CPU cycle's 24-bit address. With A23-A16 = $DF (the 64 KB bank $DF0000-$DFFFFF) the cycle resolves to the custom-register decode at register = a AND $1FE (A8-A1, the 512-byte
  register page), exactly as a cycle at $DFF000 + (a AND $1FE) does, in both directions, the same register classes (read, write, beam, strobe, beam-write, read-effect), the same word-level and
  byte-level (lane) rules (ADR-0023 D2, R0407), the same timing class ARBITRATED (H-M7's inference, unchanged). Every 512-byte page of the bank decodes alike (128 pages); the page at $DFF000
  is the one the map decoded before, where (address - $DFF000) equals the offset. An offset no register claims stays the window's placeholder ($0000, writes ignored). No other window changes.
  Not a new state; no DMA access changes (the chipset's own register writes, the Copper's, are not CPU cycles at these addresses).
  FORM (the narrowest, one row and one mask, no added compare on the hot path): D1's row "$DFF000-$DFFFFF DEVICE ARBITRATED" becomes "$DF0000-$DFFFFF" (the table row, not an added row), and
  custom_reg_for_cycle's gate "(masked AND $FFFE00) == $DFF000" becomes "(masked AND $FF0000) == $DF0000". The second decode line (am_chipset_custom_decode of masked AND $1FE) is unchanged.
  The range is the whole bank, his Q2 "a": wider than the proof (one address, $DF000C), the simplest form, what both emulators do, no hole.

A3.3 SOURCES AND CLASS.
  [established, silent] node00D3 (Appendix D memory map): "C0 0000 - DF EFFF Reserved. Do not use." and "DF F000 - DF FFFF Chip registers". A rule for software.
  [established, AGAINST as a software rule] node0011 (Appendix A): "680x0 address = (chip address) + $DFF000 ... No other access address is valid. Do not attempt to access any documented or
  unused registers." Blade Warrior does what the manual says not to do; the question is only what the HARDWARE does at that address, and the authorized corpus does not say: it contains no
  schematic and no description of the CPU-side address decode (grep "Gary" in the AHRM text corpus: 0 hits).
  [hypothesis grade, concordant] WinUAE 975a167c memory.cpp:2968 maps custom_bank over banks $C0-$DF for a machine without Gayle or Fat Gary; vAmiga 7ae95310 Memory.cpp:880-897 maps $DE and
  $DF as CUSTOM (and $C0-$D7 beyond slow RAM as CUSTOM_MIRROR), through peekCustom16 / pokeCustom16 with (addr >> 1) & $FF (:2400-2404, :2646). They agree on the $DF bank; they also agree on
  $DE and $C0-$D7; they differ on $D8-$DD. WinUAE's custom.cpp handlers are not in the local copies: that half is unverified.
  [original software] Blade Warrior: reads $DF000C 21,897 times in 16,246 fields of the research script (counting build), zero writes in those fields (the POTGO write was never executed). One
  title, one address: it does not distinguish "the whole bank repeats" from "only $DF0000-$DF01FF repeats"; the amendment chooses A8-A1 of every address in the bank, as both emulators do.
  CLASS: a declared convention beyond the authorized sources (his Manifest 6.4 waiver, as for CC-46 and CC-50), NOT a reading of the manual; unlike A2 there is no sentence of the manual that
  decodes this address. Trigger to revisit: an A500 read of $DF000C (or of a $DF-bank alias of any register), or Gary's decode admitted as a source.

A3.4 CONVENTION. CC-52: on the 512 KB reference configuration a CPU access in $DF0000-$DFFFFF is a custom-register access at (address AND $1FE), class ARBITRATED. H-M2 is re-decided for the
  $DF bank only; $DE0000-$DEFFFF, $C80000-$D7FFFF and $D80000-$DDFFFF keep H-M2 (unmapped, as before).

A3.5 WHAT CHANGES, AND THE TEXTS ANNOTATED (annotated, not rewritten).
  D1's two rows (above), the H-M2 paragraph and its Future Implications line, note (a); src/machine/am_memory.c (the table row, custom_reg_for_cycle's gate, its header comment "THE WINDOW"
  and R0586's fast-path comment, annotated); the Reference carries the same two code lines (reference/src/machine/am_memory.c, the thirteenth correction, corrections/R0591_custom_mirror.patch);
  tests/machine/test_memory_map.c's $DF0000 row (the bench posture, amended where it lives); CORRECTNESS_CAMPAIGN_STATE.md, CUSTOM_CHIPSET_MILESTONE_STATE.md and HISTORICAL_BOOT_MILESTONE_STATE.md
  H-M2 rows (at the freeze).

A3.6 ACCEPTANCE. releases/R0591_Custom_Mirror/specs/spec.md section 4 (T-M1..T-M10, machine and Reference, fail-first on the base, twelve mutants); the Oracle at epsilon = 0 on the acceptance set,
  Spooky Town, Eon and Blade Warrior; the goldens unchanged; the board: Spooky Town rule L at 1.8 GHz (check_cck_structure.sh reads SC2 DIFFERS at am_memory_read16 and am_memory_write16) and the
  board Oracle on Blade Warrior with one joystick direction pressed after 110 s, the press felt (docs/gate3/run_sheet_it.txt). The write half is not exercised by any title or by the sitting.

A3.7 ALTERNATIVES. Wait for a source (his research option b) and after the acceptance (option c): rejected by his "a: piccola release prima di R0590". Mirror every window the emulators mirror
  ($DE, $C80000-$D7FFFF): not needed by any title found, untested, the emulators disagree on $D8-$DD; each added window is a map change that is his (6.3). Only $DF0000-$DFEFFF: one more compare on
  the hot path for a hole no source asks for (his Q2 a refused it). A device row with its own class (UNCONDITIONED): rejected, the access reaches the same chips and contends for the same bus.

A3.8 REGISTER (entering STATE_OF_THE_ART_MILESTONE_STATE.md at the freeze; texts in releases/R0591_Custom_Mirror/docs/register_rows.txt).
  R-CUST-MIRROR-HW (no hardware evidence for any alias of the register page), R-CUST-MIRROR-RANGE ($DE0000-$DEFFFF and $C80000-$D7FFFF not modelled, $D80000-$DDFFFF the emulators disagree),
  R-CUST-MIRROR-POTGO (the write half is carried by the emulators and T-M2, never by a title's run).
