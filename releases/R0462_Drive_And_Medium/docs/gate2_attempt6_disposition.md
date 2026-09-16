# R0462 — Gate 2 attempt 6 on ADR-0061: disposition of every finding

**The verdict.** Attempt 6 (`gate2_review_attempt6.md`, blind, Opus) returned
**PASS WITH CONDITIONS** on revision 7: no blocker, three conditions, five
minors, all at text level. Every citation new or changed in revision 7 was
found to carry its claim, and nothing contradicted ratified A1 on substance.
The reviewer judged a seventh blind attempt unwarranted, the remaining items
being checkable by reading the diff — the same standard under which A1 was
ratified. **Revision 8** applies all of them.

**What the session verified before accepting the findings:**

| finding | verified against |
|---|---|
| A6-C1 | `src/hal/rpi4/main.c:848` (`#ifndef AMINDS_KICKSTART`, *"its one user, the R-PO +pacing stage, is compiled out of the Kickstart image"*), `:2022-2030` (the RTF-3 stage); `0059:211-212` (the only insert site is `ks_on_start`, in the Kickstart stage) |
| A6-C2 | the four indents measured: `:394` 6, `:407` 10, `:817` 9, `:831` 6, against a content column of 5 — two of them render as indented code blocks |
| m-1 | `:21` still read "(R0464, proposed)" |
| m-2 | `test_disk_sense.c:74` `#define SENSE_DF0 0x0Eu`, with eight comparison sites and the cache assertion at `:420` |
| m-4 | `:258` cited D4.5, which is FLAG; the criterion is D4.6 |
| m-5 | the release document's Status block and its "four things", against `0059:553-563`'s six |

## Conditions

| id | disposition |
|---|---|
| A6-C1 | **Applied.** D4.6 names the measurement configuration: the standard (non-Kickstart) image's R-PO +pacing stage, with a zero-filled static `am_disk_medium_t` inserted before the stage and the drive tick live, no SD card and no R0463; **R0462 Gate 3 adds the static medium and the insert call**, which the Consequences blast radius now lists as a HAL *source* change (Decision 7's "no HAL header changes" is unaffected). The field-lead figure is stated as the Kickstart stage's, read in the same board sitting, not the same run. |
| A6-C2 | **Applied.** The four bullets are re-indented: `:394`, `:817` and `:831` to 3 (siblings of the bullets they belong with) and `:407` to 5 (a continuation paragraph). |
| A6-C3 | **Applied.** The "why I-DM5 is kept" sentence adds that rows 2–3, recorded and not admitted, are used only to show that no emulator reading is safe to import, never to decide behaviour. |

## Minor

| id | disposition |
|---|---|
| m-1 | **Applied.** The Depends-on entry reads "(R0464, revision 6, **ratified 2026-09-16**)". |
| m-2 | **Applied.** D3.6 names `SENSE_DF0` (`test_disk_sense.c:74`, `0x0E` → `0x0A` with a drive at cylinder 0, its comment wrong) and `:420`'s cache assertion beside `:384`. |
| m-3 | **Applied.** D7.1(d) adds a disarm followed by a write armed ≤ 112 CCK later, whose run continues. |
| m-4 | **Applied.** `:258` cites D4.6; the heading reads "Criterion (Gate 4)". |
| m-5 | **Applied.** The release document's Status records revisions 1–8 and the attempt results, and "four things" becomes the six of ADR-0059 D10. |

## Carried to R0464

The reviewer's blast-radius sweep noted that ratified A1's steady-state
paragraphs state contiguity unqualified while its own Register row discloses
the re-arm gaps. R0464's release document now owes its **Gate 5** annotation
ADR-0061's qualifier, so the two documents do not read differently in
isolation.

## Ratification

ADR-0061 revision 8 goes to Francesco, together with the record that A1
(R0464), which it depends on, is already ratified.

## Gate 3 model

**Opus**, per rule 13.
