# Agnus Skeleton — Design Document (R0409, Gate 1)

**Status:** design for ADR-0025 (Proposed). Gate 2 before freeze
(R0398). Ground truth: the research record F-AG1…F-AG9 (complete-
cache posture).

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
| `am_chipset_beam_read(const chipset, const timing, reg, *out)` | new | VPOSR $004 / VHPOSR $006 per ADR-0025 D2's exact compositions; LOF=1 (I-6) |
| `am_memory_attach_timing(memory, timing)` | new | E3 attach, wired only in `am_machine_init`; NULL → placeholder (bench posture) |
| VERTB | chipset tick | at the existing `hpos==0 && vpos==0` observation: `intreq |= BIT5`, then derive |

Reset: `dmacon = 0` (all disabled — the safe power-on posture; DMAEN
clear masks everything anyway once gating exists).

## 3. Register map delta ($DFF000 window)

| addr | reg | dir | source |
|---|---|---|---|
| $002 | DMACONR | R | chipset (stored \| I-7 zeros) |
| $004 | VPOSR | R | timing via beam_read |
| $006 | VHPOSR | R | timing via beam_read |
| $02A/$02C | VPOSW/VHPOSW | — | NOT claimed (ADR-0025 D4) → placeholder |
| $096 | DMACON | W | chipset SET/CLR |
| $01C/$01E/$09A/$09C | (R0407's four) | | unchanged |

Byte reads: the ADR-0024 lane rule applies to the new claimed
registers exactly as to R0407's (even byte = high, odd = low); byte
writes ignored (CC-7). All other addresses/directions: placeholder.

## 4. The long-word beam read

"VPOSR,VHPOSR can be read as long words" (F-AG7) — under the
existing per-cycle rule a 32-bit read of $004 is two word cycles
(VPOSR then VHPOSR), each at the window's class. NOTE, disclosed:
the two words are read one cycle apart, so hpos advances between
them — exactly what real hardware's two-cycle long-word read does;
no atomicity is invented.

## 5. Acceptance suites (Gate 3 shape)

New `tests/machine/test_agnus_skeleton.c`:
1. Beam: VHPOSR tracks `(vpos<<8)|hpos` at driven positions,
   including `hpos = 227` on a long line and V8 via VPOSR bit 0 at
   `vpos >= 256`; LOF reads 1; unused bits read 0.
2. DMACON protocol: SET/CLR both directions, 0-bits untouched, mask
   $07FF, bits 12-11 inert, BBUSY/BZERO read 0 (I-7), bench posture.
3. VERTB chain: run a full frame boundary through the machine →
   INTREQ bit 5 latched; with INTEN+VERTB enabled → level-3
   autovector entry at $06C; INTENA-gated (latch always, present
   gated); the R0407 SOFT-set path for bit 5 still works.
4. VPOSW/VHPOSW writes → placeholder (nothing moves).
5. Determinism: two machines through a frame, byte-identical.
6. Existing suites: `test_machine_interrupts` and `test_machine_cia`
   byte-unchanged; casualty sweep for probes of
   $002/$004/$006/$096 in existing tests (none known — verify).

## 6. Accuracy classification (§17.6)

| mechanism | class | note |
|---|---|---|
| Beam registers | cycle-accurate in machine time | they READ the master clock's own counters; H8-H1 = hpos exact (280 ns = 1 CCK, sourced) |
| DMACON | functional accuracy | register semantics complete; gating deferred WITH its requesters (stated, not silent) |
| VERTB latch instant | event-accurate | the frame wrap; "at line 0" is the wrap's own definition |
| LOF (I-6), BBUSY/BZERO (I-7) | interpretations | named, reversible, discharge triggers assigned to the playfield/blitter releases |
