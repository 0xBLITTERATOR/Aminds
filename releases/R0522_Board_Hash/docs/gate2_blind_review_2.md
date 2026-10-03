# ADR-0070 revision 2 — blind Gate 2, attempt 2

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, its frontmatter default), run blind on 2026-10-03 against the ADR at `d5a39aba`; findings formed before reading attempt 1. Recorded verbatim below, followed by the dispositions.

---

# ADR-0070 revision 2: blind Gate 2, attempt 2

**Recommendation: FAIL.** There is one blocking finding, and its fix is small. Nine conditions also need to go into revision 3, and three of them change the design: the RAM buffer's bound, the key-rewind marker, and the build-identity check. The design itself holds.

- The board's loop and the exporter's loop meet the same boundaries, in the same order, from the same initial state.
- `[BI]` replays exactly under the exporter's predicate, except where a key rewinds within a field (C4).
- The `[BH]` fold computes the same way on both sides.

Approval is Francesco's.

**Model and effort.** I ran as `gate-architecture-review` on its frontmatter default, Opus (`claude-opus-5-5`). The configured effort is `high` (`~/.claude/settings.json` → `modelSettings`). The Machine Timing override does not apply; that phase closed on 2026-08-24. No fallback was observed. I edited nothing. I formed my findings before reading `gate2_blind_review_1.md`.

## What is genuinely new

1. **A board-side barrier hash.** A line is attached on the board, barriers run after every boundary callback, and the result leaves the board as a fold per field.
2. **A change to a ratified HAL interface** (ADR-0068 D3/D4, §6.3, §14.4). The input port gains a record sink.
3. **A transport contract.** It defines the `[BH]`, `[BI]`, `[BK]` and `[BM]` lines, a RAM buffer, and the policy when the link is full.
4. **A replay path.** The board's capture becomes an exporter script, compared field by field. A shared record unit in `src/hal` is linked into `tools/`, and the exporter's script cap is lifted in both builds.

No machine state is new; `src/machine` is unchanged. An ADR is required, and ADR-0070 is the right place for it.

**Priority order (§7.3 v2.0).**
- Scanline determinism, which stands above the order, is the thing being measured.
- Architectural correctness: sound, except for C1, C2 and C4.
- Performance: protected, because hashing is confined to a diagnostic image.
- Text rather than binary `[BI]` trades bandwidth for readability. That choice puts sustained mouse input beyond the link (C5), and it should be stated as such.

**Boundaries.**
- **§14.2:** respected. `guest.h` accessors carry the key and the terms, and the HAL reads no `am_bus_t` field. Reading `watch.fields` relies on what that member means; a local counter of FIELD flags in `guest.c` would be cleaner (N6).
- **§14.3:** not touched.
- **§14.4 / §6.3:** touched by the sink, which is properly declared.
- **§15.6:** touched. The sink's home file and the RAM buffer's owner are not named (N6).
- **§16.2 / §16.3:** the sink is an explicit callback. One undeclared coupling remains: the RAM buffer's drain interleaving with direct prints (C2).

## Answers to the six questions

**1. Does the board deliver the same hashed state as the host replay at every barrier?** Yes, by construction, at:
- every field-closing boundary, including a k-line step across the wrap;
- /KBRST at `vpos` 0;
- recovery events, refused events and type-ahead overflow;
- power-on: initialisation is complete, since every subsystem's init memsets, and the board has no boundary keyed 0:0;
- the rebase: idempotent on both sides.

They diverge by construction only where a key rewinds within a field:
- /KBRST at `vpos` > 0, which `[BK]` covers;
- **case (a)**, which `[BK]` misses (C4).

On the last compared field: n + 2 covers it, but the tool's E-line count check then contradicts the run length (C7).

**2. Is `[BI]` replayable, and does `[BH]` fold the same way?**
- `[BI]` is exactly replayable wherever keys increase. The grammar covers every kind the bridge and the port's recovery produce, and the bridge emits STATUS 0 or 1 only.
- The `[BH]` partition and fold are a pure function of the barrier stream on both sides.
- `bi_count` and `bi_digest` are **not** well defined per field (C3).

**3. D3: the sink and its buffer.**
- Scope: correct (the three entry points only, at the pop loop and the recovery).
- Forbidden calls: listed. A push should be added (N6).
- RAM buffer: **unbounded, with no policy for a full buffer** (C1).
- Shared unit and `RX_EV_*` equality: sound. The claim that frozen tests pin the fold is false (B1).

**4. D2 / D7.**
- §14.2: fine.
- Bench images: behaviour unchanged; cost unchanged only to within one NULL test per model call (N5).
- Stated cost: at an identical workload, but `ratio` hides cost in any window where the bench image is already at 100 (N4).
- Provenance: the ROM prefix and `medium_id` checks hold. The commit check is not implementable as written (C6).

**5. D5: lifting the script cap in both builds.** Consistent with the golden reproduction (the three goldens have 0 E lines), with R0508's grammar (`export_format.md` states no cap) and with the frozen tests (none depends on the cap). It changes the Reference build's parser again (N8).

**6. Register and amendments.** The frozen-spec supersessions are missing (C8). Two residuals have no owner after the milestone closes, and R-0068-BOARD's closure criterion is underspecified (C9). The citation defects are B1, N1 and N2.

## Findings

### B1 — BLOCKING: "byte for byte the same (R0521's frozen tests pin it)" is carried by no frozen test

ADR lines 108-110; repeated in D9's Gate 4 parenthesis, lines 216-218.

The sources say otherwise:
- **R0521 T6** (`test_exporter_record.c:7-14`) checks only relative facts: two runs differ at one barrier, in group 7 only. A fold with different field widths would pass it.
- **T10** compares E, F and END lines. **T11** is the AMBAR2 round trip.
- **The golden reproduction** runs the Reference build, which has no `rx_pub_fold`. The goldens contain no E lines at all (`grep -c "^E " golden/*/manifest.txt` gives 0, 0, 0).
- **The group-0 projection** excludes group 7.
- The layout exists only as a Gate 3 rendering (`R0521 gate3_implementation_notes.md`, R2), which no test asserts.

The claim was introduced by revision 2's disposition of attempt 1's C2; attempt 1 never made it. This is exactly the recurring defect class (§6.4; Francesco's 2026-09-06 ruling).

**Fix:**
- Delete both parentheses.
- Add a test, T7, in two parts:
  - **(a)** the unit's fold against an independent re-implementation of `refexport.c:271-293` / R2's layout, over every kind, including insert, eject and a refused result;
  - **(b)** before the move, record the sha256 of the AMBAR2 file the frozen R0521 exporter writes for a fixed script covering all eleven kinds, and require byte identity after the move (the precedent is R0520/R0521's recorded sha256).

### C1 — The RAM buffer has no bound and no policy for when it is full

Lines 99-102 and 137-141.

The ADR claims two things at once: "lossless", and "no UART stall, and no wait-hook decode, happens inside the port's boundary". When the sink finds the buffer full, it must either block, which risks a decode inside the boundary (`uart0.c:194-198` → `hal_wait_cb` at `main.c:343-347`), or drop. So one of the two claims fails.

By the ADR's own figures, a moving mouse exceeds the link (C5), so the buffer grows without limit under sustained mouse input. D4's "the drain waits" acts too late: the sink fills the buffer before `ks_drain` runs.

**Fix:**
- State the capacity, and a policy that never blocks inside the port. Recommended: `ks_drain`, which runs outside any boundary, waits while the fill exceeds the capacity minus W, where W is the worst-case appends between two drains: the queue's 4,096 entries, plus the recovery's 128 + 4 per boundary for up to 32 boundaries, plus `[BH]`/`[BK]`.
- The alternative is a sink-side spin on TXFF with the wait hook suppressed.
- Give the buffer its own counter on the status line; `tx_stalls` counts only `putc` stalls.
- Add a check to D9 and a burst case to T3.

### C2 — Lines from the buffer can be split by direct prints

`uart0_puts` writes straight into the TX ring (`uart0.c:185-211`). The hash image prints directly at:
- `guest.c:953` (MACHINE TIME REWOUND);
- `guest.c:964` (LED, after any step);
- `guest.c:987` (status line);
- the disk-swap refusal;
- the write-through and SD prints.

If `ks_drain` moves part of a line into the ring, which is likely when the ring sits near full, a direct print lands in the middle of a `[BI]` or `[BH]` line.

**Fix:** move whole lines only: a line goes into the ring only if it fits whole. Alternatively, route every print in the hash image through the buffer. Add an interleaving case to T6.

### C3 — `bi_count`/`bi_digest` are ambiguous, and `[BH]` itself is unprotected

Lines 119-121.

The events of the boundary that follows a field's last barrier are emitted before that field's `[BH]` line, but they fold into the next partition. "Emitted in that field" can therefore mean two different sets: the lines between two `[BH]` lines, or the lines in the partition. The digested bytes are also unstated: with or without the tag, and with or without the `\r\n` that `uart0_puts` adds.

Separately, a garbled `[BH]` line has no check of its own. It reads as a divergent machine, and D6 classes a FAIL as a blocking defect.

**Fix:**
- Define both values over the `[BI]` lines between the previous `[BH]` line and this one, in capture order (checkable before any replay), over the exact bytes from `[` up to `\r`.
- Add a final column to `[BH]`: a check value over the line's own preceding text.
- Have the tool check that the index is continuous.

### C4 — Keys rewind in case (a) as well as at /KBRST, and `[BK]` misses it

In case (a), the watch reports LINE without FIELD (`am_machine.h:541-546`; `am_bus.c:111-113`). `vpos` wraps to 0 while neither `fields_closed` nor `s->field` advances (R0521 T7, `test_complete_hash.c:449-452`). Keys (F, 0..312) therefore repeat within one field. The post-wrap events then do one of two things:
- they break the script's order and the exporter refuses it (`refexport.c:333`), so the tool errors out; or
- they are applied at the pre-wrap boundary, with an E line that matches their key (`:407`, `:412`), producing a false FAIL.

The ADR also never says who emits `[BK]`.

**Fix:**
- Generalise the marker: `guest.c` emits it at key capture whenever a boundary's key is less than or equal to the previous one's. This covers /KBRST at `vpos` > 0, which surfaces at the first boundary after the reset, case (a), and any future rewind. It needs no hook into the port.
- The tool compares only the `[BH]` lines emitted before the marker, and truncates the script at the marker.
- Widen R-0070-KV, and add a T3 case.

### C5 — The bandwidth figure went stale in revision 2

Fact 2 (line 24) and D4 (line 134) give 2–2.1 KB/s. That figure was computed for revision 1's `[BH]` line. Revision 2 adds the index, `bi_count` and a 16-hex `bi_digest`, giving about 66 B × 50.08 ≈ 3.3 KB/s, or about 3.4 KB/s with the status line. A moving mouse then needs about 114 % of the link, not "about the whole link". The figure went stale through the disposition of attempt 1's C14.

**Fix:** recompute both figures, and size C1's buffer from the corrected ones.

### C6 — "The same build" cannot be checked as written

- The commit in `AMINDS_IMAGE_CONFIG` is fixed at configure time (`src/hal/rpi4/CMakeLists.txt:256-260`). It goes stale after any commit made without re-running cmake, and it carries no dirty flag.
- The exporter records no build commit: `refexport.c:393` prints the free-text `--commit` argument (`refexport_main.c:17`).

**Fix:** generate the commit and a dirty flag at build time for both binaries, and refuse a dirty build. Alternatively, have `board_compare.sh` build the exporter itself from the banner's commit, in a worktree.

### C7 — D6's E-line count contradicts the n + 2 replay

Lines 160-163. The script contains `[BI]` lines beyond field n + 1, but the exporter stops when `s->field` reaches n + 2 (`refexport.c:405`), so "as many E lines as `[BI]` lines" fails spuriously.

**Fix:** the tool writes the script truncated to keys below n + 2 (and at the C4 marker), and checks the E lines against that truncated script.

### C8 — §36.2: frozen spec clauses are changed without a declaration

The ADR changes two clauses of R0520's `specs/hal_boundary.md`:
- **§2** (lines 85-139): the port's struct and its boundary calls.
- **§3** (lines 141-150): the guest loop, where the callbacks are followed directly by the rebase.

ADR-0068 and ADR-0069 superseded frozen clauses by declaration; §Amends here lists only ADRs.

**Fix:** add both clauses to §Amends, superseded by declaration.

### C9 — Register

- **R-0070-KV and R-0070-TX** (lines 280-285) are owned by "the milestone" with no successor, although the milestone closes after this release. Name *Independent Components* as successor, as SWAP and LOC already do.
- **R-0068-BOARD's closure** (line 272) needs a criterion: a PASS over a stated minimum number of fields that includes the play and the /KBRST. If the marker cuts the comparison before the /KBRST, the row does not close on it.
- **Mouse coverage:** the Decisions section (line 268) says mouse is "covered", but the recommended sitting uses no mouse. Either the closure note says mouse was not compared on the board, or the sitting adds a short mouse stretch sized against C1.

### Notes

- **N1.** Fact 5 says "at every boundary … (R0521's frozen T7)". T7 covers 400 fields of one title with no reset (`test_complete_hash.c:24-28`, `:424-435`). Equality across /KBRST holds by derivation: `on_frame` needs the beam at (0,0) (`am_bus.c:1378`), and the reset leaves it at cck 8. Cite that derivation, and have T3 assert it.
- **N2.** In ADR-0063 D5 (`0063:150-155`), "a difference is a blocking defect" governs the host's twin-run check; the board sentence comes after it. State D6's classification as this ADR's decision, reading D5 with §4.4.
- **N3.** A fixed n + 2 fields absorbs only one partition merge (a /KBRST that closes a frame-0 field). Running until n + 1 complete partitions, which attempt 1 suggested, has no such limit.
- **N4.** `ratio` measures cost only where the bench image is below 100 (89–91 during the load, per R-DN6's row). State the window in machine time (`t=`), and read the lead/FIFO counters too. Copy the card's ADF after the cost run: boot can write to the disk.
- **N5.** "Cost unchanged" (lines 81-82): the sink's NULL test is compiled into every image through the common port.
- **N6.** `am_input_port_init` clears the callbacks (`am_input_port.c:29`; `kbd_input.c:95`), so install the sink after `kbd_input_init`. Name the sink's home file and the buffer's single owner. Add "no push" to the sink's forbidden list: a push inside the recovery mutates `down` mid-loop (`am_input_port.c:224-232`).
- **N7.** `model_hash` "last before the barriers call": in `ks_field`, the refusal print and the write-through follow the port's boundary. Say exactly where it is set.
- **N8.** D5 changes the Reference build's parser; ADR-0069's Decision 1(b) made the previous such change a decision for Francesco. List it under Decisions. Each `rx_event_t` carries `path[256]`: about 280 B per event, about 190 MB for a 30-minute session with the mouse moving.
- **N9.** Decisions names one choice. Amending the ratified HAL unit, text rather than binary `[BI]`, and declaring rewinds ambiguous rather than resolving them should each carry their explanation.
- **N10.** State that Gate 3 runs escalated, as ADR-0068 D8 and ADR-0069 D10 did.
- **N11.** A failing barriers call on the board (`am_machine.c:1322-1324`) should take the halt path.

## Overlap with attempt 1, and whether its dispositions were applied

- **B1, B2, C8, C9, C10, C12:** applied correctly. C9's premise checks out: no `float` or `double` appears in `src/machine` outside comments.
- **Applied but defective:**
  - C2 introduced B1's unsupported claim.
  - C14 made C5's figure stale and left C3's ambiguity.
  - C4's marker is too narrow (C4 here).
  - C1 added the buffer without its bound (C1 here).
  - C3 is not reconciled with D6's E-line check (C7).
  - C7 is not implementable as written (C6 here).
  - C13 lists no frozen specs (C8 here).
  - C11 left two owners without a successor (C9 here).
  - B2's restored fact over-cites T7 (N1).
- **New in this attempt:** C2 and C4 (case (a)).

## Gate 2 verdict (recommendation for Francesco's approval)

**FAIL**, on B1 alone. Its fix is mechanical: delete two parentheses and add T7. Apply C1–C9 in the same revision 3; C1, C4 and C6 change what is built.

Files reviewed:
- `/home/francesco/projects/Aminds/docs/adr/0070-board-hash-against-host-run.md`
- `/home/francesco/projects/Aminds/releases/R0522_Board_Hash/R0522_Board_Hash.md`
- `/home/francesco/projects/Aminds/releases/R0522_Board_Hash/docs/gate0_research.md`
- `/home/francesco/projects/Aminds/releases/R0522_Board_Hash/docs/gate2_blind_review_1.md`
- `/home/francesco/projects/Aminds/releases/R0521_Exporter_Record/tests/host/test_exporter_record.c`
- `/home/francesco/projects/Aminds/releases/R0521_Exporter_Record/tests/host/test_complete_hash.c`
- `/home/francesco/projects/Aminds/releases/R0521_Exporter_Record/docs/gate3_implementation_notes.md`
- `/home/francesco/projects/Aminds/releases/R0520_HAL_Models_Barrier/specs/hal_boundary.md`
- `/home/francesco/projects/Aminds/tools/refexport/refexport.c`
- `/home/francesco/projects/Aminds/src/hal/am_input_port.c`
- `/home/francesco/projects/Aminds/src/hal/rpi4/guest.c`
- `/home/francesco/projects/Aminds/src/hal/rpi4/main.c`
- `/home/francesco/projects/Aminds/src/hal/rpi4/uart0.c`
- `/home/francesco/projects/Aminds/src/hal/rpi4/CMakeLists.txt`
- `/home/francesco/projects/Aminds/src/machine/am_bus.c`
- `/home/francesco/projects/Aminds/src/machine/am_machine.c`

---

## Dispositions (applied in revision 3)

New facts checked before writing: `am_input_port.c:29` (init clears callbacks), `kbd_input.c:93-97`, `refexport.c:331-334` (out-of-order script refused), `am_bus.c:1375-1379` (on_frame at (0,0) with units), `refexport.h:38` (`path[256]`).

| # | disposition |
|---|---|
| B1 | Accepted: the unsupported "(R0521's frozen tests pin it)" removed from D3 and D9; T7 added — (a) the fold against an independent re-implementation, (b) the frozen R0521 exporter's AMBAR2 sha256 for an eleven-kind script recorded before the move, byte-identical after |
| C1 | Accepted: a 512 KiB buffer; the sink never blocks; `ks_drain` waits outside any boundary while the fill exceeds capacity − W (W = 256 KiB, bounding 4,096 queue entries + 133 recovery records × 32 boundaries + `[BH]`/`[BK]`); `bh_waits`/`bh_max` counters; check and T3 burst |
| C2 | Accepted: whole lines only, moved into the ring only when they fit whole; T6 interleaving |
| C3 | Accepted: `bi_count`/`bi_digest` over the `[BI]` lines between two `[BH]` lines, exact bytes defined; a `<check>` column; index continuity |
| C4 | Accepted: `[BK]` emitted by `guest.c` whenever a key does not increase (covers /KBRST at vpos > 0 and case (a)); the tool truncates at it; R-0070-KV widened; T3 case |
| C5 | Accepted: bandwidth recomputed (≈ 3.4 KB/s for `[BH]` and status; a moving mouse ≈ 114 % of the link) |
| C6 | Accepted: build identity (commit + dirty) generated at build time for the image and the exporter (`refexport --version`, the manifest unchanged); a dirty build refused |
| C7 | Accepted: the script truncated to keys below n + 2 and at `[BK]`; E lines checked against it |
| C8 | Accepted: R0520 `hal_boundary.md` §2, §3 superseded by declaration |
| C9 | Accepted: successors for KV and TX; R-0068-BOARD's closure criterion (≥ 3,000 fields before any `[BK]`, with keyboard, joystick and one /KBRST); the mouse left out of the sitting and stated |
| N1–N11 | Accepted: fact 5's equality derived and asserted by T3 across /KBRST; the blocking classification as this ADR's reading; replay until n + 1 partitions; the cost window and counters, the ADF copied after the cost runs; the NULL test's cost stated; the sink's home, install point and "no push"; `model_hash` immediately after the port's boundary; the Reference parser change and the event memory in Decisions; each choice explained; Gate 3 escalated; a failing barriers call halts |
