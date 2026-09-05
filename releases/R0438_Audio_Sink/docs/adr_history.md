# ADR-0046 — Gate 2 / Gate 3 history (moved from the ADR at Gate 5)

The ratified ADR-0046 carries clean decisions/alternatives/consequences
(and Francesco's binding ratification conditions R1–R3); the Gate 2 review
trail and the Gate 3 notes live here.

## Model and effort

Gates 0–3 ran on Opus (user `~/.claude/settings.json` `"model": "opus"`;
project `.claude/settings.json` — `permissions` only, no pin), the Gate 0
escalation for a new HAL boundary. Effort not confirmable from either
settings file (no `effortLevel` key); recorded, not asserted.

## Gate 2 attempt 1 (blind Opus) — PASS WITH CONDITIONS

`gate2_review_attempt1.md`. The boundary was sound and faithfully reused
the ADR-0044/ADR-0045 pattern; seven bounded conditions, all inside the
ADR:

- **C1** — the per-channel sample range is −8192..+8128 (not ±8128); the
  side sum −16384..+16256; the no-saturation conclusion holds.
- **C2 (load-bearing)** — the first draft's "reload-to-K counter" adds bus
  state that ticks every CCK even when off; replaced with the stateless
  `timing->cck % 64 == 0` predicate (the true display-hook shape — no new
  bus state, unattached run bit-identical).
- **C3** — mix by the accessor's published `side[x]`, not a hardcoded
  `ch0+ch3`/`ch1+ch2` list (which would re-encode the SRC-4 side map
  ADR-0045 D4 forbids re-deciding).
- **C4** — the K=64 guarantee is time-domain (64 CCK < the ~124-CCK
  minimum output period), not a frequency-domain anti-aliasing claim; the
  ≈28.9 kHz figure is NTSC, PAL ≈28.6 kHz.
- **C5** — the tap gates on `AM_OK`.
- **C6** — one underrun policy: hold the last sample.
- **C7** — the discipline guard excludes the accessor's defining TU
  `am_chipset.c` as well as the licensed caller `am_bus.c`.

All applied; per the project's pattern (PASS WITH CONDITIONS + conditions
applied proceeds) no further attempt was run before ratification.

## Ratification

Francesco ratified 2026-09-05 (post-Gate-2, the seven conditions applied)
with three binding conditions R1–R3, which remain in the ADR body:
R1 the underrun policy is a Platform Output behaviour not the emulated
machine's; R2 SPSC ring + by-value interface, multicore needs a lock-free
queue but no interface-shape change; R3 R0438's bring-up produces the
audio-path cost for RTF-3 closure, recorded together with the owed R0436
framebuffer-path cost.

## Gate 3 notes (from `gate3_implementation_notes.md`)

- **D6 wording residue (reconciled, not reopened):** D6's Files bullet
  said "the tap counter"; D2 and C2 make the tap STATELESS (no counter).
  C2 governs; implemented stateless. Struck from D6 at Gate 5.
- **Two test-authoring bugs found and fixed:** a `%%` format literal that
  printed through the `%s` CHECK macro; a fragile two-channel check that
  compared the accessor at a non-tap instant (passed by luck) — replaced
  with a deterministic at-the-tap-instant check.
- `am_machine_t` size assert 1,319,008 → 1,319,016 (one pointer on
  `am_bus_t`), updated in `main.c` and `mmu.h` per D6.
