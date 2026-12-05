# ADR-0070 — The board's barrier hash against the host run

- **Status:** **RATIFIED by Francesco 2026-10-04** ("ratifico ADR-0070"; revision 6) — Scanline Skeleton milestone, R0522. Five blind Gate 2 reviews preceded ratification; their history is in `releases/R0522_Board_Hash/docs/adr_history.md`, not here. The ratification covers the choices named in §Decisions (a)–(f). **This ADR amends ratified ADR-0068 (D3, D4, D5, D8 check (6), C-0068-Q) and ADR-0069 (D5, Consequences), annotated inline in the ratification commit, and supersedes by declaration, never by edit (Manifest §36.2), R0520's frozen `specs/hal_boundary.md` §2 (all images) and §3 (the hash image).** Implements Manifest v2.1 §17.8's board clause and ADR-0063 D5's ("The board hashes the same state against the host run of the same build"). **AMENDED by Amendment A2 (ADR-0092 D8, R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"):** in an image built with AMINDS_EXT_DRIVES the hash image refuses every swap on every drive (D1), prints the `[XD] drives.txt:` line naming the profile and one `[BM] df<K> medium_id=<16 hex> insert_us=<n>` per drive that received a power-on diskette (D4), and board_compare.sh replays such a capture with refexport_xd (D6). Dated notes at D1, D4 and D6.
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
   the console, RX the RP2040 link. A per-line barrier stream (24 B × about 15,625 lines/s) is 32 times the link; a per-field fold line of about 88 B is about 4.4 KB/s. When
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
   barriers. Its event field is `s->field`, the `on_frame` count, which advances once per advance that saw at least one `on_frame` (the flag set at `refexport.c:147`, checked at `:463-467`, the increment at `:484`), while the board's `fields_closed` advances at every wrap (`am_bus.c:109-114`). The two agree at every boundary **except after a step that crosses two field wraps** — a nasty blit holding the bus for a whole field, which ADR-0066 D2 calls "a legal program" — where `fields_closed` advances by 2 and `s->field` by 1; a machine reset closes its record outside the counting block, so neither counts it. R0521's frozen T7 counts `on_frame` calls against `fields_closed` over 400 fields without a reset; this release's T3 asserts the boundary-by-boundary agreement across a /KBRST, and D4's marker covers the two-wrap step. It caps a script at 4,096 events and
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

### D1 — The first comparison: keyboard, joystick and /KBRST; no disk swap, no mouse

> **[ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-25.]** Amendment A2 (ADR-0092 D7.6, D8). Every drive: in an XD hash image the power-on diskettes of DF0-DF3 are the only media and every swap on every drive is refused (R-0070-SWAP unchanged).

The hash image refuses the disk-swap gesture and prints that it did, from `ks_field` after `am_disk_select_take`, outside the port's boundary. The power-on disk is the only medium. The image records mouse events like any other, but the first sitting does not compare them (D7, R-0070-MOUSE). Disk swaps — their media's provenance, the
place of the board's disk change against /KBRST, which ADR-0069 D5 handed to
R0522 to decide, and R-0069-M2 — are carried as R-0070-SWAP. Neither §17.8 nor
ADR-0063 D5 requires every input kind in one comparison.

> **[Annotated by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17 ("R0564: ratifico; tutte a»." as received; every question answered (a)).]** **The menu's request is refused the same way** (ADR-0086 D7.2 `REFUSED_HASH`, D8.3; Amends row 11): at the same point, with the same print, and the panel shows the refusal. **After either refusal the catalogue's `current` goes back to the entry before the take**, so successive refused gestures name the same next entry in their print instead of walking the catalogue (ADR-0086 D7.6).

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
  terms, through `guest.h` accessors (`guest_boundary_key`, `guest_line_terms`): the HAL code in `main.c` and `kbd_input.c` reads no `am_bus_t` field (§14.2); `guest.c` reads the field count from `am_line_watch_t.fields`, the copy of `bus.fields_closed` the header documents (`am_machine.h:553-556`); the header says the HAL must not read the bus fields directly, and no ADR yet sanctions reading the watch's members, so this is **this ADR's reading of §14.2** (Decision (b)): reading the documented copy is not bypassing the layer, and a FIELD-flag counter would miss a step that crosses two wraps; the machine gains no API;
- `main.c`'s callbacks set `model_hash` **immediately after `am_input_port_boundary` returns** (after /KBRST, before any further print or model call), from `am_pointing_model_hash(ptr, am_kbd_model_hash(kbd, FNV basis))` — the only write of `model_hash`; the record sink (D3), whose home is `kbd_input.c`, installed after `kbd_input_init` (which clears the port's callbacks, `am_input_port.c:29`), is the only writer of `pub_digest`/`pub_count`;
- a failing `am_machine_line_barriers` takes the halt path (`guest_request_halt`, ADR-0068 D3's mechanism), and every halt path drains the RAM buffer into the UART before it stops;
- the attach goes between the two calls that `guest.c:785-788` evaluates in one `if` expression, which Gate 3 splits;
- with the option OFF, none of this is compiled; the port's sink field and its NULL test are compiled into every image (a cost below measurement) and, NULL, change nothing; the bench images' behaviour is unchanged.

> **[Annotated by ADR-0090 A6 (R0577), RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)"); placed 2026-12-02; IMPLEMENTED and FROZEN 2026-12-02 (R0577).]** (ADR-0090 A6.8, A6.2, A6.6 (E); SPEC 18 row 8) The hash image may carry the virtual wire as its input source: the board-hash image built with the native USB host and its three dependent options (no flip core, ADR-0090 A6.2) takes the guest's input from core 3's wire, not UART0; its capture may carry `[USBH]` lines, which the capture parser ignores (it reads only the banner, `[BM]`, `[BI]`, `[BK]`, `[BH]`, `[BF]`, `[XD]`). The text above is not removed.

### D3 — The port's record sink: the events the models received

`am_input_port_t` gains `void (*record)(void *ctx, const am_input_record_t *r)`
and its context. The port calls it for **each call of `am_kbd_post_event`,
`am_kbd_post_reset` and `am_pointing_post`** — at the pop loop and in the
recovery, in pop and recovery order — with ADR-0069 D5's fields: the kind, the named fields, and the result as R0521's rendering R2 folds it — a `uint32_t` that is **0 when the entry point returned true or is `void`** (`am_kbd_post_reset`, as the exporter records it, `refexport.c:234`) **and 1 when it returned false**. **The
tick, the pointing hook, `am_machine_reset` and `am_kbd_model_reset` are not
records**: they follow from the model state and the field boundary on both
sides, and the exporter records none of them. The existing key observer (the
disk-select gesture) is unchanged.

> **[Amendment A1 (R0524), RATIFIED by Francesco 2026-10-04.]** "At the pop loop and in the recovery, in pop and recovery order" is read as: from the one dispatch the boundary applies to the events `port_take` yields, the queue's and the recovery's alike (ADR-0068 Amendment A1, A1.D2). `check_board_hash.sh` (5) is amended accordingly.

The sink is added to ADR-0068 D3's list of callbacks that must not call `am_machine_step`, `am_machine_line*` or a model entry point, and to D8's check (6); **the sink alone** must also not push to the port (a push from the sink inside the recovery would change `down` mid-loop) — the pushes ADR-0068 admits from decodes inside wait hooks are unaffected. **The sink prints nothing**: it folds the record into the line's
`pub_digest`/`pub_count` and appends its formatted `[BI]` line to a board-side RAM buffer owned by `main.c`, which `ks_drain` empties into the UART (D4's buffer rules); so no UART stall, and no wait-hook decode, happens inside the port's boundary.

**One shared unit**, `src/hal/am_input_record.c` with
`include/aminds/am_input_record.h`, host-compilable, holds the record type,
the kind codes, the publication fold, the `[BI]` formatter and the `[BH]` fold.
The kind codes are numerically equal to the exporter's `RX_EV_*`, pinned by a static assertion, and the exporter's `rx_pub_fold` is replaced by the unit's fold, byte for byte the same; no frozen test pins the fold's layout (it is R0521's Gate 3 rendering R2), so this release's T7 does. The board and the tools link the same unit. **The formatter's domain** is what the bridge and the recovery produce: key MAKE/BREAK (codes 0x00–0x7F), RESET, STATUS 0 or 1; pointing DX/DY (−128..127), BTN, SW, DEV_STATUS; a record outside it (which no current producer emits) is printed as `[BI] <key> unsupported` and makes the tool report the capture damaged.

> **[Annotated by ADR-0090 A6 (R0577), RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)"); placed 2026-12-02; IMPLEMENTED and FROZEN 2026-12-02 (R0577).]** (ADR-0090 A6.8, A6.6 (B); SPEC 18 row 8) With the wire as the input source the record is still after the bridge: kbd_input_poll's wire body calls am_input_bridge_byte where the UART body does, and the record sink fires after the bridge, as this decision says. The text above is not removed.

> **[Annotated by ADR-0068 A3 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (ADR-0068 A3.4; SPEC TP-6.3) The record is unchanged under AM_CORES_USB_PAD2: a player-2 SW is an AM_INREC_JOY record whose b has bit 6, a player-2 DEV_STATUS an AM_INREC_PAD_STATUS record whose b has bit 3; the player number travels in the events; the validator and the formatter need no edit. The text above is not removed.

### D4 — What the board prints

> **[ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-25.]** Amendment A2 (ADR-0092 D8.3). In an XD hash image, after DF0's unchanged `[BM] medium_id=` line, one `[BM] df<K> medium_id=<16 hex> insert_us=<n>` line per drive K that received a power-on diskette, in K order, printed only after its insert succeeded (am_inrec_bm_format's rule); the `[XD] drives.txt:` line, before the banner, is the record naming the profile. DF0's `[BM]` match (`^\[BM\] medium_id=`) does not match the new lines.

- **`[BH] <index> <frame> <first serial> <barriers> <bi_count> <bi_digest> <bk_count> <drops> <fold> <check>`**,
  one line per field: a field is a maximal run of consecutive barriers whose
  record stamp has the same `frame` (the stamp `on_barrier` receives, ADR-0069
  D6); fields are compared by `<index>` (0, 1, …), since `frame` repeats after
  a /KBRST; `<fold>` is FNV-1a 64 over the barriers' hashes, each as 8
  little-endian bytes, in order; `<bi_count>` and `<bi_digest>` count and digest (FNV-1a) the `[BI]` lines emitted **between the previous `[BH]` line and this one, in capture order**, over each line's exact bytes from `[` up to, not including, the `\r` that `uart0_puts` adds; `<bk_count>` counts the `[BK]` lines emitted in the same span (they enter `<bi_digest>` too, by the same byte rule), so a lost `[BK]` line is detected; `<drops>` counts the `[BI]` lines the buffer dropped in that span (below); `<check>` is FNV-1a over this line's own preceding text, so a garbled `[BH]` line is detected too; the tool checks that the indices are continuous. A damaged capture is reported as damaged, never as a divergence. The line is built after `am_machine_line_barriers` returns, into the same RAM buffer.

> **[Annotated by ADR-0080 (R0541), RATIFIED by Francesco 2026-10-11 ("A-Q2: (a); A-Q1: sì a tutti i gruppi.").]** **A `[BF]` line is added to the hash image only, by R0542** (ADR-0080 D15.3, Q3 a, Amends row 8): `[BF] <n> <frame_hash 16 hex> <lines>`, printed after each step in which `on_frame` fired, `n` the line's ordinal, reproducing the exporter's F line (`frame_hash` and `frame_lines`) byte for byte; `board_compare.sh` compares it n by n against fields 3 and 6 of the host exporter's F lines. This ratification changes no grammar here; **R0542 amends ADR-0070's** when it builds the line.

> **[Amended by ADR-0081 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c.").]** **A `[BF]` line is added to the hash image** (ADR-0081 D8, Amends row 10; A-Q1): `[BF] <n> <frame_hash 16 hex> <lines> <check>`, the check being FNV-1a 64 of the text before it, 16 hex digits, as every `[BH]` line carries one ("so a garbled `[BH]` line is detected too"; a damaged capture is reported as damaged, never as a divergence). It is appended through `bh_append` (never a direct print, using the reserve) right after each `am_machine_step` return at which the hash image's `on_frame` set its flag. **The reserve bound ("about 16 KB") and the bandwidth ("about 4.5 KB/s") stated in this item are recomputed with the `[BF]` lines** (ADR-0081 D8.7). `board_compare.sh` gains the `[BF]` step of ADR-0081 D8.5: a damaged `[BF]` is `DAMAGED`, a mismatch is `FAIL at [BF] n`, a cores capture with no valid `[BF]` is `DAMAGED`.

- **`[BI] <field>:<line> <event>`**, one line per record of D3, `<event>` in the
  exporter's grammar (R0508's `export_format.md:55-79`, extended by ADR-0069
  D9), `<field>:<line>` the boundary key captured at entry. With the tag
  stripped, the `[BI]` lines are the replay script.
- **`[BK] <field>:<line>`**, emitted by `guest.c` at key capture **whenever a boundary's key does not follow the previous one in the exporter's sense**: the key is less than or equal to the previous key (a rewind within a field — after a /KBRST at a boundary with `timing.vpos` above 0, and in ADR-0069's case (a), where the beam wraps without a field being counted), or the field count has advanced by more than 1 since the previous boundary (a step that crossed two wraps, where the exporter's `s->field` advances by 1, fact 5). Either would make the script's keys ambiguous (the exporter refuses an out-of-order script, `refexport.c:333`, and keys a two-wrap step's later events one field late). The first boundary's previous key is (0, 0). The tool compares only the fields before the first `[BK]`, with D6's script rule (R-0070-KV). `[BK]` is not part of the script and not part of `pub_digest`.
- **`[BM] medium_id=<16 hex> insert_us=<n>`** after the power-on insert:
  ADR-0069's delegated measurement of the insert-time identity on the Pi.
- **Bandwidth, stated**: the `[BH]` and status lines are about 4.5 KB/s; a `[BI]` line is about 26 B, so a moving mouse (about 375 events/s) adds about 9.75 KB/s — about 124 % of the link with the rest — and a saturated input burst exceeds it several times. The recommended sitting uses keyboard and joystick (D7).
- **The buffer**: 512 KiB in `main.c`, filled by the sink and the `[BH]`/`[BK]`
  lines, emptied by `ks_drain` into the TX ring **one whole line at a time, and
  only when the whole line fits** in the ring, so a direct print (the status
  line, the LED, the rewind and SD messages) can never split a buffered line.
    **The sink never blocks**: it is called inside the port's boundary.
  Instead, `ks_drain` — which runs outside any boundary — waits, draining the
  ring, while the buffer's fill exceeds its capacity minus W = 256 KiB. Each
  iteration of that wait calls the wait hook (`hal_wait_cb`), so the audio producer runs in it, as ADR-0056 D7 has every wait call it (`0056:443-446`; ADR-0059 D3.2 the precedent), and a wait of at least one field (`AM_KS_FIELD_US`) re-anchors the governor (`gov_prime`; the one-field threshold is ADR-0059 A3.2(4), `0059:1484-1491`). W is a sizing, not a proven bound:
  decodes outside `ks_drain` (the write-through's and the governor's waits)
  can refill the queue between two drains. **If the sink finds the buffer's free space below a reserve of 64 KiB**, it drops the `[BI]` line, still counts it in the field's `bi_count` and `<drops>` (so the digest cannot match and the tool reports the capture damaged, not a divergence), and counts the drop on the status line (`bh_drops=`); the record is still folded into `pub_digest`. The reserve is kept for `[BH]` and `[BK]` lines, which are never dropped, and it cannot fill: `ks_drain` runs every `DRAIN_EVERY` = 32 steps and leaves the fill at or below capacity − W; between two drains at most 32 boundaries add `[BH]`/`[BK]` lines — at most one `[BK]` and a few `[BH]` lines each, even for a nasty blit spanning several fields — about 16 KB, well under 64 KiB. `<bk_count>` therefore counts every `[BK]` line generated, all of which are written. The board
  loses real time in the waits, counted on the status line (`bh_waits=`,
  `bh_max=`) besides `tx_stalls`, and the longer stops can make the input port
  refuse events in this image (C-0068-Q's premise assumed SD operations were
  the only long stops) — observation changing execution: this ADR reads Manifest §15.7 as binding the machine, whose determinism the hash image does not touch, and discloses the input path's refusals in R-0070-TX (Decision (f)).

### D5 — The exporter reads a script of any length

In both builds the script is read into a list that grows as needed (each event about 280 B with its path field, about 190 MB for a 30-minute session with a moving mouse); a malformed line stays an error; the silent 4,096 cap is gone. The Reference build's parser changes again (a decision, §Decisions). Nothing else in the exporter's loop or event key changes (D3 moves its fold into the shared unit, D6 adds `--version`): the event key stays `s->field`, which equals the board's field count up to the first step that crosses two field wraps, where D4's `[BK]` stops the comparison (fact 5).

### D6 — The host comparison

> **[ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-25.]** Amendment A2 (ADR-0092 D8.4). `board_compare.sh CAPTURE ROM ADF [DF1_ADF [DF2_ADF [DF3_ADF]]]`: a capture with an `[XD] drives.txt:` line (either form) is replayed by refexport_xd with `--machine-profile <the line's profile>` and one `--adf-df<K>` per `[BM] df<K>` line, each ADF's `oracle fnv` equal to its line's medium_id and the count of extra ADFs equal to the count of those lines; otherwise REFUSED. A capture with no `[XD]` line is read exactly as before, and extra ADF arguments are then REFUSED.

- **`oracle barriers --fold-fields IN`** prints D4's `<index> <frame> <first
  serial> <barriers> <fold>` from an AMBAR2 file, with the shared unit's fold.
- **`oracle fnv FILE`** prints a file's FNV-1a 64 (the medium identity's
  function).
- **`refexport --version`** prints the exporter's build identity (commit and dirty flag, generated at build time); the manifest is unchanged, so the golden reproduction holds.
- **`tools/board_compare.sh CAPTURE ROM ADF`**: checks the banner's build identity against `refexport_new --version` and refuses a mismatch or a dirty build; the ROM's prefix; the
  ADF's identity against `[BM]`; extracts the `[BI]` lines as the script and
  checks each field's `bi_count`/`bi_digest` (a mismatch reports a damaged
  capture); determines n, the length of the run of valid `[BH]` lines from index 0 (each with a passing `<check>`, continuous indices, matching `bi_count`/`bi_digest`/`bk_count`, `<drops>` 0, and no `[BK]` among the lines it vouches for), reporting any invalid line that ends the run as damage; writes the script as **exactly the `[BI]` lines that precede `[BH]` n−1** — each vouched by `[BH]` 0..n−1, and all before any `[BK]`. This is sufficient: an event that can affect field n−1 is applied at a boundary at or before field n−1's last barrier, its `[BI]` line is emitted before that boundary's barriers call, and `[BH]` n−1 is appended after that call or a later one. A damage at field k leaves fields 0..k−1 comparable; runs the new-machine exporter until its folded stream has **at least n + 1 complete partitions** (starting at n + 2 fields and rerunning with more if a reset merged partitions); checks the exporter's E lines against the truncated script (as many, each at its key, no SKIPPED-late); compares **exactly the first n fields** by index; prints the first differing field, or PASS with n. The
  extra fields make sure the host has hashed every field the board has, the
  boundary closing field n−1 included (its events precede its last barrier).
  When a `[BK]` is present the tool reports "PASS over n fields, comparison stopped at `[BK]` at field F" (or the first differing field before it).
- **A FAIL is a blocking defect**: this ADR's decision, reading ADR-0063 D5's board sentence with its twin-run rule ("a difference is a blocking defect", `0063:150-155`) and §4.4; not only a trigger for localisation.

### D7 — The sitting and the stated cost

One sitting:

1. **The stated cost, at an identical workload**: this commit's bench image (option OFF) and `r0522-hash`, each from power-on to the title screen with no input, the same disk; read over the disk-load window (machine time `t=` 10–20 s, where the bench image runs below 100 %: `releases/R0472_Joystick_Delivery_Path/docs/gate4_sitting2.md:36`); both runs boot the same card image, and both must show `gen=0` on their status lines (no write to the disk, `guest.c:1057-1059`), so the two workloads are identical; `ratio`, the lead and FIFO counters, `tx_stalls`, `bh_waits`. §17.8 asks for the cost to be stated; it is a measurement, not a pass condition, and it is stated **with R0460's standing image-level variance of 6.3 %** (`PLATFORM_OUTPUT_MILESTONE_STATE.md:70-76`; ADR-0057, `0057:91`), which is of the same size as the expected cost, since the two images differ in layout.
2. **The card's image to the host, after the cost runs** (a boot can write to the disk), unless the host already has identical bytes (`oracle fnv` against `[BM]`).
3. **The comparison**: on `r0522-hash`, play with keyboard and joystick; one Ctrl-Amiga-Amiga; the capture to the tool. The mouse is not compared in this sitting (its event rate exceeds the link, D4).

### D8 — A divergence is named by its field

The first differing field is the comparison's answer. Localising inside the
field — group folds for a named window of fields, or a RAM ring dumped by a
gesture — is a later sitting's (R-0070-LOC).

### D9 — Checks and tests

- **Checks**: the buffer's sink path never waits, `ks_drain` alone waits; `guest.c` captures the boundary key before `on_field`/`on_boundary` and emits `[BK]` by both of D4's rules (these source checks tie the real loop to T3's host model); with the option ON, the attach precedes the reset and the
  barriers call follows the callbacks, before the rebase; `model_hash` written
  once, after the port's boundary; the sink called at exactly the three entry
  points, at the pop loop and the recovery, and nowhere for the tick, the hook
  or the resets; the sink prints nothing; the swap gesture refused; with the option OFF, no line attach, barriers call, buffer or `[B*]` emission in the image; `AM_KS_FIELD_US == RX_FIELD_US`; the
  models initialised at the same point on both sides (after the insert, before
  the first step); no `float` or `double` in `src/machine` or in `src/hal/am_input_record.c` (group 7's fold) outside comments (§17.8's floating-point premise holds today).

> **[Amendment A1 (R0524), RATIFIED by Francesco 2026-10-04.]** "The sink called at exactly the three entry points, at the pop loop and the recovery, and nowhere for the tick, the hook or the resets" is read as: from the one dispatch the boundary applies to the events `port_take` yields, and nowhere else; `check_board_hash.sh` (5) is amended accordingly (ADR-0068 Amendment A1, spec `releases/R0524_Input_Host_Halves/specs/input_halves.md` §5.2).

- **Tests** (`releases/R0522_Board_Hash/tests/host/`): **T1** the sink: one record
  per entry-point call, pops and recovery events in order, results included,
  nothing for the tick, hook or resets; **T2** the `[BH]` fold equal between the
  shared unit and `oracle barriers --fold-fields`; **T3 the method on the
  host**: a harness driving the machine as the board's loop does (steps, the
  watch, the port with the sink, the line, the drain into a buffer) with
  scripted live input — a refusal recovered with BREAKs, a DEV_STATUS and a
  RESET; a type-ahead overflow; a /KBRST; a step spanning several lines; an
  event at the boundary that closes the last compared field; a burst that drives the buffer past capacity minus W; a case (a) rewind and its `[BK]`; a step that crosses two field wraps and its `[BK]` — and the tool's path (extraction, exporter replay of n + 2 fields, fold) give identical
  `[BH]` folds for the first n fields and equal publication digests; **T4** a
  script of more than 4,096 events replayed; **T5** the `[BI]` formatter round
  trip: every kind over its full argument range (signed dx/dy −128..127, hex
  key codes) parses back through `rx_parse_event` to the same event; **T6** a damaged capture (a `[BI]` line dropped, a `[BH]` line garbled, a status line interleaved) reported as damaged, not divergent, and buffered lines never split by direct prints; **T7** the publication fold: (a) the shared unit's fold against an independent re-implementation of R0521's layout over every kind, insert, eject and a refused result included, the result field 0 for true or `void` and 1 for false; (b) before the fold moves, the sha256 of the AMBAR2 file the frozen R0521 exporter writes for a fixed script covering all eleven kinds is recorded, and after the move the file is byte-identical.
- **Gate 4**: T1–T7; R0517–R0521's frozen suites, R0508's `test_refexport`, the `RX_FAULT` builds and the Oracle's broken-build tests, and the golden reproduction unchanged in result (ADR-0069 D9's guard for the instrument); T7's byte identity; the board-side guards whose text D2 and D4 touch (`check_uart_overrun.sh`, `check_input_integration.sh`, `check_kbd_reset.sh`, `check_input_boundary.sh`, `check_pointing_integration.sh`, and `tools/check_r0463_line_spelling.sh`, whose exact string literals D1's refusal print and `[BM]`'s fields must not spell) passing on the source with both branches of the option present (source-level guards do not evaluate `#if`; check (3)'s single-`on_field` rule holds); `verify`; both images build; then Francesco's sitting. **Gate 3 runs escalated** (`gate-new-mechanism-implementation`), as ADR-0068 D8 and ADR-0069 D10 did.

## Alternatives considered

- **The per-line stream, or the SD card.** Rejected: 32 times the UART; the card would stop the polled machine about a quarter of the time for a per-line stream (Gate 0 G1; `gate0_research.md:40`).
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
- **Keying the exporter's events on the watch.** Not chosen: `s->field` agrees with the board's field count except after a two-wrap step (fact 5), which D4's marker stops at; keying on the watch would change the new build's event key and its frozen E-line behaviour (the Reference build has no watch, `refexport.c:90-95`). Whether the acceptance titles ever cross two wraps in one step is not measured; the longest step measured, on Kickstart 1.3, was 68,241 colour clocks (`0056:73-76`), just under one field.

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
- **R0520 `specs/hal_boundary.md` §2** (the port's struct and boundary calls): superseded by declaration for all images (the sink field, D3). **§3** (the guest loop, callbacks followed directly by the rebase; "the disk change and the write-through as today"): superseded for the hash image (D2; D1's swap refusal).
- **ADR-0068 D5** ("then the disk change and the write-through, unchanged"): in the hash image the swap gesture is refused (D1).
- **ADR-0069 D5**: the board path's publication record is produced by the port's
  sink through the shared unit (D3); "whose place in the board's record R0522
  decides" (the disk change against /KBRST): deferred to R-0070-SWAP (D1).
  **ADR-0069 Consequences**: the insert-time measurement is `[BM]`'s
  `insert_us` (D4).

## Decisions (ratified 2026-10-04)

1. **Ratify D1–D9.** The choices inside them, each with its reason:
   - **(a) The first comparison leaves disk swaps and the mouse out (D1, D7)**:
     swaps need each inserted medium's bytes on the host and touch R-0069-M2;
     a moving mouse produces more text than the UART carries. Keyboard,
     joystick and Ctrl-Amiga-Amiga are compared.
   - **(b) The input port, a ratified HAL unit (ADR-0068), gains a record sink (D3)**: the comparison needs what the models received, results included, and only the port knows it; NULL, it changes nothing. With it, **`guest.c` reads the watch's documented field count** (D2), this ADR's reading of §14.2.
   - **(c) The input is recorded as text script lines (D4)**: they are the
     replay script as they stand and readable in a capture; a binary record
     would carry a mouse but needs its own decoder.
   - **(d) A key that rewinds within a field, or a step that crosses two field wraps, stops the comparison there (D4's `[BK]`)**, rather than being resolved: rare (/KBRST on a multi-line step, case (a), a nasty blit holding the bus for a whole field), and resolving it needs a different script key.
   - **(e) The Reference build's script parser changes (D5)**: both builds share one parser (ADR-0069 D9), so lifting the 4,096-event cap changes both; the golden reproduction, the `RX_FAULT` builds and the Oracle's broken-build tests guard it.
   - **(f) §15.7 read as binding the machine (D4)**: the hash image's waits can make the input port refuse events; the machine's determinism is untouched, and the refusals are disclosed (R-0070-TX).

## Register

- **R-0068-BOARD** (owner R0522): closed when Francesco's sitting compares equal over at least 3,000 fields (one minute) before any `[BK]`, those fields including keyboard and joystick events and one /KBRST, with the note that the disk-change path and the mouse were not compared (D1, D7); ADR-0069's two notes on it are disposed of — the models' initialisation point by D9's check, the ROM's identity by D6's prefix check.
- **R-0070-SWAP** disk swaps in the board comparison. Owner: the Scanline
  Skeleton milestone, successor *Independent Components*. Trigger: a title
  that needs a second disk, or R-0069-M2's release.

> **[Amendment A2 to ADR-0068 (R0525), RATIFIED by Francesco 2026-10-04.]** The trigger **fired** (R0525 is R-0069-M2's release) and is dispositioned: the row stays a residual with a restated trigger (A2's Register).

> **[Amended by ADR-0071 (R0529), RATIFIED by Francesco 2026-10-04.]** Restated in ADR-0071's Register: the comparison of swaps is **the two-event form** (D10); D1 of ADR-0070 (the hash image refuses the swap) is unchanged.

- **R-0070-LOC** localising a divergence inside a field. Owner: the Scanline
  Skeleton milestone, successor *Independent Components*. Trigger: a sitting
  whose comparison names a field.
- **R-0070-KV** a key that rewinds within a field (/KBRST on a multi-line step, case (a)), or a step that crosses two field wraps, stops the comparison (D4's `[BK]`). Owner: the milestone, successor *Independent Components*. Trigger: a capture with a `[BK]` line before 3,000 fields. A cheap remedy for the two-wrap half: the machine states stay equal there (one tick per step on both sides), so if `[BK]` carried the field jump the tool could re-key the later `[BI]` lines instead of stopping.
- **R-0070-MOUSE** the mouse is not compared on the board (D7: its event rate exceeds the link as text). Owner: the milestone, successor *Independent Components*. Trigger: the first board comparison of a mouse-driven title (Workbench 1.3), or a sitting whose question needs the mouse. Remedy: the binary `[BI]` encoding of the Alternatives, or a sitting with rate-limited mouse use.
- **R-0070-TX** the hash image's UART stalls and buffer waits, and the input refusals they can cause. Owner: the milestone, successor *Independent Components*. Trigger: in a compared window, `in_refused` above 0, `bh_waits` or `bh_drops` above 0, or `bh_max` of at least one field (19,967 µs).
