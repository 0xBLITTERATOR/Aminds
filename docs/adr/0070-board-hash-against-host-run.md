# ADR-0070 — The board's barrier hash against the host run

- **Status:** **PROPOSED** (revision 1, 2026-10-03) — Scanline Skeleton milestone, R0522. Awaits its blind Gate 2 and Francesco's ratification. **This ADR amends ratified ADR-0068 (D3, D4) and ADR-0069 (D5, D6) in the clauses §Amends lists.** Implements Manifest v2.1 §17.8's board clause and ADR-0063 D5's ("The board hashes the same state against the host run of the same build").
- **Scope:** a diagnostic board image (`src/hal/rpi4/`, CMake option `AMINDS_BOARD_HASH`, OFF by default); the input port's record sink (`src/hal/am_input_port.c`); the new-machine exporter's script intake and event key (`tools/refexport/`); a field fold in `oracle barriers` and a comparison tool (`tools/`). The machine (`src/machine`) is unchanged. The bench images are unchanged. The Frozen Reference is untouched.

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
   board's hash stream is compared with can replay it."
2. **The UART is one PL011 at 115,200 baud** (about 11,520 B/s each way): TX is
   the console, RX the RP2040 link. The per-line barrier stream (24 B × about
   15,625 lines/s) is 32 times the link; a per-field fold is under 2 KB/s.
3. **The board steps like the host schedule**: `am_machine_step` with the line
   watch, callbacks on LINE (R0520). It attaches no line today; its reset is in
   `guest_run_kickstart` (`guest.c:788`).
4. **The input port reports only key events, to one observer**
   (`am_input_port.h:81`), and discards the models' return values; ADR-0069 D5's
   publication record needs every model call the port makes, with its result.
5. **The exporter's grammar covers every pop kind** (R0521: key make, break,
   reset, status; mouse dx, dy, btn; joy sw; pad status), and its boundaries
   and order coincide with the board's. It caps a script at 4,096 events and
   ignores the rest silently (`refexport.c:329-330`), and keys an event's field
   on `s->field`, the `on_frame` count (`:407`), which differs from the board's
   `fields_closed` in ADR-0069's case (a) only.
6. **Disk swaps need the inserted media's bytes on the host**, and write-through
   changes the card's image during a sitting; the board's disk change follows
   /KBRST, the exporter's disk events precede it; two exporter inserts trigger
   R-0069-M2.
7. **The hash costs the board** about 1 KB of FNV-1a per line, estimated +5–7 %
   [inferred], where R-DN6 has fired (ratio 93–95 during play).
8. **Provenance**: the board banner prints the ROM's sha256 prefix; the insert
   print carries no medium identity (`main.c:1823`).

## Decision

### D1 — The first comparison: keyboard, mouse, joystick and /KBRST; no disk swap

The hash image refuses the disk-swap gesture and prints that it did. The
power-on disk is the only medium. Disk swaps, with their provenance, their
order against /KBRST and R-0069-M2, are carried as R-0070-SWAP.

### D2 — A diagnostic image that hashes every barrier

With `AMINDS_BOARD_HASH=ON` (image name `r0522-hash`), `guest_run_kickstart`:

- attaches an `am_line_t` between `am_memory_load_rom` and `am_machine_reset`,
  as the exporter does (ADR-0068 D6), so the reset's record is hashed;
- after every `on_field` or `on_boundary` callback — after `ks_field`'s disk
  change and write-through — calls `am_machine_line_barriers`, then rebases the
  watch;
- sets `model_hash` after the port's boundary call (after /KBRST), from
  `am_pointing_model_hash(ptr, am_kbd_model_hash(kbd, FNV basis))`, last before
  the barriers call (ADR-0069 D5's order);
- folds `pub_digest`/`pub_count` through the port's record sink (D3);
- with the option OFF, none of this is compiled; the bench images keep their
  behaviour and cost.

### D3 — The port's record sink

`am_input_port_t` gains `void (*record)(void *ctx, const am_input_record_t *r)`
and its context. The port calls it for **every model call it makes**: each
popped event, each event the recovery synthesizes, and the RESET it applies —
with ADR-0069 D5's fields: the kind, the named fields, and the model entry
point's return value. A new header, `include/aminds/am_input_record.h`, defines
`am_input_record_t` and the kind codes, shared by the port and the exporter
(whose `RX_EV_*` map onto them). The existing key observer (the disk-select
gesture) stays as it is. The board's sink folds each record into the line's
`pub_digest`/`pub_count` (ADR-0069 D5) and prints its `[BI]` line (D4).

### D4 — What the board prints

- **`[BH] <frame> <first serial> <barriers> <fold>`**, one line per field: a
  field is a maximal run of consecutive barriers whose record stamp has the
  same `frame` (the stamp `on_barrier` receives, ADR-0069 D6); the fold is
  FNV-1a 64 over the barriers' hashes, each as 8 little-endian bytes, in order;
  printed when the next field's first barrier arrives.
- **`[BI] <field>:<line> <event>`**, one line per record of D3, `<event>` in the
  exporter's grammar (ADR-0069 D9), `<field>` the watch's field count
  (`fields_closed`) and `<line>` `timing.vpos` at the boundary. The `[BI]` lines
  with their tag stripped are the replay script.
- **`[BM] medium_id=<16 hex>`** after the power-on insert; the ROM's prefix is
  already in the banner.
- **Stall behaviour, stated**: the TX ring drains synchronously when full,
  losing nothing and counting a stall; a saturated input burst therefore costs
  real time, not data. The status line's `tx_stalls` reports it.

### D5 — The exporter replays the board's script

In the new-machine build: the script is read without the 4,096 cap (an event
list that grows as needed; a malformed line stays an error); an event's field
is keyed on the watch's field count (`fields_closed`), not on `s->field`, so it
names the board's field in case (a) too. The F lines stay on `on_frame`
(ADR-0069 D6). Its barriers are written to AMBAR2 as today.

### D6 — The host comparison

- **`oracle barriers --fold-fields IN`** prints D4's `[BH]` lines from an AMBAR2
  file.
- **`tools/board_compare.sh CAPTURE ROM ADF`** checks the ROM's prefix against
  the banner and the ADF's FNV-1a against `[BM]`; extracts the `[BI]` lines as a
  script; runs the new-machine exporter for as many fields as the capture has
  complete `[BH]` lines; folds its barriers; compares field by field; prints the
  first differing field, or PASS with the count.
- The last `[BH]` line of a capture may be cut by the power-off and is not
  compared.

### D7 — The sitting and the stated cost

One sitting on `r0522-hash`: the power-on disk's bytes on the host before it
(the card's copy if the host has no identical one, checked by `[BM]`); boot;
play with keyboard and joystick (or mouse); one Ctrl-Amiga-Amiga; the capture.
The same capture states the cost (§17.8: `ratio` against `r0520-joystick` on
the same title, `tx_stalls`), as a measurement, not a pass condition.

### D8 — A divergence is named by its field

The first differing field is the comparison's answer. Localising inside the
field — group folds for a named window of fields, or a RAM ring dumped by a
gesture — is a second sitting's, registered as R-0070-LOC.

### D9 — Checks and tests

- **Checks**: with the option ON, the attach precedes the reset and the
  barriers call follows the callbacks; `model_hash` set after the port's
  boundary; the sink called at every model call site in the port; the swap
  gesture refused; with the option OFF, no hash code in the image.
- **Tests** (`releases/R0522_Board_Hash/tests/host/`): **T1** the sink reports
  every model call — pops, recovery events, RESET — with its result; **T2** the
  fold equals across the board's function and `oracle barriers --fold-fields`;
  **T3 the method on the host**: a harness that drives the machine as the
  board's loop does (steps, the watch, the port, the line, the sink, D4's
  lines) with scripted live input including a refusal and a /KBRST, and the
  exporter replaying its `[BI]` lines, give identical `[BH]` folds and equal
  publication digests; **T4** more than 4,096 events replayed; **T5** the event
  key in case (a).
- **Gate 4**: T1–T5; R0517–R0521's frozen suites and the golden reproduction
  unchanged; `verify`; both images build (the bench image byte-identical in
  behaviour); then Francesco's sitting and its comparison.

## Alternatives considered

- **The per-line stream, or the SD card.** Rejected: 32 times the UART; the card
  stops the polled machine (fact 2).
- **A new host tool replaying the pops through `am_input_port`.** Rejected: §17.8
  names the exporter's point as the grain, the exporter's grammar and order
  already match the board's, and a second driver would duplicate it.
- **Hashing in the bench images.** Rejected: +5–7 % on a board losing real time
  (fact 7).
- **Disk swaps in the first comparison.** Rejected for now (D1, fact 6).
- **Recording the RP2040 packets instead of the port's model calls.** Rejected:
  the recovery synthesizes events and refusals drop others; the model calls are
  what the machine received.

## Consequences

- The milestone's board clause gets its instrument; the comparison itself needs
  Francesco's sitting.
- The input port's record sink is a new HAL interface (§14.4), used only by the
  hash image and the tests.
- The exporter replays scripts of any length.

## Amends

- **ADR-0068 D3/D4**: the port reports every model call it makes, with its
  result, to an optional record sink (D3); the key observer is unchanged.
- **ADR-0069 D5**: the board path's publication record is produced by the port's
  sink (D3); **ADR-0069 D6**: in the new-machine exporter the event key is the
  watch's field count (D5).

## Decisions for Francesco

1. **Ratify D1–D9.** One choice inside them: **the first comparison leaves disk
   swaps out (D1)** — they need each inserted medium's bytes on the host and
   touch R-0069-M2; keyboard, joystick, mouse and Ctrl-Amiga-Amiga are covered.

## Register

- **R-0068-BOARD**: closed when Francesco's sitting compares equal.
- **R-0070-SWAP** disk swaps in the board comparison. Owner: the Scanline
  Skeleton milestone, successor *Independent Components*. Trigger: a sitting
  that needs a swap, or R-0069-M2's correction.
- **R-0070-LOC** localising a divergence inside a field. Owner: R0522. Trigger:
  a sitting whose comparison names a field.
