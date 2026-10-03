# ADR-0069 revision 1 — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, its frontmatter default), run blind on 2026-10-03 against the ADR at `f790cd71`. Recorded verbatim below, followed by the dispositions.

---

# ADR-0069 revision 1: blind Gate 2 Architecture Review, attempt 1

**Recommendation: FAIL.** There is one blocking finding (B1): D6 contradicts ratified text and does not list the clauses it amends. There are also eight conditions. Most of the ADR is sound and should be kept: the group chain with group 0 as the continuity hash (D1), hashing the track buffer by its writes (D3), the k-line fold (D7), and the grammar fix (D9). Fixing B1 is a small design change, but it changes a Decision, so attempt 2 is needed. Final approval is Francesco's.

**Model and effort.** I ran as `gate-architecture-review` on its frontmatter default, Opus (claude-opus-5-5). Effort is `high`, read from `~/.claude/settings.json` `modelSettings`. The Machine Timing override does not apply, because that phase closed on 2026-08-24. No fallback was observed. I edited nothing.

## What is genuinely new

1. A driver-supplied term in the barrier hash, through an `on_hash` callback that runs inside `am_machine_line_barriers`.
2. The machine counts fields itself, and the board's FIELD signal is redefined on that count.
3. The medium's identity becomes machine state.
4. A versioned record format (AMBAR2) with group-level diagnosis.
5. The coverage of the hash becomes an explicit, checked list.

## Answers to questions 1–10

1. **D1 / D8.** Group 0 is R0520's hash by construction: FNV-1a from the offset basis over the same LH sequence (`am_machine.c:1000-1010`). The continuity check is valid for the three titles: they run without a script, so D9's /KBRST is never triggered and D3's stream stays separate from `stream_hash`. The 16-byte AMBAR2 header breaks R0520's frozen T8 (C1). Group-hash byte order needs stating (N5).
2. **D2.** The schedule and driver exclusions are right. The coverage check is incomplete (C4). Nothing that is real machine state is wrongly excluded.
3. **D3 / D4.** Correct. `trk` has exactly three writers: `memset` and the sector synthesis at `:273/160`, the clock fixup at `:249` (called only from `synth_track`), and the guest write at `:525`. Eject, insert and reset only invalidate it (`:1022`, `:1039`, `:651`), and `end_run`'s decode is already tapped. The identity is sound; N1 removes its collision residual.
4. **D5.** The models' state is deterministic: `now_us` advances only in `am_kbd_model_tick` (`am_kbd_model.c:447`, constant 19967) and survives the model reset (`:334-337`). It does not contradict ADR-0068 D6. It does contradict ADR-0068 D2's "no callback into the driver" (C3). D5 and D7 also contradict each other (C2), and the publication digest is underspecified (C5).
5. **D6.** On the host, the counter reproduces where the exporter's tick runs, with or without a display sink. R0520's T7, T12 and T4 keep passing: none of them has a zero-units row at the wrap. The deferred schedule fails it, and the design contradicts ADR-0066 D3 (B1). The amendment of ADR-0068 D5 belongs here (ADR-0068 D7 passes it on), but R0520's `hal_boundary.md` §1.5 must also be superseded (C6).
6. **D7.** It is consistent with ADR-0063 D1 as ADR-0066 D4 and ADR-0068 D2 already read it, and with §4.4: nothing is missed, only the line a write is attributed to is coarser. It must be declared as a reading of ADR-0063 D1 (C6). D7 also contradicts D5 (C2).
7. **D9.** Its placement relative to the SKIPPED-late `continue` is unspecified, and so is which exporter builds it applies to (C7).
8. **Scope.** Splitting R-0068-BOARD off to R0522 is consistent with §28.3: it needs new specifications, tests, instruments and a sitting. Two amendment lines are missing (C6, N9).
9. **Citations.** I checked every file:line, clause and quotation against its source. All carry their claims, with two exceptions. First, D6 misreads ADR-0066 D3 (part of B1). Second, the R-PA1 "correction" is unnecessary (N8). No citation is fabricated.
10. **Missing items.** Amendments are in C6, the sweep in C8, tests in C7 and N7, and cost in C9.

## Findings

### B1 — BLOCKING: D6 contradicts ratified ADR-0066 D3 and ADR-0063 R-SK7 without listing them, and skips the alternative they prescribe

**What the ratified texts say.**
- **ADR-0066 D3** (`0066-denise-process.md:104,108`, ratified): "the bus applies the same predicate on cores, where at the wrap the row may not exist yet". And: "`on_frame` is the **bus process's beam wrap** (ADR-0063 R-SK7 — … ADR-0069, owns it) … the audio partition and the HAL-side models' per-field steps always close on the wrap."
- **ADR-0063 R-SK7** (`0063:221`): ADR-0069's field boundary is "keyed on the bus process's beam wrap, not on Denise's late `on_frame`".

**What D6 does instead.** It puts the counter inside `am_bus_deliver_rows` (`am_bus.c:1344-1357`), so the field boundary depends on Denise's row existing and having units. That is exactly the dependency ADR-0066 D3 rules out. D6 then:
- records the consequence as a new residual (R-0069-DEF);
- leaves `reset_at_226` (`am_bus.c:1173-1177`) dead, although it is the bus-side predicate ADR-0066 D3 describes ("the bus recognises from the record: a `RESET_INSTR` entry at `hpos` 226");
- calls ADR-0066 D3's sentence "for cores" and hands it to *Components on Cores*.

§Amends lists neither ADR-0066 D3 nor ADR-0063 R-SK7, yet the Register "closes" R-SK7. The Alternatives section covers `timing.frame` but not the bus-side predicate.

**Fix (preferred).** Increment the counter in the bus at the wrap clock, in the `hpos == 0` block (`am_bus.c:102-107`) when post-tick `vpos == 0`, unless the closing record ends in a `RESET_INSTR` at `hpos` 226.
- Compute that predicate in `bus_den_close` for every driver, not only in the retained FIFO push.
- On the host this fires at the same clock as `on_frame`. Denise's `units` is 0 only for that record (`am_denise.c:1509-1547`, `:2172`), and the ring holds at most one pending row.
- It is schedule-independent, so R-0069-DEF is withdrawn, and `reset_at_226` is either read or retired.
- Add a Gate 3 instrument: counter equals `on_frame` count over the three titles, plus case (a) on the deferred schedule.

**Fix (otherwise).** Keep D6, but list ADR-0066 D3 and ADR-0063 R-SK7 in §Amends, with this alternative explicitly considered and rejected, as a decision for Francesco.

### C1 — CONDITION: the AMBAR2 header breaks R0520's frozen T8

`test_hal_boundary.c:301` asserts `(nb - 8u) % 24u == 0u` on the new exporter's barrier file. With D8's 16-byte header, `(16 + 24N − 8) % 24 = 8`, so T8 fails. D10 says the frozen suites stay unchanged, and §36.2 forbids editing them. D8 also gives no way to tell 24-byte records from 88-byte ones, because the group count is always 8.

**Fix:** a 32-byte header: the 8-byte magic plus one 24-byte header record (u32 version, u32 group count, u32 record size, u32 flags with groups-present, u64 reserved). This passes T8 and R0517/R0518's `(nb − 8) / 24` range checks (`test_line_loop.c:123`, `test_line_loop_serial.c:135`). `oracle barriers` must refuse a mixed AMBAR1/AMBAR2 pair.

### C2 — CONDITION: D5 and D7 contradict each other on group 7

D5 hashes the models' state at every barrier, through the hook. D7 says barriers 2..k hash "an empty group 7".

**Fix:** D7 should say "group 7 with the models' live state and an empty publication digest", matching D5 and D7's own "the same live scalars".

### C3 — CONDITION: the `on_hash` callback against ADR-0068 D2 and §16.3

ADR-0068 D2 (`0068:175`): "with no callback into the driver, so nothing re-enters the machine from inside a call." D5 adds a computing callback whose result enters the hash, and puts no constraint on what it may do. Research pass 2 (§1) listed a data path ("a digest argument passed to `am_machine_line_barriers`"), but Alternatives does not consider it.

**Fix (preferred):** the driver sets two fields on `am_line_t` before the barriers call. One is the models' hash, used at every barrier; the other is the publication digest, used and cleared at the first barrier. This keeps `am_machine_line_barriers`' signature, so frozen callers are unaffected.

**Fix (otherwise):** keep the hook, add ADR-0068 D2's sentence to §Amends, and state that the hook takes `const` access only and calls neither the machine nor any model function (ADR-0068 D3's list). Pin both with a structure check.

### C4 — CONDITION: the coverage check does not cover what it claims

D2's check names seven structs. It misses:
- `am_machine_t`'s own members: `den_rec[2]`, `den_closed[4096]` (record storage), `reset_digests` / `n_reset_digests` (group 0);
- `am_memory_t`'s `chip`, `rom`, `slow`, its three pointers and `initialized`;
- the nested `am_cia_timer_t` and `am_cpu_instruction_timing_t`;
- the `initialized` fields of `am_cpu_t`, `am_timing_t`, `am_chipset_t`, `am_bus_t` and `am_cia_t`, and `am_timing_t.standard`;
- both model structs, whose hash functions also claim "every field except the pointer".

**Fix:** extend the check to all of these, give each exclusion its reason, and handle arrays and nested members. Name R0518's frozen T5 (`test_denise_process.c:251`: host and deferred schedules give identical barrier hashes) in D10 as the existing check that D2's exclusions are schedule-independent.

### C5 — CONDITION: the publication digest must be deterministic and specified now

"Kind, value" leaves a disk insert's value undefined. If it is the path (the E line prints it, `refexport.c:316`), two identical runs differ by directory; T8 itself uses `mkstemp` names.

**Fix:**
- Record format: (kind, named fields, model return value).
- A disk insert is recorded by its `medium_id` (already in group 5), never its path.
- SKIPPED-late events are excluded.
- Make this the common record for R0522's popped port events, recovery events included (ADR-0068 D4's last bullet), and list that bullet as extended.

### C6 — CONDITION: missing amendments and supersessions

Beyond B1, §Amends must add:
- **ADR-0068 D6**: the loop text "with two changes", and "The Reference build is unchanged". D9 changes both builds, and D5 adds the hook.
- **ADR-0063 D5**'s ADR-0068 inline note: "deferred to R0521" becomes R0522.
- **ADR-0063 D1**, opening paragraph: D7's fold, declared as a reading of "hashes applied in line order".
- **ADR-0068 D2**'s callback sentence (C3).
- **R0520 `specs/hal_boundary.md` §1.5**: FIELD is "timing.frame changed". Supersede it by declaration (§36.2) and update the `am_machine.h:490-510` comment.

### C7 — CONDITION: /KBRST in the exporter is underspecified

A SKIPPED-late `continue` happens precisely on the pass after a field close (an event whose line never came before the wrap). "When that pass follows a field close" is therefore ambiguous.

**Fix:**
- The F block sets a pending flag. The reset check consumes it after the SKIPPED-late loop and immediately before the barriers call (before `am_machine_step` in the Reference build). This keeps ADR-0068 D3's order: tick, hook, every event of the boundary, then reset.
- State that both builds take /KBRST. Otherwise a golden made from a script with `key reset` diverges from the new machine.
- Add a T8-style test: Reference exporter against new exporter on a script with `key reset`, `key status` and `pad status`, including a SKIPPED-late in the same pass. E and F lines must be identical.

### C8 — CONDITION: sweep items not listed

- D4 adds 8 bytes to `am_drive_t`, and D6 probably adds 8 to `am_bus_t`. That moves `_Static_assert(sizeof(am_machine_t) == 1485960u)` (`main.c:201`), its comment, and the figure in `mmu.h`, and requires `verify`'s cross-compile. Alternatives says the board's size assertion "would move for nothing" (it is moving anyway).
- State whether the track-write tap counts in `line->writes`. That counter feeds the exporter's `barriers N writes M` footer (`refexport.c:385`, R0517 §5).

### C9 — CONDITION: the cost figure uses the wrong denominator

0.9 µs is 1.4 % of 64 µs of Amiga time. On the host a line costs about 12.8 µs: *State of the Art* takes 51.0 s for 3,993,600 lines (golden profile, ratio 19.9 %). So the added cost is about +7 % of host time. This matches R0517's measured +2.3 % for about 152 bytes.

The rejection of a faster word-wide hash rests on the 1.4 % figure. R0522's board will use this hash, and R-DN6 has already FIRED (the board is losing real time, at a ratio of 94–96).

**Fix:** restate the cost, and give Gate 4 a threshold. Re-evaluate the rejection with the board in view: group 0 must stay FNV-1a, but groups 1–7 need not.

### Notes

- **N1.** Hash a presence bit (`medium != NULL`) beside `medium_id`. That removes R-0069-ID entirely.
- **N2.** Consequences says the board "pays nothing". In fact the insert-time FNV runs on every `ks_disk_swap`, plus one tap branch and one counter increment. Small, but say so.
- **N3.** The `disk insert … sha256` line goes to the log stream (`refexport.c:217`), not the manifest. `medium_id` exists only in the new-machine build, so it needs `#ifdef RX_NEW_MACHINE`.
- **N4.** For continuity, also project group 0 into an AMBAR1-format stream and compare its sha256 with the recorded values in `releases/R0520_HAL_Models_Barrier/docs/gate4_r0519_ambar_sha256.txt` (R0520's AMBAR1 equals R0519's). `build-r0520-ref/` is gitignored; I verified its sha256 as `97679bfc…`. Name its source commit (`fa06b2b9`, per the release document) in D10.
- **N5.** State that group hashes are concatenated as 8-byte little-endian values, that AMBAR1 is read as native order (little-endian on every project host), and the widths used for model enums and bools.
- **N6.** For R0522, not here: the pointing model's evidence counters (`fields`, `steps`, `dropped`) and the keyboard's absolute `now_us` assume the board's models are initialised at the same point as the host replay's.
- **N7.** `key status` is a no-op in the model (`am_kbd_model.c:371-379`); say so. A pre-existing hazard should also get a register row: `apply_event` loads the new image into `medium2` before ejecting (`refexport.c:215-216`). On a second script insert, `am_drive_eject`'s `end_run` (`am_drive.c:1036`) decodes the outgoing run into the freshly loaded bytes.
- **N8.** R-PA1's citation already carried its claim: R0517's document names R0521 as ADR-0069's release. ADR-0067's own successor rule ("the milestone that adopts a stamp consumer") already covers the re-homing.
- **N9.** The state file moved R-0068-BOARD to R0522 before ratification. Ratified ADR-0068 D7 still says R0521 until ADR-0069 is ratified. The Skeleton milestone cannot close before R0522.

## What attempt 2 must change

B1 is resolved, and C1–C9 are applied. D1, D3, D4, D7's substance, D8's group mode and D9's grammar stand as written.

Files:
- `/home/francesco/projects/Aminds/docs/adr/0069-complete-hash-and-exporter-record.md`
- `/home/francesco/projects/Aminds/docs/adr/0066-denise-process.md`
- `/home/francesco/projects/Aminds/docs/adr/0068-hal-models-at-the-barrier.md`
- `/home/francesco/projects/Aminds/releases/R0520_HAL_Models_Barrier/tests/host/test_hal_boundary.c`
- `/home/francesco/projects/Aminds/releases/R0520_HAL_Models_Barrier/specs/hal_boundary.md`
- `/home/francesco/projects/Aminds/src/machine/am_bus.c`
- `/home/francesco/projects/Aminds/src/hal/rpi4/main.c`
- `/home/francesco/projects/Aminds/tools/refexport/refexport.c`

---

## Dispositions (applied in revision 2)

| # | disposition |
|---|---|
| B1 | **Accepted, preferred fix**: `fields_closed` incremented in the bus's line-close block at the wrap, unless the closing record ends in `RESET_INSTR` at `hpos` 226 (ADR-0066 D3's predicate), computed at every record's close; the watch and the exporter's tick key on it; R-0069-DEF withdrawn; `reset_at_226`'s predicate now used; Gate 3 instrument: count equal to `on_frame` over the three titles and in case (a) on both schedules |
| C1 | Accepted: AMBAR2's 32-byte prefix (magic + one 24-byte header record with version, group count, record size, flags); `oracle barriers` refuses a mixed pair |
| C2 | Accepted: barriers 2..k hash the models' hash and an empty publication digest |
| C3 | Accepted, preferred fix: `model_hash`, `pub_digest`, `pub_count` set on `am_line_t` between the phases; no callback (ADR-0068 D2 kept) |
| C4 | Accepted: the coverage check extended to `am_machine_t`'s members, `am_memory_t`, nested timers and timing, `initialized`, `standard`, both models; R0518's T5 named |
| C5 | Accepted: the publication record specified (kind, named fields, return value; insert by `medium_id`; SKIPPED-late excluded), common with R0522 |
| C6 | Accepted: ADR-0068 D6, D2, D4; ADR-0063 D5's note and D1's opening; R0520 `hal_boundary.md` §1.5 added |
| C7 | Accepted: the field-close flag consumed after the events block and its SKIPPED-late loop, before the barriers (or the next step); both builds; a Reference-vs-new test with a SKIPPED-late in the same pass |
| C8 | Accepted: the size assertion and `mmu.h` in the sweep; the track-write tap not counted in `line->writes` |
| C9 | Accepted: cost restated (+7 % host), Gate 4 threshold +10 %; groups 1–7 may change hash in R0522, group 0 stays FNV-1a |
| N1–N9 | Accepted: the presence bit (R-0069-ID withdrawn); the board's small costs stated; the log line under `RX_NEW_MACHINE`; continuity by projecting group 0 to AMBAR1 and comparing with the recorded sha256; byte order and widths stated; N6 noted for R0522; `key status` a no-op; R-0069-M2 registered; the R-PA1 "correction" withdrawn; R-0068-BOARD's move is "on ratification" |
