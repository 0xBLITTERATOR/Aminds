# Blit-start rate of the acceptance set — a preview of step (3)'s number

Roadmap v2.0 §9B step (3) asks, on the named Reference, for *"the highest
blit-start rate per line in its heavy phases with `WaitBlit` between
blits"* — the number Manifest §17.3's provisional blit-start choice
(ratified item 4: a blit starts at the barrier after its `BLTSIZE`, at most
about one per scanline) is decided on. Taken 2026-10-01 on the R0506
engine, host, with `instrument_bltrate.c`: every CPU write to `BLTSIZE`
seen on the bus trace, keyed by frame and scanline. If the engine is the
one named, this is the number; if a release moves it, re-run.

| title | frames | blits | peak per frame | peak per scanline | scanlines with 2 starts |
|---|---|---|---|---|---|
| *State of the Art* | 12,800 | 265,746 | **101** (frame 8101) | **2** | up to 79 per 250 frames (0.3 per frame) in the `$04C000` part |
| *Capricorn One* | 12,000 | 123,158 | **102** (frame 8932) | **2** (Kickstart boot only) | **0** in its heavy phase: ≈ 1 start per scanline, 99 lines a frame, frames 9250–9750 |
| *Workbench 1.3* boot | 6,000 | 1,620 | 33 | 2 | up to 134 per 250 frames while the screen opens |

No title starts three blits in one scanline. The heavy phases start about
one blit per three lines (*State of the Art*) or one per line (*Capricorn
One*'s tunnel, 102 of 312 lines), each after a `WaitBlit`. Under the
barrier rule the second start of a two-start line slips to the next line;
the chains are short of the 312-per-frame ceiling by a factor of three.

The first run of the instrument reported 1,280 starts "in one scanline":
the counter was keyed by line only, and *Capricorn One* starts one blit at
the same line of 1,280 consecutive frames. Keyed by frame and line, the
maximum is 2. Kept here so the instrument's history is not magic.
