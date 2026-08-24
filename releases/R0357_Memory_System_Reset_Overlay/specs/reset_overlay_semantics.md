# R0357 — Technical Specification: the Reset Overlay

Authority: ADR-0016 (Accepted subject to ratification) Decisions 4/5
and union conditions U4/U9/U10/C3/C9; research record F-M2 (node0171,
node012E). Binding on Gate 3.

## 1. State and API (am_memory.h/.c)

```c
    int overlay;   /* new am_memory_t field, after `bus` */
am_status_t am_memory_set_overlay(am_memory_t *memory, int active);
```
- `set_overlay`: NULL/uninitialized validated as every sibling;
  stores `active ? 1 : 0`; AM_OK.
- `am_memory_init`: overlay OFF (the whole-struct memset already does
  it; the doc comment says so explicitly).
- `am_memory_reset`: ASSERTS the overlay (power-on is a reset — D4).
  Contents and wiring still preserved; the doc comment gains the
  overlay sentence.

## 2. Decode semantics (U10 — the whole of them)

While `overlay != 0`, THE SIX TIMED ACCESSORS ONLY, bus attached or
not:
- a cycle whose MASKED address is in $000000–$03FFFF reads `rom[]` at
  that same offset (one image, no repetition — H-M6; the window and
  the image are both 256 KiB, so offset == masked address), and
  ignores writes with AM_OK (F-M2);
- its bus class is ROM's: UNCONDITIONED (the cycle is physically a
  ROM access — D3 consistency, asserted at the odd slot);
- $040000–$07FFFF stays chip; every other window is untouched;
- R0355's per-byte seam rule applies unchanged (each byte of a word
  transfer resolves — and overlay-redirects — its own masked address).
The storage sextet IGNORES the overlay always: seeding and observing
tests keep talking to the real chip RAM underneath. The memfault
harness is unaffected by construction (it compares CALL addresses).

## 3. The RESET instruction (U9 — four lines, am_cpu.c)

In `handle_reset`, after the supervisor check, BEFORE `pc += 2u`:
status-checked `am_memory_set_overlay(memory, 1)`; on failure return
with the cpu untouched. The header comment is updated: the overlay
half of RESET's effect is now modelled; the external RESET-line pulse
remains out of scope. **Alternative E, recorded per Sec 7.5 (U9):**
routing this through a reset-line abstraction between CPU and Memory
was considered and declined — one caller, one callee, no line model
exists, and inventing one for a single bit would be machinery without
a second consumer.
**Bench exemption, declared (C9):** a bench suite that executes RESET
turns the overlay on for the remaining life of that am_memory_t. No
pre-R0357 suite observes memory after RESET (test_cpu_reset_stop.c
checks only CPU state); the new tests assert the newly-visible
behaviour instead of pretending it away.

## 4. The composed-suite pair remedy (C3/U4)

`am_machine_reset` needs NO new step: am_memory_reset (inside it)
asserts the overlay, so the CPU's vector fetches at $0/$4 read the
ROM image through R0352's timed path — the historical sequence.
Composed suites that seed low chip RAM and reset are migrated with
the PAIR, both halves cause-commented:
1. a synthetic ROM image loaded via `am_memory_load_rom` whose first
   eight bytes are the big-endian SSP and initial-PC pair the suite's
   old chip-seeded vectors carried (even values only — P1-R3);
2. `am_memory_set_overlay(&m.memory, 0)` AFTER `am_machine_reset`, so
   the chip-resident program is visible again (the software-dismissal
   step, performed by the test in lieu of the future CIA write —
   disclosed).
Composed reset ASSERTIONS are rewritten against the ROM image (pc/ssp
FROM the image). The enumeration is empirical, as R0355's was: build,
run, and the failures are the list.

## 5. New tests (extend test_memory_map.c; group 10)

1. init leaves overlay OFF; set_overlay validates NULL/uninitialized.
2. Bench redirect: seed chip $0 via sextet; load ROM image;
   set_overlay(1): timed read16($0) == image word 0, timed write16($0)
   AM_OK + nothing stored; THE SEXTET still reads the chip value
   underneath (U10 asserted both ways); set_overlay(0) restores.
3. Boundaries: $03FFFE reads the image's last word; $040000 reads
   chip with the overlay ON (no repetition — H-M6).
4. am_memory_reset asserts the overlay; contents/wiring preserved.
5. RESET instruction re-asserts it (bench, supervisor mode): execute
   RESET, then a timed read at $0 returns ROM - the C9 exemption
   asserted as the new visible truth. Failure atomicity: with the
   overlay path unavailable (uninitialized memory), RESET leaves the
   cpu untouched.
6. Machine-level historical sequence: load a synthetic image (even
   SSP/PC), am_machine_reset: cpu.ssp/pc come FROM THE IMAGE, overlay
   is on; set_overlay(0): chip visible again.
7. Class consistency: from an odd slot, timed read16($0) with overlay
   ON costs 2 CCK (UNCONDITIONED - ROM's class); with overlay OFF the
   same read costs 3 (chip, ARBITRATED). Cited to D3.

## 6. Zero-diff for Gate 4

Expected non-empty: `am_memory.h/.c`; `src/machine/am_cpu.c` (ONLY
handle_reset's four lines + its comment); `test_memory_map.c`
(group 10); the composed suites the empirical enumeration lists (pair
remedy + rewritten reset assertions, cause-commented); possibly
`test_cpu_reset_stop.c` if its RESET tests now observe memory.
Zero-diff: `am_bus.*`, `am_timing.*`, `am_chipset.*`, `am_machine.*`,
`include/aminds/am_cpu.h`, `am_status.h`, `src/hal/**`,
`src/bootstrap/**`, CMakeLists.txt, every other release, the state
files. am_cpu.c's diff must be exactly the handle_reset edit - the
zero-diff check runs on the FUNCTION level there (git diff inspected
by hand at Gate 4).
