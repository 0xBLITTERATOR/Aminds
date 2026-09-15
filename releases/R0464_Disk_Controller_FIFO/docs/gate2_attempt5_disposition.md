# R0464 — Gate 2 attempt 5 on ADR-0031 Amendment A1: disposition of every finding

**Verdict.** Attempt 5 (`gate2_review_attempt5.md`, blind, Opus) returned
**PASS WITH CONDITIONS** on revision 5: no blocker, four conditions (text and
test plan), five minors. The reviewer's independent event model (over a
billion cases, including re-arms, disarms, direction changes and suspends)
found 0 lost, duplicated or reordered words, 0 underruns and DSKBLK always
after the last store. The reviewer stated that the conditions, applied as
written, need no re-review. **Revision 6** applies all of them; no rule
changes.

**Verified by the session before acceptance:**
- **C-1:** by A1's own rules a re-arm clears `dsk_wstarted`, which the take
  requires, so boundaries present nothing until the new start; the rev 5
  sweep checks lost, duplicated and reordered words only
  (`fifo_rule_sweep_rev5.c:22-25`). ADR-0061's attempt 4 found the same
  (A4-C1).
- **C-2:** the sweep's orders set the counter after the boundary step in two
  of its four orders, so the "boundary at that instant" reading depends on
  the in-tick order.
- **C-4:** `fifo_rule_sweep_rev4.c` runs the serializer at the drive's
  period P.
- **m-5:** `disk.cpp:4511`, `dma_enable = (adkcon & 0x400) ? 0 : 1`.

## Conditions

| id | disposition |
|---|---|
| C-1 | **Applied.** A1.2 item 6 replaces the continuity sentence: `writing` stays 1, but after a write re-arm boundaries usually present nothing until the new start (≈ 94 % of phases); what the drive does is ADR-0061's, and the positions keep their old content. New Register row, owner R0462, trigger "a guest re-arm mid-track losing a sector". Carried into ADR-0061 revision 6 (D5.2, D7.1(d)). |
| C-2 | **Applied.** "The clock is started only by a serializer start that finds it stopped … Arming alone does not start it"; "once started, it continues while a write is active or a word is presented"; "the slot step precedes the boundary step" within `am_chipset_tick`, and the oracle uses that order. |
| C-3 | **Applied.** A1.5 costs every `verify` part: PAL 112 ≈ 28 s; other periods and NTSC ≈ 4 s; lengths 4–7 ≈ 0.6 s; each re-arm scenario ≈ 7.6×10⁴ cases, ≈ 5 s, counted as every seventh value of the rev 5 sweep's own grid; total ≈ 43 s. The state file's figure is corrected. |
| C-4 | **Applied.** A1.3 states that the rev 4 write results at P ≠ 112 model an equal-period serializer and are not evidence for the fixed 112-CCK rule; A1.5 runs writes only at 112 CCK and varies the period for reads. |

## Minor

| id | disposition |
|---|---|
| m-1 | **Applied.** `pending` = `writing`, with the reason (no write word can be queued while `writing` is 0); the output is kept for the drive layer's predicate. |
| m-2 | **Applied.** Item 9 and the bench Register row: with NULL storage an armed write keeps `writing` = 1. |
| m-3 | **Applied.** "`*out_word` is untouched, as ratified". |
| m-4 | **Applied.** R0464's release document, the Gate 0 H-F5 note and ADR-0061's labels now name revision 6 / "A1, item 6", and ADR-0061 D4.2 cites the rev 5 re-arm result. |
| m-5 | **Applied.** WinUAE finishes a length-0 arm at `:4730-4733` whenever WORDSYNC is clear (`:4511`); only with WORDSYNC set does a length-0 write arm return at `:4735-4737`, leaving the state READ (`:4705`). |

## Ratification

A1 revision 6 is ready for Francesco. It is presented together with
ADR-0061's next review result, because the last three ADR-0061 reviews each
raised a point about A1.

## Gate 3 model

**Opus**, per rule 13.
