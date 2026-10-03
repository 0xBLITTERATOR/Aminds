# R0521 — Gate 0 research, second pass (2026-10-03, after R0520's freeze)

Read-only research by a general-purpose subagent against `main` at `6bb0a237`; every finding of the first pass (`gate0_research_1.md`) restated against the code after R0520. Recorded verbatim.

---

**R0521 Gate 0, second pass: the code at `6bb0a237` (R0520 frozen) checked against pass 1**

I changed no files. The only scratch output is a struct-layout probe in `scratchpad/r0521g0b/`, built with host gcc on aarch64 and read with `gdb ptype /o`. All `file:line` references are to HEAD. Anything I inferred is marked [inferred].

## 1. `line_barrier`'s field list compared with ADR-0063 D2 (e) and D5

**Today** (`src/machine/am_machine.c:988-1020`): `rec->serial`, the reset-only digests, `rec->digest`, `rec->paula_digest`, `mask`, `stream_hash`, `timing.cck/hpos/vpos/frame`, the 68000's registers plus `stopped`/`reset_line`, `intena intreq dmacon cop_pc blt_busy clxdat`, and one packed word of drive scalars. That is about 152 B, so about 0.19 µs per line at 1.27 ns/byte.

- **Changed:** `mask` is now `chipset.clx_merged`, read only by the first barrier and then cleared (`:1117-1119`).
- **Changed:** the hash now runs after the input steps (resolved by R0520, see §7 item 1).
- **Unchanged:** the order of the fields.

**What D2 (e) still requires that is not hashed**, with the cost per line at 1.27 ns/byte:

| group | unhashed | ≈ cost per line |
|---|---|---|
| `am_timing_t` (32 B) | `lace lof long_line` (3 B) | 4 ns |
| `am_bus_t` (now 184 B, was 176) | value fields: `cpu_word_cycles cycle_cck_debt prev_ipl external_ipl` (5 B, `am_bus.h:416,450,476,521`); `den_last_reset_key` (8 B, `:624`), which is real machine state because the merge filters on it (`am_machine.c:303`) [inferred: include] | 17 ns |
| `am_cpu_t` (96 B) | `last_instruction_timing` (8 B, offset 78) | 10 ns |
| `am_chipset_t` (560 B) | about 515 B of value fields, including `cia_a`/`cia_b` (52 B each, offsets 352/404). There is 1 pointer (`den_rec`) and 18 B of holes | 0.65 µs |
| `am_drive_t` (12,840 B) | about 41 B of scalars, **plus `trk[6392]` (12,784 B, offset 16)** | 52 ns; `trk` 16.2 µs (25 % of a 64 µs line) |
| `am_memory_t` | `overlay` (`am_memory.h:301`) | 5 ns |
| keyboard model (80 B) | about 61 B; `cia` pointer at offset 56 | 77 ns |
| pointing model (32 B) | about 22 B; `chipset` pointer at offset 0 | 28 ns |
| medium identity | none (§7 item 5) | 41 ns for a 32 B SHA per line, or hash it only on change |
| host-facing halves' publications | none | about 3 B per popped event, zero on most lines |

The total without `trk` is about 700 B, about 0.9 µs per line, about 1.4 % of a host line. On the Pi 4 it is roughly double [inferred], against R-DN6's board ratio of 94–96. Field-by-field `LH` calls add call overhead on top. Every hash changes anyway, so ADR-0069 is also free to pick a faster word-wide hash.

**Fields that must be excluded** for the hash to be the same on every schedule and on every driver:

- `am_bus_t`:
  - `den_n den_open den_pending den_n_pending den_defer`: they differ between the host and deferred schedules.
  - `den_closed_cap/head/tail den_closed_overflow den_rows_delivered`: FIFO and delivery bookkeeping.
  - `paula_ring_r paula_delivering`: already excepted by ADR-0067 D2.
  - New in R0520: `den_retain` (attachment state, which differs between a board with no line and the host) and `step_close_any/k/first` (step-local, `am_bus.h:655-658`). Their header comment says "outside the barrier hash" (`:643`), but **no ADR clause says so**.
- `am_chipset_t`:
  - `clx_merged`: already hashed as `mask`, so including it would count it twice.
  - `den_record_overflow`: zero at every successful barrier.
  - `den_hpos`, `den_tick_phase` (`am_chipset.h:2753-2754`): bus-side record bookkeeping.
- `am_machine_t`: `line_attached`, `profile`, `initialized`. `am_denise_t` is excluded whole (`0066:141`); `am_paula_t` is excluded by omission.

**Changed — the `den_*` rule:** D2 (e)'s `den_*` exclusion now catches bus-process state (`den_serial`, `den_last_reset_key`, `den_hpos`) rather than Denise's state. The rule needs to become an explicit list of names.

**The models are out of `am_machine.c`'s reach.** Both models live in `src/machine` (`am_kbd_model.c`, `am_pointing_model.c`), but their instances live in the drivers:

- the exporter's `rx_state_t.kbd/ptr` (`refexport.c:78-79,290-291`);
- the board's `g_kbd_model`, reached through `am_input_port_t.kbd/ptr` (`am_input_port.h:71-72`).

The port is in `src/hal`, so the machine cannot reach the publications either. ADR-0069 has to choose a mechanism, for example:

- model pointers registered on `am_line_t` at attach;
- a digest argument passed to `am_machine_line_barriers`;
- a `line->input_hash` that the port folds into.

## 2. R-SK11 — mostly unchanged

**Unchanged:**
- The taps are process-wide and carry neither a clock nor a serial (`am_memory.c:507-527`, `am_drive.c:336-404`).
- The first barrier takes the whole stream and resets it (`am_machine.c:1006,1011-1012`).
- Per-serial stamping is still possible: the open serial changes at `hpos 0`, before the chipset tick (`am_bus.c:101-108`). It would need a path from the tap to the machine and per-serial accumulators, and k is now bounded only by the 4,095-entry FIFO (R-0068-FIFO).

**Changed:**
- Writes made by the input steps between the two phases now fold into the next first barrier, as ADR-0068 intends:
  - a script eject or insert (`end_run`, `am_drive.c:1036`);
  - a /KBRST reset (`:643`).
- **New observation:** the k barriers of one boundary all hash the same live scalars, read at hash time (`am_machine.c:1007-1010`). So the attribution problem covers state as well as streams.

## 3. R-SK7 — the field boundary

- **(a) A row with no units at the wrap: unchanged.**
  - `on_frame` is suppressed (`am_bus.c:1350`), while the board's watch keys on `timing.frame` (`am_machine.c:1145-1157`, `guest.c:873-879`).
  - **Now worse:** the exporter's tick and hook key on `field_done` (`refexport.c:338,358-359`), but the board's port keys on the watch (`main.c:2501`). Once the models are hashed, the hash diverges by one tick in this case.
  - No acceptance title executes a `RESET` instruction (`denise_process.md:101-102`).
- **(b) Reset rewind: resolved on the board by R0520.** `am_line_watch_rebase` runs after every callback and on a `cck` rewind (`guest.c:883,926`), so there is no spurious second `on_field`.
  - The exporter still has no reset path (only `refexport.c:287`).
  - Adding R-0068-GRAMMAR's RESET would give it one. It would then have to take /KBRST at a field-closing boundary in the port's order (`am_input_port.c:253-259`), with `s->field` monotonic while `timing.frame` rewinds.
- **(c) Deferred schedule: unchanged.** The path is `am_machine.c:1053-1078` → `machine_merge` → `am_bus_den_wait` (`am_bus.c:1270-1286`) → `deliver_rows` (`:1344-1357`). The timing is past (0,0) by then, so `on_frame` almost never fires there [inferred].
  - This still contradicts ADR-0066 D3 (`0066:108`). It stays latent (`test_denise_process.c:153` sets `on_frame` to NULL).
  - `reset_at_226` is written at `am_bus.c:1173-1177` and never read.
- **(d) AMBAR1's stamp: unchanged.** `on_barrier` receives `rec->frame/vpos` (`am_machine.c:1019`), which is the record's stamp when it opens (`am_bus.c:1210`), not the beam at the boundary that `line_loop.md:91-93` describes.
  - The k records of one boundary carry distinct stamps, and the frame restarts at 0 after a reset.

## 4. The exporter's record

**Unchanged:**
- The manifest (`refexport.c:300-308,316,319,346,367-368,385`).
- AMBAR1: an 8-byte magic, then 24-byte native-order records (`:147-155,281`).
- `oracle barriers` compares bytes and names frame, vpos, line and both hashes, never a field (`oracle_main.c:8-23`).

**Changed:**
- The line is attached before the reset (`refexport.c:279-287`).
- Barriers run at the next loop top, after the F block, the tick and hook, and the events (`:325-334`), and once more after the loop (`:365`).

**R-0068-BOARD:**
- **Keys:** events must be keyed by serial. Serials start at 1 in `am_bus_den_start` (`am_bus.c:1257-1258`), and init followed by reset is identical in the exporter and in `guest_run_kickstart` (`guest.c:778-786`) [inferred: they align].
- **What to record:**
  - the port's pushes or pops, including RESET, keyboard STATUS and pointing DEV_STATUS, plus the recovery's synthesized events (ADR-0068 D4);
  - the disk swaps, which do not go through the port (`main.c:2512-2518`), with the SHA of the image at insert. Write-through means the SD image is not the pristine ADF.
- **Recording pushes vs pops:** recording pushes reproduces the refusals when replayed through `am_input_port` [inferred]. Recording pops is simpler, but it bypasses the port.
- **Conflict with ADR-0068:** D6 says "the exporter does not use `am_input_port`", so replaying through the port amends D6.
- **Transport:**
  - The full barrier stream is 24 B × about 15,625 lines/s, about 375 KB/s.
  - UART0 runs at 115200 8N1 (`uart0.h:5`), about 11.5 KB/s, and its TX already carries the console (its RX is the keyboard link).
  - That leaves SD through FatFs, which stalls like the write-through does, or a per-field fold (about 1.2 KB/s) followed by bisection on the host. Events are sparse and fit the UART.
- **Board cost:** the board would have to attach a line, which turns on `den_retain` and the FIFO, and call `am_machine_line_barriers` after its callbacks. That call only pops, so it is usable after plain steps [inferred]. Its per-byte tap and hash cost lands on R-DN6.
- **Hand-off:** the comparison itself needs a sitting, which is Francesco's.

**R-0068-GRAMMAR:** the grammar has eight kinds (`refexport.h:21-22`). There are no RESET, keyboard STATUS or DEV_STATUS events, and nothing performs /KBRST.

**R-0068-EJECT — confirmed.** On `F:L disk eject`, the 4-token fallback at `refexport.c:185` matches with `":L"`, `"disk"` and `"eject"` as tokens, and the line returns -1 at `:194`. The 3-token eject form (`:196-199`) is never reached.

## 5. Register rows

| row | current text (short) | what R0521 must do |
|---|---|---|
| R-SK10 (`STATE:86`) | complete the subset per D2 (e), plus the D5 publications | the field list, the exclusions, and the publication mechanism (§1) |
| R-SK11 (`:87`) | multi-line writes go to the first barrier | stamp per serial, or ratify the fold; scalars too (§2) |
| R-SK13 (`:94`) | R0517 scope items 2 and 3 contradict the code; R0520's half disposed of | close it with ADR-0069's list. Also items 3 ("width per store") and 4 ("named by field"), `R0517_Line_Loop.md:30-41` |
| R-0068-BOARD (`:95`) | the board's hash against the host run | recording, transport, replay, comparison (§4) |
| R-0068-GRAMMAR (`:96`) | RESET/STATUS in the grammar | add them, plus DEV_STATUS and the /KBRST path |
| R-0068-EJECT (`:97`) | `F:L disk eject` is rejected | fix the parser |
| R-PA1 (`:106`; `0067:526-535`) | no per-sample step index | add one, or pass the row to its successor owner explicitly |
| **R-SK7** | **appears in no row of the state file**: it exists only at `0063:221-222` and `0068:744` | add the row; decide (a)–(d) |

## 6. The Skeleton's acceptance and the AMBAR1 chain

- **What is already met:** R0518–R0520 each met ε = 0 and two runs identical at every barrier, but over the subset hash.
- **What R0521 adds:** "identical at every barrier" over D2 (e)'s state is ADR-0063 D5's definition, so R0521's completion is needed. D5 also asks for the board against the host, which is R-0068-BOARD.
- **Beyond R0521:** dispose of the rows the milestone owns before closure. The "ε — to derive" row is stale, since ADR-0065 sets ε = 0; O-AUDIO-DMA, R-DN1, R-PA3, R-PA5, R-0068-FIFO/TA and C-0068-Q also need re-homing.
- **The chain:** the AMBAR1 byte-identity chain ends by construction; ADR-0068 itself predicts this (`0068:543-549`). After that, acceptance can compare:
  - F lines and the Oracle against golden;
  - two runs identical under the new hash;
  - an invariance check that the `(frame, vpos, serial)` columns and the barrier count are identical to R0520's AMBAR1;
  - optionally, an R0520-equivalent sub-hash carried in the record, which keeps the chain.

## 7. Inconsistencies between ratified text and code (pass 1's ten, restated)

1. The hash ran before the merge. **Resolved by R0520** (`am_machine.c:1082-1124`, `refexport.c:325-334`).
2. "`am_bus_t` by value" against schedule independence. **Holds, and is worse:** R0520 added four bookkeeping fields that are excluded only by a header comment.
3. The exclusion list. **Changed:** ADR-0066's inline note retired the moved fields; what remains is the misscoped `den_*` prefix (§1).
4. `trk[]` against "no per-line memory scan". **Holds.**
5. No medium SHA in the machine. **Holds** (`am_drive.c:1008-1024`). The exporter logs one only (`refexport.c:217`); `src/hal/rpi4/am_sha256.c` is HAL-side.
6. R0517 scope items 3 and 4. **Holds.**
7. Stale comments in `am_machine.h`. **Holds,** now at lines 415, 438-441 and 444. Lines 419-425 are also stale ("the merge that remains is EMPTY").
8. `denise_process.md:99-103` on frame-hash closure and the `vpos`-0 stamp. **Holds.**
9. `reset_at_226` is never read. **Holds.**
10. Citations. **Holds.** Also: R-PA1's "per R0517's release document" — that document names R0521 (`:78`), not R-PA1.

New:

11. ADR-0068 D6 ("no port in the exporter") against R-0068-BOARD's replay.
12. The D5 amendment hashes "publications" that the exporter's path never forms.
13. R-SK7 is missing from the register.

## Questions only ADR-0069 can settle, most design-shaping first

1. **The board comparison (R-0068-BOARD).**
   - Does the board attach a line and pay the per-line cost on every image, or only on a dedicated image?
   - Transport: SD, or a per-field fold over UART followed by host bisection?
   - What is recorded: the port's pushes or its pops, with disk swaps and SHAs, keyed by which serial?
   - Is the replay driver the exporter (amending ADR-0068 D6) or a new tool?
2. **How the models' state and the publications reach `line_barrier`:** pointers registered on `am_line_t`, a digest argument, or a fold driven by the port?
3. **The exact field list:** an explicit list of names replacing the `den_*` prefix rule; the `am_bus_t` and `am_chipset_t` exclusions (§1); whether `den_last_reset_key` and `last_instruction_timing` are hashed.
4. **`trk[]`:** a tap on the drive's word writes, a hash only on change, or an argued derivation from the medium plus the streams.
5. **The medium's identity:** computed by the machine or published by the inserter; which SHA implementation (a third copy, or a shared one); the eject marker.
6. **R-SK7:** the field boundary as a `timing.frame` change, so the exporter also adopts the watch, against `on_frame`; behaviour in (a), (b) and (c); what becomes of `reset_at_226`; the AMBAR stamp's definition.
7. **R-SK11:** stamping per serial, against ratifying the fold for both streams and scalars.
8. **The record format:** AMBAR2 with explicit little-endian order, per-group sub-hashes (about 4× file size) or a diagnostic dump mode, and naming by field. Plus the manifest's insert SHA and serial-keyed E lines.
9. **The grammar:** RESET, keyboard STATUS and DEV_STATUS; /KBRST in the exporter; the eject fix.
10. **The hash function and its budget:** keep FNV-1a byte-wise, or a faster word-wide hash; how much per-line cost on the host and the board, given R-DN6.
11. **Acceptance after the chain breaks:** column and count invariance against R0520, and whether an R0520-equivalent sub-hash is kept.
12. **R-PA1:** add a per-sample step index now, or pass the row on explicitly.
