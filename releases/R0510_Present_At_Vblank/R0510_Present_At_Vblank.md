# R0510 — present at the display's vertical blank, scan out at 50 Hz

**OPENED 2026-10-01 at Gate 0**, out of R0509: the random horizontal lines
and the zone flicker Francesco sees on the board are the flip landing
mid-scan and the 50-on-60 Hz cadence beat — both Platform Output conventions
of ADR-0052 (D2 "residual tear … a refinement, not the acceptance"; M1
"50/60 judder is inherent"). The Reference machine is not touched: this is
the board's presentation of its output, in the platform substrate the two
trees share (Manifest §2.3.2).

## What is proposed (decision Francesco's — it refines two conventions he ratified)

1. **Flip at the vertical blank.** Keep own-the-scan-out (ADR-0052 D1) — the
   model's time is not locked to the display — but issue the "set virtual
   offset" so that it takes effect at the display's vertical blank, never
   mid-scan. The firmware's property interface offers the means (the
   framebuffer "set vsync" tag, which makes the firmware wait for vertical
   sync; alternatively the SMI/vsync signal — the D4 verify ADR-0052 named and
   never sat). Gate 0 sources the exact tag and its blocking behaviour before
   choosing; a blocking wait inside the field is a cost the governor must
   absorb without moving Amiga time (that is what the elastic audio and the
   presented-pair policy of ADR-0058 A2 exist for).
2. **A 50 Hz scan-out.** Pin an HDMI mode at 50 Hz in `config.txt`
   (`hdmi_group=1`, `hdmi_mode=19`, 1280×720 at 50 Hz, is the CEA mode every
   PAL-capable display accepts; the exact mode is Gate 0's to confirm against
   his monitor), so that each PAL field is shown exactly once. The cadence beat
   disappears; the framebuffer geometry (ADR-0058's mapping) is re-read for
   the new mode.

Both are presentation choices and are recorded as such (Platform Output
conventions, not machine behaviour). Acceptance is his eye on the board:
no stray horizontal lines on the fades at 0:35–0:38 and 0:56–1:03, no zone
flicker at 2:42, the `ratio` trace unchanged at 100.

## What is asked of Francesco

- Whether to proceed with (1) and (2) together, (1) alone, or neither (the
  conventions stand as ratified and the artefacts are accepted as the
  board's, disclosed).
- His monitor's acceptance of a 50 Hz mode, if (2): it is read from the
  firmware's EDID report at Gate 0, but a monitor that refuses 50 Hz shows
  nothing, and that is a sitting lost.
