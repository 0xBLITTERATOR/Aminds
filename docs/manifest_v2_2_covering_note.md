# Manifest v2.2 — covering note

**PROPOSED 2026-11-08 by R0555 (Gate 1), not ratified.** Until Francesco ratifies it, Manifest v2.1 governs. No Roadmap change is proposed: v2.1's Roadmap stands.

## What he asked, and what he decided

- **His request, verbatim, 2026-11-08** (after R0553's sitting): *"2. Volgio che Spooky Town hirasse la 100% sempre"*.
- **His decision on the path, verbatim:** *"R0555: a"*. Path (a) removes both waits that kept Denise close to the bus process, the per-line merge wait and the field-end wait.
- **His sequence:**
  1. a host prototype for exactness;
  2. a research sitting;
  3. then the Manifest amendment and the ADR to him for ratification;
  4. no `src/` change before that.
- The prototype and the sittings are done (`docs/research/r0555_spooky_rt/gate0_findings.md`, F7–F13). He said "ok" to Gate 1.

## Why — the record, in one paragraph

On *Spooky Town* the machine fell below real time in 19 of 70 windows after R0553. In each of them core 0 (the bus process) waited for core 1 (Denise): `W_P` was 16–23 % of the line (R0553's K reading). F7 showed that the waiting, not Denise's work, was the cost:
- at every step boundary the merge waited for her to finish line S+k−2 (ADR-0080 D8.3);
- at every field's end the bus process waited for every line it had closed (ADR-0080 D7.4);
- so the two cores could never overlap more than a line or two, and each paid the other's slow lines.

With both waits removed (the prototype, F8–F11):
- the two cores form a pipeline over the record queue;
- core 0 never waited on the board's whole run (`W_P` = 0);
- Denise's lag peaked at 44 lines, against the queue's 256;
- *Spooky Town* stayed at `ratio=100` in every window, and he heard no crackles, twice.

Exactness held on the host:
- frames and audio equal to the Frozen Reference on *State of the Art*, *Capricorn One*, *Workbench 1.3* and *Spooky Town*;
- the serial and the cores schedules equal to each other.

## What changes, and what does not

**Changed:**
- **§13.5**, the processes paragraph: Denise's distance behind the bus process, and the one in-line wait named.
- **§17.3:**
  - *within the line* and *what a component may observe*: Denise is at least one line and at most the record queue's depth behind;
  - *at the barrier*: the collision merge is lazy;
  - *no cross-core wait inside a line*: one exception, the `CLXDAT` read; the two barrier-time waits of v2.1's cores schedule are removed;
  - a new bullet: the sinks see the output later, in its order.
- **§17.6:** one sentence. The sinks' lag changes no row and no sample. The `CLXDAT` disclosure is unchanged read by read.
- **The revision history** gains the v2.2 entry.

**Unchanged:**
- the bus process and its cycle-identity with the Reference;
- Denise's arithmetic, and what she composes;
- **what every `CLXDAT` read returns** (v2.1's value, late by up to one line and a step as §17.6 discloses), and Erratum E1;
- the reset filter;
- scanline determinism (§4.4): the state is still a pure function of the previous barrier's, on every schedule;
- the Oracle (§17.8) and ε = 0;
- the acceptance set;
- the priority orders;
- milestone names and order.

## The one point to weigh

**v2.1 said "no cross-core wait inside a line", and v2.2 adds one: a `CLXDAT` read waits for Denise.**
- **Why it is needed.** Without the per-line wait, Denise can be many lines behind when the 68000 reads `CLXDAT`. The read must return the bits v2.1's machine would have merged by then. So it must wait until Denise has finished those lines.
- **Why it is acceptable:**
  - no title in scope reads `CLXDAT` (R0516's counts on the acceptance set; R0555 F1 on *Spooky Town*), so on the acceptance set the wait never runs;
  - the wait is on a closed line, which Denise finishes without anything from the bus process, so it cannot deadlock; ADR-0085 carries the proof's obligations.
- **The alternative, not chosen:** keep the per-line wait and remove only the field-end wait. F6 measured that variant on the board: the lazy merge alone moved the wait to the field end and gained nothing.

## What Francesco is asked to ratify

1. **Manifest v2.2 as written**: the sections listed above, with the revision entry.
2. **ADR-0085**, which implements it and amends the ADRs it touches. It is ratified separately, on its own question page.

## What was not done

- No `src/` change. The prototype is scratch (`docs/research/r0555_spooky_rt/evidence/nowrap_prototype.patch`).
- No Roadmap change.
