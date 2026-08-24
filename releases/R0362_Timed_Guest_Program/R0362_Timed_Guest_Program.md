# Release R0362
## The Timed Guest Program

**Release ID:** R0362 · **Status:** FROZEN (Gate 5, 2026-08-24)
**Track:** host-side validation, extending R0359's execution track ·
**Manifest** 1.3 · **Roadmap** 1.3
**Authority:** Francesco's request of 2026-08-24 — a 68000 binary with
a loop of sixty iterations that writes "Amind Rulez!!" every two
seconds and stops at the twentieth.
**Gate 0 verdict — no new ADR, no escalation:** a guest program and a
host-side checking harness. No machine-model change of any kind; the
model's own clock is read, never modified.

# 1. The design decision this release had to make first

"Every two seconds" is ambiguous in a modelled machine, and the
ambiguity is not a detail. Two readings:

- **Two seconds of MODELLED AMIGA TIME** — 2 × `AM_TIMING_CCK_HZ_PAL`
  = 7,093,790 colour clocks on the machine's own master clock.
- **Two seconds of host wall clock** — a property of whichever computer
  happens to be running Aminds.

**Adopted: Amiga time.** It is the only reading that is historically
meaningful, deterministic, reproducible on any host, and measurable
inside the model — which is what makes it testable at all. The
wall-clock reading is reported by the harness as a fact about the host,
never asserted.

The consequence is stated plainly rather than buried: on this
development machine the model runs at **0.469× real Amiga speed**, so a
line that arrives every two seconds of Amiga time arrives every ~4.3
seconds of wall clock. See §5.

# 2. How a 68000 waits when there is no clock to read

This model has no timer a program could poll: the CIA windows are
decoded placeholders (ADR-0016 H-M3) and no VBlank interrupt exists.
So the guest does what real Amiga software did before it had a timer —
it burns a known number of cycles in a counted loop of `SUBQ.L` and
`BNE`, chosen because their cost is exactly measurable and the loop
cannot be optimised away (`volatile` is load-bearing).

# 3. Calibration was MEASURED, not computed

The arithmetic answer for `SUBQ.L` + `BNE` is 9 CCK per iteration
(8 + 10 clock periods at 2 clocks per colour clock). **The real cost in
this machine is ~10.015 CCK**, for two reasons the project already
knows about: a published instruction cost includes the bus waits it
actually incurs (ADR-0013 Decision 2, clause iii), and a PAL line is
227 colour clocks — an ODD number — so the even-slot grid re-phases
once per scanline.

Calibrating from the manual would therefore have produced a delay
about 10% short. The constant was fitted against the model itself:
two-point measurement of the loop, then a direct measurement of the
line-to-line spacing, converging on **708,276 iterations**.

# 4. Measured result

Twenty lines, interval by interval, against a target of 7,093,790:

```
line  2  7093788 (-2)   line  9  7093786 (-4)   line 16  7093787 (-3)
line  3  7093789 (-1)   line 10  7093785 (-5)   line 17  7093784 (-6)
line  4  7093786 (-4)   line 11  7093786 (-4)   line 18  7093790 (+0)
line  5  7093782 (-8)   line 12  7093786 (-4)   line 19  7093788 (-2)
line  6  7093786 (-4)   line 13  7093786 (-4)   line 20  7093786 (-4)
line  7  7093786 (-4)   line 14  7093786 (-4)
line  8  7093786 (-4)   line 15  7093784 (-6)
```

Worst error **8 colour clocks in seven million** — about 2.3 parts per
million, or 2.3 microseconds of Amiga time per two seconds. The
residual jitter is real and expected: each delay starts at a different
point in the scanline, so it crosses a slightly different number of
line boundaries.

Total: 26,916,013 instructions, 134,782,605 colour clocks =
**38.000 seconds of Amiga time**.

# 5. The honest wall-clock note

The harness reports, and does not assert, that this host runs the model
at **0.469× real Amiga speed**. Watching the program, a line appears
roughly every 4.3 seconds rather than every 2. Real-time pacing was
considered and NOT implemented, because pacing can only slow a model
that runs too fast: this one runs slower than the hardware it models,
so a pacing mechanism would be machinery that never acts (§7.2).

Making the lines arrive every two seconds of WALL CLOCK is a different
program — the delay would be calibrated to ~0.94 s of Amiga time and
would need re-calibrating on every host. That is Francesco's call, not
a defect in this one.

# 6. Gate trail

Gate 0/1: this document + specs/. Gate 2: N/A (no new mechanism; the
machine model is untouched). Gate 3: main session. Gate 4: the
`timed68k` target passes; `verify` unchanged at 119/119 with zero
warnings; zero-diff on the whole machine model. Gate 5: frozen
2026-08-24. Target: N/A.

`timed68k` is deliberately NOT part of `verify`: it costs about 81
seconds of wall clock, and the mandatory gate must stay fast.
