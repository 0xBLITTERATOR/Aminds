# r0510a-bench (50 Hz scan-out) — Francesco's sitting of 2026-10-02

His words: *"da t=155 a t=190 c'è ancora video non sincronizzato nelle
prime linee in alto dello schermo. Le ultime scene prima della schermata
finale (ballerina su fondo bianco) è totalmente non sincronizzata e piena
di flickering. L'audio termina qualche secondo prima della fine della demo.
(Gli altri artefatti sembra siano scomparsi con le impostazioni del monitor
indicate sul config.txt.)"*

Read with the capture (status every 5 s; `ratio` 99–102 throughout; end
page at t = 255 s, frame 12,770, as at R0506):

| observation | reading |
|---|---|
| the other artefacts gone with the 50 Hz mode | **R0510-A effective**: the zone flicker at 0:35–0:38, 0:56–1:03 and 2:42 was the 50-on-60 Hz cadence beat (ADR-0052 M1); with each PAL field shown once it is gone |
| unsynchronised video in the **first lines at the top**, t = 155–190 (frames 7760–9515, the `$04C000` part and the EHB trail scene) | the flip still lands mid-scan — but now, with scan-out and machine both at 50 Hz, at the **same scan position every field**: the tear line no longer wanders, it stands near the top. Above it the previous frame, below it the new one |
| the finale (dancers strobing on the white dotted field, frames ≈ 11,000–12,750) "totally unsynchronised, full of flicker" | the same stationary tear on a scene that **alternates whole frames every field by design**: the band above the tear is one field behind, so it shows the opposite phase of the strobe — the top of the picture black while the rest is white and vice versa, every field. The demo's own strobe is the flicker; the band is ours |
| audio ends a few seconds before the demo's end | as on the real-hardware video and on Amiberry cycle-exact (R0507, 2026-10-01): the music ends before the white end page. Not a defect |

**Conclusion:** R0510-A done; the residual is the flip's position in the
scan — **R0510-B, present at the vertical blank**, whose Gate 0 opens on
this reading. The prediction it must meet: the band at the top disappears
in both places, the strobe finale shows whole frames, `ratio` stays 100.

## The probe (same day, second sitting): `r0510b-probe-bench`

Francesco's line:

```
[R0510B probe] set_vsync x10: 19445 19992 19995 19994 19996 19995 19993 19996 19994 19996 us; last resp=0x80000000 val=0x00000000
```

Reading: the firmware's "set vsync" tag (0x0004800E) **blocks until the next
vertical sync** — the first call waited a partial period from an arbitrary
phase, the next nine one full period each, 19,992–19,996 µs — the response
code carries bit 31 (processed) and the value is 0. Two facts follow: the
scan-out really is at 50.0 Hz under `hdmi_mode=19` (period 19.995 ms on the
generic timer); and the tag is a usable vblank wait, but at ~20 ms a call it
cannot be used per field. R0510-B's design (release document, Gate 3) uses
it to **calibrate and re-anchor** a timer-predicted vsync, and defers the
flip to that instant. The tag stays hypothesis-grade in provenance (named in
the Raspberry Pi kernel tree, absent from the property-interface wiki); its
behaviour on this board is now measured.

## Third sitting (same day): `r0510b-bench` — NEGATIVE

Francesco: *"Persistono tearing anche su altre parti del video (vedi la
parte con le parole all'inizio della demo), la parte superiore è
peggiorata e adesso il tearing ed il flickering compromettono anche
l'interno del video, le ballerine sono piene di artefatti tearing
orizzontale e la musica finisce e le ballerine ancora ballano."*

Read with the capture (status every 5 s, the new `vs:` fields):

| counter at t = 255 s | value | reading |
|---|---|---|
| `period_us` | 19999–20000 | calibration right: 50.0 Hz |
| `resyncs` / `long_waits` | 218 / **218** | **every** re-anchor waited a whole period (> 5 ms): the blocking call, made ≤ 1.5 ms before the predicted return instant, found the physical vsync already past — so the tag **returns ≥ 1.5 ms after the vsync**. Anchoring on the return instant put every flip ≥ 1.5 ms into the active scan-out: a band ~50 lines below the top, worse than R0510-A's |
| `late` / `flips`, `max_late_us` | 4678 / 12527, **19,996** | a third of the flips issued > 500 µs after their instant, some a whole field late: `max_step_cck` reads 32,000–51,000 colour clocks (9–14 ms) — one machine step (a blit holding the CPU's bus cycle, C-BL1) spans the predicted vsync and the poll cannot run until it ends; in the blit-heavy scenes (the hands, the dancers) this happens continuously — the tearing "inside the picture" |
| `replaced` | 243 | fields never shown |
| `ratio` | 98–99 for ~100 s, 118 once | the 20 ms stalls (one per second) plus the flips' mailbox round trips inside the drain hook slowed the machine by ~2 % |
| `lead_min_us` | **−767,145** | the governor fell 0.77 s behind real time by t = 235 s: the elastic audio stayed continuous while the picture lagged — "the music ends and the dancers still dance" |
| temperature / throttling | 47–55 °C, 0 | not thermal |

**Conclusion.** R0510-B's mechanism — a flip timed from inside the
machine's instruction loop — cannot work on this machine: the loop's
step is one instruction and an instruction can hold the bus for 14 ms.
Two measured facts for the next design: the firmware's vsync tag returns
at least 1.5 ms after the vertical sync (the anchor must subtract that
latency, which a boot-time binary search with the tag can measure: call
at `return − d`, the first `d` that returns quickly is the latency); and
the flip must be issued **asynchronously** — from a timer interrupt at the
predicted vsync, or from another core — never from the machine loop.
**Withdrawn as default the same evening**: `r0510c-bench` (`AMINDS_VSYNC_ALIGN`
OFF) restores R0510-A's immediate flip; the code stays behind the option.
