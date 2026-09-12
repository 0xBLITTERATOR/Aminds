# R0461 — The display fidelity mapping (Platform Output)

**Opened 2026-09-12**, by Francesco's instruction ("procedi con fedeltà
display"), as the first release of the Platform Output milestone.
**FROZEN 2026-09-12**, the same day, having been designed, reviewed
three times blind, ratified, implemented, host-checked and validated on
the board inside one sitting.

## Status at freeze

| gate | outcome |
|---|---|
| 0 — research | revision 3. Two-family sweep; the AHRM's border sentence and Commodore's published 44/44 are the load-bearing sources, committed under `docs/sources/` |
| 1 — specification | ADR-0058, three revisions |
| 2 — review | three blind Opus passes: FAIL, FAIL (both documentary, the decision endorsed), PASS WITH CONDITIONS. All applied. `docs/adr_history.md` |
| ratification | Francesco, 2026-09-12, "ratifico" |
| 3 — implementation | the window authored once on the machine side, the 640 × 512 request derived from it, the crop in the shipped sink and in both replica sinks; `test_display_window` (13 checks) and `check_display_window_spelling.sh` (mutation-tested) in `verify`; `verify` 29,012 PASS / 0 FAIL |
| 4 — acceptance | **PASS** on boot 3, every pre-declared item met. `docs/gate4_result.md` |
| 5 — freeze | this section; the ADR cleaned and its history moved |

**What shipped:** the platform presents the standard PAL display window
and nothing else — 640 × 512, horizontal 1 : 1, vertical ×2, square
lores pixels, no border, no scanline simulation, nothing resampled
inside the window.

**What it left open, each with an owner and a trigger in
`PLATFORM_OUTPUT_MILESTONE_STATE.md`:** presenting a border (D6.2), the
physical pixel aspect ≈ 1.040 (D2), the firmware scaler's own filtering
(D6.6), the replica-sink coupling, and the interlace field-to-rows
hand-off, whose owner this release moved from the closed Historical Boot
milestone to Platform Output.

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
