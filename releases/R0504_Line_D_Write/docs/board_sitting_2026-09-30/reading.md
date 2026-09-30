# r0504-bench on the board, 2026-09-30 — first reading (the capture is `capture.txt`, pasted by Francesco)

Francesco: *"In alcuni punti sono presenti artefatti, in altri la demo non viene visualizzata correttamente."* Scenes and kind not yet named; asked.

What the status stream says, before his description:

- **The run is the host's run.** Frame numbers per `t` match the host timeline (end screen `pc=$0401C2` at frame 12,770 / t = 255 s on both); the same scene sequence (`bplcon0` 2200 → C200 → 3200 → 5200 → 6200 → 4200 → 3200 → 2200). The machine is deterministic: what Denise composed on the board is what the host frame dumps show.
- **The board does not hold real time in the blitter-heavy scenes.** `max_step_cck` 32,000–44,000 through the dancer scenes (one CPU step spanning up to ~0.6 frame: the 68000 denied the bus by a BLTPRI blit for the blit's whole span — the same thing that hid the blits from the host instrument). `ratio` dips: 97/98 (t = 95–105 s), **88** (t = 195 s), 99 (200 s); recoveries at 102–103 and **110** (t = 235 s). Audio: `late` reaches **250–251 of 251 fields** in the windows t = 100–115 s and 195–235 s, `lead_min_us` down to **−733 ms**, `fill_min` 170–229 — the delivery ran far behind in those phases.
- Disk path clean throughout (`dsk_overflows=0`, `dsk_underruns=0`); no throttling (`throttled=0`, ≤ 52 °C); `tx_stalls=0`.

Reading: whatever is wrong *in the picture* is either the machine's own output (then it is on the host frames too, and a real-machine/Amiberry comparison decides) or Platform Output under load (the present path behind a machine that cannot keep pace: the two must be told apart per scene). The `ratio`/`late` figures are the Reference's board baseline for this title (Roadmap v2.0 §9B step (3)) and are recorded here as such.
