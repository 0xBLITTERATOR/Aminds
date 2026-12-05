# ADR-0069 — The complete barrier hash and the exporter's record

- **Status:** **RATIFIED by Francesco 2026-10-03** ("ratifico ADR-0069"; revision 7) **[AMENDED by Amendment A1 (ADR-0091 D6.3, D7, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)"): with no external drive attached every group is computed exactly as below, in a build with AM_EXT_DRIVES too; each attached external drive is hashed at the end of group 5; the track-write and sector taps carry a unit. Notes at D3, D4 and D10.]** — Scanline Skeleton milestone, R0521, decision 7 of R0516's seven. Six blind Gate 2 reviews preceded ratification; their history is in `releases/R0521_Exporter_Record/docs/adr_history.md`, not here. The ratification covers the choices named in §Decisions — the field boundary on the bus's wrap predicate with C-0069-FLD, the Reference build of the exporter changed, the barrier-hash baseline moved with group 0 carrying the old one — and Decision 2's recommendation (R-0069-M2 left to its own release). **This ADR amends ratified ADR-0061 (D3.1, D3.2, D6, D7.1(b)), ADR-0063 (D1's opening paragraph, D2 (e), D5 and its ADR-0068 inline note), ADR-0066 (D1, D3, D6) and ADR-0068 (D2, D4, D5, D6, D7), annotated inline in the ratification commit, and supersedes or extends, by declaration and never by edit (Manifest §36.2), the clauses §Amends lists in the frozen specifications of R0508, R0517, R0518 and R0520.** Implements ADR-0063 D2 (e) and D5 on the host, and ADR-0066 D3's field boundary ("the bus process's beam wrap").
- **Scope:** the barrier hash (`src/machine/am_machine.c`), the models' field-by-name hashing (`src/machine/am_kbd_model.c`, `am_pointing_model.c`), the drive's track-write tap and the medium's identity (`src/machine/am_drive.c`), the bus's field counter (`src/machine/am_bus.c`), the exporter's record and script grammar (`tools/refexport/`), `oracle barriers` (`tools/oracle/`). **The board's barrier hash and its comparison with the host run are not here**: once this ADR is ratified they are R0522's (R-0068-BOARD), on this hash. The Frozen Reference is untouched.

## Context

Ten facts fix this ADR's shape (R0521 Gate 0,
`releases/R0521_Exporter_Record/R0521_Exporter_Record.md`; research
`docs/gate0_research_2.md`, against the code at `6bb0a237`):

1. **The hash covers a subset.** `line_barrier` hashes about 152 bytes per
   line (`am_machine.c:988-1020`): the serial, the reset-only and record
   digests, the accumulated collision mask, the write stream, four timing
   fields, the 68000's registers, six chipset fields and one packed drive
   word. R0517 declared it a subset; R-SK10 assigns its completion here.
2. **What D2 (e) still requires is about 700 bytes of value fields** (timing,
   bus, CPU, about 515 bytes of chipset with both CIAs, drive scalars, the
   memory overlay, the two models), the medium's identity, and
   `am_drive_t.trk[]`, 12,784 bytes.
3. **FNV-1a costs 1.27 ns per byte on the host.** A host line costs about
   12.8 µs on the Reference (*State of the Art*: 51.0 s for 3,993,600 lines,
   golden profile) and about 15.4 µs on R0520 (Capricorn One, 57.7 s for
   3,744,735 lines), so the fields of fact 2 without `trk` (about 0.9 µs before
   call overhead) are about **+6 %** (5.8 %) of R0520's host time. R0517's whole line
   loop (taps, loop and hash together) measured +2.3 % (R0517 release
   document). `trk` by value would be 16.2 µs a line.
4. **D2 (e)'s `den_*` exclusion is misscoped.** Since R0518 it matches
   bus-process state (`den_serial`, `den_last_reset_key`, `den_hpos`); R0520
   added bookkeeping excluded only by a header comment (`den_retain`,
   `step_close_*`, `am_bus.h:643`). Hashing `am_bus_t` "by value" would make
   the hash depend on the schedule and on whether a line is attached.
5. **The models and the publications are out of the machine's reach**: the
   instances live in the drivers (the exporter's `rx_state_t`,
   `refexport.c:78-79`; the board's statics behind `am_input_port_t`).
6. **The track buffer has three writers** (`am_drive.c`): `memset` and the
   sector synthesis from the medium when the head reaches a track (`:273`,
   `:160`), the clock-bit fixup called only from the synthesis (`:249`), and
   the guest's write words (`:525`). Insert, eject and reset only invalidate it
   (`:1022`, `:1039`, `:651`); the decode at a run's end is already tapped.
7. **No medium identity exists in the machine** (`am_drive.c:1008-1024`).
8. **The field boundary is not yet the one ADR-0066 D3 prescribes.** ADR-0066
   D3 (ratified) first gives the predicate — "the bus recognises from the
   record: a `RESET_INSTR` entry at `hpos` 226" — and then the boundary:
   "`on_frame` is the **bus process's beam wrap** ... the HAL-side models'
   per-field steps always close on the wrap" (`0066:104-109`); ADR-0063 R-SK7:
   "keyed on the bus process's beam wrap, not on Denise's late `on_frame`".
   Today the exporter's tick follows `on_frame`, raised from the row delivery
   (`am_bus.c:1344-1357`), and the board's watch follows `timing.frame`
   (`am_machine.c:1145-1158`); the record's `reset_at_226` is computed in the
   retained-FIFO push (`am_bus.c:1173-1177`) and read nowhere.
9. **The record is AMBAR1**: an 8-byte magic and 24-byte records in native
   byte order (`refexport.c:147-155`); `oracle barriers` names the first
   differing barrier, never a field (`oracle_main.c:8-23`). Frozen tests check
   the file by `(size − 8) % 24` (R0520 `test_hal_boundary.c:301`) and count
   records within bounds (R0517 `test_line_loop.c:123`, R0518
   `test_line_loop_serial.c:135`: 40 fields give 12,480 barriers against an
   upper limit of 12,521, so one header record more still passes).
10. **The grammar has eight event kinds** (`refexport.h:21-22`): no keyboard
    reset or STATUS, no DEV_STATUS, nothing performing /KBRST; `F:L disk
    eject` is rejected (`refexport.c:185, 194`).

## Decision

### D1 — The hash is a chain of group hashes, group 0 being today's hash

The barrier hash is FNV-1a over the eight **group hashes**, each an 8-byte
little-endian value, in this order; each group hash is FNV-1a over its own
fields, from the offset basis:

| group | contents |
|---|---|
| 0 | **exactly today's field sequence** (`am_machine.c:999-1012`), unchanged in order and width |
| 1 | `am_timing_t`'s remaining fields; `am_bus_t`'s value fields (D2) |
| 2 | `am_cpu_t`'s remaining fields |
| 3 | `am_chipset_t`'s remaining value fields, CIAs excluded (D2) |
| 4 | `cia_a`, then `cia_b`: `am_cia_t`'s fields and its timers', except `initialized` (D2) |
| 5 | the drive's remaining scalars, the medium's presence and identity (D4) and the track-write stream (D3) |
| 6 | the memory overlay |
| 7 | the driver's terms (D5): the models' hash, the publication digest and its count |

Group 0's hash is, by construction, R0520's barrier hash: that is D10's
continuity check. Every field is hashed at its declared width, little-endian
on every project host; an enum or a `bool` is hashed widened to `uint32_t`.

### D2 — Every field by name, every exclusion by name, coverage checked

Fields are hashed by name, never as struct bytes: no padding and no host
pointer enters the hash. **ADR-0063 D2 (e)'s exclusion rule is replaced by an
explicit list.** Excluded, with the reason:

- **`am_bus_t`**: `den_n`, `den_open`, `den_pending`, `den_n_pending`,
  `den_defer` (schedule-dependent); `den_closed_cap`, `den_closed_head`,
  `den_closed_tail`, `den_closed_overflow`, `den_rows_delivered` (FIFO and
  delivery bookkeeping); `den_retain`, `step_close_first`, `step_close_k`,
  `step_close_any` (attachment and step-local, ADR-0068 D1);
  `paula_ring_r` (ADR-0067 D4), `paula_delivering` (ADR-0067 §Amends);
  `initialized`; every pointer. **`fields_closed` (D6) is hashed**: it is
  machine state on every schedule.
- **`am_chipset_t`**: `den_rec` (pointer); `clx_merged` (hashed in group 0 as
  the mask); `den_record_overflow` (zero at every successful barrier);
  `den_hpos` (a copy of `timing.hpos`, written at every chipset tick, `am_chipset.c:7603`, and `timing.hpos` is hashed in group 0),
  `den_tick_phase` (0 outside `am_chipset_tick`);
  `initialized`.
- **`am_cpu_t`, `am_timing_t`, `am_cia_t`**: `initialized`; `am_timing_t.standard`
  (constant; the new machine refuses NTSC, ADR-0066 D1).
- **`am_drive_t`**: `trk[]` (by its writes, D3); `medium` (pointer; replaced by
  presence and identity, D4).
- **`am_memory_t`**: `chip`, `slow` and every pointer (RAM reaches the hash
  through the write streams of group 0, ADR-0063 D2 (e)); `rom` (a read-only
  input the machine never writes, identified by the manifest's `rom sha256`
  line, `refexport.c:304`); `initialized`.
- **`am_machine_t`**: `den_rec[2]` and `den_closed[]` (record storage; their
  content reaches the hash through the record digests of group 0);
  `reset_digests`, `n_reset_digests` (group 0); `line_attached`,
  `initialized`, `profile`; `am_denise_t` whole (ADR-0066 D6); `am_paula_t`
  whole (ADR-0067 D4).
- **The models**: the host pointer each holds (`cia`, `chipset`).
- **`am_disk_medium_t`** (the caller's): its `bytes` reach the hash through
  the identity and the decoded-write stream (D4); its `generation`, which the
  machine increments on a decode (`am_drive.c:449`), is the caller's
  write-back mark (ADR-0061 D6) and is excluded.

`fields_closed` is a `uint64_t`, zero at `am_machine_init`. **Hashed**: every
other member of `am_timing_t`, `am_bus_t` (among them `den_serial`, and `den_last_reset_key`, which the merge filters on), `am_cpu_t`
(with its nested `am_cpu_instruction_timing_t`), `am_chipset_t`, `am_cia_t`
(with its `am_cia_timer_t`s), `am_drive_t`, `am_memory_t`'s `overlay`, and the
two models. Gate 1's specification enumerates the names. **A structure check
pins the coverage** over all of these structs and `am_machine_t`'s own members,
nested structs and arrays included: every declared member is either hashed or
in the list above with its reason, so a field added later cannot be left out
silently. R0518's frozen T5 (`test_denise_process.c:251`: host and deferred
schedules give identical barrier hashes) is the existing check that the
exclusions keep the hash schedule-independent; it must keep passing.

### D3 — The track buffer by its writes

A tap at the guest's write site into `trk[]` (`am_drive.c:525`) folds
`(word index, value)` into a **track-write stream**, kept in `am_line_t`
beside the memory write stream (`trk_stream`, an FNV-1a value, with its own
counter `trk_writes`), hashed in group 5 and then reset to the offset basis; `am_line_attach` initialises `trk_stream` to the offset basis and `trk_writes` to 0.
Like the memory taps it is process-wide, owned by the attached line (R-SK12),
and folds each write's word index and value as two `uint16_t`. The
synthesis, the `memset` and the clock fixup are functions of hashed state (the
medium's identity, the decoded-write stream of group 0, the head and track
scalars of group 5), so they need no tap. A divergence in the track buffer
shows at the barrier of the write that caused it. The track-write tap is
**not** counted in `line->writes`, so the exporter's `barriers N writes M`
footer keeps its meaning; `trk_writes` does not enter the manifest.

> **[Amendment A1 to ADR-0069 (ADR-0091 D6.3, D7, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** Under AM_EXT_DRIVES the line attaches unit taps for both streams (the medium's sector write tap and the track-write tap), whose callbacks take the unit; DF0's fold is unchanged (two 16-bit FNV inputs for the track tap; the record and the bytes for the sector tap); for units 1..3 the unit is folded FIRST, as one byte, into the same stream. The unit-less setters keep receiving DF0's events (ADR-0091 D6.3).

### D4 — The medium's presence and identity

`am_drive_insert` computes a 64-bit FNV-1a over the medium's bytes (901,120
bytes, about 1.1 ms) into `am_drive_t.medium_id`, appended at the struct's end, inside the range from `cyl` to the end that the drive-state comparison of ADR-0061 D7.1(e) compares (`test_disk_drive.c:1279-1292`), so `am_drive_t` grows by 8 bytes; a driver reads it through `am_machine_medium_id(const am_machine_t *)`
in `am_machine.h` (Manifest §14.2), never from the struct; group 5 hashes the presence
bit (`medium != NULL`) and the identity, so no identity value is reserved as a
marker; `am_drive_eject` zeroes `medium_id`, and `am_drive_reset` keeps it
(the medium stays inserted across a machine reset, ADR-0061). The medium's
later changes reach the hash through the decoded-write stream (group 0); this
rests on ADR-0061 D6's exclusive-writer rule ("Between insert and eject only
the decoder writes `bytes`", `0061:609-611`; D1.4), with ADR-0063 D3 for the
medium's ownership by the bus process. One driver breaks that rule today: the
exporter's script insert loads into the inserted medium's buffer before
ejecting it, and a failed load overwrites it without an eject, an insert or a
decode (R-0069-M2, pre-existing, not corrected here). No SHA-256 enters the
machine.

> **[Amendment A2 to ADR-0068 (R0525), RATIFIED by Francesco 2026-10-04.]** Corrected by A2.D7 in both exporter builds: a script insert loads into the buffer the machine does not hold; a refused read changes nothing the machine sees.

> **[Amendment A1 to ADR-0069 (ADR-0091 D6.3, D7, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** For each attached external drive, DF1 first, at the end of group 5 (after the track-write stream): exactly DF0's group-0 drive word, then exactly this group's list (chng, prev_pins, rot_hold, word, trk_cyl, trk_side, trk_valid, wspan_first, wspan_len, wspan_last, recording, last_write_cck, bad_sectors, trk_len, next_boundary_cck, the medium's presence, medium_id), then its identity sel_pin, external, unit; after the units, the bus's `twosel`, `drv_next` and `pbon_sel3`. With none attached nothing is added, so the DF0 profile's barrier hash is byte-identical (ADR-0091 D7.1-D7.2).

### D5 — The driver's terms: data, not a callback

`am_line_t` gains these fields. The driver writes the first three **outside both phases' calls, never during them** (the machine initialises them at attach and resets `pub_digest`/`pub_count` when it hashes them); the machine alone writes the last:

- `model_hash` (`uint64_t`): the models' state, hashed into group 7 at
  **every** barrier of the boundary. The driver owns it: `am_line_attach`
  sets it to 0, which is its value for a driver without models;
- `pub_digest` (`uint64_t`) and `pub_count` (`uint32_t`): the publications,
  hashed into group 7 at the **first** barrier of a call. They follow the
  write stream's pattern (`am_machine.c:938, 1014`): `am_line_attach`
  initialises them to (FNV-1a offset basis, 0); the driver **folds** each processed entry (applied or refused) into them; the machine resets them to (basis, 0) only when it
  hashes them. A barriers call that pops only reset-only records hashes
  nothing and resets nothing, so no entry is lost. The empty value is (basis,
  0) for every driver.
- `group_hash[8]` (`uint64_t`): written by `line_barrier` before it calls
  `on_barrier`, so the exporter can record D8's group hashes; `on_barrier`'s
  signature is unchanged.

No driver callback contributes to the hash (ADR-0068 D2's "no callback into
the driver" stands; `on_barrier` only reports the finished hash).

- **The models' state** is hashed by `am_kbd_model_hash(const am_kbd_model_t *,
  uint64_t h)` and `am_pointing_model_hash(const am_pointing_model_t *,
  uint64_t h)`, in `src/machine` beside the models, field by field, every
  field except the host pointer. The keyboard's `now_us` advances only in
  `am_kbd_model_tick`, by the driver's constant, and survives the model reset
  (`am_kbd_model.c:334-337, 447`); `present_us` and `sync_us` are copies of it (`:106, 315, 472, 530`); the reset's `memset` (`:335`) zeroes `present_us`, and `enter_sync` then copies `now_us` into `sync_us` (`:340`, `:315`). All three are deterministic.
  > **[Amended by ADR-0069 A2 (R0578), RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); placed 2026-12-03.]** (A2.1-A2.4; SPEC TP-5.10; A2 Amends row "ADR-0069 D5's list of the model's members") Under AM_CORES_USB_PAD2 am_pointing_model_hash folds two members more, AFTER the existing ones and BY NAME, `sw2` (player 2's word) and `p2` (the owner of the first port), and only when one of them is not zero: a run with no second player hashes exactly as before (the board's and the Oracle's values unchanged); the coverage check (D10) needs no exclusion. The text above is not removed.
- **The publication record** (ADR-0063 D5's "the host-facing halves'
  publications", ADR-0068 D4's popped events): one entry per input event
  processed at the boundary, in order — the kind, its named fields (key code,
  STATUS code, pointing kind and argument), and the model entry point's
  return value (applied or refused). A disk insert is recorded by the new
  medium's `medium_id`, never by its path; a refused or failed insert by its
  kind and the result, with no identity; an eject by its kind. SKIPPED-late
  events are not applied and not recorded. Each entry is folded into
  `pub_digest` with FNV-1a, each field at a fixed width; events applied before
  the first advance fold into the first barrier with that boundary's own.
  This is the common record for R0522's board path, where the popped events
  (recovery events included) are folded the same way.
- **The exporter** folds each script event it processes into `pub_digest`
  and `pub_count` as it processes it, and sets `model_hash` from its two
  models last before each barriers call. **The order at a boundary is: the
  events, the SKIPPED-late loop, /KBRST (D9), `model_hash`, the barriers call**
  — `am_kbd_model_reset` clears the model, so `model_hash` must follow it. R0522's board path keeps `model_hash` after its reset too; the board's disk change, which follows the reset (ADR-0063 D1 (5), ADR-0068 D5), while the exporter's disk events are script events before it, is a difference whose place in the board's record R0522 decides.

> **[Amendment by ADR-0070 (R0522), RATIFIED by Francesco 2026-10-04.]** The board path's publication record is produced by the input port's record sink through the shared unit `src/hal/am_input_record.c` (ADR-0070 D3); the place of the board's disk change against /KBRST, which this decision left to R0522, is deferred to R-0070-SWAP (ADR-0070 D1).

### D6 — The field boundary is the bus's beam wrap (ADR-0066 D3)

The bus counts closed fields: `am_bus_t.fields_closed` is incremented in the
line-close block (`am_bus.c:102-107`), at the clock where the beam is at
(0,0) after the wrap, **unless the closing record contains a `RESET_INSTR`
entry at `hpos` 226** (found by scanning back over the entries stamped 226) —
ADR-0066 D3's predicate, the case in which the
Reference delivers no row and raises no `on_frame`. The predicate is computed
in the line-close block for the record closed at the wrap only (the one the
counter needs), replacing the retained-FIFO push's `reset_at_226`, which was
written and never read; it holds on every schedule and with or without a line
attached or a display sink, at the cost of one scan of the entries stamped 226
per field.

- **`am_line_watch_step`'s FIELD flag keys on `fields_closed`**, not on
  `timing.frame` (amending ADR-0068 D5); the watch's `frame` member becomes
  `fields` (`uint64_t`).
- **Case (a)**, used below: a `RESET` instruction whose last grant falls at
  `hpos` 226 of a field's last line, so the closing record contains a
  `RESET_INSTR` entry at 226 and the Reference delivers no row and raises no
  `on_frame` for it.
- **The exporter, per build.** The F line and `s->field` follow `on_frame`
  in both builds (the golden format). The keyboard tick, the pointing hook and
  D9's field-close flag follow, in the new-machine build (`RX_NEW_MACHINE`),
  `am_line_watch_step`'s FIELD flag observed after each advance (one
  definition of FIELD for both drivers); in the Reference build, which has no
  counter, `on_frame` as today. On the host the two are the same event: Denise's row for the field's
  last line has zero units only in the `RESET_INSTR`-at-226 case
    (`am_denise.c:1509-1547`, `:2034`, `:2113-2137`, `:2172`). Gate 3 shows `fields_closed` equal to the `on_frame` count over the three titles, and no count for case (a) on either schedule. A
  step that fails at the wrap clock has already counted the field while no
  `on_frame` follows; the run ends on its ERROR either way.
- **`fields_closed` is touched by no reset**: it joins ADR-0066 D1's by-name
  list of bus-side state that neither `am_chipset_reset` nor `am_bus_reset`
  touches, so the watch and the exporter see no spurious change at a /KBRST.
- **What D6 does not close (R-SK7's remainder):** on the deferred schedule
  (test-only) `on_frame` still fires only from the row delivery while the beam
  is at (0,0) (`am_bus.c:1353`), not from the wrap as ADR-0066 D3 says for
  cores; and how a consumer that receives rows after the wrap closes its frame
  hash and rows file, with lines and samples in stamp order and the last
  line's samples drained at a run's end. These are the cores schedule's
  questions; they are carried as **R-SK7-CORES**, owner *Components on Cores*,
  and ADR-0066 D3's cores clause is listed in §Amends as deferred there.
- **AMBAR's `(frame, vpos)` is the closed record's opening stamp**
  (passed by the call at `am_machine.c:1018`), as the code has written it since
  R0518 (`cc18e5df:src/machine/am_machine.c:880`; at R0517's freeze it passed
  the beam at the boundary, as R0517's spec §5 says); this ADR is the first
  normative statement of the stamp;
  R0517's `line_loop.md` §5 is superseded by declaration.

### D7 — A k-line boundary: the fold (R-SK11), as a reading of ADR-0063 D1

When one step closes k lines, its write streams and the publication digest
reach the boundary's first barrier; barriers 2..k hash the same live
scalars, the models' hash, empty streams and an empty publication digest.
This is ADR-0063 D1's "hashes applied in line order" read as ADR-0066 D4 and
ADR-0068 D2 read it for Denise and the HAL steps: one application at the
boundary, hashed by the first barrier. Nothing is missed (§4.4: two runs of
one build still compare equal barrier by barrier); only the attribution
inside such a boundary is coarse. Per-serial attribution would need a path
from the taps to the machine for steps that need a nasty blit holding the bus
for more than a line. The coarse attribution hides no divergence; it reopens, owned by the Scanline Skeleton milestone (successor *Independent Components*), on a divergence whose diagnosis
needs per-line attribution inside a k-line boundary.

### D8 — The record: AMBAR2, groups on request

- **AMBAR2**, written by the new-machine exporter: the 8-byte magic
  `AMBAR2\0\0`, then **one 24-byte header record** — `u32 version` (1),
  `u32 group count` (8), `u32 record size` (24, or 88 with groups), `u32 flags`
  (bit 0: groups present), `u64 reserved` (0) — then the records: `u32 frame`,
  `u16 vpos`, `u16 0`, `u64 serial`, `u64 hash`, all little-endian, written
  field by field, and with groups the eight group hashes after each record.
  The 32-byte prefix keeps `(size − 8) % 24 == 0` for the default form, so the
  frozen checks of fact 9 still hold.
- **`--barrier-groups`** selects the 88-byte records (diagnostic; about 350 MB
  for a full title).
- **`oracle barriers`** reads AMBAR1 and AMBAR2 and refuses a mixed pair, and
  refuses two AMBAR2 files whose version, group count or record size differ;
  with groups on both
  sides it names the first group that differs.
  **`oracle barriers --project-group0 IN OUT`** writes an AMBAR1-format stream
  whose hash column is group 0, for D10's continuity check.
- In the new-machine build, the exporter's `disk insert` log line moves after the insert (`refexport.c:217-218`) and gains the medium's `medium_id` beside its SHA-256; a REFUSED insert's line carries no identity. The manifest's F, E, S and END lines
  are unchanged.

### D9 — The grammar, and /KBRST in both exporter builds

- **New events** (both builds, one parser): `F[:L] key reset`
  (`am_kbd_post_reset`); `F[:L] key status 0|1` (`am_kbd_post_event` with
  STATUS — a no-op in the model, `am_kbd_model.c:371-379`, recorded for the
  grammar's completeness); `F[:L] pad status N` (`am_pointing_post` with
  DEV_STATUS; `N` is the DEV_STATUS byte, bit 0 attached, bit 1 0 = pointing,
  1 = switch, ADR-0034 A1, `0034:667`).
- **/KBRST in the exporter, both builds**: a field-close flag is set where the
  build's field tick runs (D6: the watch's FIELD in the new build, the F block
  on `on_frame` in the Reference build);
  the reset check consumes it **after the events block and its SKIPPED-late
  loop, immediately before the barriers call** (new machine) or before the
  next `am_machine_step` (Reference) — ADR-0068 D3's order: tick, hook, every
  event of the boundary, then the reset. If `am_kbd_reset_asserted`:
  `am_machine_reset`, then `am_kbd_model_reset`. `s->field` stays monotonic
  while `timing.frame` rewinds. If `am_machine_reset` fails, the exporter
  prints an ERROR line, still runs `am_kbd_model_reset`, and ends the run (ADR-0068
  D3's failure path). The exporter keeps its own code and does not use
  `am_input_port` (ADR-0068 D3: "The exporter keeps its own code for the same
  order (D6)"; D6: "The exporter does not use `am_input_port`"); D6's "The
  Reference build is unchanged" does not stand, D9 changes both builds' parser
    and loop.
- **The exporter is shared tooling, not the Frozen Reference.** Manifest
  §2.3.2 defines the Reference as the copy of the machine tree and its headers;
  `reference/` holds `include/`, `src/` and its manifest, no `tools/`. D9 is
  therefore not a release that touches the Reference to correct it, and §2.3.1's
  rule for the Reference's own code is not engaged; the guard that the
  instrument still measures what it measured is D10's golden reproduction,
  with the `RX_FAULT` builds, the Oracle's broken-build tests and R0508's `test_refexport` unchanged in result. Changing the Reference build of the exporter reverses ADR-0068 D6's "The Reference build (`am_machine_step`) is unchanged"; it is a decision for Francesco
  (§Decisions).
- **The eject defect** (R-0068-EJECT): the 4-token form is accepted only when
  the frame token has no `:L` part, so `F:L disk eject` reaches the 3-token
  form. This brings the parser into line with R0508's frozen grammar, which
  already admits `<field>[:<line>] disk eject` (`export_format.md:67`), so it
  is a correction to an existing spec, not a new behaviour.

> **[Amendment A1 to ADR-0069 (ADR-0091 D6.3, D7, R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** tests/check_hash_coverage.sh's coverage gains am_machine_t.ext, am_bus_t's drv_next, twosel, pbon_sel3 and am_drive_t's sel_pin, external, unit, hashed; clause (4) counts the unit track tap's one call; a perturbation test on ext[0] (ADR-0091 D7.3).

### D10 — Checks, tests, acceptance

- **Checks**: D2's coverage check; the group order; `model_hash` and
  `pub_digest` read only in group 7 and `pub_digest` cleared after the first
  barrier; the track-write tap at the guest write site only;
  `fields_closed` incremented only in the line-close block; /KBRST's placement in the exporter (after the SKIPPED-late line, before the barriers call; machine reset, then model reset) and `model_hash` set after it, last before the barriers call; a compile-time little-endian assertion
  beside the hash. Mutation-tested.
- **Tests** (`releases/R0521_Exporter_Record/tests/host/`): group 0 equal to
  the R0520 sequence; per group, a twin with one field perturbed differs in
  that group only; the coverage check's negative case; the track-write tap;
  the medium's presence and identity; the models and the publications
  (a key event changes group 7 at its boundary; a disk insert recorded by
  `medium_id`, two runs from different paths equal); `fields_closed` against
  `on_frame` (three titles' counts equal; case (a) on both schedules: no
  count); the grammar (each new event; `F:L disk eject`); /KBRST in both
  builds: **the Reference exporter against the new exporter on a script with
  `key reset`, `key status`, `pad status` and a SKIPPED-late in the same pass:
  identical E and F lines**; AMBAR2 round trip; `oracle barriers` naming the
  group; the projection; the watch in case (a) (no FIELD although
  `timing.frame` changed); `fields_closed` across a machine reset (no
  spurious FIELD); `am_line_attach` initialising the new `am_line_t` fields (`model_hash`, `pub_digest`, `pub_count`, `group_hash`, `trk_stream`, `trk_writes`); `medium_id` across init,
  `am_machine_reset` and the RESET instruction (`am_drive_dresb`), in the
    manner of ADR-0061 D7.1(b). R0520's frozen T7 (`test_hal_boundary.c:219,
  229`) and T12 (`:455-456`), which assert FIELD with a frame change, keep their
  results: their scenarios contain no case (a) and no rewind inside a checked
  step. The Reference-vs-new comparison under /KBRST is the first comparison
  of the two machines across `am_machine_reset` (no acceptance title resets);
  a difference there is a fidelity finding under §17.8, not a reason to relax
  the test.
- **Gate 4**: the three titles at ε = 0 against golden, with the Oracle; two
  runs identical under the complete hash; **group 0 projected to AMBAR1 and
  its sha256 equal to the recorded R0519/R0520 values**
  (`releases/R0520_HAL_Models_Barrier/docs/gate4_r0519_ambar_sha256.txt`;
  R0520's AMBAR1 equals R0519's); R0517–R0520's frozen suites unchanged;
  `verify` with the board's cross-compile; **the cost solo against R0520,
  passing if it is at most +10 %** (D1's groups 1–7 are about +6 % of R0520's
  host time at 1.27 ns per byte, before call overhead). **Declared fallback,
  in order**: (1) hash each contiguous, padding-free run of fields in one call,
  which yields the same hash values; (2) if still above, FNV-1a over 64-bit
    words (one multiply per 8 bytes) for groups 1–7 only, group 0 unchanged —
  applied only after Francesco approves it with the measurements, since it
  changes the hash function; (3) otherwise the choice is his. Fallback (1)
  keeps the values only over runs without widened enum or `bool` fields. **The rebuilt Reference exporter reproduces
  `golden/*/manifest.txt` byte for byte** on the three titles, since D9 changes the tool that produced them from the Frozen Reference (the §2.3.1 instrument, which D9 leaves untouched). The golden check runs the rebuilt Reference exporter with each golden's recorded arguments (`golden/*/manifest.txt`: the title, the `machine` line, the stages file); `src/machine` is identical between the goldens' `db34afe5` and the Frozen Reference's `8aa205e5`. R0520's exporter (`build-r0520-ref/refexport_new_r0520`, sha256 `97679bfc…`, from `fa06b2b9`) is kept for the cost measurement.
- **Sweep**: `am_drive_t` (+`medium_id`) and `am_bus_t` (+`fields_closed`)
  grow, so the size is revised everywhere it is stated — the two assertions
  (`main.c:201`; `tests/machine/test_disk_drive.c:1405, 1414, 1417`, which
  also asserts `sizeof(am_drive_t)`) and the figures in comments (`main.c`,
  `mmu.h`), as ADR-0054 D5's "all three sites" practice requires — predicted
  then measured as R0518–R0520 did; the `am_machine.h` comments on the watch and the line call, `guest.c`'s
  comments on the watch and R0475's `last_frame` (`:774`, `:858-864`), `guest.h:111`, `am_bus.h:671`, `refexport.h`'s event enum, and the release document's F1 and Gate 0 positions 1, 5 and 8 (superseded by D5, D6 and D9) are updated. Gate 3 runs escalated (`gate-new-mechanism-implementation`): new
  machine state and a new hash structure.

## Alternatives considered

- **Hash the structs as bytes.** Rejected: padding, host pointers and the
  schedule-dependent fields would enter the hash (fact 4).
- **One flat field sequence.** Rejected: a divergence could not be named, and
  the continuity check (group 0) would be lost.
- **`trk[]` by value, or when it changes.** Rejected: 16.2 µs a line by value
  (fact 3); dirty tracking scans the same bytes. The write tap is exact.
- **A SHA-256 of the medium.** Rejected: a third implementation in the
  machine for an identity a 64-bit FNV-1a gives.
- **A callback from the barriers into the driver** (revision 1's `on_hash`).
  Rejected: it contradicts ADR-0068 D2 ("no callback into the driver"); two
  data fields set between the phases carry the same terms.
- **The field boundary on the row delivery (`on_frame`) or on
  `timing.frame`.** Rejected: the first depends on Denise's row and breaks on
  the deferred schedule, against ADR-0066 D3; the second departs from the
  golden exporter in the `RESET_INSTR`-at-226 case. The record's own predicate is
  ADR-0066 D3's.
- **On the board, only the input port's field steps on FIELD, the presentation,
  pacing and write-through kept on `timing.frame`.** Rejected: it splits the
  board's per-field hook into two triggers for a case no title exercises, and
  the board's presentation then follows neither the golden exporter nor a
  single definition of the field; the disclosure (C-0069-FLD) keeps one
  trigger and states the effect.
- **/KBRST in the new-machine exporter only, the Reference build unchanged.**
  Rejected: the test that compares the two machines across a reset (D10) needs
  the Reference exporter to take /KBRST too; with it in one build only, the
  comparison would measure the exporter, not the machines.
- **Per-serial attribution inside a k-line step.** Rejected for now (D7).
- **A faster word-wide hash for groups 1–7.** Not chosen now: FNV-1a is the
  house hash, the host cost is bounded by D10's threshold, and board images
  attach no line. Group 0 must stay FNV-1a for the continuity; groups 1–7 may
  change hash function in R0522 if the board's cost requires it, without
  touching group 0.

## Consequences

- **Every barrier hash changes; group 0 does not**, and the AMBAR1 chain of
  R0518–R0520 continues through it.
- **The determinism check covers D2 (e)'s state and the publications** on the
  host; the board follows in R0522.
- **Cost**: about +6 % of R0520's host time, bounded at +10 % by Gate 4 with a
  declared fallback. R0522 will hash on a board where R-DN6 has already
  fired, and measures it. Board images attach no line and pay no hash in R0521; they pay the insert-time identity on
  each disk swap (about 2–3 ms on the Pi, inferred from the host's 1.1 ms, to
  be measured at R0522's sitting), one branch per guest disk-write word, and
  one scan and increment per field.
- **The board's field cadence changes in case (a) only.** FIELD drives the
  whole of the board's per-field hook, not only the tick: in case (a)
  `ks_field` does not run for that field (`main.c:2467-2530`), so the board
  skips one field's presentation and pacing (`gov_field_paced`), the input
  port's field-closing steps, the disk change and the write-through, all of
  which run at the next field; the Reference's own board image ran them on
  `timing.frame` (`8aa205e5:guest.c:850-854`). The input steps follow the
  golden exporter there; the presentation, pacing and write-through effect is
  a Platform Output consequence, recorded as **C-0069-FLD**. No title
  exercises case (a).

> **[Amended by ADR-0072 (R0528), RATIFIED by Francesco 2026-10-06.]** **Not restated** (Q7, Form H): the clause stands as ratified here; the board skips with the HAL's FIELD hook. (Form C, not adopted, would have restated it: Alternatives 13, Q6.)
- **/KBRST is exercised in an exporter** for the first time, in both builds (R0520's `test_input_port` T3–T4 exercised it through the port).
  The Frozen Reference's board image took /KBRST in `ks_field`, between steps,
  at the step boundary after the step whose `timing.frame` changed
  (`8aa205e5:src/hal/rpi4/main.c:2261`, `guest.c:850-854`; ADR-0068 fact 5,
  R-DN8), and its live events reached the models before the tick. The
  exporters take /KBRST at the field-closing step boundary after the tick, the
  hook and that boundary's events. The place is the same except in case (a);
  the reset comes last in both.
- `am_machine_t` grows by 16 bytes; the board's size assertion moves.

> **[Amendment by ADR-0070 (R0522), RATIFIED by Francesco 2026-10-04.]** The insert-time identity on the Pi is measured as `[BM]`'s `insert_us` in R0522's sitting (ADR-0070 D4).

## Amends

- **ADR-0063 D1, opening paragraph** ("the merges and hashes applied in line
  order"): a k-line boundary's writes and publications are hashed by its first
  barrier (D7).
- **ADR-0061 D3.1** (the drive's fields): `medium_id` added. **D3.2** (the
  reset mapping): `medium_id` is 0 at init, kept by `am_machine_reset` and by
  the RESET instruction (`am_drive_dresb`), zeroed by eject. **D6** (insert
  and eject): insert computes `medium_id`, eject zeroes it. **D7.1(b)** (every
  field across the three entry points): `medium_id` included.
- **ADR-0063 D2 (e)**, "the inserted medium's identity (its SHA on insert, a
  marker on eject)": a 64-bit FNV-1a with a presence bit (D4). And: the hashed
  state is D1's groups and D2's lists; the
  models' state and the publications reach the hash as the driver's terms
  (D5); `am_drive_t` is hashed without `trk[]` (D3), with the medium's
  presence and identity (D4).
- **ADR-0063 D5**: the hash's structure is D1's chain; the publications are
  folded at the first barrier (D5). D5's ADR-0068 inline note ("deferred to
  R0521"): the board's hash is R0522's.
- **ADR-0066 D1**, the by-name list of bus-side state the resets do not touch:
  `fields_closed` joins it (D6).
- **ADR-0066 D3**: the field boundary of the HAL-side steps is D6's counter on every schedule (the F line and the audio partition stay on `on_frame`); its
  cores clause (`on_frame` from the wrap on cores, the late-row consumer's
  closure) is deferred to *Components on Cores* (R-SK7-CORES).

  > **[Annotated by ADR-0080 (R0541), RATIFIED by Francesco 2026-10-11 ("A-Q2: (a); A-Q1: sì a tutti i gruppi.").]** **Closed** (ADR-0080 D7, Amends row 2): the cores clause (`on_frame` from the wrap on cores, the late-row consumer's closure) is answered by the end-of-field mark in the record and one wait per wrapping step; no consumer changes. R-SK7-CORES closes at R0541's freeze.

- **ADR-0066 D6**: group 0 keeps its order; the hash chains the other groups
  (D1); "AMBAR1's third field and `oracle barriers`' report carry the serial"
  applies to AMBAR2 (D8).
- **ADR-0068 D2** ("with no callback into the driver"): kept; the driver's
  terms are data set between the phases (D5).
- **ADR-0068 D4**, last bullet (the publication record): its format is D5's.
- **ADR-0068 D5**: the watch's FIELD flag keys on `fields_closed` (D6).
- **ADR-0068 D6**: "with two changes" — the loop also takes /KBRST and sets the
  driver's terms; "The Reference build is unchanged" — the parser and the
  /KBRST step change both builds (D9).
- **ADR-0068 D7**: R-SK7 is resolved by D6; R-0068-BOARD moves to R0522.
- **R0517 `specs/line_loop.md` §3** (the subset): the complete list is D1–D5's.
  **§4** ("changes no machine structure"; "the drive tap once per sector"): D3
  adds a per-word track-write tap and D4/D6 add fields. **§7** (the hash's size,
  about 120 bytes): D1's groups.
  **§5** (the stamp, AMBAR1): the record's opening stamp (D6), AMBAR2 (D8).
- **R0520 `specs/hal_boundary.md` §1.5** (FIELD on `timing.frame`):
  `fields_closed` (D6). **§4** ("The Reference build is untouched", the loop's
  description): D9 changes both builds.
- **R0518 `specs/denise_process.md` §5** (the frame hash and rows close "on the first row of a later frame"; "the model ticks on `on_frame`"): superseded by D6 (the tick on the watch in the new build; the F partition on `on_frame`). Its third clause, and ADR-0066 D3's (`0066:104`): "for a title that does [execute a `RESET` instruction], the exporter reproduces the Reference's stamp for that row ... so that ε = 0 holds" — not implemented (`refexport.c`'s `on_line` uses the row's `vpos`), not superseded here, registered as R-0069-STAMP. **§2** (the barrier hash as one sequence): that sequence is group 0 (D1).
- **R0508 `specs/export_format.md`**, "The input script": extended by D9's three
  events and /KBRST.

## Decisions (ratified 2026-10-03)

1. **Ratify D1–D10 with the amendments above.** The choices inside them, each
   with its reason:
      - **(a) The field boundary moves to the bus's own wrap predicate (D6)**, the
     one ADR-0066 D3 already prescribes, so the board's input steps, the
     exporter and both schedules agree with the golden exporter; the cost is
     one counter. One consequence is a Platform Output convention,
     **C-0069-FLD**: in case (a) — a `RESET` instruction ending exactly at a
     field's last clock — the board skips that one field's presentation,
     pacing and disk write-back, which resume at the next field, where the
     Reference's own board image ran them; no title does this.
   - **(b) The Reference build of the exporter changes (D9)**, reversing
     ADR-0068 D6's "The Reference build is unchanged": the new script events
     and /KBRST go into both builds, because the test that compares the two
     machines needs the Reference exporter to take /KBRST too. The guard is
     that the rebuilt Reference exporter reproduces the golden manifests byte
     for byte (D10).
   - **(c) Every barrier hash changes (§36.2's baseline)**: the determinism
     check moves to the complete hash, and group 0 carries the old baseline
     forward byte for byte (D1, D10).
2. **The pre-existing exporter defect R-0069-M2 stays uncorrected in R0521**
   (Manifest §28.3: it changes both exporters' insert path, which is not this
   release's objective). Including it here as a minor correction would need
   your explicit approval; the recommendation is to leave it to its own
   release.

> **[Amendment A2 to ADR-0068 (R0525), RATIFIED by Francesco 2026-10-04.]** The explicit approval was given for R0525, not R0521: Francesco approved folding the fix into R0525 on 2026-10-04 ("ratifico A2"; "4. ok includi correzione"); R0521's own decision stands as ratified.

## Register

- **R-SK10** closed by R0521's freeze. **R-SK7**: its field-boundary clause
  closed by D6; its remainder carried as **R-SK7-CORES** (owner *Components on
  Cores*, trigger: its Gate 0). **R-SK11** closed by D7. **R-SK13** closed: R0521's half by D1–D2, D5 and D8, and R0517's release document's scope item 3 ("an `am_memory` write hook recording address, width, value per store", `R0517_Line_Loop.md:30-32`) and item 4 ("named by field and line", `:39-41`) superseded by declaration (the taps fold bytes, as the code has always done; a difference is named by group, D8).
- **R-0068-GRAMMAR**, **R-0068-EJECT** closed by D9. **R-0068-BOARD**: owner
  R0522 on ratification; its row also records that the board's models must be
  initialised at the same point as the host replay's (the pointing model's
  counters, the keyboard's absolute `now_us`). It also records that the ROM's identity is absent from the board comparison (the board has no manifest line for it).
- **C-0069-FLD** in case (a) the board skips one field's presentation,
  pacing, port field steps, disk change and write-through, which run at the
  next field (D6, Consequences). Owner: *Independent Components* (presentation's release). Trigger: a title that executes case (a).

> **[Amended by ADR-0072 (R0528), RATIFIED by Francesco 2026-10-06.]** **Not restated** by ADR-0072 (Form H, Q7); the row stands as recorded.
- **R-0069-STAMP** ADR-0066 D3's exporter obligation for a title that executes a `RESET` instruction (the Reference's stamp for that row) is not implemented. Owner: the Scanline Skeleton milestone, successor *Independent Components*. Trigger: a title that executes a `RESET` instruction.

> **[Amended by ADR-0072 (R0528), RATIFIED by Francesco 2026-10-06.]** **Implemented** by ADR-0072 D7; the row closes at R0528's freeze if T-STAMP holds on the real code.
- **R-0069-M2** the exporter's `apply_event` loads a new image into `medium2`
  before ejecting (`refexport.c:215-216`): (a) on a second script insert the
  eject's run decode (`am_drive.c:1036`) writes into the freshly loaded bytes,
  and the hash stays correct only because the insert recomputes `medium_id`;
  (b) a short read overwrites the inserted medium's bytes (a failed `fopen` overwrites nothing) and
  returns REFUSED with no eject, insert or decode, a change the hash does not
    see. Both break ADR-0061 D6's exclusive-writer rule. Pre-existing. R0508's `export_format.md:66` ("disk insert … ejects first") can be read as "eject
  before load", which the code does not do. Not corrected in R0521 (§28.3: it changes both exporters'
  insert path). Owner: the Scanline Skeleton milestone, successor *Independent Components*; trigger: a script
  with two inserts.

> **[Amendment A2 to ADR-0068 (R0525), RATIFIED by Francesco 2026-10-04.]** Fixed by R0525 (A2.D7); **closes at R0525's freeze**; the eject-before-load reading is rejected (A2.D7).

- **R-PA1** re-homed at R0521's freeze to *Independent Components*, which
  comes first in the Roadmap, with *Components on Cores* as its successor.
  Trigger, as ADR-0067 states it (`0067:533-535`): "a consumer of samples by
  stamp, which is C-0067-CORES's second option or A-0067-AUDIT's
  closed-records outcome" (A-0067-AUDIT's own trigger is its Paula release's
  Gate 0, state file); checked first at *Independent Components*' Gate 0, this
  ADR's choice.

## Amendment A2 (R0578; RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)", draft 4; the draft is releases/R0578_USB_Two_Players/docs/gate1/adr_0069_a2_draft.txt, placed at Gate 3) - the pointing model's hash folds two new members, and only when they are not at their initial value

Status: RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)", releases/R0578_USB_Two_Players/docs/gate2/risposte.md; the question releases/R0578_USB_Two_Players/docs/gate2/domanda_ratifica.md); placed 2026-12-03 at R0578's Gate 3; IMPLEMENTED on the host at Gate 3; NOT frozen (Gate 5). The text ratified is draft 4, placed from releases/R0578_USB_Two_Players/docs/gate1/adr_0069_a2_draft.txt, unchanged below this status; its paths docs/..., specs/... and tests/... are the release folder's (releases/R0578_USB_Two_Players/); the dated notes of its AMENDS / ANNOTATES rows are applied inline, in the project's form. The draft's own status line read: "PROPOSED, draft 4 (2026-12-03; Gate 2's narrow re-read applied, no change here: docs/gate2/revision4_record.txt), revision 3 after the blind Gate 2 round 2 (PASS WITH CHANGES; docs/gate2/round2_review.txt, answered in docs/gate2/revision3_record.txt) (no change of substance here; the clauses renumbered A2.1-A2.5 in order, R2 NOTE 11); before it draft 2 (docs/gate2/revision2_record.txt). Drafted against ADR-0069 D1-D10 (D5: group 7, the model hash; D10: the coverage check) with A1 (R0570, ADR-0091 D6.3/D7) as on main 5af848a1; letter A2 follows A1. SPEC = specs/usb_two_players.txt rev 4 (TP-5.10, T-HASH). Companion: ADR-0034 A3. Texts only. Model in force: Sonnet 5.5."


### A2 Decision

A2.1 THE FOLD (amends D5 for the pointing model): under AM_CORES_USB_PAD2 am_pointing_model_hash folds, AFTER the existing members, `sw2` and `p2` BY NAME (LH(p->sw2); LH(p->p2);) only `if (p->sw2 != 0u || p->p2 != 0u)`. REASON: the barrier hash of every run in which no second player appears is then bit-identical to R0577's: the H+U board image's [BH]/[BI] compare against the host exporter's
     (board_compare.sh) and the Oracle's runs keep their values with the macro on; a run with a second player folds both members, so the state is covered (D2's completeness: every member hashed). The members at their initial value fold nothing: the encoding is injective on the new state (the pair (0,0) folds nothing, every other pair folds at least two bytes).

A2.2 THE COVERAGE CHECK (D10, tests/check_hash_coverage.sh): the members are named in LH() arguments of am_pointing_model_hash, so the table of exclusions gains no row; the check's parser reads comment-stripped text and the conditional is textual: Gate 3 reads that the script accepts the fold inside the `if` (the AM_EXT_DRIVES precedent in am_drive.h) and amends nothing unless it does not, in which case the amendment is named in the Gate 3 record.

A2.3 WITHOUT THE MACRO the function is R0577's text (the board images byte-identical; the host's macro-off text identical by the R0541 method, SPEC TP-3.5 (e)).

A2.4 T-HASH'S DOMAIN (G2-16): the equality "macro-on hash == macro-off hash" is tested over random streams with SW bit 6 CLEAR, DEV_STATUS never with bits 1 and 3 together, plus the macro-on-only events SW 0x40 (the gap clear, the recovery, the menu's open) emitted where the consumers emit them, with sw2 = 0 and p2 = NONE: that those events leave the hash at R0577's value is a TESTED claim. A stream outside the domain (a bit-6 SW, a 0x0A or 0x0B) legitimately hashes differently, a macro-off model reading it as player 1's.

A2.5 NOT CHANGED: the group order, the FNV-1a 64, the fold of every other model, the exporter's order of calls, the exclusions table.

AMENDS / ANNOTATES (dated notes at Gate 3): ADR-0069 D5's list of the model's members.

QUESTIONS FOR FRANCESCO: none.
