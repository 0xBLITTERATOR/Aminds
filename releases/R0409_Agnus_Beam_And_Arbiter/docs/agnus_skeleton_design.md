# Agnus Skeleton — Design Document (R0409, Gate 1)

**Status:** design for ADR-0025 revision 3 (two Gate 2 FAILs, all
conditions applied; third attempt before freeze). Ground truth: the
research record **F-AG1…F-AG20** — the register sweep executed, two
Gate 0 errata on the record.

## 1. Shape

Three register groups join ADR-0023's $DFF000 word routing; the beam
reads flow from the master clock through a new explicit attach;
VERTB becomes the first custom-chip hardware interrupt source. The
arbiter is confirmed as-is (ADR-0025 D6): odd slots were never the
CPU's, and no other requester exists yet.

## 2. State and entry points

| item | where | note |
|---|---|---|
| `uint16_t dmacon` | chipset | stored mask $07FF; scalar, memcmp-safe |
| `am_chipset_custom_read/write` | existing | gains regs: DMACONR $002 R / DMACON $096 W (SET/CLR shared transcription, node0166); read composes BBUSY=0, BZERO=0 (I-7), bits 12-11 zero |
| `am_chipset_beam_read(const chipset, const timing, reg, *out)` | new | VPOSR $004 / VHPOSR $006 per ADR-0025 D2; LOF=**0** (I-6: F-AG10/F-AG12/F-AG19); **chip-ID bits 14-8 per profile — PAL $00, NTSC $10 (I-8 on F-AG16)**; bits 7-1 = 0 (ECS-only fields absent) |
| `am_memory_attach_timing(memory, timing)` | new | E3 attach, wired only in `am_machine_init`; NULL → placeholder (bench posture) |
| VERTB | chipset tick | at the existing `hpos==0 && vpos==0` observation: the set **folds into the tick's `changed` flag** (one derivation per CCK — ADR D5; note `changed` is currently scoped below the frame-wrap block, so the fold is a small real restructuring) |

Reset: `dmacon = 0` — **convention CC-13** over a genuine silence
(node0171 sources the reset's existence, nothing sources the value;
the "safe posture" phrasing is retired — ADR-0025 D3).

## 3. Register map delta ($DFF000 window)

| addr | reg | dir | source |
|---|---|---|---|
| $002 | DMACONR | R | chipset (stored \| I-7 zeros) |
| $004 | VPOSR | R | timing via beam_read |
| $006 | VHPOSR | R | timing via beam_read |
| $02A/$02C | VPOSW/VHPOSW | — | NOT claimed (ADR-0025 D4) → placeholder |
| $096 | DMACON | W | chipset SET/CLR |
| $01C/$01E/$09A/$09C | (R0407's four) | | unchanged |

Byte reads: the **ADR-0023 D2** lane rule (the code's own citation in
`timed_byte_read`; rev 2 mis-cited ADR-0024) applies to the new
claimed registers exactly as to R0407's (even byte = high, odd =
low); byte writes ignored (CC-7). All other addresses/directions: placeholder.

## 4. The long-word beam read

"VPOSR,VHPOSR can be read as long words" (F-AG7) — under the
existing per-cycle rule a 32-bit read of $004 is two word cycles
(VPOSR then VHPOSR), each at the window's class. NOTE, disclosed:
the two words are read one cycle apart, so hpos advances between
them — exactly what real hardware's two-cycle long-word read does;
no atomicity is invented.

## 5. Acceptance suites (Gate 3 shape)

New `tests/machine/test_agnus_skeleton.c`:
1. Beam: VHPOSR tracks `(vpos<<8)|hpos` at driven positions; V8 via
   VPOSR bit 0 at `vpos >= 256`; LOF reads 0 (I-6); **chip ID per
   profile: PAL VPOSR = $0000 at vpos<256, NTSC VPOSR = $1000
   (I-8)**. **Liveness must be assertable (the placeholder
   collision, NF-4): on PAL, VPOSR = $0000 for all vpos < 256 —
   byte-identical to the old placeholder — so liveness is proven
   through VHPOSR (which moves) and through a driven vpos >= 256;
   the bench-posture check asserts a CONTRAST that can fail (bench
   VHPOSR stays $0000 while the composed machine's moves).** **The `hpos = 227` case (Gate 2 condition 5): NTSC profile
   (`am_machine_init_with_profile`), read through
   `am_chipset_beam_read` directly** — through the bus it is
   unreachable, because ARBITRATED grants land only on even hpos —
   **and the expectation derives from the public `am_timing_line_length()`, never
   from a hardcoded vpos parity (H-1's phase stays conventional)**.
   Plus the emergent observable the parity rule creates: **every
   CPU-visible VHPOSR read lands on an even hpos** — asserted as
   such, the historically faithful consequence of F-AG3.
2. DMACON protocol: SET/CLR both directions, 0-bits untouched, mask
   $07FF, bits 12-11 inert, BBUSY/BZERO read 0 (I-7), bench posture.
3. VERTB chain: run a full frame boundary through the machine →
   INTREQ bit 5 latched (regardless of DMACON — D5's derivation);
   with INTEN+VERTB enabled → level-3 autovector entry at $06C;
   INTENA-gated (latch always, present gated); a SOFT-style set of
   bit 5 verified as a capability. First-frame gap asserted as
   documented (no VERTB before the first true wrap).
4. VPOSW/VHPOSW writes → placeholder (nothing moves).
5. Determinism: two machines through a frame, byte-identical.
6. Existing suites: the four enumerated sites
   (`test_machine_interrupts.c:79,457`,
   `test_memory_map.c:155,333,634`) survive numerically; the three
   carrying now-false text are reworded (documentary casualties, the
   R0400 precedent); `test_machine_cia` byte-unchanged
   (its full-frame elapse latches bit 5 but asserts only TOD and
   never enables — verified benign by the Gate 2 reviewer).

## 6. Accuracy classification (§17.6)

| mechanism | class | note |
|---|---|---|
| Beam registers | cycle-accurate in machine time — **on H-M7's substrate, named** | they READ the master clock's own counters; H8-H1 = hpos exact (280 ns = 1 CCK, triple-sourced incl. F-AG10); the VALUE depends on when the cycle is granted, so beam tests assert the composition, never positions reached by counting access costs (ADR-0025 D7) |
| DMACON | functional accuracy | register semantics complete; gating deferred WITH its requesters (stated, not silent) |
| VERTB latch instant | event-accurate | the frame wrap; "at line 0" is the wrap's own definition |
| LOF=0 (I-6), BBUSY/BZERO=0 (I-7), chip-ID bits 14-8 per profile — PAL $00 / NTSC $10 — with bits 7-1=0 (I-8), dmacon reset=0 (CC-13) | interpretations/conventions | named, reversible; discharge triggers: I-6 and the light pen at the **bitplane-DMA release (Agnus phase)**, I-7 at the blitter release, I-8's residuals (hex reading; unimplemented-bit rendering) and CC-13 by hardware evidence |
