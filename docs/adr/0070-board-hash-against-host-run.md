# ADR-0070 — The board's barrier hash against the host run

- **Status:** **PROPOSED** (revision 3, 2026-10-04) — Scanline Skeleton milestone, R0522. Blind Gate 2 attempts 1 and 2 FAIL, applied here; awaits attempt 3 and Francesco's ratification. **This ADR amends ratified ADR-0068 (D3, D4, D8 check (6), C-0068-Q) and ADR-0069 (D5, Consequences), and supersedes by declaration (Manifest §36.2) R0520's frozen `specs/hal_boundary.md` §2 and §3, as §Amends lists.** Implements Manifest v2.1 §17.8's board clause and ADR-0063 D5's ("The board hashes the same state against the host run of the same build").
- **Scope:** a diagnostic board image (`src/hal/rpi4/`, CMake option `AMINDS_BOARD_HASH`, OFF by default); the input port's record sink (`src/hal/am_input_port.c`); a shared, host-compilable record unit (`src/hal/am_input_record.c`, `include/aminds/am_input_record.h`); the exporter's script intake (`tools/refexport/`); `oracle` helpers and a comparison tool (`tools/`). The machine (`src/machine`) is unchanged. The bench images' behaviour is unchanged. The Frozen Reference is untouched.

## Context

Eight facts fix this ADR's shape (R0522 Gate 0,
`releases/R0522_Board_Hash/R0522_Board_Hash.md`; research
`docs/gate0_research.md`):

1. **§17.8 prescribes the transport and the grain.** "On the board the
   comparison is against the scanline machine's own host run — the same build,
   the same published state — through a per-field hash stream over the UART, at
   a stated cost"; input "is recorded and replayed at scanline granularity,
   applied at the first step boundary at or after the named line's start — the
   point the Reference's exporter already uses — in both machines; on the
   board, live input is recorded at that same grain so that the host run the
   board's hash stream is compared with can replay it"; and "floating-point
   stays out of the published state unless a release proves its result
   identical on host and board".
2. **The UART is one PL011 at 115,200 baud**, about 11,520 B/s each way: TX is
   the console, RX the RP2040 link. A per-line barrier stream (24 B × about 15,625 lines/s) is 32 times the link; a per-field fold line of about 66 B is about 3.3 KB/s. When
   the TX ring is full, a print drains synchronously and calls the wait hook
   (`uart0.c:190-198`), which runs the input decode.
3. **The board steps like the host schedule**: `am_machine_step` with the line
   watch, callbacks on LINE (R0520). It attaches no line today; its reset is in
   `guest_run_kickstart` (`guest.c:788`).
4. **The input port reports only key events, to one observer**
   (`am_input_port.h:81`), and discards the models' return values, which
   ADR-0069 D5's publication record needs.
5. **The exporter's grammar covers every event the port can apply** (R0508's
   `export_format.md`, extended by ADR-0069 D9: key make, break, reset, status;
   mouse dx, dy, btn; joy sw; pad status), and its boundaries and order coincide
   with the board's: tick, hook, events, recovery, /KBRST, `model_hash`,
   barriers. Its event field is `s->field`, the `on_frame` count, which equals the board's `fields_closed` at every boundary on the host schedule: both count exactly at the clock where the beam is at (0,0) with a row of units (ADR-0069 D6; `am_bus.c:1375-1379`), and a machine reset closes its record outside that block, so neither counts it; R0521's frozen T7 shows the equality over 400 fields of one title without a reset, and this release's T3 asserts it across a /KBRST. It caps a script at 4,096 events and
   ignores the rest silently (`refexport.c:329-330`).
6. **Disk swaps need the inserted media's bytes on the host**, and
   write-through changes the card's image during a sitting; the board's disk
   change follows /KBRST, the exporter's disk events precede it; two exporter
   inserts trigger R-0069-M2.
7. **The hash costs the board** about 1 KB of FNV-1a per line, estimated +5–7 %
   [inferred], where R-DN6 has fired (ratio 93–95 during play).
8. **Provenance**: the board banner prints the ROM's sha256 prefix but no
   commit; the insert print carries no medium identity (`main.c:1823`).

## Decision

### D1 — The first comparison: keyboard, mouse, joystick and /KBRST; no disk swap

The hash image refuses the disk-swap gesture and prints that it did. The
power-on disk is the only medium. Disk swaps — their media's provenance, the
place of the board's disk change against /KBRST, which ADR-0069 D5 handed to
R0522 to decide, and R-0069-M2 — are carried as R-0070-SWAP. Neither §17.8 nor
ADR-0063 D5 requires every input kind in one comparison.

### D2 — A diagnostic image that hashes every barrier

With `AMINDS_BOARD_HASH=ON` (image name `r0522-hash`; the banner carries `board-hash=on` and a build identity — the commit and a dirty flag, generated **at build time**, not at configure time — and the tool refuses a dirty build):

- `guest.c` owns the board's `am_line_t` (a static of `guest_run_kickstart`)
  and attaches it between `am_memory_load_rom` and `am_machine_reset`, as the
  exporter does (ADR-0068 D6), so the reset's record is hashed;
- after every `on_field` or `on_boundary` callback — after `ks_field`'s disk
  change and write-through — `guest.c` calls `am_machine_line_barriers`, then
  rebases the watch;
- `guest.c` captures the boundary's key — the watch's field count and
  `timing.vpos` — at boundary entry and exposes it, and the line's driver
  terms, through `guest.h` accessors (`guest_boundary_key`, `guest_line_terms`):
  the HAL code in `main.c` and `kbd_input.c` reads no `am_bus_t` field
  (§14.2), and the machine gains no API;
- `main.c`'s callbacks set `model_hash` **immediately after `am_input_port_boundary` returns** (after /KBRST, before any further print or model call), from `am_pointing_model_hash(ptr, am_kbd_model_hash(kbd, FNV basis))` — the only write of `model_hash`; the record sink (D3), whose home is `kbd_input.c`, installed after `kbd_input_init` (which clears the port's callbacks, `am_input_port.c:29`), is the only writer of `pub_digest`/`pub_count`;
- a failing `am_machine_line_barriers` takes the halt path (`guest_request_halt`, ADR-0068 D3's mechanism);
- with the option OFF, none of this is compiled, and with the sink NULL the
  port behaves as before; the bench images' behaviour and cost are unchanged.

### D3 — The port's record sink: the events the models received

`am_input_port_t` gains `void (*record)(void *ctx, const am_input_record_t *r)`
and its context. The port calls it for **each call of `am_kbd_post_event`,
`am_kbd_post_reset` and `am_pointing_post`** — at the pop loop and in the
recovery, in pop and recovery order — with ADR-0069 D5's fields: the kind, the
named fields, and the entry point's return value (`am_kbd_post_reset`, which is
`void`, recorded with result 0, as the exporter does, `refexport.c:234`). **The
tick, the pointing hook, `am_machine_reset` and `am_kbd_model_reset` are not
records**: they follow from the model state and the field boundary on both
sides, and the exporter records none of them. The existing key observer (the
disk-select gesture) is unchanged.

The sink is added to ADR-0068 D3's list of callbacks that must not call `am_machine_step`, `am_machine_line*`, a model entry point **or a port push** (a push inside the recovery would change `down` mid-loop), and to D8's check (6). **The sink prints nothing**: it folds the record into the line's
`pub_digest`/`pub_count` and appends its formatted `[BI]` line to a board-side RAM buffer owned by `main.c`, which `ks_drain` empties into the UART (D4's buffer rules); so no UART stall, and no wait-hook decode, happens inside the port's boundary.

**One shared unit**, `src/hal/am_input_record.c` with
`include/aminds/am_input_record.h`, host-compilable, holds the record type,
the kind codes, the publication fold, the `[BI]` formatter and the `[BH]` fold.
The kind codes are numerically equal to the exporter's `RX_EV_*`, pinned by a static assertion, and the exporter's `rx_pub_fold` is replaced by the unit's fold, byte for byte the same; no frozen test pins the fold's layout (it is R0521's Gate 3 rendering R2), so this release's T7 does. The board and the
tools link the same unit.

### D4 — What the board prints

- **`[BH] <index> <frame> <first serial> <barriers> <bi_count> <bi_digest> <fold> <check>`**,
  one line per field: a field is a maximal run of consecutive barriers whose
  record stamp has the same `frame` (the stamp `on_barrier` receives, ADR-0069
  D6); fields are compared by `<index>` (0, 1, …), since `frame` repeats after
  a /KBRST; `<fold>` is FNV-1a 64 over the barriers' hashes, each as 8
  little-endian bytes, in order; `<bi_count>` and `<bi_digest>` count and digest (FNV-1a) the `[BI]` lines emitted **between the previous `[BH]` line and this one, in capture order**, over each line's exact bytes from `[` up to, not including, the `\r` that `uart0_puts` adds; `<check>` is FNV-1a over this line's own preceding text, so a garbled `[BH]` line is detected too; the tool checks that the indices are continuous. A damaged capture is reported as damaged, never as a divergence. The line is built after `am_machine_line_barriers` returns, into the same RAM buffer.
- **`[BI] <field>:<line> <event>`**, one line per record of D3, `<event>` in the
  exporter's grammar (R0508's `export_format.md:55-79`, extended by ADR-0069
  D9), `<field>:<line>` the boundary key captured at entry. With the tag
  stripped, the `[BI]` lines are the replay script.
- **`[BK] <field>:<line>`**, emitted by `guest.c` at key capture **whenever a boundary's key is less than or equal to the previous boundary's**: a key that rewinds within a field — after a /KBRST at a boundary with `timing.vpos` above 0, and in ADR-0069's case (a), where the beam wraps without a field being counted — would make the script's order ambiguous (the exporter refuses an out-of-order script, `refexport.c:333`). The tool compares only the `[BH]` lines emitted before the first `[BK]` and truncates the script there (R-0070-KV). `[BK]` is not part of the script and not part of `pub_digest`.
- **`[BM] medium_id=<16 hex> insert_us=<n>`** after the power-on insert:
  ADR-0069's delegated measurement of the insert-time identity on the Pi.
- **Bandwidth, stated**: the `[BH]` and status lines are about 3.4 KB/s; a `[BI]` line is about 26 B, so a moving mouse (about 375 events/s) adds about 9.75 KB/s — about 114 % of the link with the rest — and a saturated input burst exceeds it several times. The recommended sitting uses keyboard and joystick (D7).
- **The buffer**: 512 KiB in `main.c`, filled by the sink and the `[BH]`/`[BK]`
  lines, emptied by `ks_drain` into the TX ring **one whole line at a time, and
  only when the whole line fits** in the ring, so a direct print (the status
  line, the LED, the rewind and SD messages) can never split a buffered line.
  **The sink never blocks**: it is called inside the port's boundary.
  Instead, `ks_drain` — which runs outside any boundary — waits, draining the
  ring, while the buffer's fill exceeds its capacity minus W, where W bounds
  what can be appended between two drains: the queue's 4,096 entries, plus the
  recovery's up to 133 records per boundary (128 BREAKs, the button and switch words, two DEV_STATUS, a RESET) for up to 32 boundaries (one drain per 32
  steps), plus the `[BH]`/`[BK]` lines, at most about 230 KB; W = 256 KiB. So
  the buffer cannot overflow and nothing is lost; the board loses real time
  instead, counted on the status line (`bh_waits=`, `bh_max=`) besides
  `tx_stalls`, and the longer stops can make the input port refuse events in
  this image (C-0068-Q's premise assumed SD operations were the only long
  stops).

### D5 — The exporter reads a script of any length

In both builds the script is read into a list that grows as needed (each event about 280 B with its path field, about 190 MB for a 30-minute session with a moving mouse); a malformed line stays an error; the silent 4,096 cap is gone. The Reference build's parser changes again (a decision, §Decisions). Nothing else in
the exporter changes: the event key stays `s->field`, which equals the board's
field count (fact 5).

### D6 — The host comparison

- **`oracle barriers --fold-fields IN`** prints D4's `<index> <frame> <first
  serial> <barriers> <fold>` from an AMBAR2 file, with the shared unit's fold.
- **`oracle fnv FILE`** prints a file's FNV-1a 64 (the medium identity's
  function).
- **`refexport --version`** prints the exporter's build identity (commit and dirty flag, generated at build time); the manifest is unchanged, so the golden reproduction holds.
- **`tools/board_compare.sh CAPTURE ROM ADF`**: checks the banner's build identity against `refexport_new --version` and refuses a mismatch or a dirty build; the ROM's prefix; the
  ADF's identity against `[BM]`; extracts the `[BI]` lines as the script and
  checks each field's `bi_count`/`bi_digest` (a mismatch reports a damaged
  capture); determines n, the number of complete `[BH]` lines before the first `[BK]`, minus the last (which a power-off may cut); writes the script **truncated to keys below field n + 2 and at the first `[BK]`**; runs the new-machine exporter until its folded stream has **at least n + 1 complete partitions** (starting at n + 2 fields and rerunning with more if a reset merged partitions); checks the exporter's E lines against the truncated script (as many, each at its key, no SKIPPED-late); compares **exactly the first n fields** by index; prints the first differing field, or PASS with n. The
  extra fields make sure the host has hashed every field the board has, the
  boundary closing field n−1 included (its events precede its last barrier).
  A `[BK]` line stops the comparison at its field and reports ambiguous.
- **A FAIL is a blocking defect**: this ADR's decision, reading ADR-0063 D5's board sentence with its twin-run rule ("a difference is a blocking defect", `0063:150-155`) and §4.4; not only a trigger for localisation.

### D7 — The sitting and the stated cost

One sitting:

1. **The stated cost, at an identical workload**: this commit's bench image (option OFF) and `r0522-hash`, each from power-on to the title screen with no input, the same disk; read over the disk-load window (machine time `t=` 10–20 s, where the bench image runs below 100 %) `ratio`, the lead and FIFO counters, `tx_stalls`, `bh_waits`. §17.8 asks for the cost to be stated; it is a measurement, not a pass condition.
2. **The card's image to the host, after the cost runs** (a boot can write to the disk), unless the host already has identical bytes (`oracle fnv` against `[BM]`).
3. **The comparison**: on `r0522-hash`, play with keyboard and joystick; one Ctrl-Amiga-Amiga; the capture to the tool. The mouse is not compared in this sitting (its event rate exceeds the link, D4).

### D8 — A divergence is named by its field

The first differing field is the comparison's answer. Localising inside the
field — group folds for a named window of fields, or a RAM ring dumped by a
gesture — is a later sitting's (R-0070-LOC).

### D9 — Checks and tests

- **Checks**: the buffer's sink path never waits, `ks_drain` alone waits; with the option ON, the attach precedes the reset and the
  barriers call follows the callbacks, before the rebase; `model_hash` written
  once, after the port's boundary; the sink called at exactly the three entry
  points, at the pop loop and the recovery, and nowhere for the tick, the hook
  or the resets; the sink prints nothing; the swap gesture refused; with the
  option OFF, no hash code in the image; `AM_KS_FIELD_US == RX_FIELD_US`; the
  models initialised at the same point on both sides (after the insert, before
  the first step); no `float` or `double` in `src/machine` (§17.8's
  floating-point premise holds today).
- **Tests** (`releases/R0522_Board_Hash/tests/host/`): **T1** the sink: one record
  per entry-point call, pops and recovery events in order, results included,
  nothing for the tick, hook or resets; **T2** the `[BH]` fold equal between the
  shared unit and `oracle barriers --fold-fields`; **T3 the method on the
  host**: a harness driving the machine as the board's loop does (steps, the
  watch, the port with the sink, the line, the drain into a buffer) with
  scripted live input — a refusal recovered with BREAKs, a DEV_STATUS and a
  RESET; a type-ahead overflow; a /KBRST; a step spanning several lines; an
  event at the boundary that closes the last compared field; a burst that drives the buffer past capacity minus W; a case (a) rewind and its `[BK]` — and the tool's path (extraction, exporter replay of n + 2 fields, fold) give identical
  `[BH]` folds for the first n fields and equal publication digests; **T4** a
  script of more than 4,096 events replayed; **T5** the `[BI]` formatter round
  trip: every kind over its full argument range (signed dx/dy −128..127, hex
  key codes) parses back through `rx_parse_event` to the same event; **T6** a damaged capture (a `[BI]` line dropped, a `[BH]` line garbled, a status line interleaved) reported as damaged, not divergent, and buffered lines never split by direct prints; **T7** the publication fold: (a) the shared unit's fold against an independent re-implementation of R0521's layout over every kind, insert, eject and a refused result included; (b) before the fold moves, the sha256 of the AMBAR2 file the frozen R0521 exporter writes for a fixed script covering all eleven kinds is recorded, and after the move the file is byte-identical.
- **Gate 4**: T1–T6; R0517–R0521's frozen suites, R0508's `test_refexport` and
  the golden reproduction unchanged; T7's byte identity; `verify`; both images build; then Francesco's sitting. **Gate 3 runs escalated** (`gate-new-mechanism-implementation`), as ADR-0068 D8 and ADR-0069 D10 did.

## Alternatives considered

- **The per-line stream, or the SD card.** Rejected: 32 times the UART; the card
  stops the polled machine for each block (Gate 0 G1).
- **A new host tool replaying the pops through `am_input_port`.** Rejected: §17.8
  names the exporter's point as the grain, the exporter's grammar and order
  already match the board's, and a second driver would duplicate it.
- **Hashing in the bench images.** Rejected: +5–7 % on a board losing real time
  (fact 7).
- **Disk swaps in the first comparison.** Rejected for now (D1, fact 6).
- **Recording the RP2040 packets instead of the models' calls.** Rejected: the
  recovery synthesizes events and refusals drop others; the model calls are
  what the machine received.
- **Printing from the sink.** Rejected: a full TX ring would run the wait hook's
  input decode inside the port's boundary (fact 2).
- **A compact binary encoding of `[BI]`.** Not chosen: it would fit a saturated
  burst, but the text lines are the replay script as they stand and are
  readable in a capture; the cost of a burst is stated (D4) and the sitting
  avoids one.
- **Keying the exporter's events on the watch.** Not needed: `s->field` already
  equals the board's field count (fact 5).

## Consequences

- The milestone's board clause gets its instrument; the comparison itself needs
  Francesco's sitting.
- The input port's record sink is a new HAL interface (§14.4), NULL outside the hash image and the tests; every image carries its NULL test per model call, a cost below measurement.
- The exporter replays scripts of any length; its publication fold moves into
  the shared unit unchanged.

## Amends

- **ADR-0068 D3/D4**: the port reports each call of its three event entry points,
  with its result, to an optional record sink (D3); the key observer is
  unchanged. **D3's list of callbacks** and **D8's check (6)**: the sink is
  added. **C-0068-Q / D4's capacity premise**: in the hash image, UART stalls
  lengthen the board's stops beyond the SD operations (D4).
- **R0520 `specs/hal_boundary.md` §2** (the port's struct and boundary calls) and **§3** (the guest loop, callbacks followed directly by the rebase): superseded by declaration for the hash image (D2, D3).
- **ADR-0069 D5**: the board path's publication record is produced by the port's
  sink through the shared unit (D3); "whose place in the board's record R0522
  decides" (the disk change against /KBRST): deferred to R-0070-SWAP (D1).
  **ADR-0069 Consequences**: the insert-time measurement is `[BM]`'s
  `insert_us` (D4).

## Decisions for Francesco

1. **Ratify D1–D9.** The choices inside them, each with its reason:
   - **(a) The first comparison leaves disk swaps and the mouse out (D1, D7)**:
     swaps need each inserted medium's bytes on the host and touch R-0069-M2;
     a moving mouse produces more text than the UART carries. Keyboard,
     joystick and Ctrl-Amiga-Amiga are compared.
   - **(b) The input port, a ratified HAL unit (ADR-0068), gains a record sink
     (D3)**: the comparison needs what the models received, results included,
     and only the port knows it; NULL, it changes nothing.
   - **(c) The input is recorded as text script lines (D4)**: they are the
     replay script as they stand and readable in a capture; a binary record
     would carry a mouse but needs its own decoder.
   - **(d) A key that rewinds within a field stops the comparison there (D4's
     `[BK]`)**, rather than being resolved: rare (/KBRST on a multi-line step,
     case (a)), and resolving it needs a different script key.
   - **(e) The Reference build's script parser changes (D5)**: the 4,096-event
     cap is lifted in both builds; the golden reproduction guards it.

## Register

- **R-0068-BOARD**: closed when Francesco's sitting compares equal over at least 3,000 fields (one minute) before any `[BK]`, those fields including keyboard and joystick events and one /KBRST, with the note that the disk-change path and the mouse were not compared (D1, D7).
- **R-0070-SWAP** disk swaps in the board comparison. Owner: the Scanline
  Skeleton milestone, successor *Independent Components*. Trigger: a title
  that needs a second disk, or R-0069-M2's release.
- **R-0070-LOC** localising a divergence inside a field. Owner: the Scanline
  Skeleton milestone, successor *Independent Components*. Trigger: a sitting
  whose comparison names a field.
- **R-0070-KV** a key that rewinds within a field (/KBRST on a multi-line step, case (a)) stops the comparison (D4's `[BK]`). Owner: the milestone, successor *Independent Components*. Trigger: a capture with a `[BK]` line before enough fields.
- **R-0070-TX** the hash image's UART stalls and buffer waits, and the input refusals they can cause. Owner: the milestone, successor *Independent Components*. Trigger: a capture with `in_refused` above 0 or
  stalls large enough to matter.
