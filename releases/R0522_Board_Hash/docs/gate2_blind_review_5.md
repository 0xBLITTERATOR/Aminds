# ADR-0070 revision 5 — blind Gate 2, attempt 5

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, its frontmatter default), run blind on 2026-10-04 against the ADR at `dc822d2d`; findings formed before reading attempts 1–4. Recorded verbatim below, followed by the dispositions.

---

**Recommendation: PASS WITH CONDITIONS** (C1–C3), plus eight notes. Nothing blocking. The approval decision is yours, Francesco.

I ran as `gate-architecture-review` on Opus 5.5 at effort `high`, read from `~/.claude/settings.json`. The Machine Timing override does not apply because that phase closed on 2026-08-24, and I observed no fallback. I formed my findings before reading attempts 1–4, and I edited nothing.

## What is genuinely new

- The first barrier hash taken on the board: a line attached in `guest_run_kickstart`, a barriers call after every boundary callback, one fold per field over the UART.
- A change to a ratified HAL unit: ADR-0068's input port gains a record sink, and the sink field is compiled into every image (§6.3, §14.4).
- A transport contract: the `[BH]`, `[BI]`, `[BK]` and `[BM]` lines, a 512 KiB buffer with a 64 KiB reserve, and a wait that happens only in `ks_drain`.
- A replay path: the capture becomes an exporter script, a `src/hal` record unit is linked into `tools/`, and the event cap is lifted in both exporter builds.

`src/machine` is unchanged. A new ADR is required, because the release amends ADR-0068 and ADR-0069, supersedes R0520 spec clauses and changes a HAL interface. ADR-0070 is that ADR.

## Priority order (§7.3) and boundaries

- **Priority order:** scanline determinism is the thing being measured. Performance is protected because the hash lives in a diagnostic image; the bench images pay only one NULL test per model call. Readable text lines are traded against bandwidth, and the trade is declared.
- **§14.2:** respected; see C3 on `watch.fields`.
- **§14.3:** not touched.
- **§14.4 / §6.3:** touched by the sink, declared (Decision (b)).
- **§15.6:** single writers are named (`model_hash` in `main.c`, `pub_*` in the sink, the line owned by `guest.c`).
- **§15.7:** touched in the hash image only; see N4.
- **§16.2 / §16.3:** the sink is an explicit callback, and the kind codes are pinned by a static assertion.

## Does the board hash the same state as the host replay, by construction?

Yes. I checked each step against the code:

- **Initial state:** init, ROM load, attach, reset, insert, then the models.
  - Board: `guest.c:778-788`, then `main.c:1813`, `1916-1934`.
  - Exporter: `refexport.c:343-381`.
- **Order at a boundary:** tick, hook, events, recovery, /KBRST, `model_hash`, barriers.
  - Board: `am_input_port.c:185-260`.
  - Exporter: `refexport.c:407-461`, `497-502`.
- **Nothing on the board writes machine state between the boundary and its barriers.** `gov_field_paced`, the swap refusal and `ks_write_through` only read; the drain and the LED read run after the rebase (`guest.c:957-975`).
- **Barriers depend only on the closed-record FIFO**, not on which call did the stepping (`am_machine.c:1305ff`).
- **Event keys:** the exporter applies an event when its field equals `s->field` and its line ≤ `vpos` (`refexport.c:407`). A strictly increasing sequence of board keys therefore applies each event at the same boundary on both sides.
  - Checking only consecutive pairs is enough: if every consecutive pair increases, the whole sequence does.
  - `[BK]`'s two rules cover the only ways that fails: a rewind (/KBRST at vpos > 0, case (a)), and the two-wrap step (field flag set once per advance, `refexport.c:147/465/484`; `fields_closed` counts every wrap, `am_bus.c:109-112`).
- **D6's script and sufficiency argument is correct.** I traced the damage-at-field-k case too: a dropped `[BI]` line is always caught by a `[BH]` whose index is at or before the field it affects.

## Findings

### C1 — CONDITION: the mouse is in D1's heading but out everywhere else

- D1's heading (`0070:49`) reads "The first comparison: keyboard, mouse, joystick and /KBRST".
- D7.3 (`:153`), Decision (a) (`:231-234`), R-0068-BOARD (`:246`) and R-0070-MOUSE (`:254`) all leave the mouse out.
- Decision (a) cites D1 for the mouse exclusion, but D1's text never mentions the mouse.
- The Active Release Document still states two positions the ADR rejected:
  - position 1, "keyboard, mouse, joystick" (`R0522_Board_Hash.md:76`);
  - position 2, the event key "is the `fields_closed` index (the watch)" (`:80-82`). D5 and the Alternatives keep `s->field`.
- The Release Document ranks above the specifications (§11.1).

**Fix:**
- Retitle D1 "keyboard, joystick and /KBRST; no disk swap, no mouse". Add one sentence: the image records mouse events, but the first sitting does not compare them (D7, R-0070-MOUSE).
- At ratification, annotate positions 1 and 2 as superseded by D5 and D7. ADR-0069's sweep is the precedent ("Gate 0 positions 1, 5 and 8 … updated").

### C2 — CONDITION: "should the reserve itself fill, the capture is declared damaged" has no mechanism

This comes from attempt 4's C1 disposition (`0070:119`).

- Nothing in D4 or D6 says how damage is "declared".
- `<bk_count>` counts the `[BK]` lines "emitted" (`:101`), but it does not say whether that means generated or actually written to the buffer.
- If a `[BK]` could not be written and a later `[BH]` fits, a written-only count matches what the tool sees. The two-wrap or rewind case is then compared, and D6 reports a false FAIL that it classes as a blocking defect.
- The property does in fact hold, by a bound the ADR does not state:
  - `ks_drain` runs every `DRAIN_EVERY` = 32 steps (`guest.c:957`) and leaves the fill at or below capacity − W.
  - The sink stops adding `[BI]` lines at 448 KiB.
  - Between two drains at most 32 boundaries add `[BH]`/`[BK]` lines: at most one `[BK]` and a few `[BH]` lines each, even for a multi-field nasty blit. That is about 16 KB, well under 64 KiB.

**Fix:** state this bound and delete the clause. Or keep the clause and define it:
- `bi_count` and `bk_count` count the lines generated;
- once any line cannot be written, every later `[BH]` carries `<drops>` ≥ 1 (a sticky flag).

### C3 — CONDITION: "the sanctioned channel" is supported by no source

This comes from attempt 4's N1 disposition (`0070:69`).

- The cited `am_machine.h:536-540` says the watch "encapsulates bus.den_serial and bus.fields_closed, which the HAL must not read directly".
- The member that is documented as the copy is at `:555`.
- No ADR or spec sanctions the HAL reading the watch's members. ADR-0068 D5 and R0520 §1.5 expose only the three functions.

**Fix:** cite `:553-556`, and write the sanction as this ADR's own reading of §14.2: `guest.c` may read the copy the header documents, because a FIELD-flag counter would miss a two-wrap step. List it in Decisions under (b), or add a one-line accessor; ADR-0069 D4 set that precedent.

### Notes

- **N1.** D5's "Nothing else in the exporter changes" (`:129`) contradicts D3 (the fold moves into the shared unit) and D6 (`--version`). Write "nothing else in the loop or the event key".
- **N2.** D7.1's check for a boot that writes to the disk is incomplete: the bench image prints no `[BM]`. Both status lines already print `gen=` (`guest.c:1057-1059`), so require `gen=0` in both cost runs, or compare `[BM]` with a pre-sitting `oracle fnv`. This overlaps attempt 3's N2, whose disposition was only partly applied.
- **N3.** Two figures are stale since revision 5 added two columns.
  - With realistic widths, a `[BH]` line is about 88 B, not about 80 B (fact 2): about 4.4–4.5 KB/s with the status line, not 4.1 (D4).
  - A moving mouse then needs about 124 % of the link, not about 120 %.
- **N4.** D4 reads §15.7 as binding "for the machine" (`:123-125`) and discloses input refusals in R-0070-TX. Since this is a reading of a Manifest clause, name it as Decision (f) so you ratify the reading itself. This extends attempt 3's N8.
- **N5.** D9's float/double check covers `src/machine` only. Group 7's publication fold moves to `src/hal/am_input_record.c`, so include that unit in the check (§17.8 applies to the published state).
- **N6.** Gate 4's list of touched guards (`:183`) omits:
  - `check_pointing_integration.sh`, which reads `ks_field`'s body;
  - `tools/check_r0463_line_spelling.sh:244-270`, which counts exact string literals in `main.c` such as `" refused "`, `" id="` and `" us="`. D1's refusal print and `[BM]`'s fields must not spell those.

  Both run in `verify`, so this is only the list's accuracy.
- **N7.** Decision (d)'s "resolving it needs a different script key" is true for rewinds. For the two-wrap case the machine state stays equal: one tick per step on both sides. So the tool could re-key the later `[BI]` lines by the field jump if `[BK]` carried it. This is a cheap remedy for half of R-0070-KV, not a defect.
- **N8.** For the specification:
  - each `[BH]` column's radix and width, and the exact byte span `<check>` covers;
  - the interface through which `guest.c` and `kbd_input.c` append to `main.c`'s buffer (§16.3; carried from attempt 3's N9);
  - whether `[BM]` goes through the buffer.

## Citations checked against the sources

All of these hold:

- **Manifest:** §17.8's three quotations; §15.7; §4.4.
- **ADRs:** ADR-0063 `:150-155`; ADR-0066 `:96`; ADR-0056 `:73-76` and `:443-446` (in D7); ADR-0059 D3 item 2 and A3.2(4) `:1484-1491`; ADR-0057 `:91`.
- **State file:** `PLATFORM_OUTPUT_MILESTONE_STATE.md:70-76`.
- **Code:** `guest.c:785-788`; `am_input_port.h:81`; `am_input_port.c:29`; `uart0.c:189-201` (cited as 190-198); `refexport.c:90-95, 147, 234, 329-330, 333, 463-467, 484`; `am_bus.c:109-114`; `main.c:1823`.
- **Releases:**
  - `export_format.md:54-80`;
  - `gate0_research.md:40`;
  - `gate4_sitting2.md:36`;
  - R0521 rendering R2 (`gate3_implementation_notes.md:35-42`);
  - R0521's T7 (`test_complete_hash.c:24-28`).

The only imprecision is C3's.

## Frozen artifacts, owners, §28.3

- **Frozen artifacts:**
  - R0520's `test_input_port` uses a static port, so the NULL sink is safe. `kbd_input_init` clears the callbacks, so the sink must be installed after it, as the ADR says.
  - No test or spec pins the 4,096 cap or the fold's layout; T7(b) adds that guard.
  - R0520 §2 and §3 are superseded by declaration.
  - Check (3) still passes with the barriers call placed before the rebase (`check_input_boundary.sh:153-171`).
- **Owners and triggers:** all register rows are concrete.
- **§28.3:** one objective. Swaps and R-0069-M2 are correctly left out.

## Prior attempts

Every disposition of attempts 1–4 is applied. Only attempt 4's C1 and N1 dispositions carry residues (C2, C3), both introduced by the dispositions themselves. C1 and N1, N3, N5–N7 are new in this attempt.

## Verdict

**PASS WITH CONDITIONS** — C1 (D1 and the Release Document's positions), C2 (the reserve clause's mechanism or bound) and C3 (the wording of the sanction under §14.2). All three are text changes and need no new round of design. Nothing sends the release back to Gate 0 or Gate 1. This is a recommendation; final approval rests with you, Francesco.

Main files:
- /home/francesco/projects/Aminds/docs/adr/0070-board-hash-against-host-run.md
- /home/francesco/projects/Aminds/releases/R0522_Board_Hash/R0522_Board_Hash.md
- /home/francesco/projects/Aminds/src/hal/rpi4/guest.c
- /home/francesco/projects/Aminds/tools/refexport/refexport.c
- /home/francesco/projects/Aminds/include/aminds/am_machine.h
- /home/francesco/projects/Aminds/tools/check_r0463_line_spelling.sh

---

## Dispositions (applied in revision 6)

New facts checked before writing: `am_machine.h:553-556` (the watch's `fields` member), `guest.c:1057-1059` (`gen=`), `tools/check_r0463_line_spelling.sh:244ff` (exact literals), `DRAIN_EVERY` = 32.

| # | disposition |
|---|---|
| C1 | Accepted: D1 retitled "keyboard, joystick and /KBRST; no disk swap, no mouse", with the sentence on recorded but uncompared mouse events; the release document's positions 1 and 2 annotated as superseded |
| C2 | Accepted: the reserve's bound stated (≈ 16 KB of `[BH]`/`[BK]` between two drains, under 64 KiB) and the undefined clause removed; `bk_count` counts every generated `[BK]`, all written |
| C3 | Accepted: `am_machine.h:553-556` cited; reading the documented copy stated as this ADR's reading of §14.2, listed under Decision (b) |
| N1–N8 | Accepted: D5's wording; `gen=0` required in both cost runs; ≈ 88 B `[BH]`, ≈ 4.5 KB/s, mouse ≈ 124 %; §15.7's reading as Decision (f); the float check covers `am_input_record.c`; `check_pointing_integration.sh` and `check_r0463_line_spelling.sh` in Gate 4's list; the two-wrap re-key remedy noted in R-0070-KV; N8's items to the spec |
