# R0521 — Scanline Skeleton, step 5: the complete barrier hash and the exporter's record

**Gate 0 opened 2026-10-03**, after R0520's freeze. Manifest v2.1 §4.4
(scanline determinism), §17.3, §17.8; ADR-0063 D2 (e) and D5 (as amended
inline by ADR-0066, ADR-0067 and ADR-0068); Roadmap v2.1 §9B *Scanline
Skeleton* (acceptance: "a run repeated is identical at every barrier").
Decision 7 of R0516's seven: **ADR-0069, the exporter's record and the
complete hash**, drafted by this release and taken through a blind Gate 2
before Gate 3.

Research: `docs/gate0_research_1.md` (before R0520) and
`docs/gate0_research_2.md` (after R0520, every finding restated against the
code at `6bb0a237`).

## Scope (decided at Gate 0)

**In R0521:**

1. **The complete barrier hash** over ADR-0063 D2 (e)'s state, by an explicit
   list of named fields replacing the `den_*` prefix rule, with the
   schedule- and driver-dependent bookkeeping excluded by name.
2. **The HAL-side models' state and the host-facing halves' publications in
   the hash** (ADR-0063 D5, ADR-0068 D4), reaching `line_barrier` from the
   driver that owns them.
3. **The medium's identity and the track buffer** in the hash.
4. **The exporter's record**: a versioned barrier file with explicit byte
   order and an optional per-group diagnostic mode, so that a divergence is
   named by group.
5. **The script grammar**: keyboard RESET and STATUS and pointing DEV_STATUS
   events, with /KBRST taken in the exporter (R-0068-GRAMMAR), and the
   `F:L disk eject` defect (R-0068-EJECT).
6. **R-SK7** (the field boundary), **R-SK11** (writes and scalars of a k-line
   boundary), **R-SK13** (R0521's half), **R-PA1** dispositions.

**Not in R0521 — its own release, R0522:** **R-0068-BOARD**, the board's
barrier hash compared with the host run of the same build (ADR-0063 D5's
board clause). It needs board-side recording of live events with their
boundary serials, a transport off the board (the UART cannot carry the
barrier stream: 24 B × 15,625 lines/s ≈ 375 KB/s against ≈ 11.5 KB/s, and its
TX carries the console), a host replay driver, and a sitting. That is a
distinct objective with its own instruments, so under Manifest §28.3 it gets
its own release. It depends on R0521's complete hash. R-0068-BOARD's owner
moves from R0521 to R0522. *(Blind Gate 2 attempt 4, N16: Manifest §17.8 itself speaks of "a per-field hash stream over the UART" for the board comparison; R0522's Gate 0 reconciles its transport with that wording — a per-field fold fits the UART where the per-line stream does not.)*

## Gate 0 findings (2026-10-03)

Detailed, with `file:line`, in `docs/gate0_research_2.md`. The ones that
shape ADR-0069:

- **F1 — what is hashed today** *(superseded by ADR-0069 D1–D5, swept at Gate 3: the hash is the chain of eight groups, group 0 being the sequence described here; every field and exclusion by name, D2; the models and the publications reach the hash as the driver's terms on `am_line_t`, D5, not from the machine)*: about 152 B per line (`am_machine.c:988-1020`):
  the serial, the reset-only and record digests, the accumulated collision
  mask, the write stream, four timing fields, the 68000's registers, six
  chipset fields and one packed drive word. Missing against D2 (e): about
  700 B of value fields (timing 3 B, bus 13 B, CPU 8 B, chipset about 515 B
  including both CIAs, drive scalars about 41 B, the memory overlay, the
  keyboard model about 61 B, the pointing model about 22 B), the medium's
  identity and `trk[]` (12,784 B). FNV-1a costs 1.27 ns/byte on the host:
  about 0.9 µs per line without `trk`, about +6 % of R0520's host time (a host line is about 15.4 µs on R0520; the earlier "1.4 %" divided by the Amiga's 64 µs line, an error found by blind Gate 2 attempt 1); `trk` by
  value alone would be 16.2 µs per line.
- **F2 — the `den_*` rule is misscoped.** Since R0518 the prefix matches
  bus-process state (`den_serial`, `den_last_reset_key`, `den_hpos`), not
  Denise's. R0520 added bookkeeping (`den_retain`, `step_close_*`) excluded
  only by a header comment (`am_bus.h:643`).
- **F3 — the models and the publications are out of `am_machine.c`'s reach.**
  Their instances live in the drivers (the exporter's `rx_state_t`, the
  board's statics through `am_input_port_t`).
- **F4 — no medium identity exists in the machine** (`am_drive.c:1008-1024`);
  the exporter logs a SHA-256 only, the board has one in `src/hal`.
- **F5 — R-SK7, four cases**: (a) a row with no units at the wrap suppresses
  `on_frame` (`am_bus.c:1350`) while `timing.frame` advances, so the
  exporter's field tick (keyed on `field_done`) and the board's (keyed on the
  watch) diverge by one tick there; (b) the reset rewind is resolved on the
  board by R0520's rebase, and the exporter has no reset path; (c) on the
  deferred schedule `on_frame` almost never fires (latent; test-only);
  (d) AMBAR1's `(frame, vpos)` is the record's opening stamp, not the beam at
  the boundary that R0517's `line_loop.md` §5 describes. **R-SK7 has no row in
  the state file** (it exists only in ADR-0063 and ADR-0068); a row is added.
- **F6 — R-SK11**: the taps carry no clock or serial; a k-line boundary's
  first barrier takes the whole write stream, and all k barriers hash the
  same live scalars read at hash time.
- **F7 — the record**: AMBAR1 is an 8-byte magic and 24-byte native-order
  records; `oracle barriers` compares bytes and names frame, vpos, serial and
  the two hashes, never a field (`oracle_main.c:8-23`).
- **F8 — the grammar** has eight event kinds (`refexport.h:21-22`), no reset,
  no keyboard STATUS, no DEV_STATUS; nothing in the exporter performs /KBRST.
  `F:L disk eject` is rejected by the 4-token fallback (`refexport.c:185,194`).
- **F9 — the acceptance chain**: R0518–R0520 kept every AMBAR1 hash
  byte-identical to the previous release's. A complete hash changes every
  hash by construction (ADR-0068 itself says so), so the chain needs a
  stated successor.
- **F10 — ratified text against code, still holding**: ADR-0063 D2 (e)'s
  "`am_bus_t` by value" against schedule independence (F2); "`am_drive_t` by
  value" against "no per-line memory scan" (`trk`); R0517's release document
  scope items 3 and 4 (R-SK13); stale comments in `am_machine.h` (415,
  419-425, 438-444); R0518 `denise_process.md:99-103` on the frame-hash
  closure; `reset_at_226` written (`am_bus.c:1173-1177`) and never read;
  R-PA1's citation of R0517's document, which names R0521 and not R-PA1.

## Positions ADR-0069 starts from (Gate 0's reading, to be argued and reviewed)

*(Superseded in part by ADR-0069 as reviewed: position 1's callback became data fields on `am_line_t` (D5); position 5's `timing.frame` became the bus's wrap counter (D6). The ADR governs.)*

1. *(Superseded by ADR-0069 D5: data fields on `am_line_t` - `model_hash`, `pub_digest`, `pub_count` - set by the driver between the phases, no callback.)* **Models and publications: a driver hook on `am_line_t`**
   (`on_hash(ctx, &h, first)`), called by `line_barrier` at a fixed position.
   The machine stays free of HAL dependencies. The exporter folds its
   keyboard and pointing models and the script events applied at the
   boundary (first barrier only); R0522's board path will fold the port's.
2. **An explicit name list**, the exclusions by name (bus queue and delivery
   bookkeeping, `den_retain`, `step_close_*`, `paula_ring_r`,
   `paula_delivering`, `clx_merged` (already hashed as the mask),
   `den_record_overflow`, `den_hpos`, `den_tick_phase`, `line_attached`, host
   pointers, padding), hashed field by field with FNV-1a as today.
3. **`trk[]` by its writes**: a tap on the drive's word writes into the
   track buffer, folded into the stream like memory writes, instead of the
   buffer by value. A divergence shows at the barrier of the write.
4. **The medium's identity computed by the machine at insert** (a 64-bit
   FNV-1a over the medium's bytes, about 1.1 ms per insert), zero when no
   medium is inserted; no third SHA-256 implementation.
5. *(Superseded by ADR-0069 D6: the field boundary is the bus's wrap counter `fields_closed`, ADR-0066 D3's predicate; the watch's FIELD keys on it; the exporter's tick follows it in the new-machine build and `on_frame` in the Reference build.)* **R-SK7**: the HAL field tick keyed on `timing.frame` changing in both
   drivers (the exporter adopts `am_line_watch_t` for the tick and hook; its
   F-line partition stays on `on_frame`, the golden format); (c) recorded as
   a residual of the test-only deferred schedule; `reset_at_226` recorded;
   AMBAR's stamp defined as the record's opening stamp (R0517's spec text
   superseded by declaration).
6. **R-SK11: the fold ratified** for streams and scalars: a k-line boundary's
   first barrier carries the step's writes, and barriers 2..k hash the same
   scalars with empty streams. k-line steps need a nasty blit holding the bus
   for more than a line.
7. **AMBAR2**: explicit little-endian, a version header, the same 24-byte
   records by default; with `--barrier-groups`, each record also carries one
   sub-hash per group, **group 0 being exactly R0520's hash** (the R0517
   subset), so Gate 4 can compare group 0 byte for byte with R0520's AMBAR1
   and the chain continues. `oracle barriers` names the first group that
   differs.
8. *(Superseded by ADR-0069 D9: `key status 0|1` and `pad status N`; /KBRST in both exporter builds - ADR-0068 D6's "the Reference build is unchanged" does not stand.)* **The grammar**: `F[:L] key reset`, `F[:L] key status attached|detached`,
   `F[:L] pad status ...`; the exporter takes /KBRST at a field-closing
   boundary in ADR-0068 D3's order (machine reset, then model reset), in its
   own code (ADR-0068 D6 stands: R0520's frozen T8 compares the exporter's E
   lines); the eject parser fixed.
9. **R-PA1** re-homed explicitly to *Independent Components* (Paula's audit).
10. **Acceptance after the chain breaks**: F lines and the Oracle at ε = 0;
    two runs identical under the complete hash; group 0 of each title's AMBAR2
    byte-identical to R0520's hash column, with the same barrier count and
    `(frame, vpos, serial)` columns. R0520's exporter is kept for that
    comparison (`build-r0520-ref/refexport_new_r0520`, sha256 `97679bfc…`,
    built from `fa06b2b9`).

## Gates

| gate | state |
|---|---|
| 0 | **DONE 2026-10-03** — the findings and positions above; R0522 split off for R-0068-BOARD |
| 1 | **DONE 2026-10-03** — ADR-0069 drafted (`docs/adr/0069-complete-hash-and-exporter-record.md`, revision 1): D1 the group chain with group 0 = R0520's hash; D2 every field and exclusion by name, a coverage check; D3 `trk[]` by its writes; D4 the medium's identity; D5 the driver's fold (models, publications); D6 the field boundary on the bus's field-delivery counter (the Reference exporter's); D7 the k-line fold ratified; D8 AMBAR2 and groups; D9 the grammar and /KBRST in the exporter; D10 checks, tests, acceptance; **spec** `specs/complete_hash.md` (against revision 7, ratified): the new state and its writers, the wrap predicate, the track tap, the eight groups, the coverage check, the models' hash functions, the exporter per build, AMBAR2 and `oracle barriers`, tests T1–T12, acceptance |
| 2 | blind Gate 2 of ADR-0069 (escalated: `gate-architecture-review`): attempt 1 **FAIL** (1 blocking — the field counter on Denise's row delivery against ADR-0066 D3; 9 conditions, 9 notes — `docs/gate2_blind_review_1.md`), applied as **revision 2** (the bus's wrap predicate, the driver's terms as data, AMBAR2's 32-byte prefix, the coverage check extended, the publication record, /KBRST's placement); attempt 2 **FAIL** (1 blocking — three statements whose citations did not carry them; 5 conditions, 12 notes — `docs/gate2_blind_review_2.md`), applied as **revision 3** (R-SK7's cores remainder carried, five supersessions, the exporter per build, the cost fallback declared, the register); attempt 3 **FAIL** (1 blocking — ADR-0063 D3 cited for ADR-0061 D6's rule; 8 conditions, 13 notes — `docs/gate2_blind_review_3.md`), applied as **revision 4**; attempt 4 **FAIL** (1 blocking — a false history of the Reference's /KBRST, introduced by attempt 3's N11 disposition; 7 conditions, 18 notes — `docs/gate2_blind_review_4.md`), applied as **revision 5**, every new claim checked against its source; attempt 5 **FAIL** (1 blocking — a §2.3.1 citation left by an earlier disposition; 5 conditions, 11 notes — `docs/gate2_blind_review_5.md`), applied as **revision 6**; attempt 6 **PASS WITH CONDITIONS** (5 conditions, 10 notes, no blocking — `docs/gate2_blind_review_6.md`), applied as **revision 7**; **RATIFIED by Francesco 2026-10-03** ("ratifico ADR-0069"), amendments annotated inline in ADR-0061/0063/0066/0068, history in `docs/adr_history.md`. **Frozen specifications superseded or extended by declaration, never edited (§36.2):** R0508 `export_format.md` (the input script, extended); R0517 `line_loop.md` §3, §4, §5, §7 and its release document's scope items 3–4; R0518 `denise_process.md` §2 (as group 0), §5; R0520 `hal_boundary.md` §1.5, §4 — each as ADR-0069 §Amends states |
| 3 | **DONE at the host layer 2026-10-03** — escalated (`gate-new-mechanism-implementation`, Opus); `docs/gate3_implementation_notes.md`: the eight-group chain (group 0 = R0520's sequence), the exclusion table and `tests/check_hash_coverage.sh` (7/0, 38/38 mutants), `fields_closed` on ADR-0066 D3's predicate and the watch keyed on it, the track-write tap, `medium_id` and `am_machine_medium_id`, the driver's terms on `am_line_t`, the models' hash functions; the exporter's grammar, /KBRST in both builds, the publication fold, AMBAR2 and `--barrier-groups`; `oracle barriers` on AMBAR1/AMBAR2 with `--project-group0`. `test_complete_hash` 46/0, `test_exporter_record` 38/0, R0508's `test_refexport` 20/0, R0517–R0520's frozen suites unchanged (15/0, 35/0, 55/0, 49/0, 41/0), the broken-build verdicts identical to R0513/R0514's evidence, ctest 194/194, `verify` 30,061/0; `am_machine_t` 1,485,976 B (+16, predicted then measured); board image `r0521-bench` 40/0. Early signals (not Gate 4): group 0 projected byte-identical to R0520's AMBAR1 on 400 fields of each title; `fields_closed` = `on_frame` over the three full titles; the rebuilt Reference exporter's first 400 F lines equal golden; cost +4.3 % / +4.1 % on 2,000 fields (indicative) The orchestrator's mutation check: the track-write fold disabled, T4 fails (1), restored 46/0. The spec's two discrepancies corrected in `specs/complete_hash.md` (group 5 hashes `medium_id` once; a refused insert's identity field 0). The implementer's renderings accepted (the publication record's layout R2; `--barrier-groups` requires `--barriers`; the watch rebased after /KBRST; the test's ROM and floppy paths as CMake cache variables). |
| 4 | **DONE 2026-10-03** — `logs/r0521_gate4.log`: **ε = 0 on all three titles** (F lines identical to golden: 12,800 / 12,000 / 6,000), Oracle `frames` and `progress --epsilon 0` PASS, two runs identical at every barrier under the complete hash (3,993,600 / 3,744,735 / 1,872,000); **group 0 projected to AMBAR1 byte-identical to R0519/R0520's recorded sha256 on all three** (`e9f4a064…`, `0a62a82d…`, `082db6ec…`); **the rebuilt Reference exporter reproduces `golden/*/manifest.txt` byte for byte** on all three; `verify` 30,061/0 and the frozen suites and broken-build verdicts unchanged (Gate 3); **cost solo** (Capricorn One, two alternating pairs): R0520 57.41 s / 57.33 s, R0521 59.73 s / 59.63 s — **+4.0 %**, inside ADR-0069 D10's +10 % (no fallback needed). Board image `r0521-bench` 40/0 |
| 5 | **FROZEN 2026-10-03** — closed: R-SK10, R-SK7's field-boundary clause, R-SK11 (fold ratified), R-SK13, R-0068-GRAMMAR, R-0068-EJECT; R-PA1 re-homed to *Independent Components* (successor *Components on Cores*); open and owned: R-SK7-CORES, C-0069-FLD, R-0069-STAMP, R-0069-M2; R-0068-BOARD is R0522's |
