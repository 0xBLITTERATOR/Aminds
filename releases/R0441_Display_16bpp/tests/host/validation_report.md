# R0441 — Gate 4 host validation report

**Date:** 2026-09-07. **Branch:** `release/r0441-display-16bpp` (cut at
ecfc8159; ca035ce1 test-first → b390faa6 impl → 36564aac the D6 guest →
3c4cf54a notes). **Gate 4 model:** the session's (Fable 5.1; rule-13
deviation recorded). **Verdict: HOST GREEN — hand-off to Francesco's one
boot.**

## 1. Independent verify

`cmake --build build --target verify`, run by the orchestrating session:
**28,685 [PASS] / 0 [FAIL], exit 0** — the one new line is
`test_rgb565.c` ("5 samples, 3 channels injective, 4096/4096 OCS
distinct, XRGB8888 fallback unchanged"). MCL68 1,082 assertions green;
the display-sink and audio-sink host mocks green and UNCHANGED (the
boundary was not touched). No golden or model suite moved.

## 2. Cross builds, re-run by this session

| image | bytes | sha256 (prefix) | Gate 3's |
|---|---|---|---|
| `build-rpi4/kernel8.img` (shipped) | 517,256 | `651acab0e789` | identical |
| `build-rpi4-pmu/kernel8.img` | 525,884 | `e43fa01d72c4` | identical |

Image checks 14 [PASS] / 0 [FAIL]. `sizeof(am_machine_t)` 1,319,016,
unchanged (asserted in both cross builds). Not byte-identical to R0438's
shipped image — expected, the sink changed.

## 3. Obligations mapped (ADR-0049 D1–D8), read in the code

| obligation | evidence |
|---|---|
| D1 mapping, both expansions kept (C-1) | `am_fb_rpi4.c:389` `expand_12_to_rgb565` (r5/g6/b5 bit replication, RGB565 packing) beside the kept `:352` `expand_12_to_xrgb8888`; host test proves 4096/4096 injective |
| D1/C-1 draw branch on granted depth | `:440` `if (fb->depth == 16u)` → RGB565 uint16 at `x*2`; else XRGB8888 uint32 at `x*4`; `row = base + vpos*pitch` (granted pitch) |
| D2/C-2 granted depth read back, not echoed | `:271/:286` `granted_depth = g_mbox[MBOX_DEPTH_IDX]`; `:335` `fb->depth = granted_depth` (was `= AM_FB_RPI4_REQ_DEPTH`); refuses a depth neither 16 nor 32; `order` also captured |
| D2 item 3 byte-order VERIFY | `AM_FB_RPI4_RGB565_SWAP` compile-time BGR565 (`am_fb_rpi4.h`), settled on the board |
| D3 format contract | `AM_FB_RPI4_REQ_DEPTH 16u` + RGB565 layout comment; consumers read `fb->depth/pitch`; the host mock & boundary untouched |
| D4/D5 stage prints both thresholds (m-5) | `main.c` R-PO stage: the `+fb16+audio ≥ 120` ship gate AND the ≥1.25× RTF-3 rule, validity criterion kept |
| D6 representative guest (parallel) | `tests/execution/busy_real.c` = `busy.c` + `BPL1MOD 0→0xFFD8` ONLY (code-diff confirmed empty otherwise); golden `busyreal68k.golden` sha `5b1cb0db…`; timing-invariant (same 134,784,170 CCK / 26,885,971 steps); `research/Representative_Busy_Guest/calibration.md` |
| D8 bounds | `git diff --stat main..HEAD`: `src/hal/rpi4/`, `tools/`, `CMakeLists.txt` (the guest target), `tests/execution/busy_real.c`+golden, `research/`, the release folder — nothing else; `src/machine/`, `include/aminds/`, the sink boundary, the host mock, `mmu.c` empty |

Deviations D-1..D-3 (Gate 3 notes) read and accepted: `efficient_on_line`
made depth-correct (a memory-safety requirement inside the R-PO stage's
bounds); `am_fb_rpi4_t` gains `order` and captures two response words
(D8-authorised); ADRs/state/release-doc untouched at Gate 3.

## 4. Mutations (Gate 3 §4, spot-read)

M1 (g6 `>>1`), M3 (G in wrong bits) — caught host-side. M2 (r5 without
`|>>3`) — still injective but not lossless-to-max, caught by the sample
+ endpoint assertions (the case the charge named). **M4 (depth branch
inverted) and M5 (granted-depth reverted to the echo) are board-only D2
VERIFYs** — host PASS, cross green, because the store-width branch and
`init` are exercised only by drawing pixels on the board. Honestly
recorded; the bands capture is their detector.

## 5. What the host cannot prove (ADR-0049 D2, Francesco's)

The granted depth (16 vs a firmware refusal → 32-bpp fallback), the
granted pitch (1,824 vs a rounded value), the RGB565-vs-BGR565 byte
order (M4/M5's board half), and every timing — including the release's
object, whether halving the bytes recovers the cost.

## 6. The hand-off — one boot, ~7 min, HDMI + UART

1. `git checkout release/r0441-display-16bpp && cmake --build build-rpi4`
   → `build-rpi4/kernel8.img`, **517,256 bytes**, sha `651acab0…` (the
   SHIPPED image); `config.txt` unchanged.
2. Capture the UART and photograph the monitor at the bands stage.
3. Send:
   - `[R0441] fb:` line — expected `granted depth=16 pitch=1824
     order=<RGB|BGR> path=rgb565`. `depth=32 … path=xrgb8888` means the
     firmware refused 16 (the fallback ran; the numbers are the 32-bpp
     draw's, not 16-bpp's — a new session with a different request).
   - the eight-band photograph — expected R0436's colours. **A red band
     showing blue = the R/B swap**: set `AM_FB_RPI4_RGB565_SWAP` and
     rebuild (a one-line fact, exactly like R0436's 32-bit byte order).
   - the R-PO block's five runs with their counter/ratio lines.

**Gate 5 reads, in order (ADR-0049 D4 then D5, written before the
capture):** validity (three `none` flat ±1, none below 124 — else void,
new session); **the acceptance `+fb16+audio ≥ 120`** at identical
workload (else NOT SHIPPED — the shipped sink stays 32-bpp — and the
byte-proportionality hypothesis reopens); then the RTF-3 rule on
`+fb16+audio` (≥1.25× closes; 1.24-1.25× Francesco's margin; below the
1.24× band opens Q-DN-COST with the representative guest and Lever B's
ADR). Nothing is read here.
