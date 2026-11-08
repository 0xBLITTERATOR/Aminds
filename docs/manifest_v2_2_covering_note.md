# Manifest v2.2 — covering note

**PROPOSED 2026-11-08 by R0555, revision 2, not ratified.** Until Francesco ratifies it, Manifest v2.1 governs. No Roadmap change is proposed.

## What he asked, and what he decided

- **His request, verbatim, 2026-11-08** (after R0553's sitting): *"2. Volgio che Spooky Town hirasse la 100% sempre"*.
- **His decision on the path, verbatim:** *"R0555: a"*. Path (a) removes the two waits that kept Denise close to the bus process.
- **His sequence:**
  1. a host prototype;
  2. a research sitting;
  3. the Manifest amendment and the ADR for ratification;
  4. no `src/` change before that.
- He said *"ok"* to Gate 1.
- **The blind Gate 2 failed revision 1** (`releases/R0555_Spooky_Real_Time/docs/gate2_review_attempt1.md`). Its B1 showed that revision 1's lazy merge was not deterministic.
- **His decision on the fix, verbatim:** *"R0555, B1: (b)"*. A `CLXDAT` read takes the bits of the lines up to two lines before its own.

## Why — the record

On *Spooky Town* the machine fell below real time in 19 of 70 windows after R0553. In each, core 0 (the bus process) waited for core 1 (Denise) for 16–23 % of the line.
- F7 showed the waiting, not Denise's work, was the cost:
  - at every step boundary the merge waited for her (ADR-0080 D8.3);
  - at every field's end the bus process waited for every line it had closed (ADR-0080 D7.4).
- With both removed (the prototype, F8–F11):
  - core 0 never waited on the board;
  - Denise's lag peaked at 44 lines;
  - *Spooky Town* stayed at `ratio=100` throughout;
  - he heard no crackles, twice.
- On the host, frames and audio stayed exact against the Frozen Reference on the three titles and *Spooky Town*.

## What changes, and what does not

**Changed:**
- **§13.5:** Denise's distance, and the second dependency (the `CLXDAT` read).
- **§17.3:**
  - the opening: the `CLXDAT` read is a synchronisation point;
  - at line start: the merge moves to the read;
  - within the line and what a component may observe: Denise at most the queue's depth behind;
  - at the barrier: the merge at the read, with its bound and its reset filter;
  - no cross-core wait inside a line: one, the read, with its lock;
  - a new bullet: the sinks see the output later, in its order.
- **§17.6:**
  - the `CLXDAT` disclosure: late by up to one line, not "one line and a step";
  - E1's justification: bits enter only in the read;
  - one sentence on the sinks' lag.
- **The revision history** gains the v2.2 entry.

**Unchanged:**
- the bus process;
- Denise's arithmetic and what she composes;
- Erratum E1 and the reset filter;
- scanline determinism (§4.4);
- the Oracle (§17.8) and ε = 0 on the acceptance set;
- the priority orders;
- milestone names and order.

**Not written into the Manifest:** the full-queue wait. It stays as ADR-0079 classified it, "a second synchronisation point, not a barrier", by his decision of 2026-10-11 ("Manifest: (a)"). Revision 1 had written a sentence about it that contradicted that ADR (Gate 2, B5). The sentence is removed.

## The points to weigh

1. **A cross-core wait inside a line.** v2.1 had none, and v2.2 has one: a `CLXDAT` read waits for Denise to have finished the line two before its own, and takes the collision lock.
   - No title in scope reads `CLXDAT`, so it never runs on the acceptance set.
   - The awaited line is closed, and Denise needs nothing from the bus process to finish it, so the wait cannot deadlock.
2. **What a program reads changes, in one narrow case.** A `CLXDAT` read inside a long instruction that has crossed a line's end sees that line's collisions one step earlier than under v2.1. That is closer to the hardware, where `CLXDAT` is immediate. No title reads `CLXDAT`, so the Oracle cannot see it.
3. **Coverage lost.** Under v2.1 the barrier stream compared Denise's collision results between the schedules on every line. Under v2.2 that comparison happens only where a program reads `CLXDAT`, which is nowhere in the acceptance set. ADR-0085 adds a host test that reads `CLXDAT` on every line to replace it.

## What Francesco is asked to ratify

1. **Manifest v2.2** as written (revision 2).
2. **ADR-0085**, on its own question page.

## What was not done

- No `src/` change.
- No Roadmap change.
