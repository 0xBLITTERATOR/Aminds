# R0513 — the Perceptual Oracle, frames: formats and rule

## Inputs

- **AMROWS1** (`refexport --rows FILE`): the magic `AMROWS1\0`, then per
  field `u32 field, u16 lines, lines × u64`, each u64 the FNV-1a 64 of that
  row's `(vpos, units, colour[0..units))` — the same hash R0508's manifest
  folds per field, now kept per row. Produced by both machines' exporters;
  binary, reproducible, not committed.
- **Events** (text, `F <field> <line> <bound>`): the compared machine's own
  trace of **estimated-position events** — a CPU write to a display register
  or a blit completion whose line the scanline machine estimated (Manifest
  §17.3), with the error bound it states for the estimate, in lines. The
  Reference declares none: its positions are exact.
- **Drift** (a field offset), supplied per stage by the Progress rule
  (R0515) from the stage anchors; until then a command-line value.

## The rule (Manifest §17.8, ratified translation of "±1 scanline")

Fields are paired at the drift. In a pair every row must be **equal**,
except a row inside the **span** of a declared event — rows `line−1 ..
line+bound` — and only as many differing rows per field as the field's
events admit: the **per-frame cap** is Σ over events of `(1 + bound + 1)`,
each event's span width. **Derivation**: §17.3 places an estimated event
within its stated bound of its true line, and its effect begins on the line
of the write or the line after (display fetch has already passed the write
position on the write's own line) — hence `line−1 .. line+bound`, two rows
for a bound of 0; the cap is the sum because an event cannot displace a row
outside its own span, so no row beyond the sum of spans can be explained.
With no events, no row may differ. A shifted frame fails under any events
(T6), because the rows outside the spans differ.

## Verdict

`PASS` when no field fails; `FAIL` naming the first failed field and the
counts; `EMPTY`/error (2) when nothing was compared or an input is
malformed — never a pass by absence.

## The broken builds (the Roadmap's proof)

`refexport_fault1..4`, the same exporter compiled with `-DRX_FAULT=n`, the
fault applied to the machine's output on its way to the hashes and named in
the manifest's second line: 1 palette shift (+1 on the blue nibble), 2 a
dropped line (line 100 of every field), 3 a detuned stream (1 % slow
resampling — audio, R0514's), 4 every frame one field early. Frames must
fail 1, 2 and 4 at drift 0; 3 is not a frame fault and must pass frames.
