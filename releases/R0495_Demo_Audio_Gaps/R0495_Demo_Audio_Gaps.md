# R0495 — The demo's audio gaps: host reproduction, cause, and the amendment it needs

**OPENED 2026-09-23** under Manifest §28.3, out of register row **R-AUD1**
(Francesco, 2026-09-22 and 2026-09-23: the demo's audio "ha dei buchi che
compromettono la demo, specialmente tra t75s e t95s e tra t150 e t185s"), by
the session's own decision, after the board sitting's Step 2 showed every
delivery counter clean in the first window. Owner: Custom Chipset (an
erratum against a closed milestone's ADR, recorded in the active state file
as R0458's Copper erratum was). **An investigation release: it measures and
proposes; it changes nothing in `src/`.** The fix is the separate release
R0496, opened on ADR-0036 Amendment A2's ratification (2026-09-23).

## Gate 0 — dependency analysis and research

`docs/gate0_research.md` — the record. In one paragraph: the machine's own
samples stand still for 80–320 ms at the demo's row ticks (77 holds in
frames 3500–5000, 42 in 7400–9300); the demo's replayer is a CIA-B one-shot
retrigger (latch 330 ≈ 1,655 CCK) whose channel loop must finish before the
timer; the loop runs inside a full-screen nasty-off blit; under ADR-0036 D7
the 68000 gets one access per 8 CCK against it and the loop takes 2,255 CCK;
node012B defines a memory cycle as one 280 ns colour clock, so D7's "three
consecutive CPU-eligible slots" is twice the source's count. Two host
variants of the literal rule: V1 (even-only release) leaves one hold; V2
(released cycle at either parity) clears both windows with ≈ 12 % margin.
WinUAE 5.0.0 (hypothesis-grade) renders the rule as V2 or more generous.

**New architecture?** No new engine, no new CPU state: a ratified convention
(D7, C-BL2) re-decided on evidence — §6.3 makes that Francesco's, so the
release drafts the amendment and stops there. Gate Model Policy: the
amendment's blind Gate 2 on the named `gate-architecture-review` subagent
(Opus), because it re-decides an arbitration rule of a ratified ADR; the rest
on the main session. *(Model in force this session: Fable; rule 14.)*

## Gate 1 — what this release produces

- `tools/run_audiotap.c` — the host instrument: boots ROM + ADF like R0490's
  `run_chipdep`, attaches an audio sink, writes the Paula output and a
  register-change log for a frame window, and prints HOLD runs (identical
  stereo pairs ≥ `HOLD_MS`) and ZERO runs. Reads the ROM and the ADF in place
  (`<rom> <adf> <END_FRAME> <FROM_FRAME> <out> [HOLD_MS]`); build: every
  `src/machine/*.c` except `am_engine_profile.c`, `-std=c17 -O2 -DNDEBUG
  -I include`. Its `.raw`/`.evt` outputs are content and are not committed.
- `docs/gate0_research.md` and `docs/evidence/` (summaries, tick traces,
  instruction streams without opcodes, blit spans, **and the two experiment
  variants as patches against `a2e57586` — `variant_v1.patch`,
  `variant_v2.patch`**, so the V1/V2 comparison is reproducible).
- **ADR-0036 Amendment A2 (PROPOSED)** in `docs/adr/0036-blitter.md`.

## Gate 2 — blind review of the amendment

`docs/gate2_blind_review.md` — attempts and verdicts, every finding verified
at source before it is applied (DTP-3/4/5/6 discipline carried over).
**Attempt 1 (Opus, blind): FAIL on the supporting text, the core finding
(A2.1, the unit) endorsed** — 5 B / 7 C / 4 M, all verified and applied as
errata to the ratified text, this record and R0496 (the log has the
table). A confirming attempt 2 follows.

## Gates 3–5

Not this release's: Gate 3–5 belong to the fix release (A2.5 names its
bounds and obligations). This release closes when A2 is ratified or
rejected; either way its record stands.

## Ratification

**2026-09-23, Francesco: "Ok ratifico ADR-0036, confermo che su Amiga 500 i
buchi non ci sono e si sente tutto alla perfezione."** A2 ratified; the
demo's clean playback on his A500 admitted as the secondary evidence class
(A2.4). The blind Gate 2 was still running at that moment; its verdict goes
into `docs/gate2_blind_review.md` when it lands and any finding is applied
in the fix release as a rule-14 annotation. **R0495 closes here; the fix is
R0496.**

## What Francesco was asked

1. **Ratify or reject ADR-0036 A2** (D7-A2.1–A2.3, C-BL2), explained in A2.1
   and A2.4.
2. If he can: does he remember this demo's music playing without dropouts
   on his A500 (or trust a real-hardware capture of it)? That admits the
   secondary evidence class to the amendment; the amendment does not depend
   on it.

---

## Gate 5 — FROZEN 2026-09-29 *(block written by R0502 on 2026-09-29, the Frozen Reference disposition sweep; the freeze is dated to its evidence)*

An investigation release, no `src/` change. §32.1 functional: the demo's audio gaps reproduced on the host (commit `a2e57586`, 2026-09-23), the cause located at the blitter's nasty-off release rule, and the amendment drafted; its product, **ADR-0036 Amendment A2, was RATIFIED by Francesco on 2026-09-23** (commit `4b296ab5`, with his confirmation that the demo plays clean on his Amiga 500) and **implemented by R0496**. §32.4: the amendment's blind Gate 2 history lives in this release's `docs/gate2_blind_review.md`, which the ratified text points to and does not reproduce — the clean-ADR rule is met by that pointer, and the move to a second file this document's Gate 5 plan named is not made, one copy being enough. Frozen on this evidence by R0502.
