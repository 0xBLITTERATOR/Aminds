# Annex — Input Latency Budget for the Platform Output ADR

**Status:** Annex, prepared 2026-08-26. **Input** to the future
Platform Output ADR — not normative until that ADR adopts, amends or
rejects it. Subordinate to the Manifest, the ADRs and the Release
Documents (Manifest §11.1).

**Nature of the numbers:** engineering estimates built from known PAL
timing physics and typical device-class behaviour — **not
measurements**. Every entry marked VERIFY must be established from the
Authorized Technical Ground Truth or by physical measurement before
the ADR freezes a figure on it (Manifest §6.4). The estimates exist so
the ADR starts from a structured budget instead of a blank cheque; they
are not the budget.

---

## 1. The blank cheque this annex closes

`Aminds_Bare-Metal_Multi-Core_Exec` §7.1 permits a bounded
presentation lag and requires that *"input latency remains within
project requirements."* The Manifest makes responsiveness a fidelity
requirement — §1.5 (low-latency input, preservation of the original
interaction experience) and §21.2 (input responsiveness *"evaluated as
a historical fidelity requirement"*). **No numeric requirement exists
anywhere in the project.** Until one does, §7.1 is unbounded in
practice. This annex proposes the number and the method that closes
it.

## 2. The historical reference — what "original" measured

Fidelity is relative to the machine being preserved, and **the
original experience was not zero-latency.** Estimated typical
mouse-to-photon chain on a real A500 with CRT (structure to be
VERIFIED against the AHRM and RKM at the input-related releases):

| Stage (real A500) | Typical latency | Basis |
|---|---|---|
| Mouse movement → quadrature counters | ~0 | Hardware counters, continuously updated — VERIFY mechanism |
| Software read of counters | 0–20 ms, mean ~10 | Typical vblank-driven game loop — VERIFY as characterisation, it varies by title |
| Game logic → sprite/copper update | 0–20 ms | Same frame or next |
| CRT scan-out | 0–20 ms, mean ~10 | The beam is the display; no buffering exists |

**Estimated typical total: ~30–40 ms (≈1.5–2 PAL frames).** The
project's budget does not have to beat physics; it has to avoid adding
materially to a baseline that already existed.

**Obligation:** the A500 baseline itself is measured or cited, never
assumed — on real hardware if available, otherwise from cited
literature, recorded with the ADR.

## 3. The modern chain and its two configurations

Added latency **relative to the real machine**, per stage. PAL frame =
20 ms; PAL line = 64 µs.

| Modern stage | Lazy default | Engineered | Applies to |
|---|---|---|---|
| Physical input → event | USB HID @125 Hz: **+8 ms** | USB @1 kHz: **+1 ms**, or **GPIO-native: ~0** (§4.2) | both models |
| Quantization at the deterministic event boundary | Per-frame: **+0–20 ms** | **Per-scanline: +0–64 µs** (§4.1) | both models |
| Presentation publication (worker hand-off) | Whole frame: **+20 ms** | Per line-band: **+2–5 ms** | **multi-core only** — ~0 in single-core inline presentation |
| Display buffering | Triple: **+20–40 ms** | Tight double: **+0–20 ms** (*+0–40 ms for LACED content since ADR-0058 A2 option (b), R0488, 2026-09-23: a laced pair is presented together*) | both models |
| Physical display | TV, no game mode: **+30–100 ms** | Gaming monitor / game mode: **+5–10 ms** | both models; outside project control, inside setup guidance |
| 50 Hz mismatch handling | Rate conversion: ±1 frame jitter | Custom HDMI timing from machine VSYNC: **~0** | both models; §4.4 of the architecture |

**Sums (added vs real A500):** lazy configuration **+80–190 ms** —
ruinous, and perceptibly so; engineered configuration **+8–35 ms ≈
+0.5–1.5 PAL frames** (*for laced content under ADR-0058 A2 (b): +8–55 ms,
≈ 0.4–2.75 PAL frames by exact division — above the band's upper edge at
the top of the range; 2026-09-23*). Commonly reported perception thresholds for
added latency in direct manipulation cluster around **20–50 ms**
(VERIFY: the literature varies by task and study; cite what the ADR
relies on). The engineered configuration sits at or under the
threshold: **achievable with discipline, not with heroics.** (*Stated for
the progressive case; laced content under ADR-0058 A2 (b) exceeds it at
the top of its range — see the row above; 2026-09-23.*)

## 4. Two design consequences the estimate exposes

### 4.1 Quantize input per scanline, not per frame

Determinism requires quantizing external events to a machine boundary
(architecture §10). The boundary's granularity is the latency price of
determinism — and it is **300× cheaper at the line than at the
frame**: 64 µs against 20 ms, with reproducibility and the §10.1
replay unchanged (the log records line number + event instead of frame
number + event). There is no meaningful fidelity–determinism conflict
at line granularity.

### 4.2 GPIO-native input dissolves the largest modern stage

The largest controllable modern addition is the USB stack — which on
bare-metal Pi 4 is also the hardest subsystem to write. A dedicated
Amiga machine can instead read **quadrature mouse and DB9 joystick
directly on GPIO**, and the Amiga keyboard through its original serial
protocol: near-zero added latency, no USB stack, trivially pollable at
the line boundary — and **physically original peripherals**, which is
Manifest §21.1's stated preference verbatim. The riskiest row of the
table has an exit that is simultaneously the most authentic and the
simplest. USB remains a convenience option, budgeted at its measured
cost.

## 4.3 Prior art: WinUAE's Lagless VSync (beam racing)

The reference full-machine emulator solved this same problem in 2018:
WinUAE 4.0.0's "Beam Racing Lagless VSync" reduces added input latency
to **sub-5 ms** by presenting the frame in slices synchronized to the
real display raster (the Blur Busters frame-slice algorithm), hiding
the tearline inside the sync margin. Two properties matter here:

- It is explicitly preservation-oriented: it keeps original latencies
  including **mid-screen input reads**, so software that polls input
  mid-frame sees original timing semantics.
- It scales down: slower machines use more forgiving racing margins;
  the slice count trades latency against deadline tightness.

Consequences for this budget: (a) sub-5 ms added was achieved **on a
general-purpose OS**, fighting a compositor and a driver stack — so
this annex's +10 ms stretch objective is conservative, not optimistic;
(b) on bare metal Aminds has the stronger option the architecture's
§4.4 already names — **owning the scan-out via custom display timing
derived from machine VSYNC**, which makes the two rasters phase-locked
by construction; frame-slice beam racing is the documented fallback
for displays that reject custom timing; (c) beam racing's per-slice
deadlines are the same worst-case-per-line constraint discussed in the
single-core/multi-core comparison, and WinUAE demonstrates it is
achievable on a substantially single-threaded video path.

(Source: winuae.net 4.0.0 release notes; Blur Busters lagless raster
follower algorithm; to be re-cited precisely by the ADR.)

## 5. The proposed budget

> **Proposed for the Platform Output ADR:** end-to-end input-to-photon
> latency ≤ **(measured typical A500+CRT chain) + 25 ms** (one PAL
> frame), stretch objective **+10 ms**; allocated per stage as in §3's
> *(progressive content; for LACED content ADR-0058 A2 option (b) —
> R0488, 2026-09-23 — presents a pair together, so the display-buffering
> stage alone is +0–40 ms and this cap is exceeded at the top of its range;
> a declared exception, not a re-budget)*
> engineered column; measured button-to-photon at Bare-Metal Target
> Validation; every overrun of the per-stage allocation **counted and
> reported** under the architecture's §6.1 accounting, including when
> zero.

The ADR may tighten, restructure or reject this; what it may not do,
under Manifest §21.2, is leave the requirement unnumbered.

## 6. Measurement protocol

Button-to-photon, the decades-old method: a physical actuation
(photodiode-instrumented button, or high-frame-rate camera capturing
button and screen together), count frames/time to the first changed
photon. Properties:

- It measures the **whole chain**, including everything nobody modeled.
- It runs at **Bare-Metal Target Validation** and is therefore
  **Francesco's alone** (standing exception, `CLAUDE.md`).
- The report records: input device and path (GPIO/USB), display model
  and mode, buffering configuration, machine workload during
  measurement, N samples with distribution — not a single number.
- The same protocol, run on a real A500 + CRT if one is available,
  supplies the §2 baseline with identical methodology.

## 7. Applicability to both execution models

This budget is **execution-model-neutral**: every stage except
*presentation publication* exists identically in a single-core inline
design and in the multi-core worker design. Single-core saves the
publication stage (~2–5 ms) and can in principle chase the beam more
closely; the multi-core design absorbs load variance that single-core
must instead cover with worst-case headroom per line. The budget
therefore serves as the common yardstick for the Stage-5 decision,
not as an argument for either side.

## 8. Known weaknesses of this annex

1. **Every number is an estimate.** The table's value is its
   structure — which stages exist and which knobs move them — not its
   digits. The ADR replaces digits with measurements.
2. **The A500 baseline is characterised, not measured.** "Typical
   vblank-driven read" is a fair description of common titles and an
   unfair one of others; the baseline measurement in §6 is what makes
   the budget honest.
3. **Perception thresholds are contested territory.** 20–50 ms is a
   fair reading of common reports, and the ADR should cite specific
   sources rather than inherit this range.
4. **The display row is not under project control.** The budget can
   only bound what the project ships; setup guidance (game mode,
   monitor class) belongs in user documentation, and the Gate 4
   measurement must state which display it used.
5. **USB figures are class-typical defaults**, not measurements of the
   eventual bare-metal stack; if USB is ever implemented, its real
   cost replaces the estimate.
