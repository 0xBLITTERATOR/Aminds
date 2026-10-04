# R0522 — Scanline Skeleton: the board's barrier hash against the host run

**Gate 0 opened 2026-10-03**, after R0521's freeze. Manifest v2.1 §17.8 ("On the
board the comparison is against the scanline machine's own host run — the same
build, the same published state — through a per-field hash stream over the
UART, at a stated cost"; "on the board, live input is recorded at that same
grain so that the host run the board's hash stream is compared with can replay
it"); ADR-0063 D5's board clause; register row R-0068-BOARD (owner R0522 since
ADR-0069's ratification). Research: `docs/gate0_research.md`.

**This is not the Skeleton's Roadmap acceptance** (Workbench 1.3 at ε = 0 and a
repeated host run identical at every barrier, met by R0521 on the host): it is
the board clause of ADR-0063 D5 and Manifest §17.8, which the milestone owes
before it closes.

## What this release does

1. **A diagnostic board image attaches a line and hashes every barrier** with
   R0521's complete hash, and prints **one fold per field** on the console
   UART.
2. **The board records its live input as script events**, at §17.8's grain
   (the field and the line of the boundary that applied it), on the same UART,
   so the host can replay it.
3. **The host replays the recorded input with the new-machine exporter** and
   folds its barriers the same way; the two fold streams are compared field by
   field.
4. **One sitting** gives the comparison and the stated cost.

## Gate 0 findings (2026-10-03)

Detailed, with `file:line`, in `docs/gate0_research.md`. The ones that shape
ADR-0070:

- **G1 — the per-line stream cannot leave the board.** One PL011: TX is the
  console, RX the RP2040 link, both 115,200 baud (≈ 11,520 B/s each way). The
  per-line barrier stream would be 375 KB/s (32× the link); the SD card would
  stop the polled machine about a quarter of the time. A per-field fold is
  about 0.8–2 KB/s, and it is what §17.8 prescribes.
- **G2 — the board already steps like the host schedule** (`am_machine_step`
  and the watch, callbacks on LINE). Hashing needs the line attached before the
  reset (as the exporter does since R0520) and a barriers call after every
  callback, after `ks_field`'s disk change and write-through; otherwise the
  4,096-entry FIFO overflows in about 4,095 lines and the step fails.
- **G3 — the input port discards the models' return values**, which ADR-0069
  D5's publication record needs for every processed event, the recovery's
  synthesized events included. The port needs a record sink: an amendment of
  ADR-0068 D3/D4.
- **G4 — the exporter's grammar covers every pop kind** since R0521 (key
  make/break/reset/status, mouse dx/dy/btn, joy sw, pad status), and its
  boundaries coincide with the board's (one advance per serial change, events
  at the loop top, the same order: tick, hook, events, /KBRST). Two blockers:
  the event cap (`RX_MAX_EVENTS` 4,096, extra lines ignored silently — about
  11 s of mouse movement) and the event field key (`s->field` counts
  `on_frame`, which differs from `fields_closed` in case (a) only, no title).
- **G5 — disk swaps are the hard part.** Write-through means the card's image is
  not the pristine ADF; the host needs each inserted medium's bytes as they
  were at insert; the board's disk change follows /KBRST while the exporter's
  disk events precede it; two exporter inserts trigger R-0069-M2.
- **G6 — cost.** About 1 KB of FNV-1a per line on the board, estimated +5–7 %
  [inferred], on a board where R-DN6 has fired (ratio 93–95 during play). The
  hashed image is a diagnostic variant; its sitting states the cost.
- **G7 — provenance.** The board banner prints the ROM's sha256 prefix; the
  medium's identity (`medium_id`) is not printed at insert today.
- **G8 — the volume of recorded input.** A moving mouse produces about 375
  events/s; as script lines (≈ 20 B) that is ≈ 7.5 KB/s, about 65 % of the link
  with the fold and the status line. A saturated burst exceeds the link: the TX
  ring then drains synchronously (lossless, counted as a stall), costing real
  time, not data.

## Positions ADR-0070 starts from

*(Superseded in part by ADR-0070 as reviewed: position 1's mouse is not compared in the first sitting (D1, D7); position 2's event key stays `s->field` (D5). The ADR governs.)*

1. **Scope of the first comparison: keyboard, mouse, joystick and /KBRST.** The
   hash image refuses the disk-swap gesture (it prints that it does) — the
   swap's medium provenance, its order against /KBRST and R-0069-M2 are carried
   as a residual.
2. **The replay vehicle is the new-machine exporter**, §17.8's "point the
   Reference's exporter already uses": the board's records are script lines;
   the exporter streams its script instead of capping it at 4,096; its event
   field key is the `fields_closed` index (the watch) in the new build.
3. **What the board emits**: `[BH] <field> <first serial> <barriers> <fold>` per
   field (a field = the barriers whose record stamp shares a `frame`), and
   `[BI] <field>:<line> <event>` per processed event, in the exporter's
   grammar; plus `medium_id` at insert and the ROM's prefix (already printed).
4. **A diagnostic image**, CMake option `AMINDS_BOARD_HASH` (OFF by default),
   image name `r0522-hash`; the bench images are unchanged.
5. **The port's record sink** (amending ADR-0068 D3/D4): every model call the
   port makes — popped, synthesized by the recovery, /KBRST — is reported with
   its result, feeding both `pub_digest` and the `[BI]` lines.
6. **The host side**: `oracle barriers --fold-fields` folds an AMBAR2 stream the
   same way; a comparison tool reads the board's capture (`[BH]`, `[BI]`),
   writes the script, runs the exporter, and names the first differing field.
7. **Localisation** inside a field is a second sitting's, with group folds for a
   named field window; registered, not built now.

## Gates

| gate | state |
|---|---|
| 0 | **DONE 2026-10-03** — the findings and positions above |
| 1 | **DONE 2026-10-03** — ADR-0070 drafted (`docs/adr/0070-board-hash-against-host-run.md`, revision 1): D1 no disk swap in the first comparison; D2 the diagnostic image; D3 the port's record sink; D4 `[BH]`/`[BI]`/`[BM]` lines; D5 the exporter replays without cap, keyed on the watch; D6 the host comparison; D7 the sitting and the stated cost; D8 a divergence named by field; D9 checks and tests; **spec** `specs/board_hash.md` (against revision 6, ratified): the shared record unit and its formats, the port's sink, the board buffer module, `guest.c`/`main.c`/`kbd_input.c` changes, the build identity, the exporter and oracle helpers, the comparison tool, tests T1–T7 |
| 2 | blind Gate 2 of ADR-0070 (escalated): attempt 1 **FAIL** (2 blocking — the sink's scope including /KBRST and the tick; a false case-(a) difference between `on_frame` and `fields_closed`; 14 conditions, 8 notes — `docs/gate2_blind_review_1.md`), applied as **revision 2** (the sink scoped to the three event entry points and printing nothing, a shared record unit, n + 2 replay, `[BK]`, the cost at an identical workload, the build check); attempt 2 **FAIL** (1 blocking — a claim that frozen tests pin the fold, introduced by revision 2's disposition; 9 conditions, 11 notes — `docs/gate2_blind_review_2.md`), applied as **revision 3** (T7, the bounded buffer, `[BK]` on any key rewind, build identity at build time); attempt 3 **FAIL** (1 blocking — a step crossing two field wraps separates the exporter's field count from the board's; 6 conditions, 12 notes — `docs/gate2_blind_review_3.md`), applied as **revision 4** (`[BK]` on forward jumps, the drain wait feeding audio and the governor, a defined full-buffer behaviour, the vouched script); attempt 4 **FAIL** (1 blocking — the script rule could not deliver the vouching it claimed, from attempt 3's disposition; 6 conditions, 8 notes — `docs/gate2_blind_review_4.md`), applied as **revision 5**; attempt 5 **PASS WITH CONDITIONS** (3 conditions, 8 notes, no blocking — `docs/gate2_blind_review_5.md`), applied as **revision 6**; **RATIFIED by Francesco 2026-10-04** ("ratifico ADR-0070"), amendments annotated inline in ADR-0068/0069, history in `docs/adr_history.md`; R0520 `specs/hal_boundary.md` §2 (all images) and §3 (the hash image) superseded by declaration |
| 3 | **DONE 2026-10-04** — escalated (`gate-new-mechanism-implementation`, Opus): implementation, T1–T7, `check_board_hash.sh`, the tool; results and renderings R1–R18 in `docs/gate3_implementation_notes.md`; the orchestrator's two independent mutations (a RESET record's result; the forward-jump `[BK]` rule) both killed, the second also end-to-end by the tool (`logs/r0522_gate4_mut*.log`); the dirty-build hook (R16) kept for the host tests, every PASS it allows marked NOT ADMISSIBLE |
| 4 | **host DONE 2026-10-04** on the committed tree `96a8c61b`: `verify` PASS (30,321 PASS lines, 0 `[FAIL]`, `logs/r0522_gate4_verify.log`), the R0522 suites inside it; both board images rebuilt clean — `r0522-hash` (`build-r0522-rpi4`, 909,256 B, sha256 `d2db3f58d3fb8446…`, banner `board-hash=on id=96a8c61b…` with no `-dirty`) and `r0522-bench` (`build-r0522-bench-rpi4`, 885,924 B, `0f80d9a2c7698acd…`, byte-identical to Gate 3's), boot check 40/0 each; the comparison's exporter and oracle preserved at that commit's identity in `build-r0522-cmp/` (`refexport_new` `91f856be…`, `oracle` `833fde7c…`), because any later commit moves the identity and the tool would refuse. **Board DONE 2026-10-04** (Francesco's sitting, D7): **`PASS over 17702 fields`** with 1,613 events (joystick, keyboard, one /KBRST), no `[BK]`, no refusals or drops; cost ≈ 4 % against `r0522-bench`; cost run H compared too (PASS over 7,336 fields, then receiver damage, leading to R19) — `docs/gate4_board_sitting.md` |
| 5 | **FROZEN 2026-10-04** — closed: R-0068-BOARD (the milestone's board clause, ADR-0063 D5, Manifest §17.8); not triggered: R-0070-TX, R-0070-KV; open and owned: R-0070-SWAP, R-0070-MOUSE, R-0070-LOC (successor *Independent Components*) |
