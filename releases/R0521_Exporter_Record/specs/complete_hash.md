# R0521 — specification: the complete barrier hash and the exporter's record (against ADR-0069 revision 7, ratified 2026-10-03)

The ADR is the authority (Manifest §11.1). This file fixes names, places and
tests so that Gate 3 implements one reading of it. A clause here that
disagrees with the ADR is a defect of this file.

## 1. The machine

### 1.1 New state

| where | field | type | written by | notes |
|---|---|---|---|---|
| `am_bus_t` | `fields_closed` | `uint64_t` | the line-close block in `enter_one_cck` only | 0 at init; untouched by every reset (ADR-0066 D1's list) |
| `am_drive_t` | `medium_id` | `uint64_t` | `am_drive_insert` (FNV-1a 64 over `medium->bytes`), `am_drive_eject` (0) | appended at the struct's end; 0 at init; kept by `am_drive_reset` and `am_drive_dresb` |
| `am_line_t` | `model_hash` | `uint64_t` | the driver (outside both phases' calls); `am_line_attach` sets 0 | hashed in group 7 at every barrier |
| `am_line_t` | `pub_digest`, `pub_count` | `uint64_t`, `uint32_t` | the driver folds; the machine initialises at attach to (basis, 0) and resets to (basis, 0) only when it hashes them | hashed in group 7 at a call's first barrier |
| `am_line_t` | `group_hash[8]` | `uint64_t` | `line_barrier`, before `on_barrier` | read by the exporter for AMBAR2's group mode |
| `am_line_t` | `trk_stream`, `trk_writes` | `uint64_t`, `uint64_t` | the track-write tap; `am_line_attach` sets (basis, 0); `line_barrier` resets `trk_stream` to basis | `trk_writes` never enters the manifest |

`am_line_watch_t.frame` is renamed `fields` (`uint64_t`); `am_line_watch_step`
reports FIELD when `bus.fields_closed` changed, LINE as today.

### 1.2 The wrap predicate (ADR-0069 D6)

In `enter_one_cck`'s line-close block (`am_bus.c:102-107`), when the clock is
the wrap (`timing->hpos == 0 && timing->vpos == 0`), before `bus_den_close`
hands the record over: scan the closing record's entries back from the last
while their `hpos` is 226; if any is `AM_DEN_KIND_RESET_INSTR`, do not count;
otherwise `fields_closed++`. The retained-FIFO push stops computing
`reset_at_226` (the field stays in `am_den_closed_t`, written 0; ADR-0069 D6
keeps the struct as it is).

### 1.3 The track-write tap (D3)

At the guest write site (`am_drive.c:525`, `drive->trk[drive->word] =
out_word`), a process-wide tap like the memory taps (owned by the attached
line, R-SK12): fold `(uint16_t word index, uint16_t value)` into
`line->trk_stream` with FNV-1a and increment `line->trk_writes`. With no line
attached the tap does nothing.

### 1.4 The hash (D1, D2)

`line_barrier` computes eight group hashes, each FNV-1a 64 from the offset
basis, with the `LH` idiom (by name, never struct bytes):

- **group 0**: the existing sequence at `am_machine.c:999-1012`, byte for byte
  unchanged (including `mask` = `clx_merged` at the first barrier);
- **group 1**: `am_timing_t`'s members other than those in group 0, `standard`
  and `initialized`; `am_bus_t`'s members other than ADR-0069 D2's exclusions
  (`fields_closed` included);
- **group 2**: `am_cpu_t`'s members other than group 0's and `initialized`
  (with `am_cpu_instruction_timing_t` by its members);
- **group 3**: `am_chipset_t`'s members other than group 0's, the CIAs and
  D2's exclusions;
- **group 4**: `cia_a` then `cia_b`, every member except `initialized`, timers
  by their members;
- **group 5**: `am_drive_t`'s members other than group 0's packed word, `trk[]`,
  `medium` and `medium_id`; then `(uint32_t)(medium != NULL)`, `medium_id`,
  `trk_stream` (corrected at Gate 3: `medium_id` is hashed once, after the
  presence bit);
- **group 6**: `memory.overlay`;
- **group 7**: `model_hash`; then, at the first barrier, `pub_digest` and
  `pub_count` (then reset to (basis, 0)), and at the others (basis, 0).

The barrier hash is FNV-1a 64 over the eight group hashes as 8-byte
little-endian values. Enums and `bool`s are hashed widened to `uint32_t`. A
`_Static_assert` (or equivalent compile-time check) pins little-endian hosts.

**Coverage check** `tests/check_hash_coverage.sh`: parses the member lists of
the structs named in ADR-0069 D2 from their headers (nested structs and arrays
by member), and the hash functions' `LH` lists and the exclusion table (kept
as a comment block beside `line_barrier`, one line per excluded member with
its reason); fails if any member is in neither or in both.

### 1.5 The models

`uint64_t am_kbd_model_hash(const am_kbd_model_t *, uint64_t h)` and
`uint64_t am_pointing_model_hash(const am_pointing_model_t *, uint64_t h)` in
`am_kbd_model.c` / `am_pointing_model.c`, every member by name except the host
pointer; covered by the coverage check.

### 1.6 Accessor

`uint64_t am_machine_medium_id(const am_machine_t *)` in `am_machine.h`.

## 2. The exporter (`tools/refexport/`)

- **Grammar** (both builds): `RX_EV_KEY_RESET`, `RX_EV_KEY_STATUS` (arg 0|1),
  `RX_EV_PAD_STATUS` (arg the DEV_STATUS byte); parse `F[:L] key reset`,
  `F[:L] key status N`, `F[:L] pad status N`; the 4-token fallback refuses a
  frame token containing `:`, so `F:L disk eject` reaches the 3-token form.
- **/KBRST** (both builds): a `rx_field_close` flag set where the build's tick
  runs; consumed after the events block and its SKIPPED-late loop, before the
  barriers call (new) or the next `am_machine_step` (Reference): if
  `am_kbd_reset_asserted`, `am_machine_reset` (on failure: an `ERROR` line,
  `am_kbd_model_reset`, end the run), then `am_kbd_model_reset`.
- **New build only** (`RX_NEW_MACHINE`):
  - the tick and hook run when `am_line_watch_step` reports FIELD after the
    advance (the F line still on `on_frame`);
  - every processed script event (applied or REFUSED; SKIPPED-late excluded)
    is folded into `pub_digest`/`pub_count`: kind (`uint32_t`), the event's
    named fields at fixed widths, the result (`uint32_t` 0 applied, 1 refused);
    a disk insert by `am_machine_medium_id()` after the insert; a refused
    insert carries an identity field of 0 with the refused result (ADR-0069 D5's
    "no identity", rendered as a zero field; noted at Gate 3);
  - order at a boundary: events, SKIPPED-late, /KBRST, `model_hash =
    am_pointing_model_hash(&ptr, am_kbd_model_hash(&kbd, basis))`, barriers;
  - the `disk insert` log line after the insert, with `medium_id=` (none if
    REFUSED);
  - AMBAR2 writer (§3); `--barrier-groups`.
- The Reference build keeps `on_frame` for its tick; no `am_line_*` API.

## 3. AMBAR2 and `oracle barriers`

- File: `AMBAR2\0\0`; header record `u32 version=1, u32 groups=8, u32
  record_size (24|88), u32 flags (bit0 groups), u64 0`; records `u32 frame,
  u16 vpos, u16 0, u64 serial, u64 hash` (+ 8 × `u64` group hashes with
  groups), all little-endian, written field by field.
- `oracle barriers --a --b`: reads AMBAR1 or AMBAR2; refuses a mixed pair and
  AMBAR2 pairs differing in version, group count or record size; with groups,
  names the first differing group.
- `oracle barriers --project-group0 IN OUT`: AMBAR2 with groups → AMBAR1 whose
  hash column is group 0 (same magic and native layout as AMBAR1).

## 4. Tests (`releases/R0521_Exporter_Record/tests/host/`)

`test_complete_hash.c`, `test_exporter_record.c`, registered in CMake and
`verify`:

| | what | pass |
|---|---|---|
| T1 | group 0 on a scenario equals the R0520 sequence computed independently | equal at every barrier |
| T2 | per group 1–7, a twin with one field of that group perturbed | that group's hash differs, no other |
| T3 | the coverage check on a seeded unlisted member | fails; restored, passes |
| T4 | a guest disk write | group 5 changes at its barrier; `trk_writes` advances; `line->writes` does not |
| T5 | `medium_id`: same bytes, one byte changed, eject, init, `am_machine_reset`, DRESB | equal, different, 0 with presence 0, 0, kept, kept |
| T6 | a key event at a boundary | group 7 changes at that boundary's first barrier; a disk insert recorded by `medium_id` (two runs from different paths equal) |
| T7 | `fields_closed` against `on_frame` over 400 fields of a title; case (a) on host and deferred | equal; no count in case (a) on either |
| T8 | the watch in case (a); across a machine reset | no FIELD although `timing.frame` changed; no spurious FIELD |
| T9 | the grammar: each new event; `F:L disk eject` | parsed and applied |
| T10 | Reference exporter vs new exporter on a script with `key reset`, `key status`, `pad status` and a SKIPPED-late in the same pass | identical E and F lines; /KBRST taken at the next field-closing boundary, machine before model |
| T11 | AMBAR2 round trip, with and without groups; `oracle barriers` naming a group; refusing mixed pairs; the projection | as stated |
| T12 | `am_line_attach` initialises `model_hash`, `pub_*`, `group_hash`, `trk_*` | as §1.1 |

Structure checks (mutation-tested): the coverage check; the group order; group
7's reads and the first-barrier reset; the track tap's single site;
`fields_closed`'s single site; the exporter's order (SKIPPED-late, /KBRST,
`model_hash`, barriers).

## 5. Acceptance (Gate 4)

1. R0517's `acceptance.sh` on the three titles: ε = 0 against golden, Oracle
   frames/progress PASS, two runs identical at every barrier (AMBAR2).
2. Group 0 projected to AMBAR1, sha256 equal to
   `releases/R0520_HAL_Models_Barrier/docs/gate4_r0519_ambar_sha256.txt`.
3. The rebuilt Reference exporter reproduces `golden/*/manifest.txt` byte for
   byte, run with each golden's recorded arguments.
4. R0508's `test_refexport`, the `RX_FAULT` builds and the Oracle's
   broken-build tests, R0517–R0520's frozen suites: unchanged results.
5. `verify` (with the board's cross-compile); board image builds, check 40/0.
6. Cost solo against R0520's exporter (`build-r0520-ref/refexport_new_r0520`),
   Capricorn One, two alternating pairs: ≤ +10 %, else ADR-0069 D10's fallback.
7. Sizes re-measured at every site (`main.c:201`, `test_disk_drive.c:1405,
   1414, 1417`, the figures in `main.c` and `mmu.h`).
