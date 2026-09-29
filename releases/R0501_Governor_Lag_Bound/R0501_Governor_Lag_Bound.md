# R0501 — ABANDONED 2026-09-29

**ABANDONED before any code was written**, on Francesco's refusal of
2026-09-29: *"non ratifico, respingo tutte le ADR e le ultime due
release"*. This release existed only to implement ADR-0052 Amendment A2;
with A2 refused it has no basis.

**Nothing has to be undone.** A2 was the one open amendment against which
no code had ever been written — the ADR said so explicitly — so the
abandonment costs nothing and reverts nothing. The governor behaves today
exactly as it did before this release was opened, which is A2.5's
alternative **(A) Leave it**.

**The identifier R0501 is permanently retired** (Manifest §10.1: release
identifiers are sequential and permanent, never reused, even for an
abandoned release). The next release is R0502.

**What survives, because it is a measurement and not a decision:** the
board reading of 2026-09-24 — the lead accumulating to −1.34 s across the
demo's heavy phase and repaid at `ratio` 118 / 113 — stays in the
register under **R-PERF2**, where it was before A2 was ever drafted.

*(The original release document follows, retained for the record.)*

---

# R0501 — the governor bounds its lag (ADR-0052 Amendment A2) [ABANDONED]

**OPENED 2026-09-24** on Francesco's ratification — *"ratifico DR-0059 A3
e ADR-0052 A2"* — the same evening the board produced A2's clearest
evidence. Placed inside **Historical Validation** with the optimisation
programme; **no Roadmap edit**.

Model in force: Opus 5 (1M context), per Gate Model Policy rule 14.

## Objective

**The governor abandons lost time instead of repaying it** (A2.4 D1).
When the throttle finds itself more than a bounded lag past the
deadline, it re-anchors with `gov_prime()` rather than racing the
following fields to catch up.

## Why, in one measurement

`r0498-bench`, 2026-09-24: across the demo's heavy phase `lead_min_us`
accumulated **+2,010 → −1,343,160** — a **1.34-second** debt — and the
governor repaid it at `ratio` **118** and **113**. Francesco on that
behaviour: ***"a real Amiga never does this."*** A real Amiga cannot run
at 118 % of its own rate; the overshoot is an artefact of an absolute
anchor with nothing bounding recovery.

## The bound, and the one thing the ratification did not settle

A2.4 decision 2 requires the bound to be **named in the amendment, never
invented in code** (§7.2), and A2.6 reserves it to Francesco. **The
amendment names a range, not a number** — one field (19,967 µs) as "the
smallest defensible value", "a small multiple defensible too".

**This release carries ONE FIELD, and not as a preference.** ADR-0059
Amendment A3 decision 4 — **ratified in the same message** — already
makes one field the re-anchor threshold for a storage stop, and
`AM_KS_FIELD_US = 19967u` already exists in `src/hal/rpi4/main.c`.
Using the same threshold for the governor's lag leaves the system **one
named number with one documented reason instead of two**. The constant
is reused, not redefined.

**If Francesco wants a multiple, it is that one constant and the ADR
paragraph — nothing else in this release changes.**

## Scope

- `src/hal/rpi4/main.c` only. **No `src/machine/` change**: this is the
  Platform Output governor's contract, not the machine's. Historical
  fidelity is not on the table.
- The re-anchor is **counted and reaches the status line** (A2.4 D4).
  A governor that discarded time silently would make `ratio=100` mean
  two different things.

## Exclusions

- The machine is not made faster here — A2.5 alternative (B) is not an
  alternative to this, and R-PERF1 and the optimisation programme own
  that question.
- The elastic audio controller is not asked to absorb it (A2.5 (C)):
  its reach is ±2 % against a ±14 % swing, and that would put a display
  problem into an audio instrument.

## Acceptance

1. A field that overruns by more than one field re-anchors instead of
   racing; one that overruns by less is still repaid by the following
   fields, as ADR-0059 A3 decision 4 requires.
2. The re-anchor count appears on the 5-second status line.
3. Host verify green; the boot-image check green.
4. **On the board: no `ratio` above 100 in the demo's recovery**, where
   2026-09-24 read 118 and 113. That is Francesco's, and it is the only
   thing here that needs him.
