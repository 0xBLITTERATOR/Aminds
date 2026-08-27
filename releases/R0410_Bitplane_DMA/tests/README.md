# R0410 tests — the suite-to-spec map

One new suite, `tests/machine/test_bitplane_dma.c` (**146 checks**,
target `test_bitplane_dma`, CTest name `bitplane_dma`, in `verify`), and
one extended structural script, `tests/check_bus_discipline.sh`. Every
other suite in the tree is **numerically unchanged**; nine were touched
mechanically for the threaded signature and two carry a named semantic
change (see §3).

The ten groups below are the ten of
`../docs/bitplane_dma_design.md` §7, in its order.

## 1. Group-by-group, against the spec

| group | checks | spec | what it pins |
|---|---|---|---|
| 1 `test_group1_lores_slot_map` | 16 | S-2, S-3, design §3/§4 | The lores map cell by cell for **BPU 1..4** against the figures' own `[-,4,6,2,-,3,5,1]`; **zero even slots claimed** at every plane count (F-AG3: the ≤4-plane case rides slots the 68000 never had); the plane ORDER inside one unit, proved by *which pointer moves by 2* at each of the eight cells; **80 claims per line** at BPU=4 (node012B's own figure, reproduced by the unit rule); a CPU chip-RAM access on a free even slot inside an active window costing **zero** denials |
| 2 `test_group2_the_theft` | 9 | S-2, S-4, D3 | **BPU=5** steals the twenty cell-6 slots and *only* those (plane 6's cell 2 is above the count); **BPU=6** steals cells 2 and 6, forty slots; six lores planes claim **120** per line; the wait itself — a CPU access on a stolen even slot spends 2 CCK and records **`steal_wait` 1 / `waits` 1**; and the control, a mis-phase with nothing stolen recording **`waits` 1 / `steal_wait` 0** |
| 3 `test_group3_hires_lockout` | 6 | S-2, S-3, D3 | **BPU=4 hires claims the window's whole span** — every colour clock, not a parity class — and there are exactly **160** of them (node012B's "all 160 display-time slots"); **BPU 1 and 2 steal nothing** (their cells are odd); **BPU=3 steals exactly half the even slots** (cell 2 carries plane 3), the case between the two extremes |
| 4 `test_group4_pointers_and_modulos` | 14 | S-2, D2 | BPL1MOD applied to the odd planes and BPL2MOD to the even ones, separately; a **negative modulo** underflowing and re-masking to `$00078028` (unmasked it would be `$FFFF8028` — ROM); bit 0 still 0; the **mode-aware gate both ways** — lores BPU=3 leaves planes 4-6 untouched, and **hires BPU=5 and BPU=6 leave planes 5-6's pointers exactly where they were across a full line** (CC-16) |
| 5 `test_group5_the_seven_cases` | 21 | S-3, design §4 | Design §4's **seven-case table**, each row twice: the rule against the printed figure, then the machine against the same figure. Includes both cases earlier revisions got wrong — hires `$3C/$D0` = 39 and the AHRM's hires scroll `$38/$D4` = 41 — and both `$D8` limit cases (49 with the extra unit suppressed, 40 with it allowed) |
| 6 `test_group6_per_slot_enables` | 10 | S-2, CC-13 | **BPLEN** and **DMAEN** each cleared mid-line stop the next fetch and every one after it; nothing is claimed while the bit is down; re-enabling **takes nothing back**; and the boundary's first settled edge — a mid-line disable does **not** suppress the pending modulo add |
| 7 `test_group7_vertical_and_boundary` | 16 | S-2, D1, D2 | The vertical gate **exact at both edges** (`VSTART <= vpos < VSTOP`); **both historical DIWSTOP pairs** composed through F-BP7's complement rule (`$2CC1` → 300, `$F4C1` → 244 — the standards' own line counts); the boundary's second settled edge — a DDFSTOP moved behind hpos fires the add at the **very next** colour clock, and **exactly once**; and the **wrap backstop** in both modes, with `$0000/$FFFF` proving the window cannot pass `$DF` (lores) or `$DB` (hires) |
| 8 `test_group8_conventions_and_bounds` | 17 | S-3, S-7, D5 | **CC-14** (BPU=111 claims nothing in a whole line and writes no latch); **CC-16** watched at the *latches* (distinctive words planted under planes 5-6 never appear); the **mask asymmetry** (lores ignores H3, hires respects it — F-BP8); the **clamp** at both ends; **twelve always-free even slots** per line whatever DDF says; the **denial loop bounded** — an access at the first clock of a full hires lockout is granted inside the same line; the `$D8` **hires suppression** as a span; **CC-15** (a window inverted after clamping) |
| 9 `test_group9_latches_and_decode` | 18 | S-1, D1 | BPLxDAT holding the **last** word each plane fetched, four planes from four regions; **overlay-blindness** (with OVL asserted the CPU reads the ROM image at `$000100` while Agnus reads the chip RAM underneath); all 25 selects as **write-only** stores/sign-loads/compositions; the **sign-load** (`$FFFE` is −2); **PTH bits 18:16 / PTL bits 15:1 with bit 0 forced**; the AHRM's **long-word pointer idiom** through the existing two-word path; **CC-7** (byte writes ignored); **BPLCON1/BPLCON2 not claimed** |
| 10 `test_group10_determinism_and_api` | 19 | S-8, D4 | Two machines **byte-identical after a whole fetch-active PAL frame** (312 lines of six-plane DMA, 70,824 colour clocks) — the property ADR-0026 D4 refused a stored storage pointer to keep; **NULL storage accepted and inert** on every threaded entry point; `am_chipset_tick`'s two mandatory arguments still rejected; **`am_chipset_reset` zeroing all eleven new fields** while `initialized` survives; and `am_chipset_bitplane_claims` **reading a fact** that a same-clock register write cannot desynchronize |

**146 checks**, and the arithmetic is 16+9+6+14+21+10+16+17+18+19.

## 2. The structural check

`tests/check_bus_discipline.sh` gains a **third check** (S-6): the
participant translation units — `am_chipset.c` and `am_cia.c`, the
script's own explicit-list discipline — contain **no code call** to any
timed memory accessor or any `am_bus_*` function; only
`am_memory_storage_*` may appear. **Comments are stripped before the
grep** (`${CC:-cc} -fpreprocessed -dD -E`), because `am_chipset.c`'s own
prose names `am_bus_reset` four times; if the stripper is unavailable
the check **fails loudly** rather than passing on unstripped text.

It exists because this release is the one that made the property
breakable: the two headers' "makes the Memory → Bus → Chipset → Memory
cycle **impossible**" became "makes it **terminate**". Two `[PASS]`
lines, one per participant TU — which is the whole of this release's
non-suite contribution to the `verify` count.

## 3. Existing suites: what moved and what did not

**Signature threading only** — mechanical, 91 `am_bus_*` call sites
across nine files plus 8 `am_chipset_tick` calls across four, every one
of them gaining the machine's own memory (or `NULL` where the bus under
test is deliberately uninitialized):

`tests/bench/bench_trace_hook_cost.c`,
`tests/machine/test_agnus_skeleton.c`,
`tests/machine/test_machine_boundary_poll.c`,
`tests/machine/test_machine_cia.c`,
`tests/machine/test_machine_interrupts.c`,
`tests/machine/test_machine_timed_bus.c`,
`tests/machine/test_memory_map.c`.

**Threading PLUS one named semantic change**, in two files rather than
the one ADR-0026 enumerated (disclosed as rule-14 item 1 of
`../host/validation_report.md`):

- `tests/machine/test_bus_trace.c` — the `r.reserved == 0` assertion
  becomes `r.steal_wait == 0`. There is no reserved half-word any more:
  `steal_wait` consumed exactly the one `uint16_t` R0408's own split left
  over, and the record is **still 24 bytes**, which is the property that
  actually mattered.
- `tests/machine/test_esync_access.c` — the second `reserved`
  assertion, which the ADR did not name. Kept rather than deleted,
  because `steal_wait` has a real statement to make there: an ESYNC
  cycle runs no eligibility loop at all, so theft cannot reach it and
  the counter is structurally zero for that class.

**Numerically unchanged: every suite in the tree.** A per-segment
`[PASS]`-count diff of the pristine and final `verify` logs shows
exactly two segments differing — the new suite (+146) and the new
structural check (+2) — and no other.

## 4. Frozen files

`include/aminds/am_cia.h`, `src/machine/am_cia.c` and
`tests/machine/test_cia_core.c` are **not touched**. Standalone:
`build/test_cia_core` → **88/88**, `ALL TESTS PASSED`.

## 5. How to run

```
cmake --build build --target verify        # 26,299 PASS / 0 FAIL
build/test_bitplane_dma                    # 146 PASS / 0 FAIL
build/test_cia_core                        # 88/88, standalone
bash tests/check_bus_discipline.sh         # exit 0, five [PASS] lines
```

No oracle covers any of this: SingleStepTests and MCL68 are CPU-only and
never touch `$DFF000` or Agnus. Disclosed per R0402 S-6's precedent —
the acceptance evidence is purpose-built assertions against the quoted
AHRM nodes of `../docs/research_bitplane_dma_ground_truth.md`
(F-BP1…F-BP13). Where the suite needs an oracle it **transcribes the
source itself** (the DDF rule, the two cell patterns, the two register
compositions) rather than importing anything from `am_chipset.c`.
