# Host profile after R0484 — the raw aggregation the inventory's §6 cites

**MEASURED, HOST.** Same run as `releases/R0484_Denise_Serializer_Step/docs/
gate0_profile.md` §4: `tools/research/run_guest_perf.c` at `-O3 -g -pg`,
Kickstart 1.3 + Capricorn One, `moncontrol()` on frames 9250–10250, **four
merged passes, 1,432 samples of 10 ms, 14.32 s sampled**, `gprof -l` lines
summed per symbol. The state of the phase: lores, two planes, sprites quiet on
100 % of clocks (that file's §2); four audio channels live (its §3b). The host is
the development machine; shares are host shares. The board's PMU says it is
compute-bound inside L1 (`ipc=1.90`, zero L1 misses — evaluation §0), so shares
are expected to transfer approximately [INFERRED], never exactly.

## By participant (sum of the symbols named)

| group | seconds | share |
|---|---|---|
| Denise (`den_*`) | 3.91 | 27.3 % |
| blitter (`blt_*`) | 2.05 | 14.3 % |
| bitplane DMA (`bpl_*`) | 1.60 | 11.2 % |
| **68000 side** — `am_cpu_*`, `handle_*`, `am_bus_cpu_cycle`, `am_bus_instruction_boundary`, `am_bus_elapse`, `cpu_slot_is_eligible`, `resolve_cycle`, `custom_reg_for_cycle`, `timed_*`, `path_*`, `bus_cycle`, `am_memory_*`, `am_machine_step`, the custom register read/write/decode entry points and `am_chipset_ipl`. **Note:** `am_memory_storage_*` serve the DMA engines as well, and the custom register write entry is shared with the copper, sprite and audio DMA, so this group is an UPPER bound on the CPU's own cost | 1.51 | 10.5 % |
| Paula audio (`aud_*`) | 1.34 | 9.4 % |
| `am_chipset_tick` self + `derive_ipl` (stage bookkeeping) | 1.26 | 8.8 % |
| `enter_one_cck` + `am_timing_tick` + `current_line_length` + `settle_debt` | 1.06 | 7.4 % |
| disk (`dsk_*`), drive idle | 0.59 | 4.1 % |
| copper (`cop_*`) | 0.29 | 2.0 % |
| sprite DMA (`spr_tick`) | 0.16 | 1.1 % |
| serial (`ser_*`) | 0.13 | 0.9 % |
| CIA (`am_cia_*`) | 0.10 | 0.7 % |
| everything else (`_init`, libc) | 0.32 | 2.2 % |

## Top symbols

| symbol | seconds | share |
|---|---|---|
| `am_chipset_tick` | 1.26 | 8.8 % |
| `den_tick` | 1.24 | 8.7 % |
| `aud_tick` | 1.16 | 8.1 % |
| `blt_area_word` | 1.01 | 7.1 % |
| `bpl_tick` | 0.98 | 6.8 % |
| `den_shift_cck` | 0.93 | 6.5 % |
| `enter_one_cck` | 0.60 | 4.2 % |
| `den_collide` | 0.46 | 3.2 % |
| `den_colour` | 0.41 | 2.9 % |
| `dsk_tick` | 0.40 | 2.8 % |
| `den_emit` | 0.39 | 2.7 % |
| `blt_tick` | 0.38 | 2.7 % |
| `bpl_vertical_open` | 0.35 | 2.4 % |
| `blt_step` | 0.32 | 2.2 % |
| `am_timing_tick` | 0.32 | 2.2 % |
| `blt_minterm` | 0.28 | 2.0 % |
| `bpl_ddf_window` | 0.27 | 1.9 % |
| `cop_tick` | 0.26 | 1.8 % |
| `den_sprites` | 0.24 | 1.7 % |
| `dsk_serializer_boundary` | 0.19 | 1.3 % |
| `den_flush` | 0.19 | 1.3 % |
| `resolve_cycle` | 0.18 | 1.3 % |
| `spr_tick` | 0.16 | 1.1 % |
| `am_memory_storage_read16` | 0.14 | 1.0 % |
| `am_bus_cpu_cycle` | 0.11 | 0.8 % |
| `current_line_length` | 0.10 | 0.7 % |
| `am_cia_e_tick` | 0.10 | 0.7 % |
| `am_bus_instruction_boundary` | 0.10 | 0.7 % |
| `timed_byte_read` | 0.09 | 0.6 % |
| `am_memory_storage_write16` | 0.08 | 0.6 % |
| `am_bus_elapse` | 0.08 | 0.6 % |
| `cpu_slot_is_eligible` | 0.08 | 0.6 % |
| `custom_reg_for_cycle` | 0.08 | 0.6 % |
| `ser_tick` | 0.07 | 0.5 % |
| `am_cpu_request_autovector_interrupt` | 0.07 | 0.5 % |
| `am_cpu_execute_instruction` | 0.07 | 0.5 % |

Note on the Denise figure: R0484's record says "Denise **28.4 %**" (4.07 s)
because its §1 grouped `spr_tick` — the sprite DMA engine — under Denise;
this table splits it out (3.91 + 0.16 = 4.07 s). Same run, same numbers.

Note on reproducibility: the `gmon.sum` behind this table lives in the
session's scratch directory, not in the repository — gprof output is not
committed for R0484 either. The rows that overlap R0484's record agree with
it exactly (`den_tick` 1.24, `den_shift_cck` 0.93, `den_collide` 0.46,
`den_colour` 0.41, `den_emit` 0.39, `den_sprites` 0.24; `dsk_tick` 2.8 %;
`aud_tick` ~8 %; `bpl_tick` ~7 %); the rows unique to this table are checkable
only by re-running the tool (`tools/research/run_guest_perf.c`, the recipe in
R0484's `gate0_profile.md`).

Note on the blitter figure: the 2026-09-21 evaluation's first table put the
blitter at ~14 % including an `-O3` symbol fold (`blt_line_pixel`, really
Denise's), and its addendum gave "blitter proper" as ~8 % — counting
`blt_tick`, `blt_area_word` and `blt_build_sequence` only. **This table's 14.3 %
has no fold** (`blt_line_pixel` is absent from its symbols) and its group is
wider: it adds `blt_step` (2.2 %) and `blt_minterm` (2.0 %), which the
addendum's group omitted (the addendum gives no per-symbol figure) — the same
subsystem, on the same phase, measured one release later with a group that
names every `blt_*` symbol. Of the 6.3-point difference from the
addendum, 4.2 are those two symbols and the rest is the denominator: the
phase fell from ~870 to 823 ms per window after R0484, so an unchanged blitter
is a larger share. Applying the addendum's own group to this run gives ≈10 %.
The blitter itself was touched by neither R0481 nor R0484.
