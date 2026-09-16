# ADR-0061 — review and ratification history

This file holds what the clean ratified text of ADR-0061 leaves out
(Francesco's standing rule: the ratified ADR carries decisions, alternatives
and consequences; the Gate 2 history lives here).

**Ratified:** Francesco, 2026-09-16, *"Ratifico ADR-0061 rev 8"*, revision 8.

---

## The revisions

| revision | what changed | why |
|---|---|---|
| 1–2 | the medium outside the machine by pointer, the WinUAE track layout, the AHRM drive mechanics, and G5 resolved as a three-word controller FIFO | the release's own Gate 0 |
| 3 | drive state moved out of the chipset; the FIFO split into R0464; the DRESB reset mapping; decode at every write end | Gate 2 attempt 1's five blockers |
| 4 | **the controller clocks its own write serializer** (with R0464's A1 revision 4); `am_drive_t` in `am_machine_t`; the field-by-entry reset table; no read while writing; named chipset entries; the RTF-3 criterion with its fallback | Gate 2 attempt 2's blocker and thirteen conditions |
| 5 | the ADR-0031 anchors fixed; **I-DM5** with both emulator dissents; run continuity at a re-arm; the cyclic decode and the seam; `am_bus_drive_attach` and the sense bits by value; the `check_bus_discipline.sh` lists; C-DM14 | Gate 2 attempt 3's three blockers and eight conditions |
| 6 | the per-case emulator table; the worst-field criterion on the existing field-lead instrument; the re-arm pre-start gap; `wspan_last`; the fallback's constraints; the `$38` sense default | Gate 2 attempt 4's two blockers and four conditions |
| 7 | **Francesco's option (b)**: the RTF-3 mean becomes the only go/no-go and the per-field worst case a registered residual; the contiguity citation corrected; the dissent framed as unanimous on whether a read receives words | Gate 2 attempt 5's two blockers and one condition |
| 8 | the cost criterion's measurement configuration named; four mis-indented bullets, two of which rendered as code; the admission split's framing; five minors | Gate 2 attempt 6, PASS WITH CONDITIONS |

## The Gate 2 attempts

| attempt | verdict | what it found |
|---|---|---|
| 1 | **FAIL** | the FIFO's admission, clear points, length counter and serializer start undefined; drive state in the chipset contradicted reset survival; **the ADR-0031 amendment belonged to its own release → R0464 opened**; two anchors off by a line |
| 2 | **FAIL** | with A1 revision 3 the write serializer was clocked only by a selected, spinning, loaded DF0, so a write armed otherwise never completed |
| 3 | **FAIL** | the WinUAE dissent the session had recorded was false; two ADR-0031 anchors wrong; the "no words from an empty drive" answer unsourced and missing vAmiga's dissent |
| 4 | **FAIL** | I-DM5's emulator dissents misstated case by case; the worst-field criterion named an instrument the Kickstart image refuses |
| 5 | **FAIL**, but *"architecturally ready"* | the field-lead criterion measured a different window and already read −8,535 µs with no drive; the rev5 sweep cited for contiguity it does not check |
| 6 | **PASS WITH CONDITIONS** | no blocker; three conditions and five minors, all text-level; a seventh attempt judged unwarranted |

Every finding is dispositioned in `gate2_attempt{1,…,6}_disposition.md`, and
each review is reproduced verbatim in `gate2_review_attempt{1,…,6}.md`.

## The session's own errors, recorded

- **A false WinUAE dissent** (found by attempts 3 and 4 independently). The
  session stopped reading `disk.cpp` at `:4664` and recorded a stall that the
  next seven lines contradict. It reached two ADRs, an evidence file, two
  dispositions and the state file before the reviews caught it. Corrected
  everywhere, with correction notes rather than rewritten history.
- **Two rounds of defects introduced by repairs** (attempts 4 and 5): an
  emulator characterisation broader than the code, and a criterion naming an
  instrument that could not run it. The pattern is recorded because it is the
  one that recurs — claims written furthest from the code that must satisfy
  them.
- **A misdiagnosed compiler warning** (2026-09-16, during R0463's
  integration): an LTO `-Wstringop-overflow` on the SHA-256 block index was
  read as an index-bound problem and "fixed" by masking. The message says
  *region of size 0*; the mask changed the image and removed nothing, and the
  spec had been given a false explanation. Reverted, and the record rewritten
  truthfully.
- **An ADF extracted into the worktree** (Gate 4): `unadf -r` both lists and
  extracts. The Workbench disk landed in the agent's worktree, untracked, and
  was deleted; the session verified no `.adf` or `.rom` is tracked and no byte
  of it is in any commit. Every later call passes an explicit output
  directory.

## Annotations carried at Gate 5

1. **D4.6's *"inserted before the stage"* cannot be taken literally.**
   `am_machine_disk_insert` refuses an uncomposed machine
   (`am_machine.c:669-671`) and every measured run composes its own machine
   (`guest.c:361`, `:476`), whose power-up posture is no diskette. The insert
   is made at the run's first drain callback instead — still one call, in
   `main.c`, on the caller-owned static medium, between two steps.
2. **H-DM1's second clause is falsified by measurement.** A real Kickstart
   write is 6,815 words against a 6,334-word PAL track — **1.076
   revolutions** — so every real write saturates the run and exercises the
   seam, eight times at Gate 4 with no bad sector. The first clause holds.

## What the decisions cost to establish

Six blind Gate 2 attempts over eight revisions; R0464 split out and ratified
first; an independent MFM vector generator written from the RKRM text alone;
and at Gate 4 an end-to-end proof that does not rely on this project's own
code — the guest wrote a file and Debian's `unadf` read it back.
