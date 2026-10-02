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
