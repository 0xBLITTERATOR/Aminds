# R0517 — specification: the line loop, the barrier and its hash

> **Superseded in §1, §2, §3 and §5 by ADR-0066 (R0518, ratified 2026-10-03) and `releases/R0518_Denise_Detached/specs/denise_process.md`**: the hashed and exported line index becomes the bus's line serial, the barrier loop runs over serials, the merge happens at a boundary's first barrier after the row delivery and the wait, and the hash gains the record's digest and the post-filter collision mask. The text below is R0517's as frozen.

Implements ADR-0063 D1 (the loop), D4 (the barrier, with the merge that
remains empty in this release), D5 (determinism checked), D6 (no events);
ADR-0064 D3 (the line boundary inside the bus process); ADR-0065 D1–D2
(the 68000 unchanged). Manifest v2.1 §17.2–17.3, §17.8.

## 1. The step and the line

- A **step** is one call of `am_machine_step`: one instruction, one
  interrupt entry, or one colour clock while the 68000 is `STOP`ped (the
  three clauses `am_machine.h` documents). Nothing inside a step changes.
- A **line** is 227 colour clocks on the PAL reference machine (ADR-0040:
  long and short *frames* differ in line count, never in line length). The
  **line index** of a clock is `cck / 227`.
- `am_machine_line(m, line)` calls steps until the line index has advanced,
  then returns. `line->lines_ended` = the advance (k ≥ 1); `line->steps` =
  the steps taken. The k barriers run inside the call, in line order, before
  it returns (ADR-0063 D1 (1): "the k barriers occur at that one boundary in
  line order").

## 2. The barrier, in this release

At each ended line, in this order:

1. the merge that remains — **empty** here (Denise's deltas arrive with
   R0518, the HAL-side models' machine-facing steps with R0520; the order
   ADR-0063 D4 (b) fixes is the code's order, with those two slots empty);
2. the **hash** (§3), stored in `line->barrier_hash` and delivered to
   `line->on_barrier(ctx, frame, vpos, line_index, hash)`;
3. the stream accumulator reset.

The input script's events are applied by the exporter **before** the call,
under its own predicate (`events.line ≤ vpos`), unchanged: an event is thus
applied at the first step boundary at or after its line's start — the
barrier of the line before — exactly where the Reference's exporter applied
it (ADR-0063 D1).

## 3. The hash

FNV-1a 64 (`am_line_fnv1a64`, the exporter's own function), over, in this
order, **by named field** (never struct bytes — no padding enters):

| group | fields |
|---|---|
| the line | `line_index` |
| the write stream since the previous barrier | `stream_hash`: FNV-1a over every chip- and slow-RAM byte store (`kind, offset, value` — the memory tap, §4) and every sector the drive writes back into the medium (`0xD5, medium offset, 512 bytes` — the drive tap) |
| timing | `cck, hpos, vpos, frame` |
| the 68000 | `d[8], a[7], usp, ssp, pc, sr, stopped, reset_line` |
| the chipset (R0517's subset) | `intena, intreq, dmacon, cop_pc, blt_busy` |
| the drive (R0517's subset) | `cyl, side, motor, trk_dirty` |

**This is R0517's subset.** ADR-0063 D2 (e) names the complete state (every
field of `am_timing_t`, `am_bus_t`, `am_cpu_t`, `am_chipset_t`, `am_drive_t`
by value, less host pointers and the fields Denise's process and Paula's
output own; the overlay flag; the keyboard and pointing models' state; the
medium's identity). The complete list is **R0521's** (ADR-0069), when the
exporter's record exists; until then the subset above, with the write
streams, is enough to detect any divergence that reaches memory, the
registers the acceptance set drives, or the beam.

**Attribution across a multi-line step.** Writes made inside a step that
spans k lines are folded into the **first** of the k barriers (no per-clock
stamp exists before R0518's record). Both runs of a determinism check fold
identically; the per-line attribution is R0518's.

## 4. The taps

`am_memory_set_write_tap` and `am_drive_set_write_tap`: one observer each,
**process-wide** (file-static function pointer and context), installed by
`am_line_attach`, removed by `am_line_detach`. Not fields of
`am_memory_t`/`am_drive_t` because the board image asserts
`sizeof(am_machine_t)` (`main.c`) and this release changes no machine
structure; one machine per process holds on the host and on the board. The
memory tap fires once per **byte** store (`storage_byte_write` is the one
funnel of chip and slow RAM: CPU, Blitter and disk DMA all reach it); the
drive tap once per **sector** written back (`decode_sector`, when a byte
changed).

## 5. The exporter and the Oracle

- `refexport_new` is `refexport.c` built with `RX_NEW_MACHINE` against
  `aminds_machine` (the new machine in `src/machine`); it drives the machine
  by `am_machine_line` and accepts `--barriers FILE`. `refexport` (the
  Reference build) refuses `--barriers`.
- **AMBAR1**: 8-byte magic `"AMBAR1\0\0"`, then one 24-byte record per
  barrier: `u32 frame, u16 vpos, u16 zero, u64 line_index, u64 hash`
  (little-endian host order; the two files compared are always produced on
  the same host). `frame` and `vpos` are the beam's at the step boundary
  where the barrier ran — the same for the k barriers of one boundary;
  `line_index` tells them apart.
- `oracle barriers --a A --b B`: exit 0 and `BARRIERS PASS identical at N
  barriers`, or exit 1 and the first differing record named (frame, vpos,
  line, both hashes), or `streams differ in length`.
- The manifest's footer gains `barriers N writes M`.

## 6. Acceptance (Gate 4)

`tests/host/acceptance.sh`: for each title, the candidate manifest's F lines
identical to `golden/<title>/manifest.txt`'s (frame hash, audio hash,
samples, lines — ε = 0 by the same hash definition and the same tool); the
Oracle's `frames` and `progress --epsilon 0` against a Reference run's rows
of the same build; two candidate runs identical at every barrier; the
per-field host time beside the golden profile.

## 7. Cost

One indirect call per chip/slow byte store, one per sector written back,
one hash of ~120 bytes per line. Measured in §6 against
`golden/*/profile_host.txt`; stated in the release document.
