# R0406 — CIA Implementation Specification (binding)

Authority order (§11.1): ADR-0022 rev 2 + the frozen design
(`releases/R0405_CIA_Architecture/docs/cia_architecture.md`) govern;
this spec binds their decisions to code sites. The chip core
(`include/aminds/am_cia.h`, `src/machine/am_cia.c`,
`tests/machine/test_cia_core.c`) is already in-repo and
standalone-verified (89/89); **its semantics are frozen by R0405 and
are NOT to be modified here** beyond what a Gate 4 finding forces
(rule-14 disclosure if so).

## S-1 Chipset ownership and tick (ADR-0022 D2/D4)

- `am_chipset_t` gains `am_cia_t cia_a; am_cia_t cia_b;` — scalars
  only, **no pointer may enter the struct** (four suites memcmp it).
- `am_chipset_init`/`am_chipset_reset` init/reset both instances
  (node0153 state via `am_cia_init`/`am_cia_reset`).
- `am_chipset_tick(chipset, timing)` — first real work, consuming the
  parked parameter. Derivations, stateless from the post-tick timing
  the caller passes (`enter_one_cck` calls it after `am_timing_tick`):
  - **E period:** when `timing->cck % 5 == 0`, call `am_cia_e_tick`
    on both instances (E = CCK/5 exact; CC-3 phase 0 at reset —
    first fire at cck=5; cck=0 is never observed, first call is at
    cck=1).
  - **CIA-B TOD:** when `hpos == 0` (post-tick line wrap — true
    exactly once per line), `am_cia_tod_tick(&cia_b)`.
  - **CIA-A TOD:** when `hpos == 0 && vpos == 0` (frame wrap, CC-2),
    `am_cia_tod_tick(&cia_a)`.
  - Fast-path shape per the design §3: the modulo/wrap checks run
    unconditionally; timer work is already gated inside
    `am_cia_e_tick` by `(cra|crb)&1`.
  - **No new failure mode** on the tick path (design §3's
    infallibility rule): with valid inputs the function returns AM_OK.

## S-2 Memory attach and routing (ADR-0022 D3)

- `am_memory_t` gains `struct am_chipset *chipset;` (NULL at init).
  `am_memory_attach_chipset(am_memory_t *, struct am_chipset *)` —
  the `attach_bus` E3 pattern exactly — called only from
  `am_machine_init` (after `am_memory_attach_bus`).
- Byte-path routing, CIA windows only, chipset attached:
  - `$BFE000-$BFEFFF`, **odd** address → CIAA, reg = `(addr >> 8) & 0xF`;
  - `$BFD000-$BFDFFF`, **even** address → CIAB, reg = `(addr >> 8) & 0xF`;
  - wrong-parity byte in either window → placeholder ($00 read,
    write ignored) — stated convention, same as CC-1's undriven lane;
  - chipset NULL (bench posture) → placeholder exactly as today.
  - Region class/timing untouched: DEVICE, UNCONDITIONED, 2 CCK.
- **OVL (ADR-0022 D6):** after a successful `am_cia_write` to CIAA
  reg 0 (PRA) or reg 2 (DDRA), memory re-derives
  `am_cia_port_a_pin(&chipset->cia_a, 0)` and applies it to its own
  overlay (`am_memory_set_overlay` on itself). The CIA never calls
  memory.
- Word/long: no new code — `path_word_read`/write already compose
  from two byte resolutions (CC-1 verified at Gate 2).
- `am_memory.h`'s const-contract comment is restated per design §9
  (device windows may carry documented read side effects — ICR clear,
  TOD latch; the storage promise stands).

## S-3 The RESET re-route (ADR-0022 D6, new CPU state)

- `am_cpu_t` gains `int reset_line;` documented as a **pulse** with
  the writer discipline verbatim from ADR-0022 D6: set by
  `handle_reset`; cleared by `am_cpu_execute_instruction` at the top
  of every execution before dispatch; zeroed by `am_cpu_init` and
  `am_cpu_reset` (exactly as `stopped`); **the machine never writes
  it**.
- `handle_reset`: the `am_memory_set_overlay(memory, 1)` call and its
  R0357 comment are **removed**; `cpu->reset_line = 1;` is set after
  the privilege check (U9: a privilege failure leaves the cpu
  untouched). Timing publication unchanged.
- `am_machine_step`, clause (iii) completion path: after a successful
  instruction execution, read-only check of `cpu.reset_line`; when
  set: `am_cia_reset(&chipset->cia_a)`, `am_cia_reset(&chipset->cia_b)`,
  then `am_memory_set_overlay(&memory, am_cia_port_a_pin(&chipset->cia_a, 0))`
  (which asserts it — DDRA=0 ⇒ pin 1). The machine writes no CPU
  state.

## S-4 Structural guards

- `tests/check_bus_discipline.sh`: the participant grep covers every
  participant TU — `src/machine/am_chipset.c` AND
  `src/machine/am_cia.c` (shape: same check, both files).
- The four `machine_state_equal` suites
  (`test_machine_timed_bus.c`, `test_machine_boundary_poll.c`,
  `test_timing_master_clock.c`, `test_machine_skeleton.c`): their
  `machine_wiring_is_sound` helpers learn
  `m->memory.chipset == &m->chipset`. Equality helpers need no
  change (memory compared field-by-field with pointers excluded;
  chipset memcmp works because `am_cia_t` is all scalars).

## S-5 Existing-test casualty (the ONE named by Gate 2)

`tests/machine/test_memory_map.c:715` region (bench-memory RESET
test): rework to assert the **disclosed bench divergence** — on a
bench memory (no chipset) RESET no longer touches the overlay. The
machine-level re-route gets its own new test (S-6). The four
placeholder assertions (lines 116/121/326-329/561) are bench-posture
and must NOT change.

## S-6 New acceptance suites (design §7)

New file `tests/machine/test_machine_cia.c` (composed machine):
1. **Attached-window probes** (the two-behaviour coverage
   obligation): CIAA PRA read at $BFE001 returns $FF at reset
   (node0153 pull-ups); CIAB read at $BFD000 works; wrong-parity
   bytes return $00; a don't-care mirror address inside the window
   reaches the same register; word read composes lane+$00 (CC-1).
2. **OVL sequence:** DDRA:=$03 then PRA bit0:=0 via memory writes to
   $BFE201/$BFE001 (don't-care bits exercised) → overlay drops (ROM
   vanishes from $000000 read path); PRA bit0:=1 → overlay returns.
3. **RESET re-route:** program DDRA/PRA to overlay-off, execute
   RESET via `am_machine_step` → CIAs back at node0153 state,
   overlay asserted, `cpu.reset_line` readable as consumed by the
   next step (cleared at next execution), state COHERENT (a
   subsequent identical PRA write does not flip the overlay — the
   attempt-1 failure scenario).
4. **Tick derivations:** after N steps costing k CCK, timer counters
   moved by exactly k/5 E; CIAB TOD after one full line's CCK = 1;
   CIAA TOD after one frame = 1 (use `am_machine_elapse`/NOP loops or
   the existing timed-step idioms; PAL figures from am_timing.h).
5. **Determinism:** two identical machines, identical steps ⇒
   `machine_state_equal` (chipset memcmp now covers the CIAs).
6. **Bench posture:** `am_memory_init` alone → CIA windows read $00.
- `tests/machine/test_cia_core.c` joins the build unchanged.

## S-7 Build integration

`CMakeLists.txt`: `am_cia.c` into the machine library;
`test_cia_core` and `test_machine_cia` executables into the `verify`
chain, following the existing test-target pattern exactly. Verify
echo strings updated minimally (Smallest Correct Change).

## S-8 Acceptance

`cmake --build build --target verify` fully green: all pre-R0406
suites unchanged except the S-5 rework; the two new suites PASS;
`check_no_dynamic_allocation.sh` and the extended
`check_bus_discipline.sh` PASS. Zero diffs outside the files this
spec names. No performance bench this release beyond compilation
sanity — the per-CCK delta bench is named for the E-sync release,
when the tick's cost profile is final (Gate 2 re-attempt's measured
+3.5-5.5 ns/CCK stands as the reference figure).
