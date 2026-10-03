# ADR-0069 — The complete barrier hash and the exporter's record

- **Status:** **PROPOSED** (revision 1, 2026-10-03) — Scanline Skeleton milestone, R0521, decision 7 of R0516's seven. Awaits its blind Gate 2 and Francesco's ratification. **This ADR amends ratified ADR-0063 (D2 (e), D4 (d), D5), ADR-0066 (D6), ADR-0068 (D5, D7) and the finalised specification of R0517 (`line_loop.md` §3, §5) in the clauses §Amends lists.** Implements ADR-0063 D2 (e) and D5 (the barrier hash over the bus process's line-end state and the host-facing halves' publications) on the host.
- **Scope:** the barrier hash (`src/machine/am_machine.c`), the models' field-by-name hashing (`src/machine/am_kbd_model.c`, `am_pointing_model.c`), the drive's track-buffer write tap and the medium's identity (`src/machine/am_drive.c`), the machine's field-delivery counter (`src/machine/am_bus.c`), the exporter's record and script grammar (`tools/refexport/`), `oracle barriers` (`tools/oracle/`). **The board's barrier hash and its comparison with the host run are not here**: they are R0522's (R-0068-BOARD), on this ADR's hash. The Frozen Reference is untouched.

## Context

Ten facts fix this ADR's shape (R0521 Gate 0,
`releases/R0521_Exporter_Record/R0521_Exporter_Record.md`; research
`docs/gate0_research_2.md`, against the code at `6bb0a237`):

1. **The hash covers a subset.** `line_barrier` hashes about 152 bytes per
   line (`am_machine.c:988-1020`): the serial, the reset-only and record
   digests, the accumulated collision mask, the write stream, four timing
   fields, the 68000's registers, six chipset fields and one packed drive
   word. R0517 declared it a subset and R-SK10 assigns its completion here.
2. **What D2 (e) still requires is about 700 bytes of value fields**:
   `am_timing_t`'s `lace`, `lof`, `long_line`; `am_bus_t`'s value fields;
   `am_cpu_t`'s `last_instruction_timing`; about 515 bytes of `am_chipset_t`,
   both CIAs included; about 41 bytes of drive scalars; the memory overlay;
   the keyboard model (about 61 bytes) and the pointing model (about 22);
   the medium's identity; and `am_drive_t.trk[]`, 12,784 bytes.
3. **FNV-1a costs 1.27 ns per byte on the host**: about 0.9 µs per line for
   the fields of fact 2 without `trk`, about 1.4 % of a 64 µs line; `trk` by
   value alone would be 16.2 µs per line, against D2 (e)'s own "no per-line
   memory scan".
4. **D2 (e)'s `den_*` exclusion is misscoped.** Since R0518 it matches
   bus-process state (`den_serial`, `den_last_reset_key`, `den_hpos`), not
   Denise's; R0520 added bookkeeping excluded only by a header comment
   (`den_retain`, `step_close_*`, `am_bus.h:643`). Hashing `am_bus_t` "by
   value" would make the hash differ between the host and deferred
   schedules, and between a driver with a line attached and one without.
5. **The models and the publications are out of the machine's reach.** The
   model instances live in the drivers: the exporter's `rx_state_t`
   (`refexport.c:78-79`), the board's statics behind `am_input_port_t`.
6. **The track buffer has three writers** (`am_drive.c`): the synthesis of a
   track from the medium when the head reaches it (`:160`), the clock-bit
   fixup derived from the data (`:249`), and the guest's write words
   (`:525`). Only the third carries information that is not already a
   function of the medium, the head position and the decoded writes.
7. **No medium identity exists in the machine** (`am_drive_insert` stores a
   pointer, `am_drive.c:1008-1024`); the exporter logs a SHA-256 only.
8. **The field boundary differs between the drivers (R-SK7).** The exporter
   runs its field tick when `on_frame` fires (`refexport.c:338-359`); the bus
   raises `on_frame` only for a row with units, at the beam's (0,0), and only
   if a display sink is attached (`am_bus.c:1344-1357`). The board's watch
   keys on `timing.frame` changing (`am_machine.c:1145-1158`). A row with no
   units at the wrap (a `RESET` instruction at `hpos` 226 in a field's last
   line) separates them. ADR-0063 D1 (5) places the HAL-side steps "at
   exactly that boundary" where the Reference's exporter runs them.
9. **The record is AMBAR1**: an 8-byte magic and 24-byte records in native
   byte order (`refexport.c:147-155`); `oracle barriers` compares bytes and
   names the first differing barrier, never a field (`oracle_main.c:8-23`).
10. **The grammar has eight event kinds** (`refexport.h:21-22`): no keyboard
    reset or STATUS, no pointing DEV_STATUS, and nothing in the exporter
    performs /KBRST. `F:L disk eject` is rejected (`refexport.c:185, 194`;
    R-0068-EJECT).

## Decision

### D1 — The hash is a chain of group hashes, group 0 being today's hash

The barrier hash becomes FNV-1a over the concatenation of **group hashes**,
each FNV-1a over its own fields, in this fixed order:

| group | contents |
|---|---|
| 0 | **exactly today's field sequence** (`am_machine.c:999-1012`, fact 1), unchanged in order and width |
| 1 | `am_timing_t`'s remaining fields; `am_bus_t`'s value fields (D2) |
| 2 | `am_cpu_t`'s remaining field (`last_instruction_timing`) |
| 3 | `am_chipset_t`'s remaining value fields, CIAs excluded (D2) |
| 4 | `cia_a`, then `cia_b`, every field of `am_cia_t` |
| 5 | the drive's remaining scalars, the medium's identity (D4) and the track-write stream (D3) |
| 6 | the memory overlay |
| 7 | the driver's fold (D5): the models' state and the publications |

Group 0's hash is therefore, by construction, R0520's barrier hash. It is the
continuity check of D8: R0521 may change every barrier hash, but group 0 must
stay byte-identical to R0520's hash column. A group with nothing to hash
hashes nothing (its FNV-1a is the offset basis).

### D2 — Every field by name, every exclusion by name

Fields are hashed by name, as today, never as struct bytes: no padding and no
host pointer enters the hash. **ADR-0063 D2 (e)'s exclusion rule is replaced
by an explicit list.** Excluded, with the reason:

- **`am_bus_t`**: `den_n`, `den_open`, `den_pending`, `den_n_pending`,
  `den_defer` (they differ between the host and deferred schedules);
  `den_closed_cap`, `den_closed_head`, `den_closed_tail`,
  `den_closed_overflow`, `den_rows_delivered` (FIFO and delivery
  bookkeeping); `den_retain`, `step_close_first`, `step_close_k`,
  `step_close_any` (attachment and step-local state, ADR-0068 D1);
  `paula_ring_r`, `paula_delivering` (already excepted: ADR-0067 D4 for the ring's read index, its §Amends for the delivering flag);
  `fields_delivered` (D6; it is the driver's boundary, not machine state);
  every pointer.
- **`am_chipset_t`**: `den_rec` (a pointer); `clx_merged` (hashed in group 0 as
  the mask, so not twice); `den_record_overflow` (zero at every successful
  barrier); `den_hpos`, `den_tick_phase` (the bus side's record
  bookkeeping).
- **`am_machine_t`**: `line_attached`, `initialized`, `profile`;
  `am_denise_t` whole (ADR-0066 D6); `am_paula_t` whole (ADR-0067 D4:
  "so do all of `am_paula_t`").
- **`am_drive_t`**: `trk[]` (hashed by its writes, D3), the `medium` pointer
  (replaced by the identity, D4).

**Hashed** in their groups: every other field of `am_timing_t`, `am_bus_t`
(among them `den_serial` and `den_last_reset_key`, which the merge filters on),
`am_cpu_t`, `am_chipset_t`, `am_cia_t`, `am_drive_t` and `am_memory_t`'s
overlay. Gate 1's specification enumerates the names. **A structure check
pins the coverage**: for each of these structs, every member declared in its
header is either in the hash function or in the exclusion list above, so a
field added later cannot be silently left out.

### D3 — The track buffer by its writes

A tap on the guest's write words into `trk[]` (`am_drive.c:525`, fact 6) folds
`(word index, value)` into a **track-write stream**, kept beside the memory
write stream in `am_line_t` and hashed in group 5, then reset, as the memory
stream is. The synthesis and the clock fixup are functions of hashed state
(the medium's identity, the decoded-write stream in group 0, the head and
track scalars in group 5), so they need no tap. A divergence in the track
buffer shows at the barrier of the write that caused it, at the cost of a
fold per written word, which is zero outside disk writes.

### D4 — The medium's identity, computed by the machine at insert

`am_drive_insert` computes a 64-bit FNV-1a over the medium's bytes (901,120
bytes, about 1.1 ms on the host) and stores it in `am_drive_t` (`medium_id`);
`am_drive_eject` sets it to zero, the "no medium" marker. A medium whose
FNV-1a happens to be zero would be indistinguishable from no medium; that
collision is recorded (R-0069-ID). The medium's
later changes reach the hash through the decoded-write stream (group 0). No
SHA-256 implementation enters the machine.

### D5 — The driver's fold: the models and the publications

`am_line_t` gains `uint64_t (*on_hash)(void *ctx, uint64_t h, int first)` and
its context. `line_barrier` calls it for group 7 and uses the value it
returns. With no hook, group 7 is empty.

- **The models' state** is hashed by two new functions in `src/machine`,
  beside the models: `am_kbd_model_hash(const am_kbd_model_t *, uint64_t h)`
  and `am_pointing_model_hash(const am_pointing_model_t *, uint64_t h)`, field
  by field, every field except the host pointer each holds (`cia`,
  `chipset`). The keyboard model's `now_us`, `present_us` and `sync_us` are a
  virtual clock advanced by the field tick's constant, so they are
  deterministic and hashed.
- **The publications** (ADR-0063 D5, ADR-0068 D4) are the input events applied
  at the boundary, in order, by kind and value, folded **at the first barrier
  of the boundary only** (`first`), as the collision mask is.
- **The exporter's hook** folds its two models and a digest of the script
  events it applied since the last first barrier (kind, value, and the
  applied/refused result that its E line prints), then clears the digest.
- R0522's board path will fold the port's models and its popped events with
  the same functions (R-0068-BOARD).

### D6 — The field boundary is the Reference exporter's, for both drivers

The bus counts the fields it delivers: `am_bus_t.fields_delivered` is
incremented in `am_bus_deliver_rows` exactly where `on_frame` is raised (a row
with units, the beam at (0,0)), **whether or not a display sink is attached**.
`am_line_watch_step`'s FIELD flag keys on that counter changing, not on
`timing.frame`. The board's field tick, pointing hook and /KBRST then run at
the boundary where the Reference's exporter runs them (ADR-0063 D1 (5)), in
case (a) of fact 8 too. The exporter keeps keying on `on_frame`, which is the
same event. `timing.frame` keeps its role in the machine (the beam, the
stamps).

- **On the deferred schedule** (test-only), rows are delivered at the wait,
  after the beam has left (0,0), so the counter, like `on_frame`, almost never
  advances there. Recorded as a residual of the instrument (R-0069-DEF);
  ADR-0066 D3's sentence for cores is *Components on Cores*'s.
- `reset_at_226` (`am_bus.c:1173-1177`), written and never read, stays as it
  is (Smallest Correct Change) and is recorded.
- **AMBAR's `(frame, vpos)` is the closed record's opening stamp**
  (`am_machine.c:1019`), as the code has always written it; R0517's
  `line_loop.md` §5, which describes the beam at the boundary, is superseded
  by declaration.

### D7 — A k-line boundary: the fold, ratified (R-SK11)

When one step closes k lines, its write streams and the driver's fold reach
the boundary's first barrier, and barriers 2..k hash the same live scalars
with empty streams and an empty group 7. Attributing each write to its own
line would need a path from the taps to the machine and per-serial
accumulators, for steps that need a nasty blit holding the bus for more than
a line. Two runs of one build still compare equal barrier by barrier, which
is what D5 of ADR-0063 checks; only the attribution inside such a boundary is
coarse.

### D8 — The record: AMBAR2, groups on request

- **AMBAR2** replaces AMBAR1 in the new-machine exporter: an 8-byte magic
  `AMBAR2\0\0`, a 4-byte little-endian version (1) and a 4-byte group count
  (8), then 24-byte records — `u32 frame`, `u16 vpos`, `u16 0`, `u64 serial`,
  `u64 hash` — **little-endian**, written field by field.
- **With `--barrier-groups`**, each record is followed by the eight group
  hashes (64 bytes; 88 bytes a record). It is a diagnostic mode: a full title
  is about 350 MB in it.
- **`oracle barriers`** reads both versions; on a difference between two AMBAR2
  files with groups it names the first group that differs. A new mode,
  `oracle barriers --group0-against-ambar1`, compares group 0 of an AMBAR2
  file with groups against the hash column of an AMBAR1 file, record by
  record, with the frame, vpos and serial columns and the record count.
- The manifest gains, on the existing `disk insert` log line, the medium's
  `medium_id` beside its SHA-256. The F, E, S and END lines are unchanged.

### D9 — The grammar, and /KBRST in the exporter

- **New events** (both exporter builds, same parser): `F[:L] key reset`
  (`am_kbd_post_reset`); `F[:L] key status 0|1` (`am_kbd_post_event` with
  STATUS); `F[:L] pad status N` (`am_pointing_post` with DEV_STATUS, `N` the
  DEV_STATUS argument).
- **/KBRST in the exporter**, at a field-closing boundary, after the boundary's
  events and before its barriers (ADR-0068 D3's order: tick, hook, events,
  reset): if `am_kbd_reset_asserted`, `am_machine_reset`, then
  `am_kbd_model_reset`. The exporter's loop already runs the tick and hook in
  its F block and the events at the next loop top; the reset is taken there,
  when that pass follows a field close. `s->field` stays monotonic while
  `timing.frame` rewinds. ADR-0068 D6 stands: the exporter keeps its own code
  and does not use `am_input_port` (R0520's frozen T8 compares its E lines).
- **The eject defect** (R-0068-EJECT): the 4-token form is accepted only when
  the frame token carries no `:L` part, so `F:L disk eject` reaches the
  3-token form.

### D10 — Structure checks, tests, acceptance

- **Checks**: the coverage check of D2; the hash's group order; `on_hash` called
  once per barrier at group 7; the track-write tap at the guest write site
  only; `fields_delivered` incremented only beside `on_frame`. Mutation-tested.
- **Tests** (`releases/R0521_Exporter_Record/tests/host/`): group 0 equal to
  the R0520 field sequence on a scenario; for each group, a twin machine with
  one field of that group perturbed differs in that group's hash and no
  other; the coverage check's own negative case; the track-write tap (a guest
  disk write changes group 5 at its barrier); the medium identity (same bytes,
  same id; one byte changed, a different id; eject, zero); the models in the
  hash (a key event changes group 7 at its boundary and not before); the
  field counter (a zero-units row at the wrap: no FIELD, as no `on_frame`);
  the grammar (each new event parsed and applied; `F:L disk eject` parsed;
  /KBRST taken at the next field-closing boundary, machine before model);
  AMBAR2 round trip and `oracle barriers` naming the group.
- **Gate 4**: the three titles at ε = 0 against golden, with the Oracle; two
  runs identical under the complete hash; **group 0 of each title's AMBAR2
  byte-identical to R0520's AMBAR1 hash column**, same record count and
  columns (R0520's exporter is kept, `build-r0520-ref/refexport_new_r0520`,
  sha256 `97679bfc…`); R0518's, R0519's and R0520's frozen suites unchanged;
  `verify`; the cost solo against R0520.

## Alternatives considered

- **Hash the structs as bytes.** Rejected: padding and host pointers would
  enter the hash (D2), and the schedule-dependent fields with them (fact 4).
- **One flat field sequence instead of groups.** Rejected: a divergence could
  not be named, and the R0520 continuity check (group 0) would be lost.
- **`trk[]` by value, or only when it changes.** Rejected: 16.2 µs per line by
  value (fact 3); "when it changes" needs a dirty-tracking pass over the same
  bytes. The write tap is exact and costs nothing outside writes.
- **A SHA-256 of the medium.** Rejected: a third implementation in the machine
  for an identity that a 64-bit FNV-1a gives, and the exporter keeps logging
  its SHA-256 for people.
- **Move the models into `am_machine_t`.** Rejected, as in ADR-0068: they are
  the drivers' (bound by them, ADR-0034 D9), and the board's size assertion
  would move for nothing.
- **The field boundary on `timing.frame` for both drivers.** Rejected: it
  departs from where the Reference's exporter runs the steps, which ADR-0063
  D1 (5) makes the rule; the counter costs one increment per field.
- **Per-serial attribution inside a k-line step.** Rejected for now (D7).
- **A faster word-wide hash.** Rejected: FNV-1a is the house hash (ADR-0063
  D5, ADR-0066 D6), its cost here is about 1.4 % of a host line, and the board
  pays nothing until R0522 attaches a line on its own image.

## Consequences

- **Every barrier hash changes**; group 0 does not. The AMBAR1 chain of
  R0518–R0520 continues through group 0.
- **The determinism check covers D2 (e)'s state and the publications** on the
  host. The board's comparison follows in R0522.
- **Cost**: about 0.9 µs per line on the host (about +1.4 %), measured at
  Gate 4. Board images attach no line and pay nothing.
- **The board's field tick moves** in case (a) of fact 8 only, which no title
  exercises, to where the Reference's exporter has always run it.
- **New script events** exercise /KBRST on the host for the first time.

## Amends

- **ADR-0063 D2 (e)**: "the keyboard and pointing models' state ... by value,
  except host pointers, the fields Denise's process owns (`den_*`, ...)": the
  hashed state is D1's groups and D2's lists; the models' state is folded by
  the driver (D5); `am_drive_t` is hashed without `trk[]`, which is hashed by
  its writes (D3); the medium's identity is a 64-bit FNV-1a (D4).
- **ADR-0063 D4 (d) and D5**: the hash's structure is D1's group chain; the
  host-facing halves' publications are folded at the first barrier (D5).
- **ADR-0066 D6**: group 0 keeps its by-name order; the hash then chains the
  other groups (D1).
- **ADR-0068 D5**: the watch's FIELD flag keys on `fields_delivered`, not on
  `timing.frame` (D6). **ADR-0068 D7**: R-SK7's difference is resolved by D6;
  R-0068-BOARD moves to R0522.
- **R0517 `specs/line_loop.md` §3** (the subset's field list): the complete list
  is D1–D5's. **§5** (AMBAR1's stamp as the beam at the boundary): the record's
  opening stamp (D6), and the format is AMBAR2 (D8).

## Decisions for Francesco

1. **Ratify D1–D10 with the amendments above.**

## Register

- **R-SK10** closed by R0521's freeze. **R-SK7** closed by D6. **R-SK11** closed
  by D7 (the fold ratified). **R-SK13**: R0521's half closed by D1–D2 (the list)
  and D8 (groups name a divergence); R0517's "width per store" stays as
  recorded (the taps fold bytes).
- **R-0068-GRAMMAR** and **R-0068-EJECT** closed by D9.
- **R-0069-DEF** the field counter, like `on_frame`, almost never advances on
  the test-only deferred schedule. Owner: *Components on Cores*. Trigger: its
  Gate 0.
- **R-0069-ID** a medium whose 64-bit FNV-1a is zero is indistinguishable from
  "no medium". Owner: the Scanline Skeleton milestone. Trigger: a medium that
  yields it.
- **R-PA1** re-homed to *Independent Components* (Paula's audit), its citation
  corrected (R0517's document names R0521, not R-PA1). Trigger: that
  milestone's Gate 0.
