# R0441 — Gate 2 Architecture Review (ADR-0049, 16-bpp RGB565 framebuffer)

- **Model:** Opus (Opus 4.8). Gate Model Policy: rule-13 escalation to
  Opus for an amendment to a ratified display ADR with a bring-up VERIFY
  (as R0436/R0440/ADR-0047/ADR-0048). The Machine Timing design-phase
  Fable override does NOT apply — that milestone is closed history; the
  active milestone is Custom Chipset (CLAUDE.md item 1). No model
  substitution to record.
- **Date:** 2026-09-07.
- **Review kind:** BLIND — attempt 1. The Platform Output owner's review.
  Worked from the files, re-deriving every claim rather than accepting it.
- **Scope reviewed:** ADR-0049 D1–D8; the R0441 Release Document and its
  Gate 0 record (F-16-1…F-16-5); the authority it amends/respects
  (ADR-0044 D3/D4/D5, ADR-0047 D3/D4/D5, ADR-0048, ADR-0008, ADR-0016
  C10); the stored ground truth (R0440
  `docs/sources/firmware_mailbox_property_interface.md`); the code as it
  stands (`am_fb_rpi4.c/.h`, `am_display_sink.h`, `test_display_sink.c`,
  `main.c`, `busy.c`); and the measured numbers (`findings.md`,
  `lever_comparison.md`).

---

## VERDICT: PASS WITH CONDITIONS

The architecture is sound. The mapping is provably lossless, the model is
untouched by construction, the amendment discipline follows the
ADR-0047/0048 precedent exactly, the alternatives are honest, and every
mailbox citation carries in the stored source (no §6.4 issue found —
important, because a fabricated citation would be BLOCKING wherever
found). No blocking (B) findings.

Three conditions must be applied to the ADR text (or explicitly answered
at Gate 3) before ratification, plus minor cleanups. All are
specification precision, not design faults.

---

## Conditions (must be resolved before Gate 2 is recommended forward)

### C-1 — D1 ("replaces") and D2 (fall back to 32-bpp) are in tension; the ADR must decide the fallback keeps the 32-bpp draw path

D1 says `expand_12_to_rgb565` **replaces** `expand_12_to_xrgb8888` in the
draw path. D2 item 1 says that if the firmware does not grant depth 16 the
sink **falls back to 32-bit XRGB8888 (the shipped behaviour today)**. Taken
literally, "replaces" removes the very path the fallback needs. A sound
implementation cannot simply swap the function: it must retain BOTH
expansions AND both pixel-store widths (2-byte vs 4-byte) and select at
draw time on the *granted* depth (`fb->depth == 16 ? rgb565 : xrgb8888`),
because `fb_on_line` today writes a `uint32_t` at stride `x*4` (am_fb_rpi4.c
lines 368–372) and RGB565 needs a `uint16_t` at stride `x*2`. The ADR
should state the fallback is a full 32-bpp draw path selected on granted
depth, not a function replacement — otherwise the "records it and falls
back" clause is not actually implementable as written.

### C-2 — `fb->depth` must be genuinely READ BACK, not echoed from the request constant

D2 item 1 and D3 both rest on the sink knowing the *granted* depth:
"read back the granted depth and, if it is not 16, falls back", and
"future consumers read the format from the granted geometry (the
depth/pitch fields of `am_fb_rpi4_t`), never a hardcode — so the format
contract is a struct fact, not a scattered constant." But as the code
stands, `fb->depth = AM_FB_RPI4_REQ_DEPTH` (am_fb_rpi4.c line 307) — it
echoes the REQUEST constant; only `fb->pitch` is genuinely read back
(line 302). `put_config_tags` writes `TAG_SET_DEPTH` but records no
response index, so there is no granted-depth word to branch on. For D2's
fallback and D3's "struct fact" claim to be TRUE rather than aspirational,
Gate 3 must capture the Set-depth response word and populate `fb->depth`
from it (as base/pitch are captured), then branch the draw path and the
fallback on that value. Until then the depth field is a request echo and
the fallback has nothing to test. This is squarely within D8's bounds
("the depth/pitch/byte-order VERIFY diagnostics; the fall-back-to-32bpp
path") — it needs stating as a decision, not left to the implementer.

### C-3 — D4's acceptance arithmetic mislabels the reference figure; state the threshold's physical basis

D4 records Francesco's terms as `none = 125` and `+fb32+audio = 117`,
then glosses "≥ 120 requires 16-bpp to recover **at least half** of the
32-bpp fb erosion." Two precision problems:

1. **The reference figure.** The measured *efficient-fill* display+audio
   is **116**, not 117 (`findings.md` re-measure and reproduction:
   `+fbeff+audio = 116`; `lever_comparison.md`: +display+audio direct
   = 1.16×). **117 is the efficient display-ONLY figure** (`+fbeff = 117`).
   The ADR's own footnote ("the measured +fb+audio direct was 116-117")
   discloses this, so it is honest and non-misleading — it does not hide
   the 116 — but the headline label "+fb32+audio = 117" attaches the
   display-only number to the display+audio slot.

2. **"At least half" is arithmetically loose.** Recovery to 120 from a
   116 baseline recovers 4 of the 9-unit combined erosion (≈44%); from
   117 it recovers 3 of 8 (37.5%) — neither is "at least half" of the
   *combined* erosion. The threshold **is** correct, but its true basis
   is the DISPLAY store cost alone: efficient display cost = 125→117 = 8;
   16-bpp is expected to halve the store bandwidth → 4; audio (~1)
   unchanged → `+fb16+audio ≈ 125 − 4 − 1 = 120`. State it that way:
   "≥ 120 ⇔ 16-bpp at least halves the 32-bpp display store cost, audio
   unchanged." The value 120 stands; only the wording and the 117/116
   label need correcting so a pre-declared acceptance Francesco owns is
   exact (measurement-discipline).

---

## Minor findings

- **m-1 — Store width/stride change is implied, not stated.** The 16-bpp
  draw writes 2 bytes/pixel at stride `x*2` (vs the current `uint32_t`
  at `x*4`). D1/D8 imply it; spelling it avoids the classic bug of
  changing the expansion but not the store width. Implementation note.
- **m-2 — D5's middle band is under-specified.** D5 names ≥1.25× (close),
  1.24–1.25× (Francesco's margin) and ~1.20× (Q-DN-COST opens), but not
  the (1.20, 1.24) interval. Intent is clear from ADR-0047 D4/D5 ("below
  the line, not at the line → Q-DN-COST"), and the D4 ship gate (≥1.20×)
  plus "below the margin band → Q-DN-COST opens" is coherent — a result
  in [1.20, 1.24) ships AND opens Q-DN-COST. Reword D5 as "below the
  1.24× margin band" rather than the point value "~1.20×" for
  completeness.
- **m-3 — "an even spread" (D1/F-16-3) is slightly loose.** Bit
  replication is monotonic and injective but not perfectly even: the 4→5
  values are {0,2,…,14,17,19,…,31} — a step of 3 at the midpoint, 2
  elsewhere. The property that matters (injective, 0x0→0, 0xF→max) holds;
  "even spread" overclaims marginally. Cosmetic.
- **m-4 — D6 is a parallel research charge, not R0441 scope.** The
  representative busy guest (BPL1MOD −40 / per-frame BPL1PT reload) and
  its golden are correctly NOT in D8's change bounds and correctly NOT
  gating R0441's Gate 3. Recording the CHARGE here mirrors ADR-0047 D3
  charging the display release; the guest's authoring should carry its
  own research record. No defect — noted so the boundary stays clean.
- **m-5 — main.c's R-PO stage prints "≥125 CLOSES / <125 opens E1"
  today** (lines 997, 1025). For R0441 it must print BOTH thresholds:
  D4's ship gate (`+fb16+audio ≥ 120`) and D5's RTF-3 rule (≥1.25×).
  Within D8's bounds; flagged so the two thresholds are not conflated in
  the stage text.

---

## What I verified and found correct

- **A — The mapping (D1) is correct RGB565 and provably lossless.**
  Re-derived: `r5=(r4<<1)|(r4>>3)` gives top-4-bits = r4, low bit = r4's
  MSB → 0x0→0, 0xF→31, the 16 outputs {0,2,4,6,8,10,12,14,17,19,21,23,
  25,27,29,31} all distinct (injective). `g6=(g4<<2)|(g4>>2)` → 0x0→0,
  0xF→63, top-4 = g4 → injective. `(r5<<11)|(g6<<5)|b5` places R in
  15:11, G in 10:5, B in 4:0 with no field overlap. Each channel
  injective + disjoint bit fields ⇒ the composite is injective over all
  4096 OCS colours → 4096 distinct RGB565 values, none merged. The
  "lossless for OCS" claim (F-16-2) is airtight; the "panel shows no more
  than OCS anyway" observation is sound. No off-by-one, no channel
  collision. Byte totals check: 912×313×4 = 1,141,824 → ×2 = 570,912,
  exactly halved; pitch 912×2 = 1,824.
- **B — Depth/VERIFY (D2) matches the source's "must be checked"
  discipline.** Set-depth 0x00048005 (source line 833) "may be the
  previous depth or 0 for unsupported" (line 843); request-16 +
  read-back + fall-back is exactly that wording honoured. The pitch
  reasoning is right: the draw uses the granted pitch (already true —
  am_fb_rpi4.c line 302/368) and the flush is over `height × pitch` at a
  64-byte stride (lines 415–420), so a 16-aligned-not-64-aligned pitch is
  harmless for the direct draw; the DMA path that would have cared is not
  shipped (ADR-0048, not shipped). The byte/bit-order question (RGB565 vs
  BGR565, R in 15:11 vs 4:0) is correctly deferred to the eight-band
  board capture with a one-line `#define` swap — the exact posture R0436
  took at 32-bpp, where the firmware laid R in the low byte despite a
  pixel-order-RGB request (am_fb_rpi4.c lines 330–339). No hardware fact
  is asserted that should be a VERIFY, and nothing genuinely
  board-decided is asserted as fact.
- **C — Boundary/format contract (D3).** `am_display_sink.h` is a pure
  12-bit-line type header, untouched — confirmed. `test_display_sink.c`
  does not include `am_fb_rpi4.h`; it byte-checks the LINES reaching the
  sink against `am_chipset_display_line` (lines 235–248), i.e. the
  boundary, not the board pixel format — so ADR-0049's "unchanged" claim
  is correct, and it matches ADR-0044 D5's mock description. A host test
  of `expand_12_to_rgb565` (four samples + per-channel injectivity) is
  the right and sufficient MODEL-side format proof (R0440 precedent); the
  byte/bit order remains the board's, correctly. (The "struct fact" half
  of D3 is real only once C-2 is applied.)
- **D — Pre-declared rule (D4/D5).** `none = 125` is faithful
  (findings.md `none ×4 = 125` flat). The failure branch (< 120 → not
  shipped, sink stays 32-bpp XRGB8888, byte-proportionality hypothesis
  reopened) is well-formed and mirrors R0439/R0440/ADR-0048's
  measured-not-shipped discipline. D5's reading is consistent with
  ADR-0047 D4/D5 and findings.md's ruling: no margin revisitation, the
  1.24–1.25× band is Francesco's open recorded decision, the busy guest
  is the referent. (See C-3 for the 116/117 correction and m-2 for the
  band wording.)
- **E — B's prerequisite and the fallbacks (D6/D7).** D6 is sound and
  correctly NOT gating A: the F-2 characterisation is accurate at source
  — `busy.c` line 197 sets `BPL1MOD = 0`, and its own comment (lines
  154–162) says this makes every line re-fetch the same data and "from
  the fifth open line the fetches read zeroed" RAM (uniform playfield →
  den_pf_quiet shortcut → the 194 cyc/CCK understates a real bitmap),
  with `BPL1MOD = -40` named as the fix — exactly D6's remedy. Lever B
  stays closed to code until the re-measure exists. D7's four fallbacks
  (revise 1.25×, give up strict real-time, arm_freq > 1.5 GHz cited to
  §30.11 reproducibility/thermals, faster board per Roadmap §12) match
  ADR-0047 A4/A5/A6 and lever_comparison's "yours (§4.5.1), not mine to
  open" — recorded, none opened, owner Francesco, trigger "A + B measured
  and still short." Correct.
- **F — Amendment discipline.** Amends ONLY ADR-0044 D4 (depth) and D5
  (mapping); D3 buffer policy + deferrals, D5 geometry, the host mock,
  and `am_display_sink.h` are genuinely unchanged (verified). A new ADR
  is the right instrument, not an in-place edit of ADR-0044: it carries a
  new decision (which lever, the RGB565 mapping, a pre-declared
  acceptance) needing its own ratification — exactly the ADR-0047 D3 /
  ADR-0048 precedent (ADR-0048 is itself a new ADR that amended ADR-0044
  D3 in place, dated 2026-09-07). No scope creep.
- **G — §7.3 / §6.5 / §7.5 / §6.4.** §7.3 zero-model-exposure is airtight
  (lossless mapping, no model state moves, Display Representation
  untouched; the only presentation question is a board VERIFY, not a
  fidelity claim). §6.5 smallest-change holds (one expansion, one depth
  constant + read-back, the format comment, one host test, the stage; no
  incidental refactor). §7.5 alternatives are honest: (A) DMA-16bpp
  rejected on R0440's measured double-DRAM-crossing; (B) 8-bpp CLUT
  correctly rejected — the Display Representation is already-resolved RGB
  (up to 4096 distinct values/frame, COLOR00 rewritten per period by the
  Copper), which cannot fit 256 palette slots without quantisation, a
  fidelity risk 16-bpp does not carry; (C) RGB555 correctly rejected —
  equal 2 bytes/pixel, 565 spends the spare bit on green; (D) Lever B
  deferred (not rejected) per §7.3 + cheap-information. §6.4: Set depth
  0x00048005, Set pixel order 0x00048006 (state 0x0=BGR/0x1=RGB defined
  under Get pixel order, referenced "as above" by Set), Get pitch
  0x00040008, Allocate 0x00040001 — every one carries in the stored
  source; no fabricated or misattributed citation.

---

## Recommendation

ADR-0049 can be recommended to Francesco for ratification **once C-1, C-2
and C-3 are applied** (they are text/precision fixes, not redesigns). The
architecture — halve the display store bandwidth by writing RGB565 on the
direct draw, at provably zero model-fidelity cost, model untouched by
construction, board pixel-format-only — is correct and is the right first
(presentation-side, §7.3-safe) lever, as ADR-0047 D5 and the lever
comparison already reasoned. The conditions ensure the fallback is real
(C-1/C-2) and the pre-declared acceptance Francesco owns is exact (C-3).

Final approval authority is Francesco's (Manifest §6.3; Preface). This is
a recommendation, not a gate-pass.
