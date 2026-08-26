# R0406 — CIA Implementation

**Status:** FROZEN — **Date:** 2026-08-26 — **New ADR:**
none (implements ADR-0022 rev 2, Accepted subject to
re-ratification; work proceeds under Manifest §6.3's
accepted-subject-to-ratification pattern).

**Gate model:** singleton release; **inherits R0405's two-attempt
Gate 2** (the rule-10 extension recorded in ADR-0022's header, for
Francesco's approval); Gate 0's escalation finding is anticipated by
that ADR (new CPU state `reset_line`; first device model), so **Gate
3 runs on Opus via `gate-new-mechanism-implementation`** per protocol
rule 13. Gates 4-5 ordinary.

## 1. Why it exists

R0405 froze the architecture; this release lands it: the 8520 pair
(chip core already in-repo, standalone-verified 89/89) wired into the
chipset, the memory windows, the machine step's RESET re-route, and
the structural guards — everything §7 of the frozen design document
names, except what ADR-0022 D7 explicitly defers (interrupts,
E-synchronized access timing).

## 2. Scope (binding)

`specs/cia_implementation.md` is the engineering contract. In one
line: promote the chip core into the build; give `am_chipset_t` its
two instances and `am_chipset_tick` its derivations; attach memory to
the chipset and route the two windows per the documented decode;
re-route the RESET instruction through the CIAs; extend the
structural guards; keep `verify` green with only the named casualty
changing.

## 2b. Gate history

Gate 3 ran on Opus via `gate-new-mechanism-implementation` (rule 13;
the release's escalation was anticipated by ADR-0022's header).
Result: green, six rule-14 disclosures (see
`host/validation_report.md`), +206 checks over the measured R0405
baseline (25,522 → 25,728), one named casualty reworked, zero diffs
outside the spec's sites. Gate 4: independent confirmation by the
orchestrating session, plus the three stale-comment corrections. Gate
5: this freeze. Bare-Metal Target Validation is **named, not
performed** — Francesco's alone (see the validation report §5).

## 3. Out of scope (ADR-0022 D7)

INTENA/INTREQ, IPL derivation, `/IRQ` consumption, E-synchronized
access timing (pages stay UNCONDITIONED — the §24.3 debt classified
in the design §8), SDR shifting, and every external pin driver.
