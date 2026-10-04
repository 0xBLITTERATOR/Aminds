# R0522 — specification: the board's barrier hash against the host run (against ADR-0070 revision 6, ratified 2026-10-04)

The ADR is the authority (Manifest §11.1). This file fixes names, places,
formats and tests so that Gate 3 implements one reading of it. A clause here
that disagrees with the ADR is a defect of this file.

## 1. The shared record unit (`src/hal/am_input_record.c`, `include/aminds/am_input_record.h`)

Host-compilable, no board header, linked by the board image, the exporter, the
oracle and the tests.

- `am_input_record_t { uint32_t kind; uint32_t a; uint32_t b; uint32_t result; }`
  — `kind` one of `AM_INREC_*`, numerically equal to `rx_event_kind_t`
  (`RX_EV_KEY_MAKE` 0 … `RX_EV_PAD_STATUS` 10, `refexport.h:27-31`), pinned by
  `_Static_assert`s in a translation unit that sees both; `a`/`b` the named
  fields (key code; pointing kind and argument; STATUS code; DEV_STATUS byte);
  `result` 0 for true or `void`, 1 for false (R0521 rendering R2).
- `uint64_t am_inrec_fold(uint64_t h, const am_input_record_t *r)` — R0521's
  `rx_pub_fold` layout, byte for byte; the exporter's fold becomes a call to it.
- `int am_inrec_format(char *buf, size_t n, uint64_t field, uint16_t line,
  const am_input_record_t *r)` — `"[BI] %llu:%u <event>"` with `<event>` in the
  exporter's grammar: `key make %02x`, `key break %02x`, `key reset`,
  `key status %u`, `mouse dx %d`, `mouse dy %d`, `mouse btn %u`, `joy sw %u`,
  `pad status %u`; a record outside ADR-0070 D3's domain formats as
  `"[BI] %llu:%u unsupported"`.
- `uint64_t am_inrec_bh_fold(uint64_t fold, uint64_t barrier_hash)` — FNV-1a 64
  over the hash as 8 little-endian bytes; the fold starts at the offset basis.
- `int am_inrec_bh_format(char *buf, size_t n, const am_bh_t *f)` — the `[BH]`
  line: `[BH] <index> <frame> <first serial> <barriers> <bi_count> <bi_digest>
  <bk_count> <drops> <fold> <check>`, decimal for the counts and the frame,
  `%016llx` for `bi_digest`, `fold` and `check`; `check` is FNV-1a 64 over the
  line's bytes from `[` up to, not including, the space before `check`.
- `uint64_t am_inrec_line_digest(uint64_t h, const char *line)` — FNV-1a over
  a `[BI]`/`[BK]` line's bytes from `[` up to, not including, the line end.

## 2. The input port (`src/hal/am_input_port.c/.h`)

`void (*record)(void *ctx, const am_input_record_t *r); void *record_ctx;` in
`am_input_port_t`, NULL by default. Called right after each call of
`am_kbd_post_event`, `am_kbd_post_reset`, `am_pointing_post` at the pop loop
and in the recovery, with that call's result. Never for the tick, the hook,
`am_machine_reset`, `am_kbd_model_reset`. The comment block listing the
forbidden calls in callbacks names the sink and its no-push rule.

## 3. The board (`src/hal/rpi4/`, `AMINDS_BOARD_HASH`, OFF by default)

- **Build identity**: a header generated **at build time** (a CMake custom
  command run on every build) with the commit and a dirty flag, used by the
  banner (`board-hash=on id=<commit>[-dirty]` in the image config line) and by
  the exporter's `--version`.
- **`board_hash.h` / `board_hash.c`** (new, rpi4): the 512 KiB buffer and its
  rules — `bh_append(const char *line)` (never blocks; a `[BI]` line is dropped
  when free space is below the 64 KiB reserve; `[BH]`/`[BK]` lines use the
  reserve), `bh_drain(void)` (moves whole lines into the TX ring while each
  fits), `bh_wait(void)` (while fill > capacity − 256 KiB: `hal_wait_cb`, the
  drain; a wait ≥ `AM_KS_FIELD_US` ends with `gov_prime`), `bh_flush(void)`
  (halt paths), counters `bh_waits`, `bh_max` (µs), `bh_drops`.
- **`guest.c`** (under the option): the static `am_line_t`; the attach between
  the ROM load and the reset (the combined `if` split); key capture at boundary
  entry (`watch.fields`, `timing.vpos`) with `[BK]` by both rules of ADR-0070
  D4 (initial previous key (0, 0)); after `on_field`/`on_boundary`:
  `am_machine_line_barriers` (failure → `guest_request_halt`), then the
  rebase; `on_barrier` accumulates the field partition and emits each closed
  field's `[BH]` line through `bh_append` after the barriers call returns;
  accessors `guest_boundary_key(uint64_t *field, uint16_t *line)` and
  `am_line_t *guest_line_terms(void)` in `guest.h`; `bh_flush` on every halt.
- **`main.c`**: `ks_drain` calls `bh_drain` and `bh_wait`; `ks_field` and
  `ks_boundary` set `guest_line_terms()->model_hash` immediately after
  `am_input_port_boundary` returns; the swap gesture refused with a print
  after `am_disk_select_take` (wording avoiding every literal pinned by
  `tools/check_r0463_line_spelling.sh`); `[BM] medium_id=%016llx
  insert_us=%u` printed directly after the power-on insert (before the loop);
  the status line gains `bh_waits=`, `bh_max=`, `bh_drops=`.
- **`kbd_input.c`**: `kbd_input_bind_record()` installs the sink after
  `kbd_input_init`; the sink folds the record into `guest_line_terms()`'s
  `pub_digest`/`pub_count` with `am_inrec_fold` and appends its `[BI]` line
  (key from `guest_boundary_key`); counts the field's `bi_count`/`bi_digest`
  through `board_hash.c`.

## 4. The exporter and the oracle

- `refexport`: the script list grows as needed (both builds); `--version`
  prints the build identity; the fold calls `am_inrec_fold`.
- `oracle barriers --fold-fields IN`: one line per partition, `<index>
  <frame> <first serial> <barriers> <fold>`; `oracle fnv FILE`: the file's
  FNV-1a 64 as `%016llx`.
- `tools/board_compare.sh CAPTURE ROM ADF`: ADR-0070 D6's procedure, printing
  `PASS over n fields` (with `stopped at [BK] at field F` when one exists), or
  `FAIL at field k`, or `DAMAGED at field k` / `REFUSED: build id`.

## 5. Tests (`releases/R0522_Board_Hash/tests/host/`)

T1–T7 as ADR-0070 D9 states them, in `test_board_hash.c` (T1, T2, T5, T7),
`test_board_method.c` (T3, a host harness driving the machine as `guest.c`
does with the port, the sink, the line, a host copy of the buffer rules, and
the comparison path; T4; T6). T7(b): the frozen R0521 exporter's AMBAR2 sha256
for a fixed eleven-kind script recorded in `docs/` before the fold moves.
Checks per ADR-0070 D9, mutation-tested.

## 6. Acceptance

Gate 4 per ADR-0070 D9 (host), then the board images: `r0522-hash` (option ON,
`Bubble Bobble` as `joy.adf`) and this commit's bench image (option OFF, same
disk) for D7's cost runs. The sitting (Francesco's) per D7; the comparison
closes R-0068-BOARD under its criterion.
