# R0440 — Gate 4 host validation report

**Date:** 2026-09-07. **Branch:** `release/r0440-display-dma-line-copy`
(cut at d834c8ff; a2f54f6a test → 7495507e implementation → b30d5075
test gaps closed → f42e1617 F-1 fix → 738127b8 F-3 fix → afae06cb notes).
**Gate 4 model:** the session's (Fable 5.1; rule-13 deviation recorded).
**Verdict: HOST GREEN — hand-off to the target session (Francesco's).**

## 1. Independent verify

`cmake --build build --target verify`, run by the orchestrating session
on the branch: **28,752 [PASS] / 0 [FAIL], exit 0** — identical to Gate
3's tally (28,684 on main + 68: the DMA arithmetic check's 67 lines and
its summary). No golden, no model suite, no frozen file moved; the host
mock `test_display_sink.c` unmodified and green.

## 2. Cross builds, re-run by this session

| image | bytes | sha256 (prefix) | Gate 3's |
|---|---|---|---|
| `build-rpi4/kernel8.img` (shipped) | 521,272 | `842ae5c7bc7b015f` | identical |
| `build-rpi4-pmu/kernel8.img` | 523,092 | `6fed4697388172f2` | identical |

Image checks 14 [PASS] / 0 [FAIL]. `.bss` placement read from the elf:
`g_next` 0x100000, `g_cb` 0x100040, `g_stage` 0x107040 — 64-byte
aligned, ~1 MB, four hundred times below the 1 GB bound; the inversion
F-1 fixed is real (`g_cb` below `g_stage`, against source order).

## 3. Obligations mapped (ADR-0048 D1–D6)

| obligation | evidence |
|---|---|
| D1 sequence: convert → clean → dsb → CB words → wait (bounded, ERROR sampled) → on timeout stop + fallback → arm `ACTIVE\|END\|INT` | `am_fb_rpi4.c` `fb_on_line` read by this session: the order is exactly that; `am_dma_rpi4_stop` precedes `dma_path = 0` |
| D1 clamp to `AM_FB_RPI4_REQ_WIDTH`, zero-length guard, 64-byte alignment, PRIORITY 0 | present; host check M2/M10 catch their removal |
| D2 channel choice, ENABLE read-modify-write, below-1 GB check of both ranges, DEBUG W1C, init idempotence, g_mbox ordering | host check (67 assertions, run inside verify); the mask query is the last thing `am_fb_rpi4_init` does |
| D3 single ownership; the second-init stop | `738127b8`; `am_fb_rpi4.c:516-519` |
| D4 diagnostics printed | `main.c` `[R0440] dma:` line and per-run counters (Gate 3 notes §8 carries the exact expected lines) |
| D5 stage: `none, +fb, none, +fb+audio, none`; validity, acceptance and the three cases printed | `main.c` R-PO stage (research variants removed) |
| D6 bounds | `git diff --stat main..HEAD`: `src/hal/rpi4/` (6 files), `tools/check_rpi4_driver_syntax.sh`, the release folder — nothing else; `src/machine/`, `include/aminds/`, `mmu.c`, the audio device, the sink boundary untouched |

Deviations D-1…D-10 (Gate 3 notes §4) read and accepted; D-4 (a
generic-timer deadline of `CNTFRQ_EL0/1000` ≈ 1 ms instead of an
iteration count) is the better reading of the spec's own §6.4 caveat.

## 4. What the host cannot prove (and does not claim)

The busy/timeout path (the generic timer traps at EL0 on the host —
Gate 3 F-4); whether a clean to the PoC suffices for this bus master;
which channel the firmware offers; the 0xC000_0000 alias for this
engine; every timing — including the release's whole object. All are
ADR-0048 D4/D5's, Francesco's one boot.

## 5. The hand-off (one boot, ~7 min, HDMI + UART)

1. Build or take the SHIPPED image from the branch:
   `git checkout release/r0440-display-dma-line-copy && cmake --build build-rpi4`
   → `build-rpi4/kernel8.img`, **521,272 bytes**, sha256 `842ae5c7…`
   (not the PMU image); `config.txt` unchanged.
2. Capture the UART and photograph the monitor during the bands stage.
3. Send: the `[R0440] dma:` line (expected `channel=0…6`, `below1G=yes`,
   `debug=0x00000000`, `cs_err` bit 8 clear, `stalls=0 timeouts=0
   errors=0`, `lines=312` or `313`, `path=dma`); the photograph (eight
   bands identical to R0436's — the coherency proof; a dropped line is
   invisible in it, the counters are that detector); the R-PO block's
   five `[run]` lines with their `[dma …]` counter lines.

**Gate 5 reads, in this order (ADR-0048 D5, written before the
capture):** validity (three `none` flat within ±1, none below 124 —
else void, new session); the release's own acceptance (`+fb ≥ 118` at
identical workload — else the DMA path is not shipped, `dma_path`
forced to 0 on the branch); then Francesco's rule on `+fb+audio`:
≥ 125 closes RTF-3; 124-125 his open, recorded margin decision with
Q-DN-COST's trigger conditionally met; < 124 opens Q-DN-COST. Nothing
is read here.
