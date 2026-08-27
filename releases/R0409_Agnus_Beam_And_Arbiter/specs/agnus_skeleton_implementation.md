# R0409 — Agnus Skeleton Implementation Specification (binding)

Authority (§11.1): ADR-0025 rev 3 + condition pass, and the design.
Where this names a decision, do not re-decide it.

## S-1 Chipset state and register semantics

- `am_chipset_t` gains `uint16_t dmacon;` (scalar). `am_chipset_init`
  memset covers it; `am_chipset_reset` zeroes it explicitly (CC-13).
- `am_chipset_custom_read/write` gain regs: DMACONR $002 R, DMACON
  $096 W. Write: the existing SET/CLR path (shared
  `AM_CHIPSET_INT_SETCLR` — deliberate, ADR Consequences), stored
  mask **$07FF**. Read: `dmacon | 0` — BBUSY(14)=0, BZERO(13)=0
  (I-7, sourced node0123/0126), bits 12-11 and 15 zero (CC-8
  precedent). The write path's tail `derive_ipl` call runs for
  DMACON too — a new caller, not a new point (stated in a comment).

## S-2 The beam read

- New `am_chipset_beam_read(const am_chipset_t *chipset, const
  struct am_timing *timing, uint8_t reg, uint16_t *out)`:
  - VHPOSR $006: `((vpos & 0xFF) << 8) | (hpos & 0xFF)`.
  - VPOSR $004: `(LOF << 15) | (chip_id << 8) | ((vpos >> 8) & 1)`
    with **LOF = 0** (I-6) and **chip_id derived per-read from
    `timing->standard`**: PAL → $00, NTSC → $10 (I-8). Bits 7-1 = 0
    (the I-8 convention; cite node00A2's bus-residue sentence in the
    comment).
  - The `chipset` argument: initialized check only (forward
    provision — say so in the doc comment).
- `am_memory_attach_timing(am_memory_t *, const struct am_timing *)`
  — E3 pattern, wired ONLY in `am_machine_init`; NULL → placeholder.
  The memory struct field is const-qualified pointer; the arrow is
  read-only.

## S-3 Routing ($DFF000 word clause)

$002 R and $096 W → the chipset custom entry points; $004/$006 R →
`am_chipset_beam_read` (requires BOTH chipset and timing attached —
if either is NULL, placeholder; the wiring predicate excludes the
mixed state, S-5). $02A/$02C and all direction mismatches →
placeholder. Byte reads of the claimed registers: the ADR-0023 D2
lane rule (node02D3 is the primary-source consumer — cite it). Byte
writes ignored (CC-7).

## S-4 VERTB

In `am_chipset_tick`'s frame-wrap observation (`hpos==0 && vpos==0`):
set INTREQ bit 5 and **fold into the existing `changed` flag** (one
derivation per CCK — ADR D5; `changed` is currently declared below
the frame-wrap block: restructure minimally so both feed one flag).
Latches regardless of INTENA and DMACON (comments cite D5's
derivation).

## S-5 Tests

- New `tests/machine/test_agnus_skeleton.c` per design §5's six
  groups, including: the per-profile VPOSR values (PAL $0000 at
  vpos<256 / NTSC $1000); liveness through VHPOSR and driven
  vpos>=256 (the PAL placeholder collision — assertions that CAN
  fail); the NTSC long-line case via `am_machine_init_with_profile`
  + `am_chipset_beam_read` directly, expectation derived from
  `am_timing_line_length()` (H-1's phase never asserted as fact);
  the even-hpos observable for CPU-visible reads; VERTB chain to the
  $06C entry; determinism.
- Rework the three documentary casualties' TEXT (assertion strings/
  comments at `test_machine_interrupts.c:79,457`,
  `test_memory_map.c:634` area — values survive, words go stale).
- **Every file defining `machine_wiring_is_sound`** (derive by grep;
  seven expected) learns: `m->memory.timing == &m->timing` (pointer
  IDENTITY). Fix the stale "four"/"five" helper-count comments in
  the files you touch.
- `test_machine_cia.c` byte-unchanged expected (frame elapse latches
  bit 5; asserts only TOD — verified benign at Gate 2).

## S-6 Acceptance

`cmake --build build --target verify` fully green (baseline 26,040/0
+ the new suite); standalone CIA core 88/88 untouched; zero diffs
outside named files; **casualty sweep re-run against THIS
implementation and recorded with attribution** (the R0408 S-7
discipline); validation report includes a §Target Validation section
NAMING bare-metal needs without performing them (Francesco's alone).
