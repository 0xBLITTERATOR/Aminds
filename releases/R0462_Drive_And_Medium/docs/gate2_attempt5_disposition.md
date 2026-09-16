# R0462 — Gate 2 attempt 5 on ADR-0061: disposition of every finding

**The verdict.** Attempt 5 (`gate2_review_attempt5.md`, blind, Opus) returned
**FAIL** on revision 6: two blockers, one condition, seven minors. It found
the ADR *"architecturally ready"*, with the defects in how evidence and
measurement are stated. Revision 7 carries the repairs.

**Francesco's decision, 2026-09-16.** A5-B1 offered two forms of the
worst-field criterion. Francesco chose **(b)**: the RTF-3 mean is the only
go/no-go, and the per-field worst case becomes a registered residual, as
ADR-0052 C3 already treats it. No HAL code or ratified instrument changes.

**What the session verified before accepting the findings:**

| finding | verified against |
|---|---|
| A5-B1 | `am_audio_rs_window.c:62-68` (leads recorded only from the 251st field after the prime); `main.c:966-985` (a status print with a mailbox round-trip every 5 s inside the window); **R0454 boot 4 with no drive: `lead_min5_us=-8535`** (`releases/R0454_Audio_DMA_Delivery/tests/target/09-R0454a3b_boot4_ks_d8.log:45`); `0059:221-225` (write-back stops deliberately outside the window); `0052:184-190` |
| A5-B2 | `fifo_rule_sweep_rev5.c:21-25` checks lost, duplicated, reordered, underruns, DSKBLK — no contiguity check; only `fifo_rule_sweep_rev4.c` lists contiguity |
| A5-C1 | vAmiga's empty case gives `$FF` (`FloppyDrive.cpp:799`), so "both would complete it with zero words" was wrong for that case; `0060:362` excludes drive mechanics |
| m-2 | A1's rules allow a disarm followed by an arm within a word period to leave the run open |

## Blocking

| id | disposition |
|---|---|
| **A5-B1** | **Repaired by Francesco's option (b).** D4.6 makes the RTF-3 mean the only criterion and records the per-field worst case as a Register residual (owner Platform Input; trigger: an audio hold or a dropped/repeated field during a disk transfer on R0463's board boot 2). The field-lead reading is still reported beside RTF-3, as information, with the reasons it cannot be a gate stated: the window is [prime, t = 60 s] from the 251st field, it already reads −8,535 µs with no drive because of the 5 s prints, and ADR-0059 D3 places write-back stops outside it. Decision 6 and the Register row follow; Decision 7's "No HAL header changes" stands. |
| **A5-B2** | **Repaired.** D4.2 now says the re-arm runs check stored-once, order and DSKBLK, **not** contiguity, which a re-arm usually breaks (D5.2). |

## Conditions

| id | disposition |
|---|---|
| A5-C1 | **Applied.** D4.3 states that on the operative question (does a read receive words?) the dissent is unanimous in all three cases, that the emulators differ only on content, and that for a deselected DF0 they agree on zero words. It adds this session's reasoning that the difference is confined to non-sync reads (a WORDSYNC read on `$4489` cannot sync on zeros, `$FF` or a repeated byte), and states that rows 2–3 of the table are **consulted and recorded, not admitted** (ADR-0060 S6 excludes drive mechanics). Decision 4's alternatives and cost are corrected. |

## Minor

| id | disposition |
|---|---|
| m-1 | **Applied.** `wspan_last` is in D3.1's field table and D3.2's reset row. |
| m-2 | **Applied.** D5.2 says a disarm ends the run through the same two routes, so a disarm followed by a write armed within about one word period can leave it open. |
| m-3 | **Applied.** The passed-over-positions row is owned by R0462 in both ADRs. |
| m-4 | **Applied.** Decision 2's Cost bullet is indented as a bullet of the decision. |
| m-5 | **Applied.** Alternative M names both routes and rejects both. |
| m-6 | **Applied.** D7.1(b) says ADR-0055 D5's cases are re-derived, with `$28` at cylinder 0 and every changed assertion listed. |
| m-7 | **Applied.** The Status no longer narrates the attempt pairing, and records A1 as ratified. |

## Gate 3 model

**Opus**, for R0462.
