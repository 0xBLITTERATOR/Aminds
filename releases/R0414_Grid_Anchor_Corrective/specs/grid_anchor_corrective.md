# R0414 — Grid Anchor Corrective — Implementation Specification (binding)

Authority (§11.1): ADR-0030 + R0414's record F-GC1…F-GC5. Where
this names a value, do not re-derive it.

## S-1 The grid
`am_chipset_slot_class`: odd positions — $01-$05 REFRESH;
$07-$0B DISK; $0D-$13 AUDIO; $15-$33 SPRITE; $35-$37 FREE;
≥$38 FREE (unchanged). Even positions FREE (unchanged). The
function's comment block re-anchored, citing the figure AS READ
(node02D4, the R0413 evidence) and CC-24; the H-M8 convention
text replaced by the sourced disk positions.
## S-2 The header
`am_chipset.h`: region comments corrected; "channels 0-3 in
order" gains its citation (the printed numbers); the sprite
engine's slot comment re-anchored.
## S-3 The sprite engine
`spr_slot_owner`: $15+4n / $17+4n. NOTHING else in `spr_tick`
changes.
## S-4 The suites
`test_chipset_slot_grid.c` FIRST (the primary case): all
sixteen sprite positions, all four audio, all three disk, all
three refresh asserted individually; $35/$37 free; the ten odd
positions of $01-$13 exactly filled; parity; CC-24 (exactly
three refresh); the assignments as data. `test_sprite_dma.c`:
the sixteen position assertions → $15+4n/$17+4n; group-7 steal
rows → F-GC3 (including: lores $30 BPU=1 steals NO sprite slot;
sprite 6 never at $30; lores $18 BPU=4 = sprites 1-7 full,
sprite 0 untouched — the caption's own arithmetic); group-2 slot
positions; the node0089 assertion text re-worded to the exact
reading. `test_audio_dma` does not exist yet (R0413 paused).
## S-5 Regression
`cmake --build build --target verify`: every suite EXCEPT the
two named above numerically unchanged (per-suite diff shown at
Gate 4). `check_bus_discipline.sh` all three checks.
## S-6 Documentation
The guide's Family A gains the fifth case; the live register
rows per ADR-0030 D4; the state-file ledger row.
