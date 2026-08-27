# Bitplane DMA — Design Document (R0410, Gate 1)

**Status:** design for ADR-0026 (Proposed). Gate 2 before freeze;
the meta-corrective governs. Ground truth: F-BP1…F-BP7 (sweep
published first) + R0409's banked slot figures + R0395's grid.

## 1. State (all scalars, chipset-owned, memcmp-safe)

| field | type | reset | note |
|---|---|---|---|
| `bplcon0` | uint16 | 0 | stored whole; engine consumes HIRES(15), BPU(14-12) |
| `bpl_pt[6]` | uint32 | 0 | byte address, bits 18:1 live (PTH→18:16, PTL→15:1, bit 0 forced 0) |
| `bpl1mod`, `bpl2mod` | int16 | 0 | signed; added at fetch-line end (odd/even planes) |
| `ddfstrt`, `ddfstop` | uint16 | 0 | stored as written |
| `diwstrt`, `diwstop` | uint16 | 0 | vertical halves consumed (VSTOP complement rule per F-BP7); horizontal stored for Denise |
| `bpl_dat[6]` | uint16 | 0 | landing latches; CPU-writable (sourced) |
| `bpl_line_active` | uint8 | 0 | per-line bookkeeping: fetch ran this line (for the modulo add at fetch end) |

Reset: zeros (CC-13's regime — the enables gate everything anyway,
and their observable now exists).

## 2. Register decode delta ($DFF000 word clause)

W: $100 BPLCON0, $0E0-$0F6 BPLxPTH/L, $108/$10A BPLxMOD, $092/$094
DDF, $08E/$090 DIW, $110-$11A BPLxDAT — all through
`am_chipset_custom_write` (a register-indexed extension of the
existing select enum; the SET/CLR protocol applies ONLY to
INTENA/INTREQ/DMACON — these are plain-write registers, stated).
No new reads (all W-column). BPLCON1/2 NOT claimed. Byte writes
ignored (CC-7); byte reads of W registers → placeholder (direction
rule).

## 3. The fetch engine (inside `am_chipset_tick`, storage threaded)

Gate, evaluated per CCK in this order (cheapest first):
1. `(dmacon & (DMAEN|BPLEN)) == (DMAEN|BPLEN)` — one mask test; the
   idle machine pays this and nothing more.
2. Vertical window: `VSTART <= vpos < VSTOP` (VSTOP decoded with the
   complement rule).
3. Horizontal: `ddf_start_cck <= hpos < ddf_end_cck` where the
   mapping from register values to CCK positions and the unit length
   (8 lores / 4 hires) are THE DERIVED TABLE (§4).
4. Cell lookup: `cell = (hpos - ddf_start_cck) % unit`; plane =
   pattern[cell] (lores `[-,4,6,2,-,3,5,1]`, hires `[4,2,3,1]`);
   fetch iff plane != 0 && plane <= BPU.
On fetch: `bpl_dat[plane-1] = am_memory_storage_read16(storage,
bpl_pt[plane-1])`; `bpl_pt[plane-1] += 2`; mark `bpl_line_active`.
At the line wrap with `bpl_line_active`: add `bpl1mod` to odd
planes' pointers, `bpl2mod` to even planes', clear the mark.
NULL storage view: no fetch (bench posture).

## 4. The DDF→CCK mapping (the central derivation)

DDFSTRT/DDFSTOP hold horizontal positions in the register's own
units (F-BP2: 4-pixel resolution; the worked equations $81/2−8.5=$38
etc. tie them to DIW's cck-pair space). The model's mapping:
`ddf_start_cck = ddfstrt_value` interpreted directly as the CCK
index within the line at which the first unit begins (the register's
low bits below the unit are masked per F-BP2's stated programming
resolution — 8-clock alignment lores, 4 hires), and the window
extends through `ddfstop_value` plus the completing unit (DDFSTOP
names the LAST unit's start — F-BP2's word-count relations:
STOP−START = 8×(words−1) lores). Each claim in this paragraph is
tested against F-BP2's own numeric examples: $38/$D0 lores → 20
units → 20 words per plane per line; $3C/$D4 hires → 40 words.
(The 4.5-colour-clock display offset is Denise's business — fetch
timing only here.)

## 5. The arbiter consultation (bus side)

`cpu_slot_is_eligible` grows one clause: an even slot inside an
active fetch window whose cell maps to a stealing plane (6 or 5
lores at cells 2/6 iff BPU>4; any hires cell iff BPU>=1... hires
pattern claims all cells) is NOT CPU-eligible. Exposed as
`am_chipset_slot_claimed(const chipset, const timing)` — stateless,
computed, gated exactly like §3 steps 1-3. The denial loop's
`enter_one_cck` iterations keep charging waits to the CPU (H-3's
observable, now real). The trace records the denials as `waits`
(the existing field — these ARE denied-before-grant CCK).

## 6. The threaded storage path (ADR-0026 D4)

Signatures: `am_bus_cpu_cycle(bus, cls, address, is_write,
storage)`, `am_bus_elapse(bus, cck, storage)`,
`enter_one_cck(bus, storage)`, `am_chipset_tick(chipset, timing,
storage)`. Callers: memory's accessors pass their own `memory`;
`am_machine_step`/`elapse` pass `&machine->memory`; tests driving
the bus directly pass their memory or NULL (enumerated at Gate 3).
The fetch uses the UNTIMED sextet (ADR-0015 D13's DMA rationale
quoted at the call site). No stored pointer anywhere.

## 7. Acceptance suites (Gate 3 shape)

New `tests/machine/test_bitplane_dma.c`:
1. The slot map, lores: with BPU=1..4, only odd cells 1/3/5/7 fetch
   (per-plane order 4,2,3,1 asserted via distinct pointer data);
   CPU accesses inside the window are UNDELAYED (even cells free).
2. The theft: BPU=5,6 — cells 2/6 claim; a CPU chip-RAM access
   arriving at a stolen slot WAITS (cost asserted through the trace
   `waits` and total CCK; ordering-robust style).
3. Hires: BPU=1..4 claims every cell in the window; the CPU is
   locked out for the window's whole span (F-AG2's sentence as a
   measured observable).
4. Pointer/modulo arithmetic across lines (odd/even separately,
   negative modulo included); F-BP2's numeric examples reproduced
   (20/40 words per line).
5. Per-slot enables: BPLEN cleared mid-line via a Copper-less CPU
   write → the next slot does not fetch; DMAEN master likewise.
6. Vertical gate: VSTART/VSTOP boundaries exact (complement rule).
7. BPLxDAT: fetch lands words; CPU write path works; BPU=111
   fetches nothing (CC-14); pathological DDF (CC-15) claims only
   its arithmetic's slots.
8. Determinism: two machines, one frame with fetch active,
   byte-identical. Plus: `verify` green everywhere else; the R0407/
   R0408/R0409 suites byte-unchanged except signature threading.

## 8. Accuracy classification (§17.6)

| mechanism | class | note |
|---|---|---|
| Slot map & theft | cycle-accurate in machine time | the figures' own cells on R0395's grid; phase-anchored at mapped DDFSTRT |
| Pointer/modulo/latches | cycle-accurate | storage sextet at the claimed slot |
| DDF mapping | cycle-accurate, with the register-to-CCK interpretation NAMED | tested against F-BP2's own numeric examples |
| Display offset (4.5 cck), horizontal DIW, pixels | not this release | Denise's; stored where sourced |
| CC-14/CC-15 | conventions | rows at ratification, owner + trigger |
