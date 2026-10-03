# R0521 — Gate 0 research, first pass (2026-10-03, before R0520's Gate 3)

Read-only research by a general-purpose subagent against `main` at the time
(R0519 frozen, ADR-0068 in draft). Recorded verbatim. **It predates R0520's
implementation**, which moved the barrier hash after the exporter's input
steps, split the line call into two phases, retained closed records only while
a line is attached, and added `clx_merged` and the input port; a second pass
(`gate0_research_2.md`) restates every finding against the code after R0520.

---

I've completed the read-only Gate 0 research for R0521 and changed no files. I wrote two throwaway probes in the scratchpad: a struct layout dump and an FNV-1a timing loop. Sizes come from host gcc on aarch64 (`ptype /o`), not the CMake build. Anything not read directly from code is marked [inferred].

## 1. What `line_barrier` hashes today (`am_machine.c:919-951`)

FNV-1a 64 over named fields:
- `rec->serial`
- the reset-only digests
- `rec->digest`, `rec->paula_digest`
- the post-filter `mask`
- `stream_hash`
- `timing.cck/hpos/vpos/frame`
- the CPU's `d[8] a[7] usp ssp pc sr stopped reset_line`
- the chipset's `intena intreq dmacon cop_pc blt_busy clxdat`
- one packed word of drive scalars: `cyl side motor trk_dirty`

That is about 120 B plus the digests. `clxdat` was added by R0518 (`cc18e5df`) and is not in `line_loop.md` §3.

Missing pieces measured against ADR-0063 D2 (e). Every struct is memset at init (`am_cpu.c:48`, `am_chipset.c:251`, `am_bus.c:481`, `am_drive.c:593`, `am_timing.c:98`, `am_memory.c:897`, `am_kbd_model.c:288`, `am_pointing_model.c:253`). Padding still matters: host pointers (and host ASLR) rule out raw-byte hashing, so hashing by name stays mandatory.

| struct (size) | not hashed today | host pointers / padding |
|---|---|---|
| `am_timing_t` (32) | `lace lof long_line` (3 B); `standard` (constant) | 5 B pad |
| `am_bus_t` (176) | value fields, ~21 B: `cpu_word_cycles cycle_cck_debt prev_ipl external_ipl den_serial den_last_reset_key`. Bookkeeping that differs between the host and deferred schedules: `den_n den_open den_pending den_n_pending den_defer den_closed_cap/head/tail den_closed_overflow den_rows_delivered`. ADR-0067 D4 excepts only `paula_ring_r` and `paula_delivering` | 10 pointers (80 B), 24 B holes |
| `am_cpu_t` (96) | `last_instruction_timing` (8 B). No persistent prefetch state exists [inferred: no mutable statics in `src/machine` besides lookup tables and the taps] | 2 B hole |
| `am_chipset_t` (560) | about 515 B of value fields, including two `am_cia_t` (52 B each) | `den_rec` pointer; about 18 B holes |
| `am_drive_t` (12,840) | about 41 B of scalars (`chng prev_pins rot_hold word trk_cyl/side/valid wspan_* recording last_write_cck bad_sectors trk_len next_boundary_cck`) **plus `trk[6392]`, 12,784 B** | `medium` pointer |
| `am_memory_t` | `overlay` (4 B, offset 32) | three pointers |
| `am_kbd_model_t` (80) | about 61 B | `cia` pointer, 11 B pad |
| `am_pointing_model_t` (32) | about 22 B | `chipset` pointer |
| medium identity | nothing: `am_drive_insert` stores only the pointer (`am_drive.c:1008-1024`). No SHA exists in `src/machine`. The exporter computes one at insert but writes it to the log only (`refexport.c:228-230`) | — |

Exclusions that no longer bite: `spr_sr_*`, `spr_out`, the collision tables, `bplcon1/2`, `clxcon`, the colours and `aud_flt_*` are no longer in `am_chipset_t` (they moved to `am_denise_t` 15,696 B and `am_paula_t` 312 B). The `den_*` prefix now matches only bus-side fields: `den_rec`, `den_hpos`, `den_tick_phase`, `den_record_overflow` (`am_chipset.h:2752-2755`).

Cost, measured here at 1.27 ns/byte for FNV-1a:
- The about 680 B added, without `trk`: about 0.9 µs per line, about 1.4 % of a 64 µs line, more with per-field `LH` call overhead.
- `trk[]` by value: 16.2 µs per line, 25 % of a line. Not viable per line.
- Pi 4: roughly double [inferred].

## 2. R-SK11

The taps are process-wide statics: `am_memory.c:507-527` fires once per byte at `storage_byte_write`, and `am_drive.c:336-416` fires once per changed sector in `decode_sector`. Neither carries a clock or serial. A memory record is `(kind, offset24, value, 0)` (`am_machine.c:858-867`); a drive record is `(0xD5, offset32, 512 B)`. The first barrier of a step takes the whole stream and then resets it (`am_machine.c:946`).

What per-line attribution would need: the open serial `bus->den_serial` changes at `hpos 0` in `enter_one_cck`, before the chipset tick (`am_bus.c:101-108`). CPU accesses are performed after `am_bus_cpu_cycle` grants (`am_bus.c:582-670`). So a tap that reads `den_serial` stamps every bus-process write with its own line [inferred]. To do that:
- the tap needs a path to the machine (`am_line_t` has none);
- the k-line case needs per-serial accumulators.

Writes outside steps fall on the open serial: `end_run` from eject (`am_drive.c:1036`), reset (`:643`) and flush (`:723`). Writes into `trk[]` before decode have no tap at all.

## 3. R-SK7

**Host schedule:** `on_frame` fires in `am_bus_deliver_rows` from the `hpos 0` hook (`am_bus.c:198`, `:1329-1342`), the same clock as `frame += 1` (`am_timing.c:179-181`) and the serial change. `am_machine_line` returns at that step's boundary (`am_machine.c:967-974`), and `field_done` is read after the call (`refexport.c:308`). So the exporter's field boundary and the change of `timing.frame` fall on the same step boundary, k-line steps and LACE (Agnus's interlace bit) included. The audio partition therefore keys on the step boundary after the wrap, which is consistent with R-PA1.

Where they differ:
- **(a) A zero-units row at the wrap** (a `RESET` instruction at `hpos` 226 in the field's last line): `on_frame` is suppressed (`am_bus.c:1335`), but `timing.frame` still increments. The board's loop fires `on_field` anyway (`guest.c:519-523`, `636-640`), so from then on the exporter's `s->field` lags `timing.frame` by one.
- **(b) Machine reset:** `timing.frame` goes back to 0 (`am_timing.c:118`). On the board, /KBRST resets inside `ks_field` (`main.c:2424-2425`), so the next step sees `frame != last_frame` and fires a second `on_field` with no wrap [inferred]. The exporter has no reset path.
- **(c) Deferred schedule:** rows are delivered from `am_bus_den_wait` at the barrier (`am_bus.c:1262-1278`), when live timing is already past (0,0), so `on_frame` almost never fires [inferred]. This contradicts ADR-0066 D3 ("on cores `on_frame` is the bus's wrap"). It is latent: the exporter never defers, and the test sets `on_frame` to NULL (`test_denise_process.c:153`). `am_den_closed_t.reset_at_226` (`am_bus.h:652`) is set at `am_bus.c:1169` and never read.
- **(d)** AMBAR1's `(frame, vpos)` is the record's stamp (`am_machine.c:950`), not the beam at the boundary as `line_loop.md` §5 says.

## 4. The exporter's record today

**Manifest:**
- header (ROM and power-on ADF SHA-256)
- `F field frame_hash audio_hash samples lines same`
- `E field vpos cck applied|REFUSED [path]` or `E frame - - SKIPPED-late`
- `S name frame hash`
- `END fields N total H`, where `total` covers F lines only
- then `barriers N writes M`, printed after `END` (`refexport.c:289-363`)

**AMBAR1:** an 8-byte magic, then 24-byte records `u32 frame, u16 vpos, u16 0, u64 serial, u64 hash` in native byte order (`refexport.c:146-155`).

**`oracle barriers`** (`oracle_main.c:8-23`) compares the records byte for byte and names the first difference (frame, vpos, line, both hashes) or a length mismatch. It cannot name a field, which R0517's scope item 4 promised.

**Replaying board input on the host (R-0068-BOARD):**
- Events must be keyed by serial, because the board pops its queue at every line boundary (ADR-0068 D5) and `(field, line)` breaks under (a) and (b).
- Each event needs ADR-0068 D4's fields in pop order.
- Event kinds the grammar lacks: /KBRST, `am_kbd_post_reset`, keyboard STATUS.
- A disk insert needs the medium's SHA, and the host needs the medium's bytes. Write-through means an inserted image may differ from the pristine ADF.
- Transport: 24 B × about 15,625 lines/s is about 375 KB/s, far beyond the UART. It needs the SD card (FatFs) or a per-field fold.

## 5. The models' state

- **`am_kbd_model_t`:** the only host pointer is `cia`. `now_us`, `present_us` and `sync_us` are a virtual clock advanced by the constant 19,967 µs per field tick (`refexport.c:17,339`; `main.c:1446,2396`). Hashing them by value is deterministic, provided host and board tick the same number of times, which (b) breaks.
- **`am_pointing_model_t`:** the only host pointer is `chipset`. `pend`, `fields`, `steps` and `dropped` are deterministic only if posts reach the model at boundaries, which is ADR-0068's queue.

## 6. Inconsistencies Gate 0 must record

1. **Hash before the merge:** the code hashes inside `am_machine_line`, before the models' steps and the events, which the exporter runs after the call (`refexport.c:300-307,339-340`). ADR-0063 D1 (6) and D4 order the merge first. R0520 (ADR-0068 D6) changes this, so R0521 depends on R0520 freezing.
2. ADR-0063 D2 (e)'s "`am_bus_t` by value" would make the hash differ between the host and deferred schedules, against ADR-0066 D4's claim that every barrier's hash is the same on every schedule.
3. D2 (e)'s exclusion list names fields that have left `am_chipset_t`.
4. "`am_drive_t` by value" brings in `trk[]` (12,784 B), which goes against D2 (e)'s own "no per-line memory scan".
5. The medium's SHA is computed nowhere in the machine.
6. R0517's release document, scope item 3, says "address, width, value per store"; the code taps per byte with no width. Scope item 4 promises "named by field". Both belong under R-SK13.
7. Stale comments at `am_machine.h:400-411`: "cck / 227" and "the attribution is R0518's".
8. R0518 `denise_process.md` §5 says the frame hash closes on "the first row of a later frame" and that the `vpos`-0 stamp is reproduced. The code closes on `on_frame` and has no stamp reproduction (`refexport.c:121-140`). Latent.
9. `reset_at_226` is computed and never read.
10. Citation: ADR-0063 itself holds only R-SK1, R-SK2 and R-SK7. R-SK8 is withdrawn (`0065:98`), R-SK9 is at `0064:120`, and R-SK10 and R-SK11 are R0517's.

## Questions only ADR-0069 can settle

1. The field-list rule: which `am_bus_t` fields count as schedule state and are excluded? Are `den_serial`, `den_last_reset_key` and `den_hpos`/`den_tick_phase` hashed?
2. `trk[]`: a write-stream tap, a hash only when it changes, or an argued exclusion?
3. The medium's identity: does the machine compute the SHA at insert or does the inserter publish it? How is an image changed by write-through identified, and what is the eject marker?
4. The models' state: confirm `now_us` as a virtual clock, its place in the order, and whether `dropped` is included.
5. R-SK11: stamp writes per serial (giving the tap a path to the machine), or accept the fold? How are writes outside steps attributed?
6. R-SK7: is the field boundary `timing.frame` changing at a step boundary, or `on_frame`? What happens on a reset rewind, a zero-units row at the wrap, and the deferred schedule (`reset_at_226`)?
7. Does the hash sit after the models' steps and the events (R0520's order)?
8. The record format: keep AMBAR1, or a new version with explicit byte order and per-group sub-hashes for diagnosis? Events keyed by serial? Reset, keyboard-reset and STATUS events in the grammar? The insert SHA in the manifest?
9. On the board: storage or fold of the barrier stream, which build it is compared against, and the byte-order assumption.
10. R-PA1: does R0521 add a per-sample step index, or pass it to the successor owner?
11. What per-line cost budget does the complete hash get?
