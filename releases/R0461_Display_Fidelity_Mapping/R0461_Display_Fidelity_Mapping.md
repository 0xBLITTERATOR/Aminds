# R0461 — The display fidelity mapping (Platform Output)

**Opened 2026-09-12**, by Francesco's instruction ("procedi con fedeltà
display"), as the first release of the Platform Output milestone.

## Why it exists

The Roadmap named this and deliberately did not decide it
(v1.4, §Platform Output):

> *"Mapping 320×256 PAL onto a modern HDMI output is a **preservation
> decision**, not only a technical one — Manifest §1.5 speaks of
> 'preservation of the original interaction experience.' Integer scaling,
> aspect ratio, scanline treatment and frame pacing are all choices about
> what is being preserved. **Named here, not decided here.** It needs an
> ADR of its own, owned by the first display release."*

Frame pacing was settled since, by ADR-0052's real-time governor.
**Scaling, aspect ratio and scanline treatment are still undecided**, and
what ships today is the raw field: `AM_FB_RPI4_REQ_WIDTH` 912,
`AM_FB_RPI4_REQ_HEIGHT` 313, handed to the VideoCore as the physical size
and stretched by the firmware to whatever the screen is.

**That is not a decision, it is a default** — the same shape as R0460's
layout: something the project ships without having chosen it (§7.2).

## Scope

**IN**
1. Gate 0: what the original presented, what the machine currently emits,
   and what the reference platform can be asked to do.
2. An ADR that decides, for the reference platform: the **visible window**
   that is presented, the **pixel aspect** it is presented at, and the
   **scaling** used to reach the display — with scanline treatment
   answered explicitly, including "none".
3. Whatever implementation that decision requires, and its acceptance.

**OUT**
- Frame pacing (ADR-0052 owns it).
- Anything in `src/machine`. The model's output does not change: this is
  the Platform Output Layer of §21.3's pipeline, downstream of Display
  Representation.
- A configuration menu. The project ships one behaviour, chosen and
  recorded; a switch is not a substitute for a decision.

## The decision is Francesco's

§1.5's target is *"preservation of the original interaction experience"*,
and the Roadmap calls this a preservation decision. Gate 0 puts the
options and their consequences; **the choice among them is his**, and the
ADR records it in his words.

## State

**Gate 0 DONE** (revision 3). **Gate 1 DONE**: ADR-0058 revision 3
PROPOSED; the mapping's rule is in the ADR's D3 rather than a separate
specification, and `specs/README.md` says so. **Gate 2**: attempt 1 FAIL,
attempt 2 FAIL (both documentary, the decision endorsed), attempt 3 (the
verification pass) **PASS WITH CONDITIONS**, all six applied.
**ADR-0058 RATIFIED by Francesco 2026-09-12.** **Gate 3 in progress.**
