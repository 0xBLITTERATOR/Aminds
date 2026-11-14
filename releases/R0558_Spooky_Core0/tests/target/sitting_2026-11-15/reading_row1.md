# R0558 sitting 2026-11-15, row 1: S1 on *Spooky Town* (`kernel8-r0558-s1-spooky.img`)

His word on completion, verbatim: *"ok la riga 1 è stata completata"*.

## Deviation: the banner is not in the capture
The capture begins at boot step 3 ("building translation tables"), after the `=== Aminds IMAGE` banner, as `r0555_f_sota.log` did at R0555. `s1_map.py` therefore prints "banner ... NO" and "S1 reading: NOT MADE" (exit 1, `s1_map_reading.txt`), by its own pre-sitting rule.
**The image is identified instead by tokens only the S1 image prints:** every `[CK] P` line carries `tmaxf=`, `nb=N@96450` and `pw=N/T/I`, which exist only under `AM_CORES_K_PROBE` (A3 (a)-(b); the log grammar admits them only with the probe token). The edge reads `@96450` on every line, so the reader's void rule on the edge does not fire. **The boot is not repeated** (his "Non farmi fare prove inultili"; precedent R0555's SOTA capture). The figures below are read from the reader's table; the deviation is his to overrule.

## Stop conditions
No `FATAL`, no `WARNING`, no `flip: refused`/`torn`; `throttled=0x00000000` on every status line; 77 P windows, t = 5-385, all valid.

## The map (judges nothing)
- **`W_P` = 0 in every window**: core 0 never waits on another core (A2's `sw` fix holds on the board).
- **Unpaced windows (the governor's loop ran once a field): t = 35-45 and t = 300-350**, 14 windows. Core 0's own work `O_P` there: **t = 35 98,841, t = 40 100,088 (103.8 % of B), t = 45 91,151; credits 96,969-97,446 (100.5-101.0 %)**. Everywhere else `O_P` is 78-93 k with the governor waiting.
- **t = 120**: paced on average (`PW_P` 2,667) but 73 intervals over B (`nb`), `tmax` 109,363: a burst inside the window.
- **Instructions and IPC**: in the unpaced windows 151-156 k instructions a line at IPC 1.53-1.58 (the paced windows' counts include the pace loop's spin and are not comparable).
- **L2D refill (counter 1, `L2D_CACHE_REFILL`)**: 113-135 a line everywhere, 127-131 in the unpaced windows against 123-131 in the paced ones; mean over the unpaced windows 129.6 a line, so S1(c) is readable (not void). It does not rise in the heavy windows by more than a few percent; with A3's caveat (it cannot separate coherence from bandwidth), **it does not point to memory as what makes those windows heavy**.
- **Denise (`D_1`)**: at most 93,343, under B.

## What it says for the next step (his Q1 b, Q2 audio)
Core 0 is short by **at most 3.8 % of a line (t = 40), about 1 % in the credits**, with no waiting to remove: the deficit is core 0's own work. Gate 0's board estimate for the lazy audio countdown is 5-8 k cycles a line (R0545 section 7), 5-8 % of B: on this map it would bring t = 40 to about 92-95 k and the credits to about 89-92 k, under B. That is an ESTIMATE until a board reading of the release that implements it.
